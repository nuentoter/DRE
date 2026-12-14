"""Independent per-stream checks of ordering, occupancy, storage and raw time summaries."""
import sys
sys.dont_write_bytecode=True
from array import array
import csv
import json
from pathlib import Path
from statistics import median
from inputs import cases,make


def require(x,detail):
    if not x:
        raise ValueError(detail)


def signature(data):
    words=array('I')
    words.frombytes(data)
    pos=0
    shared=[]
    for _ in range(4):
        # Seed, generation, layouts and initial state must match across the sweep.
        end=pos+2+4*16384
        shared.append(words[pos:end].tobytes())
        pos=end
        visits=[]
        count=0
        for _ in range(8):
            end=pos+1+words[pos]
            shared.append(words[pos:end].tobytes())
            pos=end
            n=words[pos]
            count+=n
            shared.append(n)
            visits.extend(words[pos+1:pos+1+n])
            pos+=n+1
        # Normalize logical block IDs to order of first appearance.
        ordinal={}
        shared.append([ordinal.setdefault(x//16,len(ordinal)) for x in visits])
        require(len(ordinal)==64,'coverage')
        pos+=count
    require(pos==len(words),'wire length')
    return shared


def audit(stage):
    root=Path(stage)
    results=json.loads((root/'summary.json').read_text())['results']
    baseline={}
    for i,(case,r) in enumerate(zip(cases(stage),results,strict=True)):
        raw,meta=make(*case)
        sig=signature(raw)
        require(baseline.setdefault(case[:2],sig)==sig,case)
        require(meta==json.loads((root/f'{i:02}.json').read_text()),case)
        with (root/f'{i:02}.csv').open() as stream:
            rows=list(csv.DictReader(stream))
        for m,t in r['times'].items():
            group=[x for x in rows if x['mode']==m]
            ns=sorted(int(x['ns']) for x in group[1:])
            require(t[:4]==[int(group[0]['ns']),median(ns),ns[95],ns[99]],(case,m))
            expected=(0 if m in 'PA' else 65536 if m in 'MD' else 8192 if m=='Q'
                      else 4480 if m=='R' else 4352 if m in 'LH' else 135424)
            require(all(int(x['aux'])==expected for x in group),(case,m))
    print(stage,len(results),'matched schedules, normalized order, inputs, storage and time summaries')


for arg in sys.argv[1:]:
    audit(arg)
