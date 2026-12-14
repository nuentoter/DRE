import numpy as np, json, resource, time, heapq
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import dijkstra
# Gates: perturbed soliton aligned modulus error <= .05; collision recovery <= .1; graph bounds never exceed exact and A* exact.
rng=np.random.default_rng(7001); n=2048; x=np.linspace(-40,40,n,endpoint=False); k=2*np.pi*np.fft.fftfreq(n,x[1]-x[0]); dt=.005
lin=np.exp(-.25j*dt*k*k)
def evolve(u,steps):
 for _ in range(steps):
  u=np.fft.ifft(lin*np.fft.fft(u)); u*=np.exp(1j*dt*abs(u)**2); u=np.fft.ifft(lin*np.fft.fft(u))
 return u
s=1/np.cosh(x); rows=[]
for a in [0,.01,.05,.1]:
 u=s*(1+a*rng.normal(size=n)); v=evolve(u,1000); rows.append(dict(perturbation=a,error=float(np.linalg.norm(abs(v)-s)/np.linalg.norm(s)),mass_relative=float(abs(np.sum(abs(v)**2)-np.sum(abs(u)**2))/np.sum(abs(u)**2))))
u=1/np.cosh(x+8)*np.exp(2j*x)+1/np.cosh(x-8)*np.exp(-2j*x); v=evolve(u,1600); target=abs(u); collision=float(np.linalg.norm(abs(v)-target)/np.linalg.norm(target))
# Grid with random positive edge weights, landmark A* versus Dijkstra (same heap implementation).
m=32; N=m*m; adj=[[] for _ in range(N)]; rr=[];cc=[];ww=[]
for i in range(N):
 for j in [i+1 if i%m<m-1 else -1,i+m if i+m<N else -1]:
  if j>=0:
   w=int(rng.integers(1,10)); adj[i].append((j,w));adj[j].append((i,w));rr.extend([i,j]);cc.extend([j,i]);ww.extend([w,w])
D=dijkstra(csr_matrix((ww,(rr,cc)),shape=(N,N)),indices=[0,m-1,N-m,N-1]); pairs=rng.integers(0,N,(100,2))
def search(s,t,h):
 q=[(h[s],0,s)]; dist={s:0}; count=0
 while q:
  _,g,i=heapq.heappop(q)
  if g!=dist[i]:continue
  count+=1
  if i==t:return g,count
  for j,w in adj[i]:
   z=g+w
   if z<dist.get(j,float('inf')):dist[j]=z;heapq.heappush(q,(z+h[j],z,j))
counts=[0,0]; errors=0; times=[0,0]
for s,t in pairs:
 h=np.max(abs(D-D[:,t,None]),axis=0); out=[]
 for a,b in enumerate([np.zeros(N),h]):
  start=time.perf_counter(); z,c=search(s,t,b);times[a]+=time.perf_counter()-start;counts[a]+=c;out.append(z)
 errors+=out[0]!=out[1]
print(json.dumps(dict(seed=7001,persistence=rows,collision_fixed_profile_error=collision,graph=dict(errors=errors,expanded=counts,search_seconds=times,index_bytes=D.nbytes),rss_kib=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss),indent=2))
