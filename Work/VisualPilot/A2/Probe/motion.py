"""Look for identical, blank or anomalous consecutive frames. Use source PNGs, no re-encoding."""
from pathlib import Path
from PIL import Image
import numpy as np,csv
root=Path(__file__).resolve().parents[1]
with (root/'Evidence/motion.csv').open('w') as out:
    w=csv.writer(out)
    w.writerow(['variant','frame','second','mean_luma','sd_luma','mean_abs_change_from_previous'])
    for variant in ('Clip0','Clip'):
        prev=None
        changes=[]
        for i in range(240):
            with Image.open(root/f'Native/{variant}/move{i:04d}.png') as img:
                assert img.size==(1280,720)
                a=np.array(img.convert('L'),dtype=np.float32)
            diff=float(np.abs(a-prev).mean()) if i else None
            prev=a
            if i:changes.append(diff)
            assert a.std()>5
            w.writerow([variant,i,round(i/24,5),round(float(a.mean()),4),round(float(a.std()),4),round(diff,4) if i else None])
        print(variant,'frames 240, zero-change pairs',changes.count(0.),'largest mean luma change',round(max(changes),3),'at frame',np.argmax(changes)+1)
