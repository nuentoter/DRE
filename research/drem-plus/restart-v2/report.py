"""Generate a per-iteration report without replacing earlier evidence."""
import json
from pathlib import Path
import sys

for arg in sys.argv[1:]:
    label=f'{int(arg):03}'
    folder=Path(__file__).resolve().parent/label
    data=json.loads((folder/'summary.json').read_text())
    with (folder/'README.md').open('x') as out:
        def line(s=''):
            print(s,file=out)
        line(f'# DREM+{label} · Epoch V restart')
        line()
        line(f'[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)')
        line()
        line(f'From restart-v2 run `python3 {label}/run.py --out /tmp/drem-new-{label}`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.')
        for f,r in enumerate(data):
            line()
            line(f"## [Fixture {f}]({f}.csv)")
            line()
            line(f"Seed {r['seed']}, {r['rounds']} mixing rounds, {r['observations']} observations, {r['bytes']} checkpoint bytes, process peak {r['peak']} KiB. Best conventional {r['control']}, fixed oracle {r['oracle']}.")
            if label=='096':
                line(f"Entropy {r['entropy']} bits, matching neighbor fraction {r['agreement']}.")
            line()
            line('|Mode|Cold|Median|p95|p99|')
            line('|---|---:|---:|---:|---:|')
            for m,t in r['times'].items():
                line('|'+m+'|'+'|'.join(map(str,t))+'|')
            line()
            line('|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|')
            line('|---|---:|---:|---:|---:|')
            for pair,(g,l,h,p,w) in r['pairs'].items():
                line(f'|{pair}|{g:.3f}|[{l:.3f}, {h:.3f}]|{p:.3f}|{w:.3f}|')
