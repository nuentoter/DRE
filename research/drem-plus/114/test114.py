"""Check the instrumented builds, damaged data, exact code paths and counter logs."""
import sys
sys.dont_write_bytecode=True
from run import ROOT, Path, make, tempfile, subprocess, build, limit, json
from analyze import check, validate
import resource
import csv


def limits():
    limit()
    resource.setrlimit(resource.RLIMIT_CORE,(0,0))


def run(tmp,blob,bad=False):
    (tmp/'stream').write_bytes(blob)
    result=subprocess.run([tmp/'bench',tmp/'stream'],preexec_fn=limits,timeout=60,
                          capture_output=True,text=True)
    if bad:
        check(result.returncode and '114 contract failure' in result.stderr,result.stderr)
    else:
        check(result.returncode==0 and not result.stderr,result.stderr)


def diagnostics():
    d=ROOT/'diagnostic'
    with (d/'perf.csv').open() as stream:
        records=list(csv.DictReader(stream))
    check(len(records)==24,'counter rows')
    meta=make(714001,'even',1,0)[1]
    for record in records:
        m=record['mode']
        stem=d/(m+'-'+record['rep'])
        with stem.with_suffix('.csv').open() as stream:
            validate(list(csv.DictReader(stream)),m,meta['traces'])
        lines=stem.with_suffix('.stat').read_text().splitlines()
        check(all(any(l.startswith(record[k]+';') for l in lines)
                  for k in ('cycles','instructions','cache_misses')),record)
    counts=json.loads((d/'instructions.json').read_text())
    for mode in 'EV':
        check(counts['obs_'+mode+'_a'].get('pslld',0)>0,'SIMD')
        check(counts['obs_'+mode+'_s'].get('imul',0)>0,'scalar')
    print('counter logs and instruction checks passed')


if __name__=='__main__':
    diagnostics()
    with tempfile.TemporaryDirectory() as name:
        tmp=Path(name)
        build(tmp,sanitize=True)
        for case in [(714001,'even',1,0),(714101,'affine',8,1),(714102,'alternate',1,1)]:
            data=make(*case)[0]
            run(tmp,data)
            print(case,'UBSan passed',flush=True)
        for index in (-1,-16385):
            corrupt=bytearray(data)
            corrupt[4*index]^=1
            run(tmp,corrupt,True)
        print('answer and checkpoint corruptions rejected')
