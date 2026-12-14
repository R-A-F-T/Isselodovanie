"""Rebuild the shipped field recordings and station IDs. No network use in game."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import urllib.request
import wave
import zipfile

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Content' / 'Audio'
MANIFEST = json.loads((ROOT / 'Tools' / 'audio_sources.json').read_text('utf-8'))
RATE = 24000
BLOCK = 512
FRAMES = (BLOCK - 4) * 2 + 1
# Each exchange is one radio clip so pausing in the middle or switching off
# the handset cannot play a lone reply in the next session.
TRUCKERS = (
    ('Мужики, у переезда как там?', 'Уже открыли. Давай за мной, Серёг.'),
    ('Кто до Троицка? Чай будешь?', 'Буду. Вставай у кафе, за синей фурой.'),
    ('Коля, ты на связи? Приём.', 'Да слышу я, слышу. Тише сделай.'),
    ('Ни́ва, на обочине! Трос нужен?', 'Есть трос. Сейчас подтянем. Спасибо, брат!'),
)
SHOTS = {'start', 'stop', 'door', 'dog', 'horn', 'coldstart', 'gearbox', 'selector', 'blowoff', 'collision'}
WORDS = json.loads(re.search(r'const airchecks=(\[.*?\]);',
    (ROOT / 'Content' / 'Rules' / 'outing.js').read_text('utf-8'), re.S).group(1))


WORDS.extend([
    'Прерываем эфир. Водители сообщают об аварии. Место происшествия на экране приёмника.',
    'Урал эф эм. Настраивайтесь на длинную дорогу. Музыка до самого утра.',
    'Ноль часов, город спит. В эфире Ночной тракт. Всем своим на пятнадцатом, привет!',
    'Володь! Ты бельё из машинки достал? Опять весь вечер в гараже просидел!',
])

def download(cache, file):
    url, digest = MANIFEST['files'][file]
    path = cache / file
    if path.is_file() and hashlib.sha256(path.read_bytes()).hexdigest() == digest:
        return path
    print('Fetching', file)
    with urllib.request.urlopen(url, timeout=100) as response:
        payload = response.read(100_000_000)
    if hashlib.sha256(payload).hexdigest() != digest:
        raise ValueError(f'Unexpected SHA-256 for {file}')
    path.write_bytes(payload)
    return path


def render(name, source, start, length, hp, lp):
    import numpy as np
    # Match the IMA block length *before* encoding so FFmpeg never appends
    # silence to a loop. The blend wraps the end into the discarded head.
    ff = ['ffmpeg', '-v', 'error', '-nostdin', '-y']
    raw = subprocess.check_output(ff + ['-i', 'pipe:0', '-ss', str(start), '-t', str(length),
        '-ac', '1', '-ar', str(RATE), '-af', f'highpass=f={hp},lowpass=f={lp}',
        '-f', 'f32le', '-'], input=source)
    y = np.frombuffer(raw, '<f4').copy()
    y -= y.mean()
    if name in SHOTS or name.startswith(('voice', 'truck')):
        edge = min(360, len(y)//4)
        y[:edge] *= np.linspace(0, 1, edge)
        y[-edge:] *= np.linspace(1, 0, edge)
        y = np.pad(y, (0, (-len(y)) % FRAMES))
    else:
        blend = min(18000, len(y) // 10)
        keep = (len(y)-blend) // FRAMES * FRAMES
        fade = np.linspace(0, 1, blend)
        y[keep:keep+blend] = y[:blend] * np.sqrt(fade) + y[keep:keep+blend] * np.sqrt(1-fade)
        y = y[blend:keep+blend]
    y = np.tanh(.155 * y / max(1e-6, np.sqrt(np.mean(y*y))))
    pcm = (y*30200).astype('<i2').tobytes()
    subprocess.run(ff + ['-f', 's16le', '-ac', '1', '-ar', str(RATE), '-i', 'pipe:0',
        '-c:a', 'adpcm_ima_wav', '-block_size', str(BLOCK), '-bitexact', str(OUT/(name+'.wav'))],
        input=pcm, check=True)


def truck_radio(cache, speaker):
    import numpy as np
    from piper_tts import SynthesisConfig
    for i, exchange in enumerate(TRUCKERS):
        joined = []
        for j, phrase in enumerate(exchange):
            path = cache / f'truck{i}_{j}.wav'
            with wave.open(str(path), 'wb') as sound:
                speaker.synthesize_wav(phrase, sound, syn_config=SynthesisConfig(
                    length_scale=.94 if j else .98, noise_scale=.45, noise_w_scale=.49))
            with wave.open(str(path), 'rb') as sound:
                source_rate = int(sound.getframerate() * (1.055 if j else .934))
                raw = sound.readframes(sound.getnframes())
            # Narrow band with a brief squelch tail at each release of the key.
            audio = subprocess.check_output(['ffmpeg', '-v', 'error', '-nostdin',
                '-f', 's16le', '-ar', str(source_rate), '-ac', '1', '-i', 'pipe:0',
                '-af', 'highpass=f=390,lowpass=f=2450', '-ar', str(RATE), '-f', 'f32le', '-'], input=raw)
            line = np.frombuffer(audio, '<f4')
            rng = np.random.default_rng(i * 2 + j)
            hiss = rng.normal(0., .012, len(line) + 2112)
            hiss[:768] *= np.linspace(5., 1., 768)
            hiss[-2112:] *= np.linspace(8., 0., 2112)
            hiss[:len(line)] += .6 * np.tanh(line * 3.8)
            joined.extend([hiss, np.zeros(10560 if not j else 600)])
        path = cache / f'truck{i}.wav'
        with wave.open(str(path), 'wb') as sound:
            sound.setparams((1, 2, RATE, 0, 'NONE', 'not compressed'))
            sound.writeframes((np.concatenate(joined)*30200).astype('<i2').tobytes())
        render(f'truck{i}', path.read_bytes(), 0, 15, 320, 3150)


def rebuild(cache):
    cache.mkdir(parents=True, exist_ok=True)
    OUT.mkdir(parents=True, exist_ok=True)
    for name, (file, member, *trim) in MANIFEST['clips'].items():
        path = download(cache, file)
        if member:
            with zipfile.ZipFile(path) as archive:
                data = archive.read(member)
        else:
            data = path.read_bytes()
        render(name, data, *trim)
    from piper_tts import PiperVoice, SynthesisConfig
    model = download(cache, 'ru_RU-dmitri-medium.onnx')
    download(cache, model.name+'.json')
    speaker = PiperVoice.load(model)
    truck_radio(cache, speaker)
    for i, words in enumerate(WORDS):
        name = f'voice{i}'
        src = cache/(name+'.wav')
        with wave.open(str(src), 'wb') as sound:
            speaker.synthesize_wav(words, sound, syn_config=SynthesisConfig(
                length_scale=.98, noise_scale=.48, noise_w_scale=.53))
        render(name, src.read_bytes(), 0, 10, 155, 5480)


def verify():
    sizes = []
    for name in [*MANIFEST['clips'], *(f'voice{i}' for i in range(len(WORDS))),
                 *(f'truck{i}' for i in range(len(TRUCKERS)))]:
        audio = (OUT/(name+'.wav')).read_bytes()
        ok = (60 < len(audio) < 200_000 and audio[:4] == b'RIFF'
              and audio[8:16] == b'WAVEfmt ' and audio[52:56] == b'data'
              and struct.unpack_from('<HHI', audio, 20) == (17,1,RATE)
              and struct.unpack_from('<HHHH', audio, 32) == (BLOCK,4,2,FRAMES)
              and struct.unpack_from('<I', audio, 56)[0] == len(audio)-60
              and (len(audio)-60) % BLOCK == 0
              and max(audio[62::BLOCK]) <= 88)
        if not ok:
            raise ValueError(f'Invalid ADPCM in {name}')
        sizes.append(len(audio))
    print(f'{len(sizes)} mono IMA WAVs, {sum(sizes)} bytes total, largest {max(sizes)} bytes')


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('--check', action='store_true', help='Offline structural check only')
    args.add_argument('--cache', type=Path, default=ROOT/'Saved'/'AudioCache')
    options = args.parse_args()
    if not options.check:
        rebuild(options.cache)
    verify()
