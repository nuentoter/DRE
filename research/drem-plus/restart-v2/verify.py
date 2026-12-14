"""Check archived v2 streams, pairing and source provenance without timing."""
import csv
import hashlib
import json
from pathlib import Path
import sys
sys.dont_write_bytecode = True
from inputs import counts, fixture
from run import root, repo, summarize


def check(condition, label):
    if not condition:
        raise ValueError(label)


def verify(last):
    samples = observations = peak = 0
    seen = set()
    training = []
    for i in range(96, last+1):
        folder = root/f'{i:03}'
        env = json.loads((folder/'environment.json').read_text())
        for path, sha in env['hashes'].items():
            check(hashlib.sha256((repo/path).read_bytes()).hexdigest()==sha, path)
        data = json.loads((folder/'summary.json').read_text())
        check(len(data)==counts[i-96],folder)
        if i >= 103:
            check(env['model']==''.join(training), 'model drift')
        for f, r in enumerate(data):
            blob, meta = fixture(i,f)
            sha = hashlib.sha256(blob).hexdigest()
            if i==98:
                check(sha in seen, 'unmatched training')
                training.append(r['decision'])
            else:
                check(sha not in seen,'stream reused')
            seen.add(sha)
            meta['sha256'] = sha
            path = folder/f'{f}.csv'
            with path.open() as log:
                rows = list(csv.DictReader(log))
            modes = set(x['mode'] for x in rows)
            check({'D0','P0','L0','A0'}<=modes, 'missing control')
            if i>=109:
                check(modes=={m+str(n) for m in 'PDLACHJSW' for n in range(2)},'ablation')
            check(all(int(x['ns'])>0 and x['bytes']=='32775' and int(x['switches'])<=2
                      and int(x['rollback'])==int(x['mode']=='F0') for x in rows),path)
            check(summarize(path,i,meta)==r, path)
            samples += len(rows)
            observations += len(rows)*meta['observations']
            peak = max(peak,r['peak'])
        if i==96:
            check(data[0]['entropy']==data[1]['entropy'] and data[0]['agreement']>data[1]['agreement'],'pair')
        if i==105:
            pred = json.loads((folder/'predictions.json').read_text())
            check([x['dense'] for x in pred]==[False,False,True,True],'forecast drift')
    print(last, 'verified', samples,'mode-rounds', observations,'comparisons',peak,'KiB peak')


if __name__=='__main__':
    verify(int(sys.argv[1]) if len(sys.argv)>1 else 110)
