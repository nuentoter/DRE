#!/usr/bin/env python3
import argparse, pathlib, subprocess, os, json, time, resource, platform, hashlib, statistics, sys, datetime
ROOT=pathlib.Path(__file__).resolve().parent
p=argparse.ArgumentParser();p.add_argument('--repeat',type=int,default=3);p.add_argument('--timeout',type=int,default=60);p.add_argument('--memory-mib',type=int,default=1024);p.add_argument('--out',default='runs/'+datetime.datetime.now().strftime('%Y%m%d-%H%M%S'));p.add_argument('--only',help='substring of batch ID');a=p.parse_args();assert a.repeat>0 and a.timeout>0 and a.memory_mib>0
out=pathlib.Path(a.out).resolve();out.mkdir(parents=True,exist_ok=False)
env=dict(os.environ,OPENBLAS_NUM_THREADS='1',OMP_NUM_THREADS='1',MKL_NUM_THREADS='1',NUMEXPR_NUM_THREADS='1',PYTHONHASHSEED='0')
def limit():resource.setrlimit(resource.RLIMIT_AS,(a.memory_mib*1048576,)*2)
def run(cmd,folder,name):
 t=time.monotonic(); f=folder/(name+'.stdout'); e=folder/(name+'.stderr'); m=folder/(name+'.rss'); status=None
 with f.open('w') as fo,e.open('w') as er:
  try:status=subprocess.run(['timeout','-k','1',str(a.timeout),'/usr/bin/time','-f','%M','-o',str(m),*cmd],cwd=folder,env=env,stdout=fo,stderr=er,timeout=a.timeout+3,preexec_fn=limit).returncode
  except subprocess.TimeoutExpired:status='timeout'
  except OSError as exc:status=str(exc)
 return dict(status=status,wall_seconds=time.monotonic()-t,peak_rss_kib=int(m.read_text().splitlines()[-1]) if m.exists() and m.read_text().splitlines() and m.read_text().splitlines()[-1].isdigit() else None,stdout=f.name,stderr=e.name)
def diffs(x,y,path=''):
 if type(x)!=type(y):return [dict(path=path,reference=x,replay=y)]
 if isinstance(x,dict):return [v for k in sorted(x.keys()|y.keys()) for v in (diffs(x[k],y[k],path+'/'+k) if k in x and k in y else [dict(path=path+'/'+k,reference=x.get(k),replay=y.get(k))])]
 if isinstance(x,list):return [v for i,(u,w) in enumerate(zip(x,y)) for v in diffs(u,w,path+'/'+str(i))]+([] if len(x)==len(y) else [dict(path=path+'/length',reference=len(x),replay=len(y))])
 return [] if x==y else [dict(path=path,reference=x,replay=y)]
rows=[]
meta=dict(platform=platform.platform(),python=sys.version,cpu=pathlib.Path('/proc/cpuinfo').read_text().splitlines()[:30],settings=vars(a),dependencies={k:__import__('importlib.metadata',fromlist=['version']).version(k) for k in ('numpy','scipy','networkx')})
(out/'environment.json').write_text(json.dumps(meta,indent=2))
for item in json.loads((ROOT/'manifest.json').read_text()):
 if a.only and a.only not in item['ids']:continue
 folder=out/item['ids'];folder.mkdir();src=ROOT/item['source'];row=dict(**item,sha256=hashlib.sha256(src.read_bytes()).hexdigest(),runs=[]);rows.append(row);print(item['ids'],flush=True)
 cmd=[sys.executable,str(src)]
 if item['kind']=='cpp':
  binary=folder/'runner';row['compile']=run(['g++','-std=c++17','-O3','-Wall','-Wextra',str(src),'-o',str(binary)],folder,'compile');cmd=[str(binary)]
  if row['compile']['status']!=0:continue
 for i in range(a.repeat):
  q=run(cmd,folder,str(i));row['runs'].append(q)
  if q['status']==0:
   try:
    val=json.loads((folder/q['stdout']).read_text());(folder/f'{i}.json').write_text(json.dumps(val,indent=2));
    if item['reference']:
     delta=diffs(json.loads((ROOT/item['reference']).read_text()),val);(folder/f'{i}-differences.json').write_text(json.dumps(delta,indent=2));q['changed_leaves']=len(delta)
   except Exception as exc:q['parse_error']=str(exc)
 good=[q['wall_seconds'] for q in row['runs'] if q['status']==0];row['median_wall_seconds']=statistics.median(good) if good else None
 (out/'summary.json').write_text(json.dumps(rows,indent=2))
(out/'summary.json').write_text(json.dumps(rows,indent=2)); lines=['# Laptop replay — scientific record','', 'Raw differences include timings and environment; inspect before claiming reproducibility.','', '| Batch | Successful runs | Median wall seconds |','|---|---:|---:|'];
for r in rows:lines.append(f"| {r['ids']} | {sum(q['status']==0 for q in r['runs'])}/{a.repeat} | {r.get('median_wall_seconds')} |")
(out/'SCIENTIFIC.md').write_text('\n'.join(lines)+'\n');(out/'IMPRESSIONS.md').write_text('# Laptop replay — philosophical journal\n\nRecord interpretations after inspecting raw results. Separate observed evidence, established mathematics, speculation and failures.\n');print('Results:',out)
sys.exit(any(len(r['runs'])!=a.repeat or any(q['status']!=0 or 'parse_error' in q for q in r['runs']) for r in rows))
