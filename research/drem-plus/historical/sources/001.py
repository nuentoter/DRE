import numpy as np, json, time, zlib
N=4096;t=np.arange(N)/N
rows=[]
for seed in range(10):
 r=np.random.default_rng(seed)
 for kind in ('aligned','offgrid','noise'):
  k=r.choice(np.arange(1,100),8,replace=False).astype(float); k+=r.uniform(-.4,.4,8) if kind=='offgrid' else 0
  a=r.uniform(.2,1,8); p=r.uniform(-np.pi,np.pi,8)
  y=np.cos(2*np.pi*t[:,None]*k+p)@a if kind!='noise' else r.normal(size=N)
  start=time.perf_counter(); f=np.fft.rfft(y); ix=np.argsort(abs(f))[-8:]; sparse=np.zeros_like(f);sparse[ix]=f[ix]; pred=np.fft.irfft(sparse,n=N); fft_ms=(time.perf_counter()-start)*1000
  # Fit continuous frequencies from data, not generator parameters.
  from scipy.optimize import least_squares
  start=time.perf_counter(); residual=y.copy(); modes=[]
  for j in range(8):
   i=int(np.argmax(abs(np.fft.rfft(residual))[1:])+1); c=np.fft.rfft(residual)[i]*2/N
   def fun(v): return v[1]*np.cos(2*np.pi*t*v[0])+v[2]*np.sin(2*np.pi*t*v[0])-residual
   v=least_squares(fun,[i,c.real,-c.imag],bounds=([max(0,i-1),-np.inf,-np.inf],[i+1,np.inf,np.inf]),max_nfev=30).x;modes.extend(v);residual+=fun(v)*0-(v[1]*np.cos(2*np.pi*t*v[0])+v[2]*np.sin(2*np.pi*t*v[0]))
  def model(v):
   v=v.reshape(-1,3); q=2*np.pi*t[:,None]*v[:,0];return np.sum(np.cos(q)*v[:,1]+np.sin(q)*v[:,2],axis=1)
  fit=least_squares(lambda v:model(v)-y,modes,max_nfev=60).x; ms=(time.perf_counter()-start)*1000
  err=lambda x:float(np.linalg.norm(x-y)/np.linalg.norm(y))
  rows.append(dict(seed=seed,kind=kind,raw_bytes=y.nbytes,zlib_bytes=len(zlib.compress(y.tobytes())),fft_bytes=8*20+8,fit_bytes=fit.nbytes+8,fft_error=err(pred),fit_error=err(model(fit)),fft_ms=fft_ms,fit_ms=ms))
print(json.dumps(rows,indent=2))
