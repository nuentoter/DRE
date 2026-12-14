import sys
sys.dont_write_bytecode=True
"""Replay the second campaign into a fresh directory, one iteration or a range."""
from pathlib import Path
import argparse
import csv
import hashlib
import json
import math
import platform
import random
import resource
import subprocess
import sys
import tempfile
from statistics import median
from inputs import fixture, counts

root = Path(__file__).resolve().parent
repo = root.parents[2]
sources = [root/'bench.cpp', root.parent/'epoch5/bridge.cpp', repo/'src/core.cpp']
flags = ['-O3','-Wall','-Wextra','-Werror']


def digest(data):
    return hashlib.sha256(data).hexdigest()


def save(path, obj):
    with path.open('x') as stream:
        json.dump(obj,stream,indent=2)
        stream.write('\n')


def limit():
    resource.setrlimit(resource.RLIMIT_AS,(1<<30,)*2)


def compile_native(tmp):
    objects = []
    for idx, source in enumerate(sources):
        obj = tmp/f'{idx}.o'
        subprocess.run(['g++','-std=c++20' if idx else '-std=c++17',*flags,
                        '-I',repo/'include','-c',source,'-o',obj],check=True)
        objects.append(obj)
    subprocess.run(['g++',*objects,'-o',tmp/'bench'],check=True)


def quant(v, p):
    return sorted(v)[math.ceil(len(v)*p)-1]


def compare(x,y,seed):
    gains = [100*(1-a/b) for a,b in zip(x,y,strict=True)]
    rng = random.Random(seed)
    boots = [median(rng.choices(gains,k=len(gains))) for _ in range(2000)]
    return [median(gains),quant(boots,.025),quant(boots,.975),quant(x,.95)/quant(y,.95),min(gains)]


def summarize(path,i,meta):
    with path.open() as stream:
        rows = list(csv.DictReader(stream))
    modes = sorted(set(x['mode'] for x in rows))
    groups = {m:[x for x in rows if x['mode']==m] for m in modes}
    if any([int(x['round']) for x in g]!=list(range(102)) for g in groups.values()):
        raise ValueError('incomplete timing')
    times = {m:[int(x['ns']) for x in g[1:]] for m,g in groups.items()}
    best = lambda allowed:min((m for m in modes if m[0] in allowed),key=lambda m:median(times[m]))
    control = best('PDLA')
    result = dict(meta,control=control,oracle=best('PDLCHJ'),peak=max(int(r['rssKiB']) for r in rows),
                  bytes=int(rows[0]['bytes']),entropy=float(rows[0]['entropy']),
                  agreement=float(rows[0]['adjacent_equal']),times={},pairs={})
    for m,v in times.items():
        g = groups[m]
        result['times'][m] = [int(g[0]['ns']),median(v),quant(v,.95),quant(v,.99)]
        if m in ('S0','W0','F0','B0','D0'):
            result[m] = {key:g[1][key] for key in ('selected','switches','rollback','table_peak')}
            for key in ('selection_ns','translation_ns'):
                result[m][key] = median(int(r[key]) for r in g[1:])
    pairs = [('D0','P0'),('C0',control),('S0',control),('W0','P0'),('F0','P0'),
             ('H0','P0'),('H0','D0'),('J0','P0'),('J0','D0'),('R0','H0'),('T0','H0'),('B0','H0')]
    for a,b in pairs:
        if a in times and b in times:
            result['pairs'][a+'/'+b] = compare(times[a],times[b],meta['seed'])
    if i == 98:
        gain,lower,*_ = result['pairs']['C0/'+control]
        choice = control[0]
        if choice == 'A':
            choice = 'D' if meta['observations']>16384 else 'P'
        result['decision'] = 'C' if gain>=10 and lower>0 else choice
    return result


def run(i,out,tmp):
    label = f'{i:03}'
    folder = out/label
    folder.mkdir()
    def prior(key):
        p = out/key
        return json.loads((p if p.exists() else root/key).read_text())
    model = 'D'*8
    if i>=103:
        train = prior('098/summary.json')
        model = ''.join(r['decision'] for r in train)
    if i==105:
        predictions = []
        for f in range(4):
            _,meta = fixture(i,f)
            slot = 4+int(meta['trace'][0][0]>=1024)
            t = train[slot]
            predictions.append(dict(slot=slot,dense=t['times']['D0'][1]<t['times']['P0'][1],
                                    training_pair=t['pairs']['D0/P0'],threshold=meta['observations']>16384))
        save(folder/'predictions.json',predictions)
    files = sources+[root/'run.py',root/'inputs.py',root.parent/'epoch5/world.cpp',repo/'include/dre/core.hpp',
                     root/'PROTOCOL.md',root/label/'protocol.md']
    save(folder/'environment.json',dict(model=model,flags=flags,platform=platform.platform(),python=sys.version,
         cpu=next(l for l in Path('/proc/cpuinfo').read_text().splitlines() if 'model name' in l),
         ram=Path('/proc/meminfo').read_text().splitlines()[0],
         compiler=subprocess.check_output(['g++','--version'],text=True).splitlines()[0],
         hashes={str(p.relative_to(repo)):digest(p.read_bytes()) for p in files}))
    results = []
    for f in range(counts[i-96]):
        data,meta = fixture(i,f)
        meta['sha256'] = digest(data)
        if i==98 and prior('097/summary.json')[f]['sha256']!=meta['sha256']:
            raise ValueError('unmatched training')
        inp = tmp/'stream'
        inp.write_bytes(data)
        path = folder/f'{f}.csv'
        with path.open('x') as log:
            subprocess.run([tmp/'bench',label,inp,model],stdout=log,timeout=60,check=True,preexec_fn=limit)
        r = summarize(path,i,meta)
        results.append(r)
        print(label,f,r['control'],r.get('decision',''),r['agreement'],flush=True)
    save(folder/'summary.json',results)
    if i==96 and (results[0]['entropy']!=results[1]['entropy'] or results[0]['agreement']<=results[1]['agreement']):
        raise ValueError('classification failed')


if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('first',type=int,choices=range(96,111))
    parser.add_argument('--through',type=int,choices=range(96,111))
    parser.add_argument('--out',required=True,type=Path)
    args = parser.parse_args()
    last = args.through or args.first
    if last<args.first:
        parser.error('invalid range')
    subprocess.run([sys.executable,root.parent/'foundation/catalog.py'],check=True)
    args.out.mkdir(parents=True,exist_ok=False)
    with tempfile.TemporaryDirectory() as name:
        tmp = Path(name)
        compile_native(tmp)
        for i in range(args.first,last+1):
            run(i,args.out,tmp)
