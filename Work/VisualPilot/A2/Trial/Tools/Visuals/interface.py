"""Ocean Survival, original inventory and navigation art. Bake with librsvg."""
from pathlib import Path
import subprocess, math
root=Path(__file__).resolve().parents[2]
svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1536" height="960" viewBox="0 0 800 500"><defs>']
def gradient(key,colors,vertical=False):
    attr='x2="0%" y2="100%"' if vertical else ''
    svg.append(f'<linearGradient id="{key}" {attr}>')
    for i,c in enumerate(colors):
        svg.append(f'<stop offset="{i/(len(colors)-1):.4f}" stop-color="#{c[:6]}" stop-opacity="{int(c[6:] or "ff",16)/255}"/>')
    svg.append('</linearGradient>')
gradient('wood',['5b321a','f4c58a','bb7445','754028','402519'])
gradient('rope',['5f391d','d89b57','f5cb87','a96636','603716'])
gradient('slate',['353d41','8c9ea2','c6c6bb','555c60','2e313b'])
gradient('stone',['b1c3c2','63747a','474e56','262e34'],True)
gradient('fire',['fff3ba','ffb246','f46b28','9c361e'],True)
gradient('food',['a84719','f2b455','e77529','8f3313'])
gradient('sun',['fff0bb','c69860','875133','562f14'],True)
gradient('nut',['433817','b78f28','a8ac2c','75761c','313113'])
gradient('leaf',['f7d955','96bc42','457b2b','265128'],True)
gradient('fish',['277886','59a3aa','d3ded1','eab671'],True)
gradient('iron',['151313','2d2928','46403e','1c1919'])
gradient('steel',['9ca4ac','eef3f7','c7cfd6','7f878f'])
gradient('fade',['ffffff','ffffffd6','ffffff81','ffffff28','ffffff00'])
gradient('soft',['ffffff00','ffffff28','ffffff79','ffffffcd','ffffff'],True)
gradient('panel',['ffffff','fffffff9','fffffff0','ffffffdf','ffffffae'])
gradient('radialbar',['ffffff00','ffffff79','ffffffd3','ffffffef','ffffffd3','ffffff79','ffffff00'])
svg.append('</defs>')
def tile(i,s):
    svg.append(f'<g transform="translate({i%8*100} {i//8*100})">{s}</g>')
def color(c):return 'url(#'+c[1:]+')' if c[0]=='@' else '#'+c
def path(d,c='ffffff'):return f'<path d="{d}" fill="{color(c)}"/>'
def line(d,w=4,c='ffffff'):return f'<path d="{d}" stroke-linejoin="round" fill="none" stroke-linecap="round" stroke-width="{w}" stroke="{color(c)}"/>'
def oval(x,y,a,b,c='ffffff'):return f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{color(c)}"/>'
def rect(x,y,w,h,c,r=0):return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{color(c)}"/>'
def turn(s,angle,x=50,y=50):return f'<g transform="rotate({angle} {x} {y})">{s}</g>'
def wrap(y,n=6,width=16):
    return ''.join(turn(rect(50-width*.5,y+i*2.3,width,2.4,'@rope',1),(-1)**i*8,50,y+i*2.3) for i in range(n))
def stick(y=14,w=12):
    return rect(50-w/2,y,w,95-y,'@wood',w*.27)+line('M49 36L48 60L49 81',.73,'7e4529')+wrap(77,3,w+1.7)
def rock(ox=0,oy=0,k=1):
    return f'<g transform="translate({ox} {oy}) scale({k})">'+path('M13 58L21 36L39 23L59 20L79 29L92 59L79 74L42 82L20 73Z','@stone')+path('M21 36L50 32L63 42L39 52L20 70L13 58Z','79888b')+path('M22 35L39 23L59 20L78 29L51 33Z','bec4bf')+path('M62 42L78 29L93 59L77 72L64 65Z','454952')+line('M31 62L40 52L57 46M66 46L63 57L68 63',1.34,'373a3e')+'</g>'
def log(x,y,w,h):
    return rect(x,y,w,h,'@wood',3)+oval(x+w/2,y+1,w/2,w*.31,'f0be78')+oval(x+w/2,y+1,w*.31,w*.21,'a46536')+oval(x+w/2,y,w*.22,w*.144,'dea463')+line(f'M{x+w*.26} {y+10}l2 27l-2 7',1,'92522a')
tile(0,turn(log(23,24,17,56)+log(57,25,19,59)+log(36,16,23,70)+wrap(58,3,54),39))
tile(1,rock(0,2,.83)+rock(49,45,.48))
frond=line('M50 9Q45 54 52 91',3,'daca62')
for j in range(11):
    y=14+5.7*j
    for s in [-1,1]:
        d=(11+15*math.sin(j*.3))*s
        frond+=path(f'M49 {y+6}q{d*.61} -17 {d} -14l{-d*.93} 19Z','@leaf')
tile(2,turn(frond,34)+turn('<g transform="translate(20 15) scale(.76)">'+frond+'</g>',-12))
tile(3,path('M32 19Q51 13 67 20L80 35Q94 57 78 76Q54 94 28 79Q5 57 21 33Z','@nut')+path('M31 19L45 39L76 35L65 20Z','d2ab53')+path('M31 19L47 38L20 33Z','ae8034')+oval(49,20,18,7,'fff4cb')+oval(49,20,10,3.7,'53311d')+line('M35 39Q21 60 38 80M64 45Q74 55 64 74M51 39L44 66',1.4,'e4b942'))
tile(4,turn(path('M29 50L6 28L12 48L7 69L29 55M32 38L57 17L63 33M40 62L54 82L68 60','aa5b37')+path('M20 52Q55 10 94 49Q62 86 20 52Z','@fish')+oval(79,47,4,4,'243138')+line('M72 40Q60 53 72 62M38 50L45 54L51 50L57 54',2,'498288'),-31))
meat=stick(6,6)
for j in range(3):
    y=12+j*17
    meat+=turn(rect(35,y,30,18,'@food',6)+line(f'M39 {y+3}l24 6m-23 -1l19 6',2,'673321'),j*11-12,50,y+9)
tile(5,turn(meat,36))
axe=stick(8,12)+path('M11 19L28 13L63 18L77 13L81 25L75 35L61 30L39 34L20 44Z','@slate')
axe+=path('M11 19L21 18L28 35L20 44Z','c8d0c4')+path('M24 18L42 21L37 31L27 34Z','647681')+line('M21 19L26 33L21 40',1.4,'f1e7c6')+wrap(35,5,15)
hammer=stick(9,13)+rect(17,12,65,25,'@slate',6)+path('M19 16L25 11L74 11L81 16Z','c6cec6')+wrap(36,4)
for j in range(5):
    for a in [-1,1]:
        band=f'M{44+j*3-6*a} 12l{12*a} 24'
        cord=line(band,3,'64422a')+line(band,1.8,'d39957')
        axe+=cord;hammer+=cord
tile(6,turn(axe,36))
tile(7,turn(stick(-1,7)+path('M50 -4L40 23L50 31L60 23Z','@slate')+path('M50 -4L50 29L40 23Z','bfccd0')+wrap(27,6,12)+line('M51 34Q77 37 59 54',2,'c6864a'),45))
tile(8,turn(hammer,36))
tile(9,turn(log(43,38,15,65),71,50,71)+turn(log(43,38,15,65),-71,50,71)+path('M49 6Q52 30 66 41L74 30Q92 73 50 75Q8 74 32 29L36 43Q48 30 49 6Z','@fire')+path('M53 33Q43 57 37 64Q48 85 62 61Z','fff0a8'))
tile(10,rect(23,45,54,40,'@wood')+rect(41,53,17,32,'462b1e')+path('M4 51L45 10L55 10L96 51L80 52L49 25L20 52Z','@sun')+line('M15 51L50 16L85 51M17 86H86',4,'e0a95f'))
tile(11,turn(''.join(log(x,32,13,54) for x in range(16,82,14))+wrap(35,2,69)+wrap(75,2,69),35))
tile(12,path('M50 85L17 52C-7 21 31 1 50 29C69 1 107 21 83 52Z'))
tile(13,path('M50 6C40 25 21 43 21 61A29 29 0 0 0 79 61C79 43 60 25 50 6Z')+line('M33 60Q33 72 46 77',5,'2277ae'))
tile(14,path('M31 57C31 29 62 6 80 20C105 39 76 73 45 70L25 89L14 79Z')+oval(17,78,9,9)+oval(24,85,9,9))
tile(15,path('M54 6L18 56L45 56L38 94L83 39L55 39L66 6Z'))
tile(16,oval(39,62,23,23)+oval(72,28,13,13)+oval(81,66,8,8))
tile(17,line('M50 92Q13 51 20 30A31 31 0 0 1 80 30Q87 51 50 92Z',6)+oval(50,37,11,11))
tile(18,oval(50,50,21,21)+''.join(turn(line('M50 8V18',6),45*k) for k in range(8)))
cloud=path('M21 68A17 17 0 0 1 22 34A25 25 0 0 1 71 33A18 18 0 1 1 75 68Z')
tile(19,cloud)
tile(20,cloud+line('M33 77L28 89M51 77L46 89M69 77L64 89',5))
tile(21,line('M21 19H73V87H21ZM34 20V86M45 38H63M45 53H60M15 36H26M15 69H26',6))
tile(22,line('M21 80V43Q21 22 50 22Q79 22 79 43V80Q50 88 21 80ZM37 21V11H63V21M34 74V54H66V74M13 52V73M87 52V73',6))
tile(23,line('M12 22L37 13L63 24L88 14V79L63 88L37 77L12 86ZM37 13V77M63 24V88',6))
tile(24,line('M22 43V83H78V43M10 49L50 12L90 49M41 83V58H59V83',6))
tile(25,path('M50 2L86 78L50 60L14 78Z')+path('M50 22L50 53L72 66Z','244842')+line('M12 91Q35 76 50 87Q68 98 89 82',5))
tile(26,line('M19 54L40 75L83 26',10))
tile(27,line('M50 12V88M12 50H88',7))
tile(28,oval(50,50,48,48))
tile(29,rect(0,0,100,100,'@fade'))
tile(30,rect(0,0,100,100,'@soft'))
tile(31,rect(0,0,100,100,'@radialbar'))
tile(32,rect(2,2,96,96,'ffffff',13))
tile(33,'<rect x="3" y="3" width="94" height="94" rx="13" fill="none" stroke="white" stroke-width="2"/>')
tile(34,line('M6 52Q12 37 33 45Q40 58 60 52Q71 37 91 45M6 73Q12 58 33 66Q40 79 60 73Q71 58 91 66',6)+path('M29 35A21 21 0 0 1 71 35Z'))
tile(35,line('M18 47L50 21L82 47M18 75L50 49L82 75',7))
tile(36,rect(0,0,100,100,'@panel'))
tile(37,turn(rect(0,0,100,100,'@soft'),180))
tile(38,turn(rect(0,0,100,100,'@fade'),180))
# Tile 39: Vietnamese forged Dao Phay cleaver (rolled iron socket + black forged upper blade + bright ground bevel)
cleaver = (
    # Rolled tubular iron socket handle at bottom-right/upper-right, tilted diagonally like the real tool
    rect(44, 66, 11, 27, '@iron', 3)
    + line('M46 69V91', 1.4, '56504e')
    + line('M53 68V91', 1.2, '0b0a0a')
    # Wide rectangular forged cleaver blade with curved choil into socket
    + path('M30 12L66 12L66 56Q66 64 55 68L44 68L44 62Q35 58 30 52Z', '@iron')
    # Bright ground silver bevel edge along the left cutting edge with organic forged-to-ground line
    + path('M30 12L42 12L41 21L43 29L40 38L43 47L39 54L30 52Z', '@steel')
    + line('M31 13L31 51', 1.6, 'ffffff')
    + line('M41 13L41 21L43 29L40 38L43 47L39 54', 1.1, '5f666c')
)
tile(39, turn(cleaver, 42))
svg.append('</svg>')
subprocess.run(['rsvg-convert','-o',str(root/'Content/Art/Interface12.png')],input=''.join(svg).encode(),check=True)
