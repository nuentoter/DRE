"""Generate stage tables directly from the preserved comparison records."""
import sys
sys.dont_write_bytecode=True
import csv
from run import ROOT,json
from statistics import median


def interval(v):
    return f'{v[0]:+.3f} [{v[1]:+.3f}, {v[2]:+.3f}]'


def stage_report(stage):
    d=ROOT/stage
    summary=json.loads((d/'summary.json').read_text())
    with (d/'report.md').open('x') as out:
        def line(s=''):
            print(s,file=out)
        line(f'# DREM+114 {stage}')
        line()
        line('Positive gains favor the first mode. Brackets give paired bootstrap 95% intervals. Each family sums the four condition times within seed and round. Observation excludes setup and verification. Use total time for the gate.')
        for name,r in summary['families'].items():
            line()
            line(f'## {name.title()}')
            a=r['ns']
            b=r['observe_ns']
            c=a['controls']['']
            line()
            line(f"Ra {a['medians']['Ra']} ns vs {c} {a['medians'][c]} ns. Paired savings {interval(a['pairs']['Ra/'+c])}%, p95 ratio {a['pairs']['Ra/'+c][3]:.3f}.")
            line()
            line('|Contrast|Total gain % [CI]|Observation gain % [CI]|')
            line('|---|---:|---:|')
            for key in ('Ra/Ea','Rs/Es','Es/Ea','Rs/Ra','Va/Ea','Vs/Es','Ra/Va','Rs/Vs','Ra/Wa','Rs/Ws'):
                line(f"|{key}|{interval(a['pairs'][key])}|{interval(b['pairs'][key])}|")
        line()
        line('## Total time by fixture')
        line()
        line('|Raw|Seed|Family|Spacing|Shuffled|E/R evaluations|Ra vs Ea %|Rs vs Es %|Ra vs Wa %|')
        line('|---|---|---|---:|---:|---:|---:|---:|---:|')
        for i,r in enumerate(summary['results']):
            row=[f'[{i:02}]({i:02}.csv)',*r['case'],r['evals']]
            row.extend(interval(r['ns']['pairs'][p]) for p in ['Ra/Ea','Rs/Es','Ra/Wa'])
            line('|'+'|'.join(map(str,row))+'|')


def counter_report():
    d=ROOT/'diagnostic'
    with (d/'perf.csv').open() as f:
        rows=list(csv.DictReader(f))
    with (d/'report.md').open('x') as out:
        print('# User-space counters\n\nThree separate processes per mode. Median totals include loading and all 102 mode-rounds per process. Single ascending pilot fixture only. These are not observation-only counters.\n',file=out)
        print('|Mode|Cycles|Instructions|Cache misses|\n|---|---:|---:|---:|',file=out)
        for m in sorted({r['mode'] for r in rows}):
            vals=[median(int(r[k]) for r in rows if r['mode']==m) for k in ('cycles','instructions','cache_misses')]
            print('|'+m+'|'+'|'.join(map(str,vals))+'|',file=out)


for stage in sys.argv[1:]:
    if stage=='diagnostic':
        counter_report()
    else:
        stage_report(stage)
