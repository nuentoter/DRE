"""Rebuild paired outcomes from raw mode-rounds."""
import sys
sys.dont_write_bytecode=True
from run import read,times,median,random,json,Path,save


def gain(a,b):
    return 100*(1-a/b)


def paired(x,y,seed):
    g=[gain(a,b) for a,b in zip(x,y,strict=True)]
    rng=random.Random(seed)
    bs=sorted(median(rng.choices(g,k=len(g))) for _ in range(2000))
    return [median(g),bs[49],bs[1949],sorted(x)[95]/sorted(y)[95]]


def aggregate(blocks):
    def flat(m):
        return [v for b in blocks for v in b[m]]
    c=min('PDLMAK',key=lambda m:median(flat(m)))
    report=dict(control=c)
    for mode in sorted({c,'K'}):
        rng=random.Random(111)
        groups=[[gain(a,b) for a,b in zip(block['S'],block[mode],strict=True)] for block in blocks]
        bs=sorted(median([x for g in rng.choices(groups,k=len(groups))
                          for x in rng.choices(g,k=len(g))]) for _ in range(2000))
        ratio=sorted(flat('S'))[383]/sorted(flat(mode))[383]
        report[mode]=[median(sum(groups,[])),bs[49],bs[1949],ratio]
    return report


def analyze(folder):
    records=json.loads((folder/'summary.json').read_text())
    raw=[times(read(folder/f'{idx:02}.csv')) for idx in range(len(records))]
    rows=[]
    for idx,(r,t) in enumerate(zip(records,raw,strict=True)):
        control=min('PDLMAK',key=lambda m:median(t[m]))
        row=dict(idx=idx,control=control,oracle=min('PDLM',key=lambda m:median(t[m])))
        if 'S' in t:
            row['signed_ns']=median([a-b for a,b in zip(t['S'],t['K'])])
            for other in sorted({control,'K','U','O'}):
                row[other]=paired(t['S'],t[other],111+idx)
        rows.append(row)
    result=dict(rows=rows)
    if records[0]['case'][1]==1:
        for n in (1,2):
            blocks=[]
            for seed in range(611201,611205):
                group=[t for r,t in zip(records,raw) if r['case'][:2]==[seed,n]]
                if len(group)!=4:
                    raise ValueError('incomplete factorial')
                blocks.append({m:list(map(sum,zip(*(t[m] for t in group)))) for m in group[0]})
            result[str(n)]=aggregate(blocks)
    return result


if __name__=='__main__':
    folder=Path(sys.argv[1])
    save(folder/'paired.json',analyze(folder))
