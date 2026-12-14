"""Separate counter collection and static instruction audit. Never use final inputs."""
import sys
sys.dont_write_bytecode=True
from run import ROOT,FLAGS,Path,build,limit,make,subprocess,tempfile,save
from collections import Counter
from random import Random
import os
import re


def inspect(tmp,out):
    src=ROOT.parent/'113/bench.cpp'
    subprocess.run(['g++',*FLAGS,'-fopt-info-vec-optimized='+str(out/'113.vec'),
                    '-c',src.name,'-o',tmp/'prior.o'],cwd=src.parent,check=True)
    counts={}
    for obj in ['a','s','prior.o']:
        code=subprocess.check_output(['objdump','-d','-C','--no-show-raw-insn',tmp/obj],text=True)
        sections=re.split(r'(?m)^[0-9a-f]+ <(.+)>:\n',code)
        for name,body in zip(sections[1::2],sections[2::2]):
            if name.startswith('obs_') or name.startswith('trial('):
                symbol='113_trial' if obj=='prior.o' else name
                if 'cold' in name:
                    continue
                counts[symbol]=dict(Counter(re.findall(r'(?m)^\s*[0-9a-f]+:\s+(\w+)',body)))
                if obj!='prior.o':
                    (out/(name+'.asm')).write_text(body.rstrip()+'\n')
    save(out/'instructions.json',counts)


def counters(tmp,out):
    raw,_=make(714001,'even',1,0)
    (tmp/'stream').write_bytes(raw)
    env=dict(os.environ,LC_ALL='C')
    rng=Random(714001)
    modes=[m+b for m in 'EVRW' for b in 'as']
    with (out/'perf.csv').open('x') as f:
        f.write('rep,mode,cycles,instructions,cache_misses\n')
        for rep in range(3):
            rng.shuffle(modes)
            for m in modes:
                log=out/f'{m}-{rep}.stat'
                args=['perf','stat','-x',';','-e','cycles:u,instructions:u,cache-misses:u',
                      '-o',log,'--',tmp/'bench',tmp/'stream',m]
                with (out/f'{m}-{rep}.csv').open('x') as stream:
                    p=subprocess.run(args,env=env,preexec_fn=limit,stdout=stream,
                                     capture_output=False,timeout=60,check=False)
                if p.returncode:
                    raise RuntimeError(f'perf returned {p.returncode}, {log}')
                metrics={}
                for line in log.read_text().splitlines():
                    items=line.split(';')
                    if len(items)>=3:
                        metrics[items[2].split(':')[0]]=items[0] if items[0].isdigit() else 'NA'
                values=[metrics.get(k,'NA') for k in ['cycles','instructions','cache-misses']]
                f.write(','.join([str(rep),m,*values])+'\n')
                print(rep,m,*values,flush=True)


if __name__=='__main__':
    out=Path(sys.argv[1]).resolve()
    out.mkdir(parents=True,exist_ok=False)
    with tempfile.TemporaryDirectory() as name:
        tmp=Path(name)
        build(tmp,out)
        inspect(tmp,out)
        counters(tmp,out)
