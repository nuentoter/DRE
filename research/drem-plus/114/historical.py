"""Compile and measure the archived 113 code, never modifying its files."""
import sys
sys.dont_write_bytecode=True
import importlib.util
from run import ROOT,FLAGS,limit,save,Path,subprocess,tempfile,hashlib,json
from analyze import compare,check
import csv

prior=ROOT.parent/'113'
spec=importlib.util.spec_from_file_location('old_inputs',prior/'inputs.py')
old=importlib.util.module_from_spec(spec)
spec.loader.exec_module(old)


def run(out):
    out.mkdir(parents=True,exist_ok=False)
    env=json.loads((prior/'pilot/environment.json').read_text())
    for f in ('inputs.py','bench.cpp'):
        check(hashlib.sha256((prior/f).read_bytes()).hexdigest()==env['hashes'][f],f)
    save(out/'environment.json',dict(base=env,compiler=subprocess.check_output(
        ['g++','--version'],text=True).splitlines()[0],scalar_extra='-fno-tree-vectorize'))
    summary={}
    with tempfile.TemporaryDirectory() as name:
        tmp=Path(name)
        for b,extra in [('a',[]),('s',['-fno-tree-vectorize'])]:
            subprocess.run(['g++',*FLAGS,*extra,'bench.cpp','-o',tmp/b],cwd=prior,check=True)
        for idx,i in enumerate([2,3,6,7]):
            raw,meta=old.make(*list(old.cases('pilot'))[i])
            check(meta==json.loads((prior/f'pilot/{i:02}.json').read_text()),i)
            (tmp/'input').write_bytes(raw)
            summary[i]={}
            for b in ('as' if idx in (0,3) else 'sa'):
                path=out/f'{i:02}{b}.csv'
                with path.open('x') as log:
                    subprocess.run([tmp/b,tmp/'input'],stdout=log,timeout=60,preexec_fn=limit,check=True)
                with path.open() as log:
                    rows=list(csv.DictReader(log))
                check(len(rows)==14*102,i)
                data={m:[int(r['ns']) for r in rows if r['mode']==m and r['round']!='0'] for m in 'RL'}
                check(all(len(v)==101 for v in data.values()),i)
                summary[i][b]=compare([data],'R','L')
            print(i,summary[i],flush=True)
    save(out/'summary.json',summary)


if __name__=='__main__':
    run(Path(sys.argv[1]))
