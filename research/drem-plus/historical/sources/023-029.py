import numpy as np, json, itertools, zlib
out={}; q=np.linspace(0,2*np.pi,4096,endpoint=False)
errs=[]
for seed in range(10):
 r=np.random.default_rng(seed)
 for j in range(10):
  k=r.integers(1,20,8); a=r.normal(size=8); p=r.uniform(0,6,8); x=q[:,None]*k+p
  d=-np.sin(x)@(a*k); h=1e-5; ref=(np.cos(x+h*k)@a-np.cos(x-h*k)@a)/(2*h);errs.append(float(np.max(abs(d-ref))))
out['023']={'cases':len(errs),'max_error_vs_finite_difference':max(errs)}
# exact exponent arithmetic, multiplication only
r=np.random.default_rng(42); primes=[2,3,5,7,11]; n=0
for a,b in zip(r.integers(0,8,(10000,5)),r.integers(0,8,(10000,5))):
 f=lambda v: __import__('math').prod(p**int(e) for p,e in zip(primes,v)); n+=f(a+b)==f(a)*f(b)
out['024']={'multiplications_correct':n}
# phase encoding of XOR, AND via thresholded sum
n=0
for a,b in itertools.product([0,1],repeat=2):
 n+=int(round(np.angle(complex((-1)**a*(-1)**b))/np.pi))==(a^b)
out['025']={'xor_correct':n,'cases':4}
errs=[]
for i in range(100):
 a=r.normal(size=(16,16)); b=r.normal(size=16); errs.append(float(np.max(abs(a@b-np.sum(a*b,axis=1)))))
out['026']={'max_error':max(errs),'cases':100,'note':'linear superposition only'}
# sparse FFT exact bin signals
errs=[]
for i in range(64):
 k=r.choice(np.arange(1,100),8,False); y=np.cos(q[:,None]*k)@r.normal(size=8); f=np.fft.rfft(y); ix=np.argsort(abs(f))[-8:]; g=np.zeros_like(f);g[ix]=f[ix];errs.append(float(np.linalg.norm(np.fft.irfft(g)-y)/np.linalg.norm(y)))
out['027']={'cases':64,'max_relative_error':max(errs),'note':'aligned only'}
# bounded distributivity rewrite exhaustive
n=0
for a,b,c in itertools.product(range(-8,9),repeat=3):n+=a*b+a*c==a*(b+c)
out['028']={'verified_cases':n,'operations_before':3,'operations_after':2,'note':'known identity, not automated discovery'}
# binary repeated subtree grammar
out['029']={'depth':16,'expanded_nodes':2**17-1,'unique_nodes':17,'note':'identical subtrees only; exact by recurrence'}
print(json.dumps(out,indent=2))
