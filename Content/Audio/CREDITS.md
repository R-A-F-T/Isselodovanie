# Звук «Где-то на Урале»

Полевые записи для звукового движка распространяются по [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Ниже указаны авторы и исходные страницы. Для подготовки использованы общедоступные версии с Freesound (HQ) и файлы OpenGameArt. В игре звучат короткие обработанные фрагменты.

| Фрагмент | Запись и автор |
| --- | --- |
| classic | [412_rev.wav by Mihacappy](https://freesound.org/people/Mihacappy/sounds/871128/) |
| rev | [412_high2.wav by Mihacappy](https://freesound.org/people/Mihacappy/sounds/874247/) |
| diesel | [bluehdi_idle2.wav by Mihacappy](https://freesound.org/people/Mihacappy/sounds/819131/) |
| touring | [Car Engine Start, Idle, and Revving.wav by NHumphrey](https://freesound.org/people/NHumphrey/sounds/200973/) |
| sport | [Car Engine Contact Recording-Mini Cooper S 2019.wav by TheLittleCrow](https://freesound.org/people/TheLittleCrow/sounds/669618/) |
| compact | [SFX_Car_Engine_Outside_Idle.wav by GiocoSound](https://freesound.org/people/GiocoSound/sounds/401552/) |
| sedan | [Engine Idle by microman502](https://freesound.org/people/microman502/sounds/818291/) |
| moped | [Motorbike Idling.wav by lmbubec](https://freesound.org/people/lmbubec/sounds/119455/) |
| hatch, start, stop, door, horn | [car-sound-effects-pack-low-quality · GGBotNet](https://opengameart.org/content/car-sound-effects-pack-low-quality) |
| asphalt | [Car rolling on asphalt .wav by orlandorizo](https://freesound.org/people/orlandorizo/sounds/591079/) |
| gravel | [Car driving on a gravel dirt road, close recording of front wheel from outside by felix.blume](https://freesound.org/people/felix.blume/sounds/685231/) |
| tyres | [tire_rolling_1.wav by mhad](https://freesound.org/people/mhad/sounds/390798/) |
| traffic | [Highway far away by Daniel.T](https://freesound.org/people/Daniel.T/sounds/505474/) |
| train | [Electric train passing by by Globofonia](https://freesound.org/people/Globofonia/sounds/551001/) |
| dog | [Rural Distant Dog barks by Sadiquecat](https://freesound.org/people/Sadiquecat/sounds/737196/) |
| rain | [rain-loopable · Ylmir](https://opengameart.org/content/rain-loopable) |
| roof | [rain-on-window-loop · alxl](https://opengameart.org/content/rain-on-window-loop) |
| birds | [amb-morning-sounds-perfect-loop · Kresiek The Furry](https://opengameart.org/content/amb-morning-sounds-perfect-loop) |
| crickets | [cricket-sounds · syncopika](https://opengameart.org/content/cricket-sounds) |

Ведущий Серёга говорит по-русски. Реплики из `Content/Rules/outing.js` синтезированы заранее в Piper с помощью [Dmitri, medium, v1.0.0](https://huggingface.co/rhasspy/piper-voices/blob/v1.0.0/ru/ru_RU/dmitri/medium/MODEL_CARD). Датасет голоса выпущен под CC0. Для игры не нужны сеть, Python, речевая модель или сервис синтеза. Музыка «Радио двора» и дискотеки синтезируется в самой игре.

Реальные записи сгруппированы по тембру. Старые легковые машины получают слой звука ИЖ-412, спортивные используют контактную запись Mini Cooper S, для тяжёлых есть профиль Peugeot BlueHDi. Это художественный подбор по классам, без гарантии модельного совпадения. Тяга, обороты и скорость влияют на тембр и громкость. Дождь за стеклом использует отдельную запись капель на окне.

**R** в автомобиле или с колонкой «Волна» в руке включает локальный плейлист из папки Music. Повторное нажатие останавливает воспроизведение. Колонку можно поставить на землю или стол. Личные MP3 слышны только владельцу и не передаются в сеть. Общее радио и дискотека используют время ведущего игрока.

### Повторная подготовка

В репозитории уже есть готовые клипы. Для их пересборки нужны Python 3, FFmpeg с кодеком adpcm_ima_wav и пакеты `numpy`, `piper-tts==1.9.1`. В корне проекта выполните `python3 Tools/prepare_audio.py`. Скрипт проверяет SHA-256 исходных записей и голосовой модели по `Tools/audio_sources.json`. Из-за вариативности синтеза новые реплики могут немного отличаться от приложенных. Режим `--check` проверяет готовые клипы без загрузки исходников.

Все звуки этой папки рассчитаны на один стереомикшер с частотой 24 кГц. Монофонические WAV-файлы IMA ADPCM распаковываются в память один раз. В непрерывных записях сглажены стыки, убраны лишние низкие частоты и выровнена громкость. Если файла нет, сохраняются процедурные слои окружения, музыки и мотора.
