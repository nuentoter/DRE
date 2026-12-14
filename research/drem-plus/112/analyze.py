"""Validate streams, counter semantics, and paired timing uncertainty."""
import sys
sys.dont_write_bytecode=True
import csv
import json
import math
from pathlib import Path
from random import Random
from statistics import median
from inputs import make, cases, CAPS
from run import sources, save

CONTROLS=('P','D','M','A','Q32','Q128')
BLOCKS=tuple(prefix+str(cap) for prefix in 'BV' for cap in CAPS)
MODES=CONTROLS+BLOCKS+('J','C')


def check(ok,details):
    if not ok:
        raise ValueError(details)


def quant(x,p):
    return sorted(x)[math.ceil(len(x)*p)-1]


def paired(groups, candidate, control, key='ns'):
    # Each group contains paired rounds for one independent seed.
    x,y=[],[]
    gains=[]
    for group in groups:
        a,b=group[candidate][key],group[control][key]
        x.extend(a)
        y.extend(b)
        gains.append([100*(1-u/v) for u,v in zip(a,b,strict=True)])
    rng=Random(112)
    samples=[]
    for _ in range(2000):
        picks=gains if len(groups)==1 else rng.choices(gains,k=len(groups))
        samples.append(median([v for g in picks for v in rng.choices(g,k=len(g))]))
    return [median(sum(gains,[])),quant(samples,.025),quant(samples,.975),quant(x,.95)/quant(y,.95)]


def validate(mode,rows,traces):
    check([int(r['round']) for r in rows]==list(range(102)),mode)
    label=mode[1:] if mode in BLOCKS else '1024' if mode in ('J','C') else mode
    if label=='M':
        label='Q1024'
    ref=[sum(t['reference'].get(label,[0,0])[j] for t in traces) for j in range(2)]
    builds=4 if mode.startswith('B') else 2 if mode.startswith('V') or mode in ('J','C') else 0
    for r in rows:
        check([int(r['misses']),int(r['evictions'])]==ref,(mode,ref,r))
        check(int(r['maps'])==builds and int(r['bytes'])==32774*4 and int(r['ns'])>0,r)
    check(len({r['estimate'] for r in rows})==1,mode)


def load(folder,i,case):
    meta=json.loads((folder/f'{i:02}.json').read_text())
    check(meta==make(*case)[1],case)
    with (folder/f'{i:02}.csv').open() as stream:
        rows=list(csv.DictReader(stream))
    check(set(r['mode'] for r in rows)==set(MODES),case)
    data={}
    result=dict(case=case,peak=max(int(r['rss']) for r in rows),times={},counts={},
                truth=sum(t['distinct'] for t in meta['traces']))
    for m in MODES:
        g=[r for r in rows if r['mode']==m]
        validate(m,g,meta['traces'])
        data[m]={k:[int(r[k]) for r in g[1:]] for k in ('ns','build_ns','observe_ns','probe_ns')}
        t=data[m]['ns']
        result['times'][m]=[int(g[0]['ns']),median(t),quant(t,.95),quant(t,.99),
                            *[median(data[m][k]) for k in ('build_ns','observe_ns','probe_ns')]]
        result['counts'][m]=[int(g[0][k]) for k in ('misses','evictions','maps','estimate','cache_bytes')]
    c=min(CONTROLS,key=lambda m:median(data[m]['ns']))
    result['control']=c
    result['block_vs_control']={m:paired([data],m,c) for m in BLOCKS}
    result['reuse']={str(cap):{k:paired([data],f'V{cap}',f'B{cap}',k)
                               for k in ('ns','build_ns')} for cap in CAPS}
    return meta,data,result


def combine(pair):
    return {m:{'ns':[a+b for a,b in zip(pair[0][m]['ns'],pair[1][m]['ns'],strict=True)]}
            for m in MODES}


def analyze(folder):
    env=json.loads((folder/'environment.json').read_text())
    check(env['hashes']==sources(),'source drift')
    records=[]
    families={}
    total=0
    for i,case in enumerate(cases(env['stage'])):
        meta,data,result=load(folder,i,case)
        records.append(result)
        total+=sum(sum(t['schedule']) for t in meta['traces'])*len(MODES)*102
        if i%2==0:
            first=meta,data,result
        else:
            for a,b in zip(first[0]['traces'],meta['traces'],strict=True):
                for k in ('seed','version','schedule','multiset','distinct','adjacent'):
                    check(a[k]==b[k],k)
            check(first[2]['counts']['V32'][0]<result['counts']['V32'][0],case)
            check(first[2]['counts']['V1024'][0]==result['counts']['V1024'][0],case)
            families.setdefault(case[1],[]).append(combine([first[1],data]))
    aggregates={}
    for name,groups in families.items():
        med={m:median([v for g in groups for v in g[m]['ns']]) for m in MODES}
        c=min(CONTROLS,key=med.get)
        aggregates[name]=dict(control=c,median=med,primary=paired(groups,'V1024',c),
                              reuse=paired(groups,'V1024','B1024'))
    errors={name:sum(abs(r['counts'][m][3]/factor-r['truth']) for r in records)/len(records)
            for name,m,factor in [('adjacent','J',1),('known_four','J',4),('coverage','C',1)]}
    return dict(results=records,families=aggregates,mean_absolute_errors=errors,
                mode_rounds=len(records)*len(MODES)*102,observations=total,
                peak=max(r['peak'] for r in records))


if __name__=='__main__':
    folder=Path(sys.argv[1])
    obj=analyze(folder)
    if '--verify' in sys.argv:
        check(json.loads(json.dumps(obj))==json.loads((folder/'summary.json').read_text()),'summary drift')
    else:
        save(folder/'summary.json',obj)
    for k,v in obj['families'].items():
        print(k,v['control'],v['primary'],v['reuse'])
    print(obj['mean_absolute_errors'],obj['mode_rounds'],obj['observations'],obj['peak'])
