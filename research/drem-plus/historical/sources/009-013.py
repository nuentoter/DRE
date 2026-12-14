import numpy as np,json,zlib,time
from scipy.sparse import diags
from scipy.fft import fft,ifft
out={}
# 009 periodic nearest-neighbor linear oscillator network
r=np.random.default_rng(0);n=4096;t=np.arange(256)*.02;p=r.normal(size=n);v=r.normal(size=n);w=np.sqrt(1+2*.3*(1-np.cos(2*np.pi*np.arange(n)/n)));start=time.perf_counter();a=ifft(np.cos(t[:,None]*w)*fft(p)+np.sin(t[:,None]*w)*fft(v)/w,axis=1).real;spec=time.perf_counter()-start;q=p.copy();u=v.copy();hist=[];force=lambda q:-q+.3*(np.roll(q,1)+np.roll(q,-1)-2*q);start=time.perf_counter()
for _ in t:
 hist.append(q.copy());u+=.01*force(q);q+=.02*u;u+=.01*force(q)
step=time.perf_counter()-start;out['009']=dict(error=float(np.linalg.norm(a-hist)/np.linalg.norm(a)),rule_bytes=p.nbytes+v.nbytes+8,snapshot_bytes=a.nbytes,spectral_ms=spec*1000,step_ms=step*1000)
# 010 learned tile dictionary with residuals, held-out seeds
r=np.random.default_rng(0);tiles=r.integers(0,2,(8,512),dtype=np.uint8);train=np.repeat(tiles,4,axis=0);learn=np.unique(train,axis=0);rows=[]
for seed in range(10,20):
 r=np.random.default_rng(seed);ids=r.integers(0,8,512);a=tiles[ids].copy();a[np.arange(512),r.integers(0,512,512)]^=1;dist=np.count_nonzero(a[:,None,:]!=learn[None,:,:],axis=2);ix=dist.argmin(1);res=a^learn[ix];packed=np.packbits(a).tobytes();payload=np.packbits(learn).tobytes()+ix.astype('u1').tobytes()+zlib.compress(np.packbits(res).tobytes());assert np.array_equal(a,learn[ix]^res);rows.append(dict(grammar_bytes=len(payload),zlib_bytes=len(zlib.compress(packed)),dictionary_baseline_bytes=len(payload)))
out['010']=rows
# 011 random controls, fallback
rows=[]
for seed in range(10):
 r=np.random.default_rng(seed);a=r.integers(0,256,32768,dtype=np.uint8).tobytes();b=zlib.compress(a);encoded=(b'Z'+b) if len(b)<len(a) else b'R'+a;assert (zlib.decompress(encoded[1:]) if encoded[:1]==b'Z' else encoded[1:])==a;rows.append([len(a),len(b),len(encoded)])
out['011']=rows
# 012 closed world procedural baseline identical rules; discrete trajectories exact
r=np.random.default_rng(0);tiles=r.integers(0,2,(8,16,16,16),dtype=np.uint8);ids=r.integers(0,8,(8,8,8),dtype=np.uint8);p=r.integers(0,128,(4096,3),dtype=np.int16);v=r.integers(-1,2,(4096,3),dtype=np.int16);ticks=np.arange(256,dtype=np.int16);a=(p[None]+ticks[:,None,None]*v[None])%128;q=p.copy();hist=[]
for _ in ticks:hist.append(q.copy());q=(q+v)%128
payload=np.packbits(tiles).tobytes()+ids.tobytes()+p.tobytes()+v.tobytes();out['012']=dict(exact=bool(np.array_equal(a,hist)),candidate_bytes=len(payload),procedural_baseline_bytes=len(payload),compressed_history_bytes=len(zlib.compress(a.tobytes())),logical_cells=128**3,entities=4096)
# 013 scaled implicit queries
r=np.random.default_rng(0);ids=r.integers(0,8,(16,16,16),dtype=np.uint8);p=r.integers(0,256,(16384,3),dtype=np.int32);v=r.integers(-1,2,(16384,3),dtype=np.int32);i=r.integers(0,len(p),1000);t=r.integers(0,256,1000);start=time.perf_counter();ans=(p[i]+t[:,None]*v[i])%256;ms=(time.perf_counter()-start)*1000;ref=[]
for j,k in zip(i,t):
 q=p[j].copy()
 for _ in range(k):q=(q+v[j])%256
 ref.append(q)
out['013']=dict(exact=bool(np.array_equal(ans,ref)),query_ms=ms,representation_bytes=tiles.nbytes+ids.nbytes+p.nbytes+v.nbytes,logical_cells=256**3,entities=len(p))
print(json.dumps(out,indent=2))
