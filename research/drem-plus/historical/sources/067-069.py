import numpy as np, time,json,resource,zlib
rng=np.random.default_rng(6701)
# Gate: max error <= .005000001, compare actual compressed payloads including shared base.
rows=[]
for s in [.001,.01,.1,1.]:
 x=np.sin(np.arange(256)/20)+rng.normal(0,s,(128,256)); g=x.mean(0)
 d=np.rint(x/.01).astype('<i2'); r=np.rint((x-g)/.01).astype('<i2')
 rows.append(dict(spread=s,direct_error=float(abs(x-d*.01).max()),residual_error=float(abs(x-g-r*.01).max()),direct_bytes=len(zlib.compress(d.tobytes()))+9,residual_bytes=len(zlib.compress(g.astype('<f8').tobytes()+r.tobytes()))+9))
# 068: train crossover on separate batches; test selection against measured faster method.
def bench(q):
 def direct():return np.sin(q*.001)
 def table():return np.sin(np.arange(10000)*.001)[q]
 assert np.array_equal(direct(),table())
 out=[]
 for f in [direct,table]:
  ts=[]
  for _ in range(21):
   t=time.perf_counter_ns();f();ts.append(time.perf_counter_ns()-t)
  out.append(float(np.median(ts)))
 return out
sizes=[100,1000,10000,100000]; train=[bench(rng.integers(0,10000,n)) for n in sizes]; test=[bench(rng.integers(0,10000,n)) for n in sizes]
# 069: reuse inverse index vs rebuild; exact equality, include construction separately
q=rng.integers(0,10000,100000); v=rng.normal(size=10000)
t=time.perf_counter_ns();u,inv=np.unique(q,return_inverse=True);build=time.perf_counter_ns()-t
assert np.array_equal(v[q],v[u][inv]); timings={}
for name,f in [('direct',lambda:v[q]),('reuse',lambda:v[u][inv]),('rebuild',lambda:(lambda a:v[a[0]][a[1]])(np.unique(q,return_inverse=True)))]:
 ts=[]
 for _ in range(21):
  t=time.perf_counter_ns();f();ts.append(time.perf_counter_ns()-t)
 timings[name]=float(np.median(ts))
print(json.dumps(dict(residual=rows,forecast=dict(sizes=sizes,train_ns=train,test_ns=test,correct=int(sum(np.argmin(a)==np.argmin(b) for a,b in zip(train,test)))),index=dict(build_ns=build,bytes=u.nbytes+inv.nbytes,median_ns=timings),rss_kib=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss),indent=2))
