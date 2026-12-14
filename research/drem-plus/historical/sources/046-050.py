import numpy as np, json, zlib, struct, time
r=np.random.default_rng(46); out={}
# 046 mixed exact blocks, tagged codecs
blocks=[bytes([i])*4096 for i in range(20)]+[r.integers(0,256,4096,dtype=np.uint8).tobytes() for _ in range(20)]+[(r.integers(0,256,32,dtype=np.uint8).tobytes()*128) for _ in range(20)]
def enc(b):return min([b'R'+b,b'Z'+zlib.compress(b)]+([b'C'+b[:1]] if b==b[:1]*4096 else []),key=len)
def dec(b):return b[1:] if b[:1]==b'R' else zlib.decompress(b[1:]) if b[:1]==b'Z' else b[1:]*4096
es=list(map(enc,blocks));out['046']={'exact':sum(dec(e)==b for e,b in zip(es,blocks)),'adaptive':sum(len(e)+4 for e in es),'zlib':sum(len(zlib.compress(b))+5 for b in blocks)}
# 047 billion cells, periodic tile; independent scalar reference
T=r.integers(0,2,(16,16,16),dtype=np.uint8);q=r.integers(0,1024,(100000,3));t=time.perf_counter();v=T[tuple((q%16).T)];elapsed=time.perf_counter()-t
ref=np.array([T[int(x)%16,int(y)%16,int(z)%16] for x,y,z in q]);out['047']={'cells':1024**3,'queries':len(q),'exact':int(sum(v==ref)),'bytes':len(np.packbits(T))+8,'query_ms':elapsed*1000}
# 048 recover affine field from samples, test held out and ambiguity
x=r.uniform(-1,1,(2000,3));a=np.c_[np.ones(len(x)),x];w=r.normal(size=4);y=a@w;fit=np.linalg.lstsq(a[:32],y[:32],rcond=None)[0];out['048']={'heldout':1968,'max_error':float(np.max(abs(a[32:]@fit-y[32:]))),'ambiguity':'Any nonzero function vanishing at training points is indistinguishable there.'}
# 049 bounded search over polynomial degree with held-out data
x=r.uniform(-1,1,200);y=2+3*x*x; candidates=[]
for d in range(7):
 p=np.polynomial.polynomial.polyfit(x[:100],y[:100],d);err=float(np.max(abs(np.polynomial.polynomial.polyval(x[100:],p)-y[100:])));candidates.append((d,err))
out['049']={'candidates':candidates,'selected':min(d for d,e in candidates if e<1e-10)}
# 050 integrated periodic terrain + ballistic integer entities + duplicate queries
pos=r.integers(0,1024,(16384,3),dtype=np.int32);vel=r.integers(-3,4,(16384,3),dtype=np.int32);ids=r.integers(0,len(pos),50000);ticks=r.integers(0,256,50000);ids=np.tile(ids,2);ticks=np.tile(ticks,2);keys=ids*256+ticks
start=time.perf_counter();p=(pos[ids]+vel[ids]*ticks[:,None])%1024;baseline=T[tuple((p%16).T)];direct=time.perf_counter()-start
start=time.perf_counter();u,inv=np.unique(keys,return_inverse=True);p2=(pos[u//256]+vel[u//256]*(u%256)[:,None])%1024;res=T[tuple((p2%16).T)][inv];cached=time.perf_counter()-start
out['050']={'queries':len(keys),'unique':len(u),'exact':int(sum(res==baseline)),'state_bytes':pos.nbytes+vel.nbytes+T.nbytes,'direct_ms':direct*1000,'dedup_ms':cached*1000}
print(json.dumps(out,indent=2))
