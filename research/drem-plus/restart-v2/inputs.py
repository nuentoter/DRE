"""Fresh little-endian fixture streams and independent arithmetic oracle."""
from array import array
import random
import sys

N = 128**2
counts = [2,8,8,1,1,4,1,4,2,4,1,1,4,2,2]


def fixture(i, f):
    seed = 510000 + 100*(97 if i == 98 else i) + (0 if i in (96,104) else f)
    rng = random.Random(seed)
    k = 10 if i not in (97,98) or f >= 4 else 1
    if i == 108 and f == 1:
        k = 0
    r = [rng.randrange(256 if i == 108 else 8) for _ in range(N)]
    if i == 96:
        r = [x//2048 for x in range(N)]
        if f:
            random.Random(seed+39).shuffle(r)
    if i == 107:
        r[:4] = [7,31,173,249]
    words = array('I', [seed, k, *r])
    heights = []
    for x, residual in enumerate(r):
        z = x + seed
        for _ in range(k):
            z = ((z ^ (z//8192))*2654435761) % 4294967296
        heights.append(z % 65536 + (17*x) % 256 + residual)
    agents = [0]*256
    expected, trace = [], []
    for t in range(8):
        q = 4096 if f & 1 else 128
        u = 512 if f & 2 else 8
        if i == 96:
            q = 512
        if i == 104:
            q = 1024 if t < 3 else (6144 if f else 80)
        if i == 105:
            q = [320,720,1600,3000][f]
        if i in (100,106,107):
            q = 3072
        if i == 108:
            q = [2304,4096,13000 if not t else 45,5000 if t%2 else 24][f]
        if i >= 109:
            u = 600 if t in (1,3,6) else 17
            q = [320,5100,640,4100,960,3500,1950,4080][(t+3*f+i)%8]
        trace.append([q,u])
        updates = [rng.randrange(N) for _ in range(u)]
        for x in updates:
            heights[x] += 1
        agents = [(a+b+j+t)%N for j,(a,b) in enumerate(zip(agents,agents[1:]+agents[:1]))]
        requests = []
        for j in range(q):
            x = rng.randrange(N)
            if i == 101:
                x = (j*53+t*89)%N
            elif i == 103:
                x = (x%384+1439*t)%N
            elif i == 105:
                x = (j*(j+1)//2+t*269)%N
            elif i == 107 and j < 4:
                x = j
            elif i == 109:
                x = (x%768+1987*t if f else j*j+17*j+733*t)%N
            elif i == 110:
                x = ((j//2)*(73 if j%2 else 113)+231*t if f else
                     int(f'{j:014b}'[::-1],2)+t*197)%N
            requests.append(x)
            expected.append(heights[(x+agents[x%256])%N]+agents[(x+1)%256])
        words.extend([u,*updates,q,*requests])
    words.extend(expected)
    if sys.byteorder != 'little' or words.itemsize != 4:
        raise RuntimeError('little-endian uint32 required')
    return words.tobytes(), dict(seed=seed, rounds=k, trace=trace, cells=[128,128],
                                 precision='uint32 exact', observations=len(expected))
