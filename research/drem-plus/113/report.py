"""Generate a human-readable extract of the frozen measurements."""
from pathlib import Path
import json
from statistics import median
import sys


def interval(v):
    return f'{v[0]:.2f} [{v[1]:.2f}, {v[2]:.2f}]'


for stage in sys.argv[1:]:
    d=Path(stage)
    summary=json.loads((d/'summary.json').read_text())
    records=summary['results']
    with (d/'report.md').open('x') as file:
        def line(s=''):
            print(s,file=file)
        line(f'# DREM+113 {stage}')
        line()
        line('Positive percentages favor the first method. Brackets show paired 95% bootstrap intervals. The integrated comparison sums four conditions per seed and round before taking medians.')
        line()
        line('|Family|Control|Control ns|L ns|L savings % [CI]|p95 ratio|')
        line('|---|---|---:|---:|---:|---:|')
        for name,r in summary['families'].items():
            c=r['control']
            line(f"|{name}|{c}|{r['median'][c]}|{r['median']['L']}|{interval(r['primary'])}|{r['primary'][3]:.3f}|")
        line()
        line('## Matched contrasts')
        line()
        line('Medians of fixture-level paired gains across seeds and families. Lanes count distinct requested cells per logical block. Each block is visited twice.')
        line()
        pairs=['RL','HL','VH','JV','VB','JI','YX']
        line('|Lanes|Slots used|'+'|'.join(f'{a} vs {b} %' for a,b in pairs)+'|')
        line('|---:|---:|'+'---:|'*len(pairs))
        for lanes in (1,16):
            for clash in (0,1):
                group=[r for r in records if r['case'][2:]==[lanes,clash]]
                values=[median(r['pairs'][p][0] for r in group) for p in pairs]
                line(f"|{lanes}|{32 if clash else 64}|"+'|'.join(f'{v:.2f}' for v in values)+'|')
        line()
        line('## Individual trials')
        line()
        line('Evaluation counts sum the mixer calls over four traces. The X/Y permutation changes block membership. It is excluded from the matched translation contrasts.')
        line()
        line('|Raw|Seed|Family|Lanes|Conflict|Control|Fastest|L vs control % [CI]|R vs L % [CI]|L evals|R evals|Y evals|')
        line('|---|---|---|---:|---:|---|---|---:|---:|---:|---:|---:|')
        for i,r in enumerate(records):
            row=[f'[{i:02}]({i:02}.csv)',*r['case'],r['control'],r['fixed'],
                 interval(r['vs_control']['L']),interval(r['pairs']['RL']),
                 *[r['counts'][m][2] for m in 'LRY']]
            line('|'+'|'.join(map(str,row))+'|')
