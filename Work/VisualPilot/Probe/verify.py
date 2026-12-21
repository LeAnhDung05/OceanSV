"""Integrity checks for A0. Read-only except when stdout is redirected."""
import csv, hashlib, json, re, subprocess
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]
ev=root/'Evidence'
def check_manifest(manifest,directory):
    entries=(ev/manifest).read_text().splitlines()
    for row in entries:
        expected,name=row.split('  ',1)
        h=hashlib.sha256()
        with (directory/name).open('rb') as f:
            for block in iter(lambda:f.read(1<<20),b''):h.update(block)
        assert expected==h.hexdigest(),name
    print(manifest,len(entries),'SHA256 OK')
check_manifest('base.sha256',root.parents[1])
check_manifest('Neon-source.sha256',root)
for doc in ('A0.md','Nguon.md'):
    links=re.findall(r'\]\(([^)]+)\)',(root/doc).read_text())
    for link in links:assert (root/link).exists(),link
    print(doc,len(links),'links OK')
for src,folder,n,h,nh in [('still','A0',76,720,11),('pie','PIE',16,764,8),('entryProbe','EntryCheck',9,720,0)]:
    log=(ev/(src+'-details.txt')).read_text().splitlines()
    plan=[line.split()[0]+'_'+line.split()[-1] for line in (ev/folder/'plan.txt').read_text().splitlines()]
    assert len(plan)==len(set(plan))==n
    requests=[s for s in log if s.startswith('shot ')]
    assert plan==[s.split()[1] for s in requests]
    assert all('waiting=0' in s for s in requests)
    assert set(plan)=={p.stem for p in (ev/folder).glob('*.png')}
    for name in plan:
        with Image.open(ev/folder/(name+'.png')) as im:
            im.load()
            assert im.format=='PNG' and im.size==(1280,h)
            assert max(b-a for a,b in im.getextrema()[:3])>10,name
    renders=[s for s in log if s.startswith('render ')]
    assert len(renders)==n
    for name,line in zip(plan,renders):
        assert 'primary=0.7500' in line and ('AA=0' if name.endswith('_LOD') else 'AA=4') in line
        assert ('min=0.420 max=1.250' if name.endswith('_Game') else 'min=0.800 max=0.800') in line
    hidden=None
    pairs=0
    for s in log:
        if s.startswith('hide '):
            assert hidden is None and s.endswith('visible=0')
            hidden=s.split()[2]
        if s.startswith('restored '):
            assert hidden==s.split()[1] and s.endswith('visible=1')
            hidden=None
            pairs+=1
    assert pairs==nh and hidden is None
    counts=[s for s in log if s.startswith('count ')]
    assert len(counts)==sum(s.endswith('_Lit') for s in plan)
    assert all('oceans=1' in s and 'local=1355 other=0 PCGactors=0 Landscape=0' in s for s in counts)
    print(folder,n,'PNG decoded; plan, exposure, AA, scale, actors and waiting=0 OK;',pairs,'hide/restore pairs OK')
tex=[row for row in (ev/'still-details.txt').read_text().splitlines() if row.startswith('tex ')]
assert len(set(tex))==39 and len(tex)==8*39 and all(t.endswith(('11/11','12/12')) for t in tex)
print('8 x 39 material/texture records with full residency')
assert sum('equal True' in l for l in (ev/'source.log').read_text().splitlines())==113
assert (ev/'match.log').read_text().count('Entry exact logged pose+scale (1355, 0, 0)')==8
assert (ev/'match.log').read_text().count('PIE exact logged pose+scale (1355, 0, 0)')==4
assert 'same points, transforms, meshes and seeds on both runs' in (ev/'pcg.log').read_text()
assert len([s for s in csv.DictReader((ev/'contacts.csv').open()) if float(s['above_analytic_terrain_cm'])>1])==44
assert len(list(csv.DictReader((ev/'roots.csv').open())))==40
print('OSM, trial/Entry/PIE comparison, PCG repeat, contact and root records OK')
raw=root/'Native/Clip'
imgs=[raw/('move%04d.png'%i) for i in range(240)]
assert all(p.stat().st_size>0 for p in imgs)
assert len({hashlib.sha256(p.read_bytes()).hexdigest() for p in imgs})==240
video=ev/'A0_walk.mp4'
meta=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-select_streams','v:0','-show_entries','stream=width,height,r_frame_rate,nb_read_frames,duration','-of','json',str(video)]))['streams'][0]
assert meta['nb_read_frames']=='240' and meta['r_frame_rate']=='24/1' and float(meta['duration'])==10 and meta['width']==1280 and meta['height']==720
subprocess.run(['ffmpeg','-v','error','-xerror','-nostdin','-i',str(video),'-f','null','-'],check=True)
print('240 distinct source PNG; H264 decoded 1280x720, 24 fps, 10 seconds')
summary=list(csv.DictReader((ev/'perf.csv').open()))
assert [int(row['n']) for row in summary]==[722,633,580]
assert all(30<=float(r['seconds'])<30.1 and float(r['max_wanting'])==0 for r in summary)
assert (ev/'automation.log').read_text().count('Test Completed. Result={Success}')==3
assert (ev/'core.log').read_text().count('PASS ')==37
print('3 Development runs, 1935 frames; 3 automation and 37 Core tests recorded')
print('These checks do not approve graphics, shader compatibility or frame budget.')
