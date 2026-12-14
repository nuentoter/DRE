"""Compare paid and free overrides on eligible validation streams."""
import sys
sys.dont_write_bytecode=True
from run import ROOT, read, times, json
from analyze import paired

print('|Fixture|Votes|Paid vs K, % [95% CI]|Free vs K, % [95% CI]|')
print('|---|---:|---:|---:|')
d=ROOT/'sensitivity'
for i,r in enumerate(json.loads((d/'summary.json').read_text())):
    if r['votes']>=32:
        t=times(read(d/f'{i:02}.csv'))
        def cell(m):
            g,l,h,_=paired(t[m],t['K'],111+i)
            return f'{g:.2f} [{l:.2f}, {h:.2f}]'
        print(f"|{i}|{r['votes']}|{cell('S')}|{cell('O')}|")
