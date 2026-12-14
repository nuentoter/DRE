"""Only the already exposed validation stream is permitted for this ablation."""
import sys
sys.dont_write_bytecode=True
import subprocess
import tempfile
from run import ROOT, FLAGS, Path, json, generate, save, read, summary, limit, hashlib
from analyze import analyze

def run(out):
    v=ROOT/'validation'
    lock=json.loads((v/'locked.json').read_text())
    out.mkdir(parents=True,exist_ok=False)
    source=(ROOT/'bench.cpp').read_text().splitlines()
    idx,=[i for i,s in enumerate(source) if 'bool worth =' in s]
    source[idx]='      bool worth = true;'
    code='\n'.join(source)+'\n'
    env=json.loads((v/'environment.json').read_text())
    env['forced_source_sha256']=hashlib.sha256(code.encode()).hexdigest()
    save(out/'environment.json',env)
    results=[]
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp)
        (d/'forced.cpp').write_text(code)
        subprocess.run(['g++',*FLAGS,d/'forced.cpp','-o',d/'bench'],check=True)
        (d/'fit').write_text(''.join(f'{a} {b}\n' for a,b in lock['model']['fit']))
        for idx,info in enumerate(lock['fixtures']):
            raw,meta=generate(*info['case'])
            if meta['sha256']!=info['sha256'] or info['case'][0] not in (611101,611102):
                raise ValueError('wrong stream')
            (d/'input').write_bytes(raw)
            path=out/f'{idx:02}.csv'
            with path.open('x') as log:
                subprocess.run([d/'bench',d/'input',d/'fit','validation'],timeout=60,
                               preexec_fn=limit,stdout=log,check=True)
            g=read(path)
            choice='L' if meta['votes']>=32 else info['K']
            if any(r['choice']!=choice for m in 'SO' for r in g[m]):
                raise ValueError('ablation drift')
            results.append(summary(g,dict(meta,case=info['case'])))
    save(out/'summary.json',results)
    save(out/'paired.json',analyze(out))

if __name__=='__main__':
    run(Path(sys.argv[1]))
