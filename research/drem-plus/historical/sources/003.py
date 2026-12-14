import math, struct, json, time
N=65536
spf=list(range(N+1))
for p in range(2,math.isqrt(N)+1):
 if spf[p]==p:
  for j in range(p*p,N+1,p):
   if spf[j]==j: spf[j]=p
start=time.perf_counter(); payload=bytearray(); logs=[]; errors=[]; counts=[]
for n in range(1,N+1):
 x=n; factors=[]
 while x>1:
  p=spf[x]; e=0
  while x%p==0:x//=p;e+=1
  factors.append((p,e))
 b=bytes([len(factors)])+b''.join(struct.pack('<HB',p,e) for p,e in factors);payload.extend(b);counts.append(len(b))
 decoded=math.prod(p**e for p,e in struct.iter_unpack('<HB',b[1:]));assert decoded==n
 l=math.fsum(e*math.log(p) for p,e in factors);logs.append(l);errors.append(abs(math.exp(l)-n))
print(json.dumps(dict(count=N,exact_roundtrip=N,prime_bytes=len(payload),binary_bytes=N*2,max_log_decode_error=max(errors),rounded_log_correct=sum(round(math.exp(l))==n for n,l in enumerate(logs,1)),phase_unique={str(bits):len({round((l%(2*math.pi))/(2*math.pi)*(2**bits))%(2**bits) for l in logs}) for bits in (8,16,24,32)},elapsed_seconds=time.perf_counter()-start),indent=2))
