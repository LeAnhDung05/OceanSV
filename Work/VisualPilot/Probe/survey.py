from pathlib import Path
from collections import Counter
import csv
root=Path(__file__).resolve().parents[1]
for file in ['3/rocks','4/forest','5/understory','5/grass','5/debris']:
 rows=list(csv.DictReader((root/('Trial/Saved/Task'+file+'.csv')).open()))
 subset=[r for r in rows if -6600<=float(r['x_cm'])<=-5400 and -9700<=float(r['y_cm'])<=-8500]
 print(file,'all',len(rows),Counter(r['mesh'] for r in rows))
 print('12m patch',len(subset),Counter(r['mesh'] for r in subset))
