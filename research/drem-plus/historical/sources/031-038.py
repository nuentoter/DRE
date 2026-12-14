import numpy as np,json
r=np.random.default_rng(42); out={}
# 031 persistent localized packet under discrete diffusion
x=np.arange(256); a=np.exp(-((x-128)/8)**2); b=a.copy()
for _ in range(100): b+=.2*(np.roll(b,1)+np.roll(b,-1)-2*b)
out['031']={'mass_error':float(abs(a.sum()-b.sum())), 'peak_ratio':float(b.max()/a.max())}
# 032 translation via Fourier shift
f=np.fft.fft(a); k=np.fft.fftfreq(len(a)); b=np.fft.ifft(f*np.exp(-2j*np.pi*k*37)).real
out['032']={'error':float(np.max(abs(b-np.roll(a,37))))}
# 033-035 pair potential, velocity Verlet
for sign in [1,-1]:
 p=np.array([-1.,1.]);v=np.zeros(2);dt=.001
 def acc(p): return -sign*(p-p.mean())
 def energy(p,v):return .5*np.sum(v*v)+sign*.5*np.sum((p-p.mean())**2)
 e=energy(p,v); errors=[]
 for _ in range(1000):
  v+=dt/2*acc(p);p+=dt*v;v+=dt/2*acc(p);errors.append(abs(energy(p,v)-e))
 out['033' if sign==1 else '034']={'final_distance':float(p[1]-p[0]),'max_energy_error':float(max(errors)),'momentum':float(v.sum())}
out['035']={'max_energy_error':max(out['033']['max_energy_error'],out['034']['max_energy_error'])}
# 036 nearest-neighbor causal cone
b=np.zeros(257);b[128]=1
for _ in range(40):b=.5*b+.25*(np.roll(b,1)+np.roll(b,-1))
out['036']={'outside_cone_nonzero':int(np.count_nonzero(b[np.abs(np.arange(257)-128)>40]))}
# 037 Kuramoto all-to-all coupling
vals=[]
for seed in range(10):
 t=np.random.default_rng(seed).uniform(-np.pi,np.pi,128); initial=abs(np.exp(1j*t).mean())
 for _ in range(500):z=np.exp(1j*t).mean();t+=.02*2*np.imag(z*np.exp(-1j*t))
 vals.append([float(initial),float(abs(np.exp(1j*t).mean()))])
out['037']={'mean_initial':float(np.mean(vals,axis=0)[0]),'min_final':min(v[1] for v in vals)}
# 038 predator prey positive initial states, RK4
p=np.array([2.,1.]); hist=[]
def rhs(p):x,y=p;return np.array([x*(1-y),y*(x-1)])
def inv(p):return float(sum(p-np.log(p)))
e=inv(p)
for _ in range(10000):
 h=.01;k1=rhs(p);k2=rhs(p+h*k1/2);k3=rhs(p+h*k2/2);k4=rhs(p+h*k3);p+=h*(k1+2*k2+2*k3+k4)/6;hist.append(p.copy())
out['038']={'min_pop':float(np.min(hist)),'max_pop':float(np.max(hist)),'invariant_error':abs(inv(p)-e)}
print(json.dumps(out,indent=2))
