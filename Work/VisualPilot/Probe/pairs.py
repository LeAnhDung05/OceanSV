from PIL import Image
from pathlib import Path
import numpy as np,sys,csv
base=Path(__file__).resolve().parents[1]/'Evidence'
folder=base/sys.argv[1]
def img(n):
 with Image.open(folder/(n+'.png')) as im:
    assert im.format=='PNG'
    return np.array(im.convert('RGB'),dtype='int16')
def compare(a,b):
 dif=np.abs(b-a)
 return round(dif.mean(),3),round(100*(np.max(dif,2)>24).mean(),3)
rows=[]
for line in (folder/'plan.txt').read_text().splitlines():
 a=line.split()
 n,m=a[0],a[-1]
 base_img=img(n+'_Lit')
 full=img(n+'_'+m)
 assert full.shape==base_img.shape
 mae,frac=compare(base_img,full)
 rows.append([n,m,full.shape[1],full.shape[0],round(full.mean(),3),round(full.std(),3),mae,frac])
 if m.startswith('SM_') or m in ('Ground','Restored'):print(n,m,mae,frac)
with (folder/'pixels.csv').open('w') as f:
 out=csv.writer(f)
 out.writerow(['camera','mode','width','height','RGB_mean','stdev','MAE_vs_Lit','pct_max_channel_abs_delta_gt_24'])
 out.writerows(rows)
print(len(rows),'decoded PNGs')
