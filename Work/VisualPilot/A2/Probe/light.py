"""Descriptive display-code statistics, not a physical lighting or HDR measurement."""
from pathlib import Path
import numpy as np,csv
from PIL import Image
ev=Path(__file__).resolve().parents[1]/'Evidence'
def pixels(f):
    return np.asarray(Image.open(f).convert('RGB')).astype(float)
def y(a):
    return a@np.array([.2126,.7152,.0722])
with (ev/'light.csv').open('w') as f:
    w=csv.writer(f)
    w.writerow(['group','cam','mode','y_p10','y_p50','y_p90','y_p99','pct_any_channel_ge250','pct_G_minus_R_gt80','pct_y_lt25'])
    for group in ['A0','B1','B2','B3','B4','leafGrey']:
        for cam in ['A05','Leaf','Shade','Near3','A2','A8','Side','LeafSide','Rock0','Rock1','Rock2']:
            for mode in ['Game','Lit','BaseColor','LightingOnly','Roughness']:
                path=ev/group/f'{cam}_{mode}.png'
                if not path.exists():continue
                a=pixels(path)
                lum=y(a)
                out=[*np.percentile(lum,[10,50,90,99]),100*np.mean(a.max(axis=2)>=250),100*np.mean(a[:,:,1]-a[:,:,0]>80),100*np.mean(lum<25)]
                w.writerow([group,cam,mode,*[round(float(v),4) for v in out]])
