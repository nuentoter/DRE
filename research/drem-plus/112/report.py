"""Readable extract, retaining the raw phase data in numbered CSVs."""
from pathlib import Path
from statistics import median
import json

root=Path(__file__).resolve().parent
for stage in ('pilot','final'):
    d=root/stage
    obj=json.loads((d/'summary.json').read_text())
    records=obj['results']
    with (d/'report.md').open('x') as file:
        def line(s=''):
            print(s,file=file)
        line(f'# DREM+112 {stage}')
        line()
        line('Time savings are paired percentages. Positive favors versioned full blocks. Intervals are paired 95% bootstrap intervals. Rows sum the matched short and long fixtures per seed-round.')
        line()
        line('|Family|Control|Control ns|V1024 ns|V vs control [CI]|p95 ratio|V vs B1024 [CI]|')
        line('|---|---|---:|---:|---:|---:|---:|')
        def ci(a):
            return f'{a[0]:.2f} [{a[1]:.2f}, {a[2]:.2f}]'
        for name,f in obj['families'].items():
            c=f['control']
            line(f"|{name}|{c}|{f['median'][c]}|{f['median']['V1024']}|{ci(f['primary'])}|{f['primary'][3]:.3f}|{ci(f['reuse'])}|")
        line()
        line('## Cache and observation counters')
        line()
        line('Per fixture, totals over four traces. Miss columns include first fills. J/4 uses the known visit count. C and J times are median probe ns.')
        line()
        line('|Raw|Seed|Family|Order|V32 misses|V128 misses|V1024 misses|True blocks|C|J/4|C ns|J ns|')
        line('|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|')
        for i,r in enumerate(records):
            k=r['counts']
            row=[f'[{i:02}]({i:02}.csv)',*r['case'],*[k[m][0] for m in ('V32','V128','V1024')],
                 r['truth'],k['C'][3],k['J'][3]/4,r['times']['C'][-1],r['times']['J'][-1]]
            line('|'+'|'.join(map(str,row))+'|')
        line()
        line('## Effect of reusing the inverse')
        line()
        line('Ranges across fixture-level paired median gains. Build time includes table allocation and initialization. Each V/B comparison has identical capacity.')
        line()
        line('|Capacity|Build savings %|Whole trial savings %|')
        line('|---:|---:|---:|')
        for cap in ('32','128','1024'):
            row=[cap]
            for key in ('build_ns','ns'):
                values=[r['reuse'][cap][key][0] for r in records]
                row.append(f'{min(values):.2f} to {max(values):.2f}')
            line('|'+'|'.join(row)+'|')
