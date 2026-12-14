"""Sanitizer replay and targeted negative controls in temporary builds."""
import sys
sys.dont_write_bytecode=True
from array import array
import resource
import subprocess
import tempfile
from pathlib import Path
from inputs import make
from run import ROOT, limit


def limits():
    limit()
    resource.setrlimit(resource.RLIMIT_CORE,(0,0))


def compile_test(tmp,code):
    (tmp/'check.cpp').write_text(code)
    subprocess.run(['g++','-std=c++17','-O1','-g','-fsanitize=undefined',
                    '-fno-sanitize-recover=all',tmp/'check.cpp','-o',tmp/'check'],check=True)


def run(tmp,blob,negative=False):
    (tmp/'stream').write_bytes(blob)
    result=subprocess.run([tmp/'check',tmp/'stream'],timeout=60,preexec_fn=limits,
                          stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    if negative:
        if result.returncode==0 or '113 contract failure' not in result.stderr:
            raise AssertionError(result.stderr)
    elif result.returncode or result.stderr:
        raise AssertionError(result.stderr)


with tempfile.TemporaryDirectory() as name:
    tmp=Path(name)
    code=(ROOT/'bench.cpp').read_text()
    compile_test(tmp,code)
    for lanes,conflict in [(1,0),(16,1)]:
        blob,_=make(713001,'even',lanes,conflict)
        run(tmp,blob)
        print('UBSan passed',lanes,conflict,flush=True)
    invalid=array('I')
    invalid.frombytes(blob)
    invalid[2+2*16384]=invalid[3+2*16384]
    run(tmp,invalid.tobytes(),True)
    print('duplicate key rejected',flush=True)
    for find,repl in [('version != p.version','inverse.empty()'),('masks[slot] = 0;', '')]:
        if code.count(find)!=1:
            raise ValueError(find)
        compile_test(tmp,code.replace(find,repl))
        run(tmp,blob,True)
        print('caught fault in',find,flush=True)
