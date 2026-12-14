"""Non-overwriting master replay. Python 3.11+, GNU time, g++, historical dependencies."""
from pathlib import Path
import argparse,csv,hashlib,json,math,platform,random,resource,subprocess,sys,tempfile,time
from statistics import median
root=Path(__file__).resolve().parent
src=root/'epoch5'
repo=root.parents[1]
fixtures={96:[5,6],97:[0,1,2,3],98:[0,1,2,3],99:[0],100:[1],101:[0,1],102:[0,1],
          103:[0,1,2,3],104:[4,10],105:[8,9,3],106:[1],107:[1],108:[4,5,6,7],109:[10,11],110:[12,13]}
def limit():
    resource.setrlimit(resource.RLIMIT_AS,(1<<30,)*2)
def quant(x,p):
    return sorted(x)[math.ceil(len(x)*p)-1]
def compare(x,y,seed):
    gains=[100*(1-a/b) for a,b in zip(x,y,strict=True)]
    rng=random.Random(seed)
    bs=[median(rng.choices(gains,k=len(gains))) for _ in range(2000)]
    return [round(v,3) for v in (median(gains),quant(bs,.025),quant(bs,.975),quant(x,.95)/quant(y,.95))]
def analyze(file,i,f):
    rows=list(csv.DictReader(file.open()))
    groups={m:sorted([r for r in rows if r['mode']==m],key=lambda r:int(r['round'])) for m in sorted(set(r['mode'] for r in rows))}
    assert all([int(r['round']) for r in g]==list(range(22)) for g in groups.values())
    ns={m:[int(r['ns']) for r in g[1:]] for m,g in groups.items()}
    def best(modes):
        return min((m for m in ns if m[0] in modes),key=lambda m:median(ns[m]))
    control=best('DPCA')
    pair=lambda a,b:compare(ns[a],ns[b],100*i+f)
    stats={m:[int(groups[m][0]['ns']),median(x),quant(x,.95),quant(x,.99)] for m,x in ns.items()}
    result=dict(control=control,oracle=best('DPCAH'),times=stats,peak=max(int(r['rssKiB']) for r in rows),
                pairs={m+'/'+control:pair(m,control) for m in ns if m!=control})
    for a,b in ['AD','PD','HD','HP','SA','RH','TH','BH','WA']:
        if a+'0' in ns:result['pairs'][a+b]=pair(a+'0',b+'0')
    if i==97:
        c=best('DPC')
        g=pair('H0',c)
        result['choice']='H' if g[0]>=10 and g[1]>0 else c[0]
    return result
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--only',type=int,choices=fixtures)
    parser.add_argument('--range',nargs=2,type=int,metavar=('FIRST','LAST'))
    parser.add_argument('--out',type=Path,default=Path('runs')/time.strftime('%Y%m%d-%H%M%S'))
    parser.add_argument('--repeat',type=int,default=1,help='historical repetitions')
    a=parser.parse_args()
    out=a.out.resolve()
    out.mkdir(parents=True,exist_ok=False)
    if not a.only and not a.range:
        subprocess.run([sys.executable,root/'historical/replay.py','--repeat',str(a.repeat),'--out',out/'historical'],check=True)
    flags=['-O3','-Wall','-Wextra','-Werror']
    files=[src/'world.cpp',src/'bridge.cpp',repo/'src/core.cpp']
    hashes={str(p.relative_to(repo)):hashlib.sha256(p.read_bytes()).hexdigest() for p in files+[repo/'include/dre/core.hpp',Path(__file__).resolve()]}
    meta=dict(cpu=next(l.strip() for l in Path('/proc/cpuinfo').read_text().splitlines() if 'model name' in l),
              ram=Path('/proc/meminfo').read_text().splitlines()[0],os=platform.platform(),python=sys.version,
              gcc=subprocess.check_output(['g++','--version'],text=True).splitlines()[0],flags=flags,sha256=hashes)
    with tempfile.TemporaryDirectory() as td:
        binary=Path(td)/'run'
        objects=[]
        for k,file in enumerate(files):
            obj=Path(td)/f'{k}.o'
            subprocess.run(['g++','-std=c++20' if k else '-std=c++17',*flags,'-I',repo/'include','-c',file,'-o',obj],check=True)
            objects.append(obj)
        subprocess.run(['g++',*objects,'-o',binary],check=True)
        for i in ([a.only] if a.only else range(a.range[0],a.range[1]+1) if a.range else fixtures):
            folder=out/f'{i:03}'
            folder.mkdir()
            summary={}
            model='PPPP'
            if i>=103:
                train=out/'097' if (out/'097').exists() else root/'097'
                t=json.loads((train/'summary.json').read_text())
                model=''.join(t[str(j)]['choice'] for j in range(4))
            (folder/'environment.json').write_text(json.dumps(dict(meta,model=model),indent=2))
            for f in fixtures[i]:
                path=folder/f'{f}.csv'
                with path.open('x') as log:
                    subprocess.run([binary,str(i),str(f),model],stdout=log,timeout=60,preexec_fn=limit,check=True)
                summary[f]=analyze(path,i,f)
                print(i,f,summary[f]['control'],summary[f].get('choice',''),flush=True)
                (folder/'summary.json').write_text(json.dumps(summary,indent=2))
if __name__=='__main__':
    main()
