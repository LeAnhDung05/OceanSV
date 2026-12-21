"""Quantiles of real-time Development runs, using UE's CSV Profiler and an independent wall clock."""
import csv, math, statistics
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def metrics(folder,run):
    with (folder/f'path{run}.csv').open() as f:
        path=list(csv.DictReader(f))
    with (folder/f'ue{run}.csv').open() as f:
        reader=csv.DictReader(f)
        data=[]
        for row in reader:
            if row['EVENTS']=='EVENTS' or row['EVENTS'].startswith('[HasHeaderRowAtEnd]'):break
            data.append(row)
    assert len(data)==len(path)
    n=len(data)
    def values(key, rows=data):
        ls=[float(x[key]) for x in rows]
        assert all(math.isfinite(x) for x in ls)
        return ls
    def med(key, rows=data):
        return statistics.median(values(key,rows))
    def p95(key, rows=data):
        return sorted(values(key,rows))[math.ceil(n*.95)-1]
    assert all(int(x['index'])==i for i,x in enumerate(path,1))
    assert min(values('FrameTime'))>0
    seconds=float(path[-1]['t_s'])
    assert abs(sum(values('wall_ms',path))/1000-seconds)<.001
    out=dict(run=run,n=n,seconds=seconds,csv_ms_p50=med('FrameTime'),csv_ms_p95=p95('FrameTime'),
        game_ms=med('GameThreadTime'),draw_ms=med('RenderThreadTime'),gpu_ms=med('GPUTime'),
        gpu_ms_p95=p95('GPUTime'),render_visibility_wait_ms=med('Exclusive/RenderThread/EventWait/Visibility'),
        unit_game_ms=med('game_ms',path),unit_draw_ms=med('draw_ms',path),unit_gpu_ms=med('gpu_ms',path),
        wall_ms_p50=med('wall_ms',path),wall_ms_p95=p95('wall_ms',path),fps=n/seconds,
        max_used_physical_MiB=max(values('resident_bytes',path))/2**20,
        min_free_MB=min(values('MemoryFreeMB')),max_wanting=max(values('wanting',path)),
        max_pending_MB=max(values('TextureStreaming/PendingStreamInData')),
        min_loaded_pct=min(values('TextureStreaming/DesiredDataLoadedPercent')),
        max_wanted_MB=max(values('TextureStreaming/WantedMips')),
        over_30fps_budget_pct=100*sum(v>1000/30 for v in values('FrameTime'))/n)
    return dict(stage=folder.name,**{k:round(v,4) for k,v in out.items()})
data=[]
for folder in sorted((root/'Native').iterdir()):
    if folder.is_dir():
        for f in sorted(folder.glob('path*.csv')):
            data.append(metrics(folder,int(f.stem[4:])))
with (root/'Evidence/perf.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(data[0]))
    w.writeheader()
    w.writerows(data)
for r in data:print(r['stage'],r['run'],*(round(r[k],2) for k in ['csv_ms_p50','csv_ms_p95','game_ms','draw_ms','gpu_ms','max_used_physical_MiB','max_wanting','min_loaded_pct','fps']))
