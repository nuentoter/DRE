"""Independent oracle and permutation generation, no timing dependencies."""
from array import array
from hashlib import sha256
from random import Random
import sys

N=16384
CAP=64


def cases(stage):
    seeds=(713001,713002) if stage=='pilot' else range(713101,713105)
    families=('even',) if stage=='pilot' else ('rotate','mirror')
    for seed in seeds:
        for family in families:
            for lanes in (1,16):
                for clash in (0,1):
                    yield seed,family,lanes,clash


def maps(seed,v):
    rng=Random(seed*11+v)
    structured=[((x//16+37+113*v)%1024)*16+(x+3+4*v)%16 for x in range(N)]
    slots=list(range(64))
    rng.shuffle(slots)
    irregular=[0]*N
    for slot in range(64):
        banks=list(range(16))
        rng.shuffle(banks)
        for bank in range(16):
            lanes=list(range(16))
            rng.shuffle(lanes)
            for j,lane in enumerate(lanes):
                irregular[(bank*64+slot)*16+j]=(banks[bank]*64+slots[slot])*16+lane
    scatter=list(range(N))
    rng.shuffle(scatter)
    return structured,irregular,scatter


def requests(s,family,lanes,clash):
    rng=Random(s+333)
    step=17 if family=='rotate' else 1
    slots=[(s+step*j)%64 for j in range(64)]
    if family=='mirror':
        rng.shuffle(slots)
    blocks=[((s+j//32)%16)*64+slots[j%(32 if clash else 64)] for j in range(64)]
    if family=='even':
        order=blocks*2
        schedule=[256]*8
    elif family=='rotate':
        order=blocks+blocks[11:]+blocks[:11]
        schedule=[640,384,320,256,160,128,96,64]
    else:
        order=blocks+blocks[::-1]
        schedule=[64,448,96,416,128,384,160,352]
    ids=[b*16+(s+j%lanes)%16 for b in order for j in range(16)]
    if sum(schedule)!=len(ids) or len(set(ids))!=64*lanes:
        raise ValueError('occupancy')
    return ids,schedule


def simulate(ids,width,slots):
    tags={}
    hits={}
    misses=evictions=lazy=0
    for x in ids:
        block=x//width
        slot=block%slots
        if block!=tags.get(slot):
            misses+=1
            evictions+=int(slot in tags)
            tags[slot]=block
            hits[slot]=set()
        if x not in hits[slot]:
            lazy+=1
            hits[slot].add(x)
    return [misses,evictions,lazy]


def make(seed,family,lanes,clash):
    if sys.byteorder!='little' or array('I').itemsize!=4:
        raise ValueError('little endian uint32 required')
    data=array('I')
    meta=dict(case=[seed,family,lanes,clash],traces=[])
    for t in range(4):
        s=seed*10+t
        rng=Random(s)
        if t%2==0:
            layout=maps(seed,t//2)
        ids,schedule=requests(s,family,lanes,clash)
        base=[rng.randrange(256) for _ in range(N)]
        data.extend([s,t//2])
        for perm in layout:
            data.extend(perm)
        data.extend(base)
        h=[]
        for x,res in enumerate(base):
            z=s+x
            for _ in range(10):
                z=((z^(z//8192))*2654435761)%4294967296
            h.append(z%65536+res)
        agents=[0]*256
        answers=[]
        updates=[]
        cursor=0
        for tick,n in enumerate(schedule):
            changes=[rng.randrange(N) for _ in range(16+tick*3)]
            req=ids[cursor:cursor+n]
            cursor+=n
            data.extend([len(changes),*changes,n,*req])
            updates.extend(changes)
            for x in changes:
                h[x]+=1
            agents=[(a+b+j+tick)%N for j,(a,b) in enumerate(zip(agents,agents[1:]+agents[:1]))]
            answers.extend(h[x]+agents[(x+1)%256] for x in req)
        data.extend(answers)
        reference={'L':simulate(ids,16,CAP),'Q':simulate(ids,1,CAP*16)}
        for key,perm in zip('BIX',layout):
            reference[key]=simulate([perm[x] for x in ids],16,CAP)
        if not reference['L']==reference['B']==reference['I']:
            raise ValueError('unmatched physical conflicts')
        meta['traces'].append(dict(seed=s,version=t//2,schedule=schedule,
            updates=sha256(array('I',updates).tobytes()).hexdigest(),keys=len(set(ids)),
            blocks=len(set(x//16 for x in ids)),slots=len(set(x//16%64 for x in ids)),
            reference=reference))
    blob=data.tobytes()
    meta['sha256']=sha256(blob).hexdigest()
    return blob,meta
