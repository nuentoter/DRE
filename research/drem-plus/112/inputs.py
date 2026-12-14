"""Independent v7 arithmetic and cache expectations for DREM+112."""
from array import array
from hashlib import sha256
from random import Random
import sys

N = 16384
CAPS = (32, 128, 1024)


def cases(stage):
    seeds = (712001, 712002) if stage == 'pilot' else range(712101, 712105)
    families = ('small', 'large') if stage == 'pilot' else ('stride', 'banks')
    for seed in seeds:
        for family in families:
            for order in ('short', 'long'):
                yield seed, family, order


def sequence(seed, family, order):
    start = seed % 1024
    if family == 'stride':
        blocks = [(start+37*j)%1024 for j in range(160)]
        weights = [1,2,3,4,5,6,5,6]
    elif family == 'banks':
        blocks = [(start+8*(j//16)+j%8+512*((j//8)%2))%1024 for j in range(224)]
        weights = [1,1,10,4,1,12,2,1]
    else:
        blocks = [(start+j)%1024 for j in range(64 if family=='small' else 192)]
        weights = [4]*8
    width = 8 if order=='short' else len(blocks)
    ids = [16*b+8*(t%2)+lane for offset in range(0,len(blocks),width)
           for t in range(4) for b in blocks[offset:offset+width] for lane in range(8)]
    return ids, [w*len(blocks) for w in weights]


def simulate(keys, slots):
    tags = {}
    misses = evictions = 0
    for key in keys:
        slot = key % slots
        if tags.get(slot) != key:
            misses += 1
            evictions += int(slot in tags)
            tags[slot] = key
    return [misses, evictions]


def make(seed, family, order):
    if sys.byteorder != 'little' or array('I').itemsize != 4:
        raise ValueError('requires little-endian uint32')
    words = array('I')
    meta = dict(case=[seed,family,order], traces=[])
    for trace in range(4):
        s = seed*10+trace
        ids, schedule = sequence(seed+trace, family, order)
        rng = Random(s)
        version = trace//2
        # Preserve block membership, change the inverse and shift the physical block.
        keys = [(16*((x//16+version*17)%1024)+(x%16+version*3)%16) for x in range(N)]
        base = [rng.randrange(256) for _ in range(N)]
        words.extend([s,version,*keys,*base])
        blocks = [keys[x]//16 for x in ids]
        record = dict(seed=s,version=version,schedule=schedule,
                      multiset=sha256(array('I',sorted(ids)).tobytes()).hexdigest(),
                      distinct=len(set(blocks)), adjacent=sum(x==y for x,y in zip(blocks,blocks[1:])),
                      reference={})
        for cap in CAPS:
            record['reference'][str(cap)] = simulate(blocks,cap)
            record['reference']['Q'+str(cap)] = simulate(ids,cap*16)
        h = []
        for x,residual in enumerate(base):
            z = s+x
            for _ in range(10):
                z = ((z^(z//8192))*2654435761) % 4294967296
            h.append(z%65536+residual)
        a = [0]*256
        expected = []
        cursor = 0
        for t,count in enumerate(schedule):
            changes = [rng.randrange(N) for _ in range(8+24*(t%3))]
            requests = ids[cursor:cursor+count]
            cursor += count
            words.extend([len(changes),*changes,count,*requests])
            for x in changes:
                h[x] += 1
            a = [(v+w+i+t)%N for i,(v,w) in enumerate(zip(a,a[1:]+a[:1]))]
            expected.extend(h[x]+a[(x+1)%256] for x in requests)
        if cursor != len(ids):
            raise ValueError('schedule')
        words.extend(expected)
        meta['traces'].append(record)
    blob=words.tobytes()
    meta['sha256']=sha256(blob).hexdigest()
    return blob,meta
