import numpy as np, json, time
rows=[]
q=np.arange(4096)/4096*2*np.pi
for seed in range(10):
 r=np.random.default_rng(seed)
 for kind in ('grid','offgrid','shared'):
  k=r.choice(np.arange(1,65),8,False).astype(float); l=k.copy() if kind=='shared' else r.choice(np.arange(1,65),8,False).astype(float)
  if kind=='offgrid': k+=r.uniform(-.4,.4,8);l+=r.uniform(-.4,.4,8)
  a,b=r.uniform(.2,1,(2,8));p,s=r.uniform(-np.pi,np.pi,(2,8))
  def direct(): return (np.cos(q[:,None]*k+p)@a)*(np.cos(q[:,None]*l+s)@b)
  def bind():
   d={}
   for i in range(8):
    for j in range(8):
     for sign in (1,-1):
      f=k[i]+sign*l[j]; c=a[i]*b[j]/2*np.exp(1j*(p[i]+sign*s[j]))
      if f<0:f=-f;c=c.conjugate()
      d[f]=d.get(f,0)+c
   return np.array(list(d)),np.array(list(d.values()))
  def evaluate():
   f,c=bind();return np.real(np.exp(1j*q[:,None]*f)@c)
  ref=direct(); f,c=bind();err=float(np.max(abs(evaluate()-ref)))
  def timing(fn):
   ts=[]
   for _ in range(5):
    t=time.perf_counter();fn();ts.append((time.perf_counter()-t)*1000)
   return float(np.median(ts))
  rows.append(dict(seed=seed,kind=kind,modes=len(f),error=err,direct_ms=timing(direct),bind_ms=timing(bind),bound_eval_ms=timing(evaluate)))
print(json.dumps(rows))
