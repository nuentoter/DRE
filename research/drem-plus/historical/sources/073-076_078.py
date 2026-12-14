import numpy as np, zlib, json, itertools, resource, time
r=np.random.default_rng(7301); out={}
a=r.integers(-100,100,(16,1,256),dtype=np.int32); x=a+r.integers(-2,3,(16,32,256),dtype=np.int32); d=x-a
p=zlib.compress(x.tobytes()); q=zlib.compress(a.tobytes())+zlib.compress(d.astype('int8').tobytes()); out['073']={'exact':bool(np.array_equal(x,a+d.astype('int8'))),'direct_bytes':len(p),'hierarchical_bytes':len(q)+8}
x=np.r_[np.array([-2**31,2**31-1],dtype=np.int64),r.integers(-2**31,2**31,10000,dtype=np.int64)]; d=np.diff(x,prepend=0);out['074']={'exact':bool(np.array_equal(x,np.cumsum(d))),'raw_bytes':x.astype('int32').nbytes,'delta_bytes':d.nbytes}
def enc(b): return min(b'R'+b,b'Z'+zlib.compress(b),key=len)
def dec(b):return b[1:] if b[:1]==b'R' else zlib.decompress(b[1:])
blocks=[bytes(4096),r.bytes(4096),bytes(range(256))*16]*30; out['075']={'exact':all(dec(enc(b))==b for b in blocks),'max_overhead':max(len(enc(b))-len(b) for b in blocks)}
# polynomial tuples, exact canonical coefficients; enumerate bounded expression grammar
P={(0,):'0',(1,):'1',(2,):'2',(0,1):'x'}; target=(1,2,1); counts=[]
for depth in range(3):
 old=list(P.items()); new=dict(P)
 for (a,s),(b,t) in itertools.product(old,repeat=2):
  for op,c in [('+',tuple(int(v) for v in np.polynomial.polynomial.polyadd(a,b))),('*',tuple(int(v) for v in np.convolve(a,b)))]:
   while len(c)>1 and c[-1]==0:c=c[:-1]
   new.setdefault(c,f'({s}{op}{t})')
 P=new;counts.append(len(P))
 if target in P:break
out['076']={'counts':counts,'expression':P.get(target),'exact_coefficients':target in P}
out['078']={'adaptive_bytes':sum(len(enc(b)) for b in blocks),'raw_bytes':sum(len(b)+1 for b in blocks),'zlib_bytes':sum(len(zlib.compress(b))+1 for b in blocks),'exact':all(dec(enc(b))==b for b in blocks)}
out['peak_rss_kib']=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss;print(json.dumps(out,indent=2))
