"""Check the private replay archive against recovered code without extracting."""
from pathlib import Path
import json,hashlib,tarfile,statistics
root=Path(__file__).resolve().parent
archive=root/'local-evidence/drem-laptop-results.tar.gz'
assert hashlib.sha256(archive.read_bytes()).hexdigest()=='3a6eff7b1ebca7fc4935fda39dc21bcba52ba0958dc71ae8955de278105936a3'
with tarfile.open(archive) as tar:
    def read(name):
        return json.load(tar.extractfile('runs/20261213-193441/'+name))
    records=read('summary.json')
    runs=[r for b in records for r in b['runs']]
    print(len(records),len(runs),sum(r['wall_seconds'] for r in runs),max(r['peak_rss_kib'] for r in runs))
    for b in records:
        assert hashlib.sha256((root/'historical'/b['source']).read_bytes()).hexdigest()==b['sha256']
        for i,r in enumerate(b['runs']):
            assert r['status']==0 and read(f"{b['ids']}/{i}.json")==read(f"{b['ids']}/{i}.stdout")
    for i in range(3):
        def get(prefix):
            name=next(b['ids'] for b in records if b['ids'].startswith(prefix))
            return read(f'{name}/{i}.json')
        times=get('082')['runs']
        wins=[min((r for r in times if r['seed']==seed and r['updates']==u),key=lambda r:r['median_ms'])['mode'] for seed in (95,96) for u in (32,2048)]
        graph=get('070')['graph']
        print(i,wins,graph,get('014')['014'],get('067')['forecast']['correct'],get('073')['073'],get('077'),get('003')['prime_bytes'],statistics.median(x['fit_ms'] for x in get('001') if x['kind']=='offgrid'))
