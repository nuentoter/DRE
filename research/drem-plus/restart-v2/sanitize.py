"""Pre-freeze UBSan exercise on nonfinal fixtures, no timing interpretation."""
import sys
sys.dont_write_bytecode = True
import subprocess
import tempfile
from pathlib import Path
from run import fixture, limit, sources, repo
with tempfile.TemporaryDirectory() as name:
    tmp=Path(name)
    subprocess.run(['g++','-std=c++20','-O1','-g','-fsanitize=undefined',
                    '-fno-sanitize-recover=all','-I',repo/'include',*sources,'-o',tmp/'check'],check=True)
    for i,f in [(96,1),(99,0),(100,0),(102,0),(104,0),(106,0),(107,0),(108,1),(109,1)]:
        (tmp/'input').write_bytes(fixture(i,f)[0])
        subprocess.run([tmp/'check',str(i),tmp/'input','DDDDDDDD' if i==102 else 'PPPPPDPD'],
                       timeout=60,preexec_fn=limit,stdout=subprocess.DEVNULL,check=True)
        print(i,f,'passed',flush=True)
