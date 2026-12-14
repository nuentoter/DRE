import numpy as np, json, time
r=np.random.default_rng(39); out={}
# 039: low pass observation of smooth periodic field
x=np.arange(4096)*2*np.pi/4096; y=np.sin(x)+.3*np.cos(7*x)+.01*np.sin(100*x); f=np.fft.rfft(y)
out['039']={str(k):float(np.linalg.norm(np.fft.irfft(np.where(np.arange(len(f))<=k,f,0),n=len(x))-y)/np.linalg.norm(y)) for k in [1,7,100]}
# 040: shared query cache, overlapping observers
q=[r.choice(10000,2000,replace=False) for _ in range(8)]; union=np.unique(np.concatenate(q)); out['040']={'requests':16000,'unique':len(union),'saved':16000-len(union),'exact':bool(all(np.array_equal(np.sin(a),np.sin(union)[np.searchsorted(union,a)]) for a in q))}
# 041: interval sum using prefix index
v=r.integers(-100,101,100000,dtype=np.int64); p=np.r_[0,np.cumsum(v)]; a=r.integers(0,99000,1000); b=a+r.integers(1,1000,1000); out['041']={'correct':int(np.sum(p[b]-p[a]==np.array([v[i:j].sum() for i,j in zip(a,b)]))),'index_bytes':p.nbytes}
# 042: fit known frequencies on training only, extrapolate heldout
n=np.arange(2048); A=np.column_stack([np.sin(n*.03),np.cos(n*.03),np.sin(n*.07),np.cos(n*.07)]); y=A@np.array([1,.3,.2,.5]); pred=A[1024:]@np.linalg.lstsq(A[:1024],y[:1024],rcond=None)[0]; out['042']={'smooth_rmse':float(np.sqrt(np.mean((pred-y[1024:])**2))),'noise_rmse':float(np.sqrt(np.mean((pred-y[1024:]-r.normal(0,.1,1024))**2)))}
# 043: exact cancellation integer control
v=r.integers(-10000,10000,100000); w=r.integers(-10000,10000,100000); out['043']={'exact':bool(np.array_equal(v+w-v,w)),'ops_before':2*len(v),'ops_after':0}
# 044: spectral memory noisy signal
z=y+r.normal(0,.1,len(y)); fit=A@np.linalg.lstsq(A,z,rcond=None)[0]; out['044']={'raw_rmse':float(np.sqrt(np.mean((z-y)**2))),'fit_rmse':float(np.sqrt(np.mean((fit-y)**2))),'coefficient_bytes':32,'raw_bytes':z.nbytes}
# 045: choose actual serialized payload among raw, constant and zlib
import zlib
counts={}; total=0; base=0
for i in range(90):
 v=(np.full(4096,i,dtype=np.uint8) if i%3==0 else np.tile(np.arange(16,dtype=np.uint8),256) if i%3==1 else r.integers(0,256,4096,dtype=np.uint8)).tobytes(); options={'raw':b'R'+v,'zlib':b'Z'+zlib.compress(v)}
 if len(set(v))==1:options['constant']=b'C'+v[:1]
 k=min(options,key=lambda k:len(options[k])); d=options[k]; assert (d[1:] if k=='raw' else zlib.decompress(d[1:]) if k=='zlib' else d[1:]*4096)==v; counts[k]=counts.get(k,0)+1;total+=len(d);base+=len(options['zlib'])
out['045']={'choices':counts,'bytes':total,'zlib_bytes':base}
print(json.dumps(out,indent=2))
