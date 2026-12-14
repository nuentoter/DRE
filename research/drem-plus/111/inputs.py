from array import array
from random import Random
from hashlib import sha256

N=16384

def cases(stage):
    if stage=='train':
        for seed in (611001,611002):
            for n in (512,4096):
                for s in (0,1):
                    yield seed,n,s,s,0
    if stage=='validation':
        for seed in (611101,611102):
            for n in (256,1536,3584):
                for flip in range(1+(n==1536)):
                    for s in (0,1):
                        for q in (0,1):
                            yield seed,n,s,q,flip
    if stage=='final':
        for seed in range(611201,611205):
            for n in (1,2):
                for s in (0,1):
                    for q in (0,1):
                        yield seed,n,s,q,0

def generate(seed,n,scatter,shuffle,flip):
    order=Random(seed+1)
    rng=Random(seed)
    mapping=list(range(N))
    if scatter:
        Random(seed+2).shuffle(mapping)
    r=[rng.randrange(256) for _ in range(N)]
    h=[]
    for x in range(N):
        z=x+seed
        for _ in range(10):
            z=((z^(z//8192))*2654435761)%4294967296
        h.append(z%65536+r[x])
    words=array('I',[seed,*mapping,*r])
    a=[0]*256
    answers=[]
    probes=[]
    schedule=[]
    for t in range(8):
        if n==1:
            count=384+448*t
            base=(seed+911*t)%N
        elif n==2:
            count=[128,512,5504,5120,192,320,4096,4608][t]
            base=(seed+139*t*t)%N
        elif seed>=611100:
            count=n+(1 if t%2 else -1)*(n//4)
            base=(seed+t*257)%N
        else:
            count=n
            base=0
        schedule.append(count)
        changes=[rng.randrange(N) for _ in range(12+18*(t%3))]
        for x in changes:
            h[x]+=1
        a=[(v+w+j+t)%N for j,(v,w) in enumerate(zip(a,a[1:]+a[:1]))]
        # Repeat a working set of up to 1024 logical cells each frame.
        ids=[(base+(j%1024 if n!=2 else -(j%1024)))%N for j in range(count)]
        if shuffle ^ (flip and t>=3):
            order.shuffle(ids)
        for j in range(8):
            b=(len(ids)//16)*2*j
            probes.append(mapping[ids[b]]//16==mapping[ids[b+1]]//16)
        words.extend([len(changes),*changes,count,*ids])
        answers.extend(h[x]+a[(x+1)%256] for x in ids)
    words.extend(answers)
    raw=words.tobytes()
    return raw,dict(sha256=sha256(raw).hexdigest(),votes=sum(probes),schedule=schedule,total=len(answers))
