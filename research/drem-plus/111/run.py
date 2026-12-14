"""Run one locked stage into a fresh folder. No historical results replaced."""
import sys
sys.dont_write_bytecode=True
import argparse
import csv
import hashlib
import json
import platform
import random
import resource
import subprocess
import tempfile
from pathlib import Path
from statistics import median
from inputs import cases, generate

ROOT=Path(__file__).resolve().parent
FLAGS=['-std=c++17','-O3','-Wall','-Wextra','-Werror']


def save(path,obj):
    with path.open('x') as file:
        json.dump(obj,file,indent=2)
        file.write('\n')


def limit():
    resource.setrlimit(resource.RLIMIT_AS,(1<<30,)*2)


def read(path):
    with path.open() as file:
        rows=list(csv.DictReader(file))
    grouped={m:[r for r in rows if r['mode']==m] for m in sorted(set(r['mode'] for r in rows))}
    if any([int(r['round']) for r in g]!=list(range(102)) for g in grouped.values()):
        raise ValueError('incomplete rounds')
    return grouped


def times(groups):
    return {m:[int(r['ns']) for r in g[1:]] for m,g in groups.items()}


def train(results):
    coeff=[]
    for mode,layout in [('P',1),('D',1),('L',1),('M',1),('L',0)]:
        y=[median(r['times'][mode][1] for r in results if r['case'][1:3]==[n,layout])
           for n in (512,4096)]
        slope=(y[1]-y[0])/(32768-4096)
        coeff.append([y[0]-4096*slope,slope])
    extra=median(r['select']['U']-r['select']['K'] for r in results)
    return dict(fit=coeff,extra=extra)


def predict(model,meta):
    costs=[max(1,a+b*meta['total']) for a,b in model['fit']]
    best=min(range(4),key=costs.__getitem__)
    buy=costs[4]<=.95*costs[best]
    switch=buy and meta['votes']>=32
    return dict(K='PDLM'[best],buy=buy,S='L' if switch else 'PDLM'[best],
                signed_ns=(costs[4]-costs[best] if switch else 0)+(model['extra'] if buy else 0))


def summary(g,info):
    t=times(g)
    return dict(info,times={m:[int(g[m][0]['ns']),median(v),sorted(v)[95],sorted(v)[99]]
                            for m,v in t.items()},
                rss=max(int(row['rss']) for v in g.values() for row in v),
                bytes=int(g['P'][0]['bytes']),blocks=int(g['L'][0]['blocks']),
                select={m:median(int(r['selection_ns']) for r in g[m][1:]) for m in g},
                choice={m:v[0]['choice'] for m,v in g.items()})


def run(stage,out,modelpath):
    out.mkdir(parents=True,exist_ok=False)
    model=json.loads(modelpath.read_text()) if stage!='train' else dict(fit=[[1,0]]*5,extra=0)
    inputs=[]
    for case in cases(stage):
        _,meta=generate(*case)
        info=dict(meta,case=list(case))
        if stage!='train':
            info.update(predict(model,meta))
        inputs.append(info)
    save(out/'locked.json',dict(model=model,fixtures=inputs))
    save(out/'environment.json',dict(cpu=next(l for l in Path('/proc/cpuinfo').read_text().splitlines()
         if 'model name' in l),ram=Path('/proc/meminfo').read_text().splitlines()[0],
         platform=platform.platform(),python=sys.version,flags=FLAGS,
         gcc=subprocess.check_output(['g++','--version'],text=True).splitlines()[0],
         hashes={f:hashlib.sha256((ROOT/f).read_bytes()).hexdigest()
                 for f in ('inputs.py','bench.cpp','protocol.md','run.py','analyze.py')}))
    results=[]
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp)
        subprocess.run(['g++',*FLAGS,ROOT/'bench.cpp','-o',d/'bench'],check=True)
        (d/'model').write_text(''.join(f'{a} {b}\n' for a,b in model['fit']))
        for idx,info in enumerate(inputs):
            blob,meta=generate(*info['case'])
            if meta['sha256']!=info['sha256']:
                raise ValueError('input drift')
            (d/'input').write_bytes(blob)
            path=out/f'{idx:02}.csv'
            with path.open('x') as log:
                subprocess.run([d/'bench',d/'input',d/'model',stage],preexec_fn=limit,
                               stdout=log,timeout=60,check=True)
            g=read(path)
            if stage!='train':
                for m in 'SK':
                    if any(row['choice']!=info[m] for row in g[m]):
                        raise ValueError('policy drift')
                if any(int(row['votes'])!=info['votes'] for row in g['U']):
                    raise ValueError('sample drift')
            results.append(summary(g,info))
            print(idx,info['case'],results[-1]['choice'].get('S','train'),flush=True)
    save(out/'summary.json',results)
    if stage=='train':
        save(out/'model.json',train(results))


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('stage',choices=['train','validation','final'])
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--model',type=Path,default=ROOT/'train/model.json')
    a=p.parse_args()
    run(a.stage,a.out,a.model)
