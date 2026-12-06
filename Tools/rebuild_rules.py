"""Rebuild one bundled native rules library. mac: Apple clang; win/linux: Zig 0.14.1."""
from argparse import ArgumentParser
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

p = ArgumentParser()
p.add_argument('platform', choices=['mac','linux','win'])
p.add_argument('--zig', default='zig')
args = p.parse_args()
root = Path(__file__).resolve().parents[1]
lib = root/'ThirdParty'/'AlderRules'
src = lib/'src'
sources = [str(src/'quickjs-amalgam.c'),str(src/'alder_vm.c')]
def run(*a): subprocess.run([str(x) for x in a], check=True)

with TemporaryDirectory() as d:
    build = Path(d)
    if args.platform == 'mac':
        slices = []
        for arch in ['arm64','x86_64']:
            objects = []
            for source in sources:
                obj = build/(Path(source).stem+arch+'.o')
                run('xcrun','clang','-O2','-g0','-fPIC','-fvisibility=hidden','-std=gnu11','-arch',arch,
                    '-mmacosx-version-min=12.0','-c',source,'-o',obj)
                objects.append(obj)
            archive=build/(arch+'.a')
            run('xcrun','libtool','-static','-o',archive,*objects)
            slices.append(archive)
        dest=lib/'lib/Mac/libAlderRules.a'
        dest.parent.mkdir(parents=True,exist_ok=True)
        run('xcrun','lipo','-create',*slices,'-output',dest)
    elif args.platform == 'linux':
        objects=[]
        for source in sources:
            obj=build/(Path(source).stem+'.o')
            run(args.zig,'cc','-target','x86_64-linux-gnu.2.28','-O2','-g0','-fPIC','-fvisibility=hidden','-std=gnu11','-D_GNU_SOURCE','-c',source,'-o',obj)
            objects.append(obj)
        dest=lib/'lib/Linux/libAlderRules.a'
        dest.parent.mkdir(parents=True,exist_ok=True)
        run(args.zig,'ar','rcs',dest,*objects)
    else:
        dest=root/'Binaries/ThirdParty/AlderRules/Win64/AlderRules.dll'
        dest.parent.mkdir(parents=True,exist_ok=True)
        run(args.zig,'cc','-target','x86_64-windows-gnu','-O2','-std=gnu11','-shared',
            '-DALDER_RULES_EXPORT=1','-s',*sources,'-Wl,--out-implib,'+str(build/'AlderRules.lib'),'-o',dest)
    print(dest)
