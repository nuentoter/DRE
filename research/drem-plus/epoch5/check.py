"""Independent integer reconstruction, reading only initial residuals and event stream."""
import sys
def read():
    n,*v=map(int,input().split())
    assert len(v)==n
    return v
for f in (12,13):
    heights=read()
    for j in range(len(heights)):
        x=j+11000+f
        for _ in range(6):
            x=((x^(x>>13))*2654435761)&0xffffffff
        heights[j]+=(x&65535)+(j*17)%256
    agents=[0]*256
    expected=[]
    for t in range(12):
        for i in read():
            heights[i]+=1
        agents=[(v+w+i+t)%16384 for i,(v,w) in enumerate(zip(agents,agents[1:]+agents[:1]))]
        for j in read():
            expected.append(heights[(j+agents[j%256])%16384]+agents[(j+1)%256])
    actual=read()
    if actual!=expected:
        sys.exit(f'fixture {f} failed')
    print(f,len(actual),'exact')
