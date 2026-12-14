import numpy as np, json,time,resource,zlib,platform
from scipy.sparse.csgraph import shortest_path
from scipy.sparse import csr_matrix
R=np.random.default_rng(6501); O={}
def bench(f):
 t=[]
 for _ in range(7):
  s=time.perf_counter(); v=f();t.append((time.perf_counter()-s)*1000)
 return v,t
x=np.linspace(0,6,4096); a=R.normal(size=8); b=R.normal(size=8); k=np.arange(1,9); l=k+.31
f=lambda: (np.cos(x[:,None]*k)@a)*(np.cos(x[:,None]*l)@b)
g=lambda: .5*(np.cos(x[:,None]*(k[:,None]+l).ravel())+np.cos(x[:,None]*(k[:,None]-l).ravel()))@(a[:,None]*b).ravel()
u,t=bench(f);v,s=bench(g);O['053']=dict(error=float(max(abs(u-v))),factor_ms=t,expanded_ms=s)
q=R.integers(0,10000,100000); data=R.normal(size=10000)
def direct():return np.sin(data[q])
def cached():return np.sin(data)[q]
u,t=bench(direct);v,s=bench(cached);O['054']=dict(error=float(max(abs(u-v))),direct_ms=t,build_query_ms=s)
A=np.zeros((128,128));i=np.arange(127);A[i,i+1]=A[i+1,i]=1
for i,j in R.integers(0,128,(150,2)):
 if i!=j:A[i,j]=A[j,i]=1
D=shortest_path(csr_matrix(A),directed=False); L=D[::16]; B=np.max(abs(L[:,:,None]-L[:,None,:]),axis=0);O['055']=dict(overestimate=float(np.max(B-D)),exact_fraction=float(np.mean(B==D)),index_bytes=L.nbytes)
p=R.integers(0,100,4096);v=R.integers(-3,4,4096); ticks=R.integers(0,256,1000);ids=R.integers(0,4096,1000)
a,t=bench(lambda:p[ids]+v[ids]*ticks);b,s=bench(lambda:(p[None,:]+np.arange(256)[:,None]*v)[ticks,ids]);O['056']=dict(exact=bool(np.array_equal(a,b)),address_ms=t,history_ms=s)
# focusing NLS split step, exact stationary soliton modulus
x=np.linspace(-20,20,1024,endpoint=False);dx=x[1]-x[0];k=2*np.pi*np.fft.fftfreq(len(x),dx);u=1/np.cosh(x)+0j;initial=abs(u);dt=.002
for _ in range(500):
 u*=np.exp(1j*abs(u)**2*dt/2);u=np.fft.ifft(np.fft.fft(u)*np.exp(-.5j*k*k*dt));u*=np.exp(1j*abs(u)**2*dt/2)
O['057']=dict(relative_shape_error=float(np.linalg.norm(abs(u)-initial)/np.linalg.norm(initial)),mass_error=float(abs(np.sum(abs(u)**2)-np.sum(initial**2))*dx))
phase=R.normal(0,.05,128);freq=R.normal(0,.1,128)
for _ in range(500):phase+=.01*(freq+2*np.imag(np.mean(np.exp(1j*phase))*np.exp(-1j*phase)))
O['058']=dict(max_individual_error=float(max(abs(phase-phase.mean()))),order=float(abs(np.mean(np.exp(1j*phase)))))
values=R.integers(0,100,1024);cache={};hits=0;errors=0
for i in range(10000):
 j=int(R.integers(1024))
 if i%5==0:values[j]+=1;cache.pop(j,None)
 if j in cache:hits+=1
 else:cache[j]=int(values[j])**2
 errors+=cache[j]!=int(values[j])**2
O['059']=dict(hits=hits,errors=int(errors))
blocks=[bytes(4096),R.bytes(4096),b'abcd'*1024]; sizes=[]
for b in blocks:
 z=zlib.compress(b); enc=b'Z'+z if len(z)<len(b) else b'R'+b;assert (zlib.decompress(enc[1:]) if enc[0]==90 else enc[1:])==b;sizes.append(len(enc))
O['060']=dict(bytes=sizes,exact=True)
# bounded polynomial rewrite by exact coefficient equality
cases=0
for a in range(-8,9):
 for b in range(-8,9):
  for c in range(-8,9):assert a*(b+c)==a*b+a*c;cases+=1
O['061']=dict(exact_integer_cases=cases,identity='distributivity',autonomous=False)
# policy chooses cached table when query count exceeds table size; conventional adaptive uses same rule
for seed,key in [(6501,'062'),(6502,'064')]:
 r=np.random.default_rng(seed);d=r.normal(size=10000);rows=[]
 for n in [100,100000]:
  q=r.integers(0,len(d),n);direct=lambda:np.sin(d[q]);cache=lambda:np.sin(d)[q];policy=lambda:cache() if len(q)>len(d) else direct();a,t=bench(direct);b,s=bench(cache);c,p=bench(policy);e,h=bench(policy);rows.append(dict(n=n,exact=bool(np.array_equal(a,c) and np.array_equal(c,e)),direct_ms=t,cache_ms=s,policy_ms=p,matched_control_ms=h))
 O[key]=rows
# interacting ring state and irregular terrain, versioned query cache versus direct vectorized
r=np.random.default_rng(6503);terrain=r.integers(0,256,65536);state=r.integers(0,100,4096);queries=r.integers(0,4096,20000)
def world(shared):
 a=state.copy();out=[]
 for tick in range(32):
  a=(a+np.roll(a,1)+np.roll(a,-1))%257;f=lambda q:a[q]+terrain[(q+tick*31)%len(terrain)]
  if shared:
   q,inv=np.unique(queries,return_inverse=True);out.append(f(q)[inv])
  else:out.append(f(queries))
 return np.array(out)
a,t=bench(lambda:world(False));b,s=bench(lambda:world(True));O['063']=dict(exact=bool(np.array_equal(a,b)),direct_ms=t,shared_ms=s)
O['environment']=dict(python=platform.python_version(),numpy=np.__version__,peak_rss_kib=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss)
print(json.dumps(O,indent=2))
