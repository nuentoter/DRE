"""Exercise actual paid/refused paths with synthetic costs, independent of measured claims."""
import sys
sys.dont_write_bytecode=True
from run import ROOT, Path, subprocess, tempfile, limit, generate, read

with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    subprocess.run(['g++','-std=c++17','-O1','-g','-fsanitize=undefined',
                    '-fno-sanitize-recover=all',ROOT/'bench.cpp','-o',d/'bench'],check=True)
    for layout,order,price,vote,chosen in [(0,0,1,60,'L'),(0,1,1,2,'P'),(0,0,20,-1,'P')]:
        blob,_=generate(611101,256,layout,order,0)
        (d/'in').write_bytes(blob)
        (d/'model').write_text('10 0\n20 0\n30 0\n40 0\n'+str(price)+' 0\n')
        with (d/'log').open('w') as log:
            subprocess.run([d/'bench',d/'in',d/'model','validation'],timeout=60,
                           preexec_fn=limit,stdout=log,check=True)
        rows=read(d/'log')
        if any(r['choice']!=chosen or int(r['votes'])!=vote for r in rows['S']):
            raise ValueError('wrong purchase or choice')
        print(layout,order,price,vote,chosen,'passed')
