"""One-time copy of the pilot functions. Never overwrite Neon changes or write a library."""
import ast, json, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=root/'Trial/Tools/Visuals'
dest=root/'Neon4/Source'
if any(dest.iterdir()): raise SystemExit('Refusing to overwrite the handoff')
sys.path.insert(0,str(src))
import geometry, jungle, rainforest, woodland
g=(src/'geometry.py').read_text().split('def write_library(')[0].splitlines()
(dest/'geometry.py').write_text('\n'.join(s for s in g if not s.startswith(('from pathlib','import struct','ROOT =','LIBRARY =')))+'\n')
parts=dict(highlands=['bamboo'],rainforest=['heart','taro'],valley=['sedge'],montane=['meadow'],jungle=['tuft'],woodland=['slab'])
for name,keys in parts.items():
    code=(src/(name+'.py')).read_text()
    selection=[ast.get_source_segment(code,node) for node in ast.parse(code).body if isinstance(node,ast.ImportFrom) or (isinstance(node,ast.FunctionDef) and node.name in keys)]
    (dest/(name+'.py')).write_text('\n\n'.join(selection)+'\n')
# Save Python's RNG immediately before the original authoring calls. Other species need no global RNG.
states={}
for i in range(3):jungle.palm(i)
states['Grass']=geometry.rng.getstate()
geometry.rng.seed(85100)
jungle.climber()
states['Bamboo']=geometry.rng.getstate()
geometry.rng.seed(241224)
rainforest.crag()
rainforest.crag(True)
states['Taro']=geometry.rng.getstate()
geometry.rng.seed(802221)
woodland.pepper()
woodland.ginger()
woodland.litter()
states['MossSlab']=geometry.rng.getstate()
(dest/'states.json').write_text(json.dumps(states))
