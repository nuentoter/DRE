import numpy as np, networkx as nx, json,time
from scipy.spatial.distance import pdist
r=np.random.default_rng(14019); out={}
# 014 frozen workload: direct vs dedup, cached, and combined
p=r.integers(0,1024,(16384,3));v=r.integers(-3,4,p.shape); q=r.integers(0,16384,50000); t=r.integers(0,256,50000); q=np.tile(q,2);t=np.tile(t,2); keys=q*256+t
ref=(p[q]+v[q]*t[:,None])%1024
u,inv=np.unique(keys,return_inverse=True)
def direct():return (p[q]+v[q]*t[:,None])%1024
def dedup():
 a,b=np.unique(keys,return_inverse=True);return ((p[a//256]+v[a//256]*(a%256)[:,None])%1024)[b]
def cached():return ((p[u//256]+v[u//256]*(u%256)[:,None])%1024)[inv]
out['014']={}
for f in (direct,dedup,cached):
 ts=[]
 for _ in range(15):
  s=time.perf_counter();a=f();ts.append((time.perf_counter()-s)*1000);assert np.array_equal(a,ref)
 out['014'][f.__name__]={'median_ms':float(np.median(ts)),'p95_ms':float(np.percentile(ts,95))}
out['014']['index_bytes']=u.nbytes+inv.nbytes
# 019 Laplacian component count and adjacency cospectral counterexample
G=nx.star_graph(4);H=nx.disjoint_union(nx.cycle_graph(4),nx.empty_graph(1)); spec=lambda g:np.linalg.eigvalsh(nx.to_numpy_array(g)); lap=lambda g:np.linalg.eigvalsh(np.diag([d for _,d in g.degree()])-nx.to_numpy_array(g))
out['019']={'adjacency_spectrum_error':float(max(abs(spec(G)-spec(H)))),'components':[nx.number_connected_components(g) for g in (G,H)],'laplacian_zero_counts':[int(sum(abs(lap(g))<1e-9)) for g in (G,H)],'cycle_ranks':[g.number_of_edges()-g.number_of_nodes()+nx.number_connected_components(g) for g in (G,H)]}
# 021 labeled rigid equivalence and perturbation
errs=[]; neg=[]
for _ in range(100):
 x=r.normal(size=(64,3));Q,_=np.linalg.qr(r.normal(size=(3,3)));y=x@Q+r.normal(size=3);d=pdist(x);errs.append(max(abs(d-pdist(y))));y[0]+=.01;neg.append(max(abs(d-pdist(y))))
out['021']={'positive_max':float(max(errs)),'negative_min':float(min(neg)),'positives':100,'negatives':100}
# 030 search polynomial expression via Horner and sparse power forms, exact integer held-out
wins=0; savings=[]
for _ in range(100):
 c=r.integers(-5,6,9).tolist();c=[a if r.random()<.4 else 0 for a in c];c[-1]=1
 def dense(x):return sum(a*x**i for i,a in enumerate(c))
 def horner(x):
  y=c[-1]
  for a in c[-2::-1]:y=y*x+a
  return y
 def sparse(x):return sum(a*x**i for i,a in enumerate(c) if a)
 # explicit cost model: power by repeated multiplication, coefficient multiply and sum
 costs=[sum(max(0,i-1)+1 for i in range(9))+8,16,sum(max(0,i-1)+1 for i,a in enumerate(c) if a)+sum(a!=0 for a in c)-1]; fs=[dense,horner,sparse];j=int(np.argmin(costs));assert all(fs[j](int(x))==dense(int(x)) for x in r.integers(-100,101,100));wins+=j!=0;savings.append(1-costs[j]/costs[0])
out['030']={'fixtures':100,'heldout_queries':10000,'selected_alternative':wins,'mean_model_cost_reduction':float(np.mean(savings))}
print(json.dumps(out,indent=2))
