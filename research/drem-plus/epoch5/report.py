"""Render the recorded statistics without changing raw observations."""
from pathlib import Path
import json,sys,csv,statistics
root=Path(__file__).resolve().parents[1]
for arg in sys.argv[1:]:
    folder=root/f'{int(arg):03}'
    results=json.loads((folder/'summary.json').read_text())
    print(folder.name)
    with (folder/'README.md').open('x') as out:
        def line(s=''):
            print(s,file=out)
        line(f'# DREM+{folder.name} screening')
        line()
        line(f"Run `python3 {folder.name}/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.")
        for f,r in results.items():
            rows=list(csv.DictReader((folder/(f+'.csv')).open()))
            first=rows[0]
            c=r['control']
            print(f,c,'oracle',r['oracle'],r.get('choice',''),{k:v for k,v in r['pairs'].items() if '/' not in k or k.startswith('S0/')})
            line()
            line(f"## [Fixture {f}]({f}.csv)")
            line()
            line(f"{first['queries']} queries, {first['updates']} updates, {first['bytes']} serialized terrain bytes, peak {r['peak']} KiB. Control {c}, offline best fixed policy {r['oracle']}.")
            line()
            line('|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|')
            line('|---|---:|---:|---:|---:|---:|---:|')
            for m,t in r['times'].items():
                g,l,h,p=r['pairs'].get(m+'/'+c,[0,0,0,1])
                line(f'|{m}|'+ '|'.join(map(str,t))+f'|{g} [{l}, {h}]|{p}|')
            if int(arg)==100:
                print('conversion',statistics.median(int(x['translation_ns']) for x in rows if x['round']!='0'))
            if int(arg)==104:
                print([(x['switches'],x['rollback']) for x in rows if x['mode']=='W0'][:1])
