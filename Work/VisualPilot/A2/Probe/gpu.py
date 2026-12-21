"""Additional profiling runs only. Retain zeros reported by UE including boundary frames."""
from pathlib import Path
from statistics import median
from math import ceil
import csv
root=Path(__file__).resolve().parents[1]
with (root/'Evidence/gpu.csv').open('w') as out:
    writer=csv.writer(out)
    writer.writerow(('stage','run','scope','frames','positive_samples','median_ms','p95_ms'))
    for path in sorted((root/'Native').glob('*/ue*.csv')):
        run=path.stem[2:]
        with path.open() as f:
            rows=list(csv.DictReader(f))
        assert rows[-2]['EVENTS']=='EVENTS'
        rows=rows[:-2]
        stats=[]
        for h in rows[0]:
            if h.startswith('GPU/') or h=='GPUTime':
                vs=sorted(float(r[h]) for r in rows)
                n=len(vs)
                stats.append([path.parent.name,run,h,n,sum(x>0 for x in vs),round(median(vs),4),vs[ceil(.95*n)-1]])
        writer.writerows(sorted(stats,key=lambda s:-s[5]))
