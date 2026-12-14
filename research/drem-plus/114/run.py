"""Archive raw evidence before analysis, refuse existing destinations."""
import sys
sys.dont_write_bytecode=True
import argparse
import hashlib
import json
from pathlib import Path
import platform
import resource
import subprocess
import tempfile
from inputs import cases, make

ROOT=Path(__file__).resolve().parent
FLAGS=['-std=c++17','-O3','-Wall','-Wextra','-Werror']


def limit():
    resource.setrlimit(resource.RLIMIT_AS,(1<<30,)*2)


def save(path, obj):
    with path.open('x') as stream:
        json.dump(obj,stream,indent=2)
        stream.write('\n')


def sources():
    return {name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest()
            for name in ('bench.cpp','observe.cpp','observation.hpp','inputs.py','protocol.md','run.py')}


def build(tmp,diagnostics=None,sanitize=False):
    flags=FLAGS if not sanitize else FLAGS+['-O1','-fsanitize=undefined','-fno-sanitize-recover=all']
    for suffix,extra in [('a',[]),('s',['-fno-tree-vectorize'])]:
        report=[f'-fopt-info-vec-optimized={diagnostics}/{suffix}.vec'] if diagnostics else []
        subprocess.run(['g++',*flags,*extra,*report,'-DSUFFIX='+suffix,'-c','observe.cpp',
                        '-o',tmp/suffix],cwd=ROOT,check=True)
    subprocess.run(['g++',*flags,'bench.cpp',tmp/'a',tmp/'s','-o',tmp/'bench'],cwd=ROOT,check=True)


def run(stage,out):
    out.mkdir(parents=True,exist_ok=False)
    save(out/'environment.json',dict(stage=stage,flags=FLAGS,scalar_extra="-fno-tree-vectorize",platform=platform.platform(),
         python=sys.version,compiler=subprocess.check_output(['g++','--version'],text=True).splitlines()[0],
         cpu=next(l for l in Path('/proc/cpuinfo').read_text().splitlines() if 'model name' in l),
         ram=Path('/proc/meminfo').read_text().splitlines()[0],hashes=sources()))
    with tempfile.TemporaryDirectory() as name:
        tmp=Path(name)
        build(tmp)
        for idx,case in enumerate(cases(stage)):
            data,meta=make(*case)
            save(out/f'{idx:02}.json',meta)
            (tmp/'stream').write_bytes(data)
            with (out/f'{idx:02}.csv').open('x') as stream:
                subprocess.run([tmp/'bench',tmp/'stream'],stdout=stream,check=True,
                               timeout=60,preexec_fn=limit)
            print(idx,*case,flush=True)


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('stage',choices=('pilot','final'))
    p.add_argument('--out',type=Path,required=True)
    args=p.parse_args()
    run(args.stage,args.out)
