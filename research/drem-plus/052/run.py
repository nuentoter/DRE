import random,json,time,resource,platform,hashlib
from dataclasses import dataclass
@dataclass(frozen=True)
class Poly:
    coefficients: tuple
    def __post_init__(self):
        c=list(self.coefficients)
        if any(type(x) is not int for x in c): raise TypeError('integer coefficients required')
        while c and c[-1]==0: c.pop()
        object.__setattr__(self,'coefficients',tuple(c))
    def encode(self): return json.dumps(['Z[x]',self.coefficients],separators=(',',':')).encode()
    def direct(self,x): return sum(c*x**i for i,c in enumerate(self.coefficients))
    def horner(self,x):
        y=0
        for c in reversed(self.coefficients): y=y*x+c
        return y
pool={}
def intern(p): return pool.setdefault(p,p)
def finite_contract(a,b,domain,tol): return all(abs(a(x)-b(x))<=tol for x in domain)
r=random.Random(5201); ps=[intern(Poly(tuple(r.randint(-9,9) for _ in range(r.randint(1,13))))) for _ in range(100)]; xs=[[r.randint(-20,20) for _ in range(100)] for p in ps]
assert all(intern(Poly(p.coefficients+(0,0))) is p for p in ps)
assert all(p!=Poly((p.coefficients[0]+1,)+p.coefficients[1:]) if p.coefficients else p!=Poly((1,)) for p in ps)
times={}; outputs={}
for name in ('direct','horner'):
    ts=[]
    for _ in range(15):
        t=time.perf_counter_ns(); out=[getattr(p,name)(x) for p,xx in zip(ps,xs) for x in xx]; ts.append((time.perf_counter_ns()-t)/1e6)
    times[name]=sorted(ts); outputs[name]=out
assert outputs['direct']==outputs['horner']
assert not finite_contract(lambda x:(x+1.0)-x,lambda x:1.0,[1e16],1e-12)
assert finite_contract(lambda x:x*2,lambda x:x+x,[0.,1.,-1.,1e16],1e-12)
print(json.dumps(dict(seed=5201,exact_cases=10000,mutations_rejected=100,interned=100,unique_nodes=len(pool),float_negative_rejected=True,serialized_bytes=sum(len(p.encode()) for p in ps),times_ms=times,peak_rss_kib=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss,python=platform.python_version(),source_sha256=hashlib.sha256(open(__file__,'rb').read()).hexdigest()),indent=2))
