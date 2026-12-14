"""Independent v7 arithmetic oracle with complete, equal-work groups."""
from array import array
from hashlib import sha256
from random import Random
import sys

N = 16384


def cases(stage):
    seeds = (714001,714002) if stage=='pilot' else range(714101,714105)
    for seed in seeds:
        for family in (('even',) if stage=='pilot' else ('affine','alternate')):
            for spacing in (1,8):
                for shuffled in (0,1):
                    yield seed,family,spacing,shuffled


def sequence(s,family,spacing,shuffled):
    slots=list(range(64))
    schedule=[2]*8
    if family=='affine':
        slots=[(19*j+s)%64 for j in slots]
        schedule=[1,3,2,1,2,3,1,3]
    elif family=='alternate':
        Random(s+9).shuffle(slots)
        schedule=[4,1,1,2,1,2,4,1]
    rng=Random(s+13)
    ids=[]
    for turn in range(2):
        for batch in range(8):
            blocks=[]
            for j in range(8):
                slot=slots[batch*8+j]
                change=turn*(int(family=='affine')+int(family=='alternate')*(j%2))
                block=64*((s+batch+change)%16)+slot
                lanes=list(range(16))
                if shuffled:
                    rng.shuffle(lanes)
                blocks.append([16*block+x for x in lanes])
            for start in range(0,8,spacing):
                for lane in range(16):
                    ids.extend(b[lane] for b in blocks[start:start+spacing])
    return ids,[128*g for g in schedule]


def simulation(ids, width):
    cache={}
    misses=evictions=0
    for x in ids:
        key=x//width
        slot=key%(1024//width)
        if cache.get(slot)!=key:
            misses+=1
            evictions+=int(slot in cache)
            cache[slot]=key
    return [misses,evictions]


def make(seed,family,spacing,shuffled):
    if sys.byteorder!='little' or array('I').itemsize!=4:
        raise ValueError('requires little endian uint32')
    words=array('I')
    meta=dict(case=[seed,family,spacing,shuffled],traces=[])
    for index in range(4):
        s=seed*10+index
        rng=Random(s)
        ids,schedule=sequence(s,family,spacing,shuffled)
        r=[rng.randrange(256) for _ in range(N)]
        words.extend([s,*r])
        h=[]
        for x,res in enumerate(r):
            z=s+x
            for _ in range(10):
                z=((z^(z//8192))*2654435761)%4294967296
            h.append(z%65536+res)
        expected=[]
        a=[0]*256
        pos=0
        matched=array('I',r)
        for t,n in enumerate(schedule):
            changes=[rng.randrange(N) for _ in range(9+t*11)]
            for x in changes:
                h[x]+=1
                r[x]+=1
            a=[(v+w+j+t)%N for j,(v,w) in enumerate(zip(a,a[1:]+a[:1]))]
            req=ids[pos:pos+n]
            words.extend([len(changes),*changes,n,*req])
            matched.extend([len(changes),*changes,n])
            for j in range(0,n,128):
                group=req[j:j+128]
                matched.extend(sorted(group))
                blocks={x//16 for x in group}
                if len(set(group))!=128 or len({b%64 for b in blocks})!=8 or len(blocks)!=8:
                    raise ValueError('incomplete or conflicting group')
                for b in blocks:
                    offsets=[k for k,x in enumerate(group) if x//16==b]
                    if offsets!=list(range(offsets[0],offsets[0]+16*spacing,spacing)):
                        raise ValueError('unexpected first-use spacing')
            pos+=n
            expected.extend(h[x]+a[(x+1)%256] for x in req)
        if pos!=2048:
            raise ValueError('schedule')
        words.extend(expected)
        # Final residual words for independent byte-by-byte checkpoint verification.
        words.extend(r)
        block=simulation(ids,16)
        key=simulation(ids,1)
        if key!=[16*x for x in block]:
            raise ValueError('unequal work')
        meta['traces'].append(dict(seed=s,schedule=schedule,unique=len(set(ids)),block=block,
            key=key,span=spacing*15,matched=sha256(matched.tobytes()).hexdigest()))
    blob=words.tobytes()
    meta['sha256']=sha256(blob).hexdigest()
    return blob,meta
