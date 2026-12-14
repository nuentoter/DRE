"""UBSan plus deliberate stale inverse and mislabeled generation controls."""
import sys
sys.dont_write_bytecode=True
import resource
import subprocess
import tempfile
from array import array
from pathlib import Path
from inputs import make
from run import ROOT,limit


def limits():
    limit()
    resource.setrlimit(resource.RLIMIT_CORE,(0,0))


def run(tmp,blob,fail=False):
    (tmp/'input').write_bytes(blob)
    result=subprocess.run([tmp/'check',tmp/'input'],preexec_fn=limits,timeout=60,
                          stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
    if fail:
        if result.returncode==0 or '112 contract failure' not in result.stderr:
            raise AssertionError(result.stderr)
    elif result.returncode or result.stderr:
        raise AssertionError(result.stderr)


def compile_test(tmp,src):
    (tmp/'test.cpp').write_text(src)
    subprocess.run(['g++','-std=c++17','-O1','-g','-fsanitize=undefined',
                    '-fno-sanitize-recover=all',tmp/'test.cpp','-o',tmp/'check'],check=True)


with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    original=(ROOT/'bench.cpp').read_text()
    compile_test(tmp,original)
    for order in ('short','long'):
        blob,meta=make(712001,'small',order)
        run(tmp,blob)
    print('UBSan short and long passed')
    # Locate trace 1 and change its mapping without changing its version.
    words=array('I')
    words.frombytes(blob)
    offset=2+2*16384
    for _ in range(16):
        offset+=1+words[offset]
    offset+=sum(meta['traces'][0]['schedule'])+2
    words[offset],words[offset+1]=words[offset+1],words[offset]
    run(tmp,words.tobytes(),True)
    print('unversioned mapping change rejected')
    # Keep version metadata valid, break the actual invalidation code only.
    broken=original.replace('version != p.version','inverse.empty()')
    if original==broken:
        raise AssertionError('injection failed')
    compile_test(tmp,broken)
    run(tmp,blob,True)
    print('stale inverse produced a detectable pointwise failure')
