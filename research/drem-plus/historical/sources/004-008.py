import numpy as np, json,zlib,time
from scipy.spatial.distance import cdist
from scipy.linalg import eigh
out={}
# 004 spectral occupancy
x,y,z=np.meshgrid(*[np.linspace(-1,1,64)]*3,indexing='ij'); shapes=[x*x+y*y+z*z<.6, (np.sqrt(x*x+y*y)-.55)**2+z*z<.12, (x*x+y*y+z*z<.6)&(np.sin(13*x+4*y)+np.cos(9*z)>-.4)]
rows=[]
for a in shapes:
 f=np.fft.fftn(a); idx=np.argsort(abs(f.ravel()))[::-1]; row=[]
 for k in [128,1024,8192,65536]:
  g=np.zeros(f.size,complex);g[idx[:k]]=f.ravel()[idx[:k]]; b=np.fft.ifftn(g.reshape(a.shape)).real>.5;row.append([k,float((a&b).sum()/(a|b).sum()),k*20])
 rows.append(dict(raw_packed=32768,zlib=len(zlib.compress(np.packbits(a).tobytes())),spectral=row))
out['004']=rows
# 005 graph spectral embedding
rows=[]
for seed in range(10):
 r=np.random.default_rng(seed);p=r.random((256,3));d=cdist(p,p);w=np.exp(-d*d/.08);np.fill_diagonal(w,0);L=np.diag(w.sum(1))-w;v,u=eigh(L);q=u[:,1:4];e=cdist(q,q);scale=(d*e).sum()/(e*e).sum();rows.append(float(np.linalg.norm(e*scale-d)/np.linalg.norm(d)))
out['005']=rows
# 006 coupled linear oscillators analytic vs recurrence
rows=[]
for seed in range(10):
 r=np.random.default_rng(seed);a=r.normal(size=(32,32));K=a@a.T/32+np.eye(32);w,U=eigh(K);w=np.sqrt(w);p=r.normal(size=32);v=r.normal(size=32);dt=.01;t=np.arange(1024)*dt;exact=(np.cos(t[:,None]*w)*(U.T@p)+np.sin(t[:,None]*w)*(U.T@v)/w)@U.T; q=p.copy(); vel=v.copy(); hist=[]
 for _ in t:
  hist.append(q.copy());vel-=dt/2*(K@q);q+=dt*vel;vel-=dt/2*(K@q)
 rows.append(dict(error=float(np.linalg.norm(exact-hist)/np.linalg.norm(exact)),rule_bytes=K.nbytes+p.nbytes+v.nbytes,snapshot_bytes=exact.nbytes,zlib_bytes=len(zlib.compress(exact.tobytes()))))
out['006']=rows
# 007 repeated tiles dictionary vs packed zlib
rows=[]
for seed in range(10):
 r=np.random.default_rng(seed);tiles=r.integers(0,2,(8,16,16,16),dtype=np.uint8);ids=r.integers(0,8,(8,8,8),dtype=np.uint8);world=tiles[ids].transpose(0,3,1,4,2,5).reshape(128,128,128);packed=np.packbits(world).tobytes();payload=np.packbits(tiles).tobytes()+ids.tobytes();rest=np.unpackbits(np.frombuffer(payload[:4096],dtype=np.uint8)).reshape(8,16,16,16);ii=np.frombuffer(payload[4096:],dtype=np.uint8).reshape(8,8,8);assert np.array_equal(rest[ii].transpose(0,3,1,4,2,5).reshape(world.shape),world);rows.append(dict(dictionary_bytes=len(payload),zlib_bytes=len(zlib.compress(packed)),raw_bytes=len(packed)))
out['007']=rows
# 008 direct indexed tile query
r=np.random.default_rng(0);q=r.integers(0,128,(100000,3));a,b,c=q.T;start=time.perf_counter();ref=world[a,b,c];dense=time.perf_counter()-start;start=time.perf_counter();ans=tiles[ids[a//16,b//16,c//16],a%16,b%16,c%16];sparse=time.perf_counter()-start;out['008']=dict(exact=bool(np.array_equal(ref,ans)),dense_ms=dense*1000,tile_ms=sparse*1000,dense_bytes=world.nbytes,tile_bytes=tiles.nbytes+ids.nbytes)
print(json.dumps(out,indent=2))
