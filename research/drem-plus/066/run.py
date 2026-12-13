import numpy as np,json,time,resource
rng=np.random.default_rng(6601)
rows=[]
for spread in [.001,.01,.1,1.]:
 x=rng.normal(0,spread,(128,256))+np.sin(np.arange(256)/20)
 g=x.mean(axis=0); r=x-g
 q=np.rint(r/.01).astype(np.int16)
 y=g+q*.01
 rows.append(dict(spread=spread,aggregate_error=float(np.max(abs(x-g))),residual_error=float(np.max(abs(x-y))),raw_bytes=x.nbytes,residual_bytes=g.nbytes+q.nbytes,exact_error=float(np.max(abs(x-(g+r))))))
print(json.dumps(dict(seed=6601,rows=rows,peak_rss_kib=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss),indent=2))
