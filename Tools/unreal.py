"""Build, prepare and launch with an installed Unreal Engine. Uses Epic's own UBT and UAT."""
import argparse
import json
import os
from pathlib import Path
import platform
import plistlib
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
UPROJECT=ROOT/'ALongLife.uproject'
HOST={'Windows':'Win64','Darwin':'Mac','Linux':'Linux'}.get(platform.system())
SUBDIR={'Win64':'','Mac':'Mac','Linux':'Linux'}
PREFERRED_ENGINE = 'UE_' + json.loads(UPROJECT.read_text(encoding='utf-8'))['EngineAssociation']

def locate(explicit=None):
    roots=[]
    if explicit: roots.append(Path(explicit))
    if os.getenv('UE_ROOT'): roots.append(Path(os.environ['UE_ROOT']))
    if HOST in ('Win64','Mac'):
        if HOST=='Win64':
            data=Path(os.environ.get('PROGRAMDATA',r'C:\ProgramData'))/'Epic/UnrealEngineLauncher/LauncherInstalled.dat'
        else:
            data=Path.home()/'Library/Application Support/Epic/UnrealEngineLauncher/LauncherInstalled.dat'
        if data.is_file():
            try:
                entries=json.loads(data.read_text(encoding='utf-8-sig')).get('InstallationList',[])
                ordered=sorted(entries,key=lambda e:(e.get('AppName','')==PREFERRED_ENGINE,e.get('AppName','')),reverse=True)
                roots.extend(Path(e['InstallLocation']) for e in ordered if e.get('AppName','').startswith('UE_5.'))
            except (ValueError,OSError,KeyError):pass
    defaults=[Path(os.getenv('PROGRAMFILES',r'C:\Program Files'))/'Epic Games'] if HOST=='Win64' else (
        [Path('/Users/Shared/Epic Games'),Path('/Users/Shared/UnrealEngine'),Path.home()/'Epic Games'] if HOST=='Mac' else
        [Path('/opt'),Path.home(),Path.home()/'Epic Games'])
    for base in defaults:
        roots.append(base/PREFERRED_ENGINE)
        roots.extend(sorted(base.glob('UE_5.*'),reverse=True))
        roots.append(base/'UnrealEngine')
    for candidate in roots:
        candidate=candidate.expanduser().resolve()
        if candidate.name=='Engine':candidate=candidate.parent
        version=candidate/'Engine/Build/Build.version'
        if version.is_file():
            data=json.loads(version.read_text(encoding='utf-8-sig'))
            if (data.get('MajorVersion'),data.get('MinorVersion',0))>=(5,8) and data['MajorVersion']==5:
                return candidate
    raise RuntimeError('Не найдена установка Unreal Engine 5.8 или новее. Укажите папку движка через UE_ROOT или --engine.')

def checked(args):
    args=list(map(str,args))
    print('>',subprocess.list2cmdline(args),flush=True)
    subprocess.run(args,cwd=ROOT,check=True)

PRIVACY={
    'NSMicrophoneUsageDescription':'Удерживайте U для разговора с друзьями в локальной игре.',
    'NSLocalNetworkUsageDescription':'Локальная сеть нужна, чтобы присоединиться к друзьям или создать комнату.',
}

def prepare_mac_privacy(ue,project=ROOT):
    # Use a project-owned copy. Never edit the installed editor or a signed app.
    dest=project/'Build/Mac/Resources'
    names=('Template-Info.plist','Template.plist','Info.plist')
    for folder in (dest,ue/'Engine/Build/Mac/Resources'):
        for name in names:
            source=folder/name
            if not source.is_file():continue
            data=source.read_bytes()
            try: info=plistlib.loads(data)
            except (ValueError,plistlib.InvalidFileException):continue
            if not isinstance(info,dict) or 'CFBundleIdentifier' not in info:continue
            if any(not info.get(k) for k in PRIVACY):
                for key,value in PRIVACY.items():
                    if not info.get(key):info[key]=value
                dest.mkdir(parents=True,exist_ok=True)
                target=dest/name
                staging=target.with_suffix('.plist.tmp')
                staging.write_bytes(plistlib.dumps(info,sort_keys=False))
                staging.replace(target)
            return
    print('Шаблон Info.plist не найден. Разрешение микрофона будет проверено в сборке.',file=sys.stderr)

def check_mac_privacy(project=ROOT):
    bundles=list((project/'Builds').rglob('ALongLife*.app/Contents/Info.plist'))
    if not bundles:
        print('Не найден Info.plist приложения для проверки микрофона.',file=sys.stderr)
        return False
    info=plistlib.loads(max(bundles,key=lambda p:p.stat().st_mtime_ns).read_bytes())
    missing=[key for key in PRIVACY if not info.get(key)]
    if missing:print('В приложении нет описаний доступа. Проверьте проект Xcode до подписи — '+', '.join(missing),file=sys.stderr)
    return not missing

def main():
    p=argparse.ArgumentParser(description='Где-то на Урале / Unreal Engine 5.8')
    p.add_argument('action',choices=['play','editor','package','test','review'],nargs='?',default='play')
    p.add_argument('--engine',help='папка установки UE, содержащая Engine')
    p.add_argument('--ready',action='store_true',help='быстрый запуск уже собранного проекта без сборки и импорта')
    args=p.parse_args()
    if HOST is None:raise RuntimeError('Требуется настольная система Windows, macOS или Linux.')
    full_xcode=Path('/Applications/Xcode.app/Contents/Developer')
    if HOST=='Mac' and full_xcode.is_dir():
        os.environ.setdefault('DEVELOPER_DIR',str(full_xcode))
    ue=locate(args.engine)
    scripts=ue/'Engine/Build/BatchFiles'
    binaries=ue/'Engine/Binaries'/HOST
    if HOST=='Mac':
        editor=binaries/'UnrealEditor.app/Contents/MacOS/UnrealEditor'
        cmd=editor
    elif HOST=='Win64':
        editor=binaries/'UnrealEditor.exe';cmd=binaries/'UnrealEditor-Cmd.exe'
    else:
        editor=binaries/'UnrealEditor';cmd=editor
    builder=scripts/SUBDIR[HOST]/('Build.bat' if HOST=='Win64' else 'Build.sh')
    if not editor.is_file() or not builder.is_file():raise RuntimeError('В указанной установке отсутствуют редактор или скрипт сборки.')
    if args.ready:
        if args.action!='play':raise RuntimeError('--ready применим только к play.')
        if not (ROOT/'Binaries'/HOST/'UnrealEditor.modules').is_file() or not (ROOT/'Content/Alder/Vehicles/skyline/SM_skyline_body.uasset').is_file():
            raise RuntimeError('Сначала запустите Play.command для сборки и импорта ресурсов.')
        checked([editor,UPROJECT,'/Engine/Maps/Entry?game=/Script/ALongLife.AlderGameMode','-game','-windowed','-ResX=1440','-ResY=900'])
        return
    checked([builder,'ALongLifeEditor',HOST,'Development','-Project='+str(UPROJECT),'-WaitMutex','-NoHotReloadFromIDE'])
    if not (ROOT/'Resources/Vehicles/prepared_skyline.glb').is_file():
        checked([sys.executable,ROOT/'Tools/vehicle_parts.py'])
    if not (ROOT/'Resources/Vehicles/lada_body.glb').is_file():
        checked([sys.executable,ROOT/'Tools/prepare_lada.py'])
    maps=ROOT/'Intermediate/UralMaps4'
    if any(not (maps/(name+'_'+role+'.png')).is_file() for name in ('Asphalt','Meadow') for role in ('Surface','Normal')):
        checked([sys.executable,ROOT/'Tools/create_surfaces.py','--district'])
    marker=ROOT/'Saved/AlderAssets.ready'
    if marker.is_file():marker.unlink()
    checked([cmd,UPROJECT,'-run=pythonscript',"-script=__import__('alder_assets').prepare_for_launch()",
             '-unattended','-nop4','-nosplash','-NullRHI','-NoHttp'])
    if not marker.is_file():
        raise RuntimeError('Редактор не подтвердил импорт ресурсов. Подробности в Saved/Logs/ALongLife.log.')
    if args.action=='package':
        if HOST=='Mac':prepare_mac_privacy(ue)
        uat=scripts/('RunUAT.bat' if HOST=='Win64' else 'RunUAT.sh')
        checked([uat,'BuildCookRun','-project='+str(UPROJECT),'-noP4','-platform='+HOST,
                 '-clientconfig=Development','-build','-cook','-stage','-pak','-iostore','-package',
                 '-archive','-archivedirectory='+str(ROOT/'Builds'),'-unattended','-utf8output'])
        if HOST=='Mac':check_mac_privacy()
    elif args.action=='test':
        report=ROOT/'Saved/Automation/Alder'
        index=report/'index.json'
        if index.is_file():index.unlink()
        checked([cmd,UPROJECT,'-unattended','-NullRHI','-nop4','-nosound','-NoHttp',
                 '-ExecCmds=Automation RunTests ALongLife.Native','-TestExit=Automation Test Queue Empty',
                 '-ReportExportPath='+str(report)])
        if not index.is_file():raise RuntimeError('Unreal не создал отчёт автоматической проверки.')
        result=json.loads(index.read_text(encoding='utf-8-sig'))
        if not result.get('succeeded') or result.get('failed') or result.get('notRun'):
            raise RuntimeError('Автотесты UE не подтвердили успешный результат: '+str(report))
    elif args.action=='review':
        # The development controller writes to an isolated profile, then exits.
        directory=ROOT/'Saved/VehicleReview'
        directory.mkdir(parents=True,exist_ok=True)
        names=('lada-cockpit','lada-steering','lada-exterior','skyline-cockpit','skyline-exterior',
               'road-monument','niva-cockpit','uaz-cockpit','first-person','smoke','steam','table',
               'rain','storm','bath-yard','bag','atlas','actions','market','club','kiosk','bite','rink','lake','crossing','blizzard',
               'niva-exterior','uaz-exterior','vaz2109-exterior','vaz2114-exterior',
               'priora-exterior','bmw-exterior','mark2-exterior','tractor-exterior')
        shots=[directory/f'{i:02}-{name}.png' for i,name in enumerate(names,1)]
        previous={p:p.stat().st_mtime_ns for p in shots if p.is_file()}
        checked([editor,UPROJECT,'/Engine/Maps/Entry?game=/Script/ALongLife.AlderGameMode',
                 '-game','-windowed','-ResX=1440','-ResY=900','-AlderVehicleReview','-unattended','-nop4'])
        missing=[p.name for p in shots if not p.is_file() or p.stat().st_size<100
                 or previous.get(p)==p.stat().st_mtime_ns]
        if missing:raise RuntimeError('Не получены новые кадры для проверки — '+', '.join(missing))
        print('Кадры для проверки —',directory)
    elif args.action=='play':
        checked([editor,UPROJECT,'/Engine/Maps/Entry?game=/Script/ALongLife.AlderGameMode','-game','-windowed','-ResX=1440','-ResY=900'])
    else:
        checked([editor,UPROJECT])

if __name__=='__main__':
    try:main()
    except (RuntimeError,OSError,subprocess.CalledProcessError) as error:
        print(str(error),file=sys.stderr)
        sys.exit(1)
