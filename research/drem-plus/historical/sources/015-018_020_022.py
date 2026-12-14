import numpy as np,json,zlib
from scipy.spatial.distance import pdist,squareform
from scipy.sparse.csgraph import shortest_path
from scipy.ndimage import label
from scipy.spatial import ConvexHull
out={}
for seed in range(10):
 r=np.random.default_rng(seed); x=r.normal(size=(256,3)); d=pdist(x); Q=np.linalg.qr(r.normal(size=(3,3)))[0]; e=np.max(abs(d-pdist(x@Q+r.normal(size=3))))
 out.setdefault('015',[]).append(float(e))
 for dim in range(1,7):
  x=r.normal(size=(128,dim))@np.linalg.qr(r.normal(size=(8,8)))[0][:dim]; s=np.linalg.svd(x-x.mean(0),compute_uv=False);out.setdefault('016',[]).append(int(sum(s>s[0]*1e-8))==dim)
 x=r.integers(0,4,(4096,5)); packed=np.sum(x*4**np.arange(5),axis=1); decoded=(packed[:,None]//4**np.arange(5))%4;out.setdefault('017',[]).append(bool(np.array_equal(x,decoded)))
 x=r.normal(size=(256,3)); d=squareform(pdist(x)); g=np.where(d<2,d,np.inf); g[np.arange(255),np.arange(1,256)]=d[np.arange(255),np.arange(1,256)]; g[np.arange(1,256),np.arange(255)]=d[np.arange(1,256),np.arange(255)]; np.fill_diagonal(g,0); D=shortest_path(g); L=D[:16]; pred=np.max(abs(L[:,:,None]-L[:,None,:]),axis=0); mask=np.isfinite(D)&np.isfinite(pred);out.setdefault('018',[]).append(float(np.linalg.norm((pred-D)[mask])/np.linalg.norm(D[mask])))
# 020 analytic finite difference curvature on graph surfaces at origin
for h in [.1,.01,.001]:
 for name,f,truth in [('plane',lambda x,y:0,0),('sphere',lambda x,y:1-np.sqrt(1-x*x-y*y),1),('saddle',lambda x,y:x*x-y*y,-4)]:
  xx=(f(h,0)+f(-h,0)-2*f(0,0))/h**2; yy=(f(0,h)+f(0,-h)-2*f(0,0))/h**2;out.setdefault('020',[]).append([h,name,float(xx*yy),truth])
# 022 finite queries of periodic and Thue-Morse rules
r=np.random.default_rng(42); q=r.integers(0,10**9,1000); a=[int(i).bit_count()%2 for i in q]; b=[sum(map(int,bin(int(i))[2:]))%2 for i in q];out['022']={'matches':sum(x==y for x,y in zip(a,b))}
print(json.dumps(out,indent=2))
