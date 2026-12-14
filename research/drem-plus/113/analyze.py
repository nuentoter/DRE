"""Validate streams, counter semantics, and paired timing uncertainty."""
import sys
sys.dont_write_bytecode=True
import csv
import json
import math
from pathlib import Path
from random import Random
from statistics import median
from inputs import make, cases
from run import sources, save

CONTROLS='PDMAQ'
BLOCKS='LRHBVIJXY'
MODES=CONTROLS+BLOCKS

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


def expected(mode,t):
    counts=t['reference']
    name={'H':'L','R':'L','V':'B','J':'I','Y':'X'}.get(mode,mode)
    misses,evictions,lazy=counts.get(name,[0,0,0])
    if mode=='M':
        misses=t['keys']
    evaluations=16*misses
    if mode in 'RQ':
        evaluations=lazy
    elif mode=='M':
        evaluations=misses
    elif mode=='D':
        evaluations=16384
    elif mode in 'PA':
        evaluations=sum(t['schedule'])
    return misses,evictions,evaluations


def load(folder,i,case):
    meta=json.loads((folder/f'{i:02}.json').read_text())
    check(meta==make(*case)[1],case)
    with (folder/f'{i:02}.csv').open() as stream:
        rows=list(csv.DictReader(stream))
    check(set(r['mode'] for r in rows)==set(MODES),case)
    data={}
    result=dict(case=case,peak=max(int(r['rss']) for r in rows),times={},counts={})
    for m in MODES:
        g=[r for r in rows if r['mode']==m]
        check([int(r['round']) for r in g]==list(range(102)),(case,m))
        counters=list(map(sum,zip(*(expected(m,t) for t in meta['traces']))))
        maps=4 if m in 'BIX' else 2 if m in 'VJY' else 0
        slots=0 if m in 'PA' else 16384 if m in 'DM' else 1024
        for r in g:
            check([int(r[k]) for k in ('misses','evictions','evaluations')]==counters,(case,r,counters))
            check(int(r['maps'])==maps and int(r['slots'])==slots and int(r['bytes'])==131096,r)
            check(int(r['ns'])>0 and int(r['aux'])>=slots*4,r)
        data[m]={k:[int(r[k]) for r in g[1:]] for k in ('ns','build_ns','observe_ns')}
        t=data[m]['ns']
        result['times'][m]=[int(g[0]['ns']),median(t),quant(t,.95),quant(t,.99),
                            median(data[m]['build_ns']),median(data[m]['observe_ns'])]
        result['counts'][m]=counters+[maps,slots,int(g[0]['aux'])]
    c=min(CONTROLS,key=lambda m:median(data[m]['ns']))
    result['control']=c
    result['fixed']=min(MODES,key=lambda m:median(data[m]['ns']))
    result['vs_control']={m:paired([data],m,c) for m in BLOCKS}
    result['pairs']={a+b:paired([data],a,b) for a,b in ['RL','HL','VH','JV','VB','JI','YX']}
    return meta,data,result


def analyze(folder):
    env=json.loads((folder/'environment.json').read_text())
    check(env['hashes']==sources(),'source drift')
    records=[]
    groups={}
    total=0
    fixed={}
    for i,case in enumerate(cases(env['stage'])):
        seed,family,lanes,clash=case
        meta,data,r=load(folder,i,case)
        signature=[(t['seed'],t['schedule'],t['updates'],t['blocks']) for t in meta['traces']]
        check(fixed.setdefault((seed,family),signature)==signature,case)
        check(all(t['blocks']==64 and t['keys']==64*lanes and t['slots']==(32 if clash else 64)
                  for t in meta['traces']),case)
        check(r['counts']['L'][2]==r['counts']['R'][2]*(16//lanes),case)
        records.append(r)
        groups.setdefault(family,{}).setdefault(seed,[]).append(data)
        total+=sum(sum(t['schedule']) for t in meta['traces'])*len(MODES)*102
        print(i,case,r['control'],r['fixed'],round(r['vs_control']['L'][0],2),flush=True)
    aggregates={}
    for family,seeds in groups.items():
        combined=[]
        for conditions in seeds.values():
            check(len(conditions)==4,family)
            combined.append({m:{'ns':list(map(sum,zip(*(d[m]['ns'] for d in conditions))))}
                             for m in MODES})
        med={m:median([v for g in combined for v in g[m]['ns']]) for m in MODES}
        c=min(CONTROLS,key=med.get)
        aggregates[family]=dict(control=c,median=med,primary=paired(combined,'L',c))
    eligible=[]
    if env['stage']=='pilot':
        for m in BLOCKS:
            for lanes in (1,16):
                for clash in (0,1):
                    g=[r['vs_control'][m] for r in records if r['case'][2:]==(lanes,clash)]
                    check(len(g)==2,'pilot pair')
                    if all(p[1]>0 for p in g):
                        eligible.append([m,lanes,clash])
    return dict(results=records,families=aggregates,pilot_pass=eligible,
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
        print(k,v['control'],v['primary'])
    print(obj['pilot_pass'],obj['mode_rounds'],obj['observations'],obj['peak'])
