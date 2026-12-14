"""Recreate reference data, validate every trial and estimate paired effects."""
import sys
sys.dont_write_bytecode=True
from run import Path, json, save, sources
from inputs import make, cases
from random import Random
from statistics import median
from math import ceil
import csv

MODES=[m+b for b in 'as' for m in 'PDMQEVRW']
CONTROLS=[m for m in MODES if m[0] in 'PDMQ']


def check(ok,detail):
    if not ok:
        raise ValueError(detail)


def quant(v,p):
    return sorted(v)[ceil(len(v)*p)-1]


def bootstrap_ranks():
    # Resampling ranks of the sorted paired gains is equivalent in distribution
    # to resampling original pairs. The median of 101 is an observed order statistic.
    rng=Random(714)
    return sorted(median(rng.choices(range(101),k=101)) for _ in range(2000))


RANKS=bootstrap_ranks()


def compare(groups,a,b):
    x,y=[],[]
    gains=[]
    for group in groups:
        x.extend(group[a])
        y.extend(group[b])
        gains.append([100*(1-u/v) for u,v in zip(group[a],group[b],strict=True)])
    if len(groups)==1:
        ordered=sorted(gains[0])
        lo,hi=ordered[RANKS[49]],ordered[RANKS[1949]]
    else:
        rng=Random(714)
        bs=sorted(median([v for g in rng.choices(gains,k=len(groups))
                          for v in rng.choices(g,k=101)]) for _ in range(2000))
        lo,hi=bs[49],bs[1949]
    return [median(sum(gains,[])),lo,hi,quant(x,.95)/quant(y,.95)]


def contrasts(groups,pooled=False):
    def best(build):
        return min((m for m in CONTROLS if m.endswith(build)),
                   key=lambda m:median([v for g in groups for v in g[m]]))
    controls={b:best(b) for b in ['','a','s']}
    pairs=[('Ra',controls['']),('Es','Ea'),('Rs','Ra')]
    for b in 'as':
        pairs.extend([(x+b,y+b) for x,y in ('RE','VE','RV','RW')])
        pairs.append(('R'+b,controls[b]))
    return dict(controls=controls,pairs={a+'/'+b:compare(groups,a,b) for a,b in dict.fromkeys(pairs)})


def validate(g,m,traces):
    check([int(r['round']) for r in g]==list(range(102)),m)
    block=[sum(t['block'][i] for t in traces) for i in range(2)]
    key=[sum(t['key'][i] for t in traces) for i in range(2)]
    distinct=sum(t['unique'] for t in traces)
    counts={'P':[0,0,8192,0,0], 'D':[0,0,65536,16384,65536],
            'Q':[*key,key[0],1024,8192], 'M':[distinct,0,distinct,16384,65536]}
    expected=counts.get(m[0],[*block,key[0],1024,4352 if m[0]=='E' else 4480])
    for row in g:
        check([int(row[k]) for k in ('misses','evictions','evals','slots','aux')]==expected,(row,expected))
        check(int(row['ns'])>int(row['observe_ns'])>0 and int(row['bytes'])==131096,row)


def load(folder,i,case):
    meta=json.loads((folder/f'{i:02}.json').read_text())
    check(meta==make(*case)[1],case)
    with (folder/f'{i:02}.csv').open() as log:
        rows=list(csv.DictReader(log))
    check(len(rows)==102*len(MODES),case)
    data={'ns':{},'observe_ns':{}}
    report=dict(case=case,peak=max(int(r['rss']) for r in rows),evals=0)
    for m in MODES:
        g=[r for r in rows if r['mode']==m]
        validate(g,m,meta['traces'])
        if m=='Ea':
            report['evals']=int(g[0]['evals'])
        for k in data:
            data[k][m]=[int(r[k]) for r in g[1:]]
    for k,v in data.items():
        report[k]=contrasts([v])
        report[k]['times']={m:[int(next(r[k] for r in rows if r['mode']==m)),
                               median(t),quant(t,.95),quant(t,.99)] for m,t in v.items()}
    return meta,data,report


def analyze(folder):
    env=json.loads((folder/'environment.json').read_text())
    check(env['hashes']==sources(),'input source drift')
    records=[]
    grouped={}
    matched={}
    for i,case in enumerate(cases(env['stage'])):
        seed,family,spacing,shuffled=case
        meta,data,r=load(folder,i,case)
        sig=[(t['matched'],t['block'],t['key'],t['unique']) for t in meta['traces']]
        check(matched.setdefault((seed,family),sig)==sig,'unmatched factorial')
        records.append(r)
        grouped.setdefault(family,{}).setdefault(seed,[]).append(data)
    families={}
    for family,seeds in grouped.items():
        families[family]={}
        for k in ('ns','observe_ns'):
            groups=[]
            for conditions in seeds.values():
                check(len(conditions)==4,family)
                groups.append({m:list(map(sum,zip(*(d[k][m] for d in conditions)))) for m in MODES})
            out=contrasts(groups)
            out['medians']={m:median([v for g in groups for v in g[m]]) for m in MODES}
            families[family][k]=out
    eligibility=[]
    if env['stage']=='pilot':
        for b in 'as':
            for spacing in (1,8):
                for shuffled in (0,1):
                    rows=[r['ns'] for r in records if r['case'][2:]==(spacing,shuffled)]
                    if len(rows)==2 and all(r['pairs']['R'+b+'/'+r['controls'][b]][1]>0 for r in rows):
                        eligibility.append([b,spacing,shuffled])
    trials=len(records)*len(MODES)*102
    return dict(results=records,families=families,mode_rounds=trials,observations=trials*8192,
                peak=max(r['peak'] for r in records),qualified=eligibility)


if __name__=='__main__':
    folder=Path(sys.argv[1])
    obj=analyze(folder)
    if '--verify' in sys.argv:
        check(json.loads(json.dumps(obj))==json.loads((folder/'summary.json').read_text()),'summary drift')
    else:
        save(folder/'summary.json',obj)
    for family,values in obj['families'].items():
        for k,r in values.items():
            print(family,k,r['controls'],{p:round(v[0],3) for p,v in r['pairs'].items()})
    print(obj['qualified'],obj['mode_rounds'],obj['observations'],obj['peak'])
