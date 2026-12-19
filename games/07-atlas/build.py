"""Run with Python 3.9+ inside this directory. Source geometry in 40 m units."""
import json, math, random, re
from pathlib import Path
from xml.etree import ElementTree
lines=Path('regions.txt').read_text().splitlines()
grid=[3,10,6,11,9,1,8,12,5,4,7,2]
names={i:lines[i*5-5].split('|') for i in grid}
# ABCDE = west, north, east, south, central. Terrain below is illustrative.
points=[
[(19,44),(43,19),(78,34),(65,65),(51,44)],
[(14,34),(43,15),(81,40),(58,59),(46,34)],
[(12,38),(61,15),(83,43),(38,64),(52,38)],
[(17,35),(47,20),(80,42),(57,66),(47,42)],
[(18,48),(40,17),(84,30),(68,62),(51,38)],
[(15,29),(55,17),(78,40),(46,64),(46,40)],
[(20,32),(63,19),(84,49),(41,66),(51,40)],
[(14,40),(48,18),(86,40),(60,63),(52,40)],
[(19,37),(45,21),(82,44),(53,66),(61,35)],
[(15,37),(51,11),(85,37),(48,72),(50,60)],
[(16,44),(63,14),(79,39),(51,62),(42,33)],
[(15,42),(36,21),(80,33),(61,65),(40,43)]]
palette='bdcfab d9ccb2 92b596 d7ceba a8bd86 c4bbaa dcd18c c5c69c c3b595 a7c69d 98b29a b3c299'.split()
roadtypes=['pppppptp','pppppppp','gpgptpgg','pppppppp','gpgggptt','ppppgppp','pgppggpg','hphp pppp'.replace(' ',''),'gpggpgtt','pgppggpp','pggpttgg','ppgggtgg']
ink='#173a39'; cream='#fff6da'; red='#b44024'; water='#589ca8'
def slug(i):return f'{i:02}-'+names[i][0].lower().replace('’','').replace(' ','-')
def origin(i):k=grid.index(i);return (k%4*100,k//4*80)
def coords(i,p):
 x,y=origin(i);return [round((x+p[0])*40),round((y+p[1])*40)]
def line(p,c,w,d=''):
 return '<polyline fill="none" stroke="%s" stroke-width="%s" stroke-linejoin="round" stroke-linecap="round" %s points="%s"/>'%(c,w,('stroke-dasharray="'+d+'"') if d else '', ' '.join('%g,%g'%tuple(q) for q in p))
def rect(x,y,w,h,c):return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}"/>'
def label(x,y,s,z=2.5,c=ink,a='middle',b=700):return f'<text x="{x}" y="{y}" text-anchor="{a}" font-family="DejaVu Sans,sans-serif" font-weight="{b}" font-size="{z}" fill="{c}">{s}</text>'
def oval(x,y,a,b,c):return f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}"/>'
def sign(x,y,k):return oval(x,y,3.05,3.05,cream)+oval(x,y,2.64,2.64,red)+label(x,y+1.05,k,2.95,cream)
def ring(x,y,a,b):return [(round(x+a*math.cos(j*math.pi/16),2),round(y+b*math.sin(j*math.pi/16),2)) for j in range(33)]
def terrain(i):
 r=random.Random(i)
 s=rect(0,0,100,80,'#'+palette[i-1])
 if i in (3,9,11,12,1,10,5):
  for _ in range(12):
   x,y=r.randrange(100),r.randrange(80)
   s+=oval(x,y,r.randrange(6,19),r.randrange(4,14),'#86a783' if i!=9 else '#aa987c')
  for _ in range(65):
   x,y=r.randrange(2,98),r.randrange(2,78)
   s+=f'<path fill="#547e65" d="M{x} {y}l1 -2 l1 2Z"/>'
 if i in (3,9,11):
  for j in range(6):
   s+=line(ring(48 if i==9 else 19,44 if i==9 else 24,8+j*5,4+j*3),'#897961' if i==9 else '#658570',.37)
 if i in (2,4,6,8):
  for x in range(7,95,10):
   for y in range(9,75,9):
    if r.random()<.75:s+=rect(x,y,r.randrange(4,9),r.randrange(3,7),'#b1a48f' if i!=8 else '#a9b384')
 if i==7:
  for x in range(3,96,16):
   for y in range(3,76,19):
    s+=rect(x,y,14,16,r.choice(['#b4b66a','#e6c481','#c5b165']))
    for h in range(2,16,3):s+=line([(x,y+h),(x+14,y+h)],'#a59962',.26)
 if i==5:
  for x,y in [(9,21),(32,43),(82,57),(39,69),(68,16),(59,54)]:s+=oval(x,y,6,3,water)
 if i==10:s+=oval(50,36,24,16,water)+oval(56,30,3,2,'#8fab76')
 if i==2:
  s+=rect(0,66,100,14,water)+rect(87,36,13,32,water)
  for x in (22,40,60,74):s+=rect(x,65,5,9,'#927e65')
 if i==1:s+=line([(3,0),(9,22),(30,33),(28,47),(38,62),(26,80)],water,2)
 if i==4:s+=line([(26,0),(33,22),(30,48),(23,66),(24,80)],water,2.3)
 return s
data={'extent_m':[16000,9600],'axes':'NW origin, east x, south y, metres. Concept v1.','regions':{},'edges':[]}
ports={}; tiles={}; summary=[]; regional=[]
for i in grid:
 x,y=origin(i);r=random.Random(i+90);name,tag,*places=names[i]
 P=dict(zip('ABCDE',points[i-1]));links={}
 for k,dx,dy in [('W',-100,0),('N',0,-80),('E',100,0),('S',0,80)]:
  if 0<=x+dx<400 and 0<=y+dy<240:
   n=grid[(y+dy)//80*4+(x+dx)//100]
   key='-'.join(sorted([f'{i:02}',f'{n:02}']))
   q=random.Random(key)
   p=(0 if dx<0 else 100,q.randrange(26,54)) if dx else (q.randrange(34,69),0 if dy<0 else 80)
   if {i,n}=={7,8}:p=(50,p[1])
   if {i,n} in ({1,8},{8,12}):p=(p[0],40)
   ports.setdefault(key,[]).append(coords(i,p));P['G'+key]=p;links[k]=(n,key,p)
 data['regions'][i]={'name':name,'nw_m':coords(i,(0,0)),'places':{f'{i:02}{k}':[v,coords(i,P[k])] for k,v in zip('ABCDE',places)}}
 routes=[]
 def add(a,b,t,mids=None):
  u,v=P[a],P[b]
  if mids==None:
   if i in (2,4,6) and a=='E':mids=[]
   elif i in (2,4,6):mids=[(u[0],v[1])] if a+b in ('AB','CD','EC','EA') else [(v[0],u[1])]
   else:
    mx,my=map(lambda j:(u[j]+v[j])//2,range(2))
    mids=[(mx+r.randrange(-4,5),my+r.randrange(-4,5))] if t!='h' else []
  path=[u]+mids+[v];path=[pt for j,pt in enumerate(path) if not j or path[j-1]!=pt]
  routes.append((t,path))
  data['edges'].append([*(f'{i:02}'+k if len(k)==1 else k for k in (a,b)),t,[coords(i,q) for q in path]])
 custom={(7,'EB'):[(61,33)],(8,'EB'):[(52,26)],(3,'AB'):[(23,23),(39,26),(29,17),(45,16)],(3,'EB'):[(69,32),(47,26),(64,23)],(9,'ED'):[(43,38),(68,48),(42,54)],(10,'AB'):[(20,19),(33,12)],(10,'BC'):[(73,16),(80,24)],(10,'EA'):[(29,56),(21,48)],(10,'EC'):[(73,55),(80,47)],(10,'EB'):[(24,57),(13,49),(9,22),(29,7)],(10,'CD'):[(89,53),(73,68)],(10,'DA'):[(24,66),(10,57)],(1,'CD'):[(78,49),(72,55)]}
 for ab,t in zip(['EA','EB','EC','ED','AB','BC','CD','DA'],roadtypes[i-1]):
  if i==10 and ab=='EB':continue
  add(*ab,t,custom.get((i,ab)))
 if i==10:add('A','C','w',[])
 for k,(n,key,p) in links.items():add('ABCD'['WNES'.index(k)],'G'+key,'h' if {i,n} in ({1,8},{8,12}) else 'p',[])
 base=terrain(i)
 for t,path in routes:
  if t in 'hp':base+=line(path,ink,2.45 if t=='h' else 1.65)
 for t,path in routes:
  base+=line(path,dict(h='#ffac39',p=cream,g='#8a4d2a',t='#883d27',w='#fdffff')[t],dict(h=1.55,p=.95,g=1.08,t=.85,w=.8)[t],dict(w='2 1',t='1 1').get(t,''))
 tiles[i]=base
def svg(w,h,s):return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w*8}" height="{h*8}" viewBox="0 0 {w} {h}">'+rect(0,0,w,h,cream)+s+'</svg>'
def mapbox(i,x,y):
 return f'<g transform="translate({x} {y})"><defs><clipPath id="c{i}"><rect width="100" height="80"/></clipPath></defs><g clip-path="url(#c{i})">'+tiles[i]+'</g></g>' 
def legend():
 s=''
 for x,t,c,d in [(0,'Crown','#ea9020',''),(22,'Paved',ink,''),(43,'Gravel','#8a4d2a',''),(65,'Trail',red,'1 1'),(83,'Winter',water,'2 1')]:
  s+=line([(x,0),(x+5,0)],c,1,d)+label(x+6.4,.82,t,2.28,ink,'start')
 return s
def save(file,s):
 ElementTree.fromstring(s);Path(file+'.svg').write_text(s+'\n')
s=rect(0,0,400,33,ink)+label(9,12,'FOR THE LOVE OF THE WHEEL     /     FIELD ATLAS     07',4.4,'#ffca67','start')+label(8,27,'Saint Alder County',13,cream,'start')+label(391,13,'CONCEPT   01     /     N ↑',5,cream,'end')+label(391,25,'16 km × 9.6 km    •    12 districts',5,cream,'end')
for i in grid:
 x,y=origin(i);s+=mapbox(i,x,y+33)
for x in (100,200,300):s+=line([(x,33),(x,273)],ink,.4,'2 2')
for y in (113,193):s+=line([(0,y),(400,y)],ink,.4,'2 2')
for i in grid:
 x,y=origin(i);y+=33
 north=next((p[0][0]/40-x for k,p in ports.items() if f'{i:02}' in k.split('-') and p[0][1]==40*(y-33)),100)
 words=names[i][0].rsplit(' ',1)
 if i==12:words=['Rustwood','']
 if i==11:words=['The','Borderlands']
 left=x+(2 if (north>=50 and i!=7) or i==10 else 53)
 if i==7:left=x+2
 s+=rect(left,y+2,45,12,ink)+rect(left,y+2,10,12,red)+label(left+5,y+9.6,f'{i:02}',4.8,cream)+label(left+11.5,y+7,words[0],4.2,cream,'start')+label(left+11.5,y+12,words[1],4.2,cream,'start')
 a,b=points[i-1][-1];s+=oval(x+a,y+b,2.8,2.8,cream)+oval(x+a,y+b,1.9,1.9,red)
s+='<g transform="translate(9 284) scale(2.35)">'+legend()+'</g>'+oval(258,284,2,2,red)+label(263,286,'Hub E',5,ink,'start')+line([(320,282),(370,282)],ink,1.4)+line([(345,282),(370,282)],red,1.4)+label(320,290,'0',4.1)+label(345,290,'1',4.1)+label(370,290,'2 km',4.1)
save('county',svg(400,295,s))
for i in sorted(grid):
 x,y=origin(i);name,tag,*places=names[i];file=slug(i)
 s=rect(0,0,160,16,ink)+label(4,5.5,'FOR THE LOVE OF THE WHEEL    /    SAINT ALDER COUNTY',2.6,'#ffd278','start')+label(4,13,f'{i:02}   {name}',6,cream,'start')+label(156,12,'N ↑',4,cream,'end')+mapbox(i,0,16)
 for k,(a,b) in zip('ABCDE',points[i-1]):s+=sign(a,b+16,k)
 s+=label(104,23,'PLACES',2.6,red,'start')
 for j,p in enumerate(places):s+=sign(107,30+j*7.4,'ABCDE'[j])+label(112,31+j*7.4,p,3.12,ink,'start')
 s+=label(104,68,'ROADS OUT',2.6,red,'start')
 exits=[]
 for key,pp in ports.items():
  if f'{i:02}' not in key.split('-'):continue
  n=sum(map(int,key.split('-')))-i
  a,b=origin(n);k=('W' if a<x else 'E') if a!=x else ('N' if b<y else 'S')
  j=len(exits);s+=label(104,74+j*5.7,k,2.7,red,'start')+label(110,74+j*5.7,f'{n:02}  '+names[n][0],2.62,ink,'start')
  exits.append(f'{k} [{names[n][0]}]({slug(n)}.md) via G{key}')
 s+='<g transform="translate(3 102)">'+legend()+'</g>'+line([(105,101),(130,101)],ink,1)+line([(117.5,101),(130,101)],red,1)+label(134,102,'1 km',2.8,ink,'start')
 save(file,svg(160,108,s))
 summary.append(f'| [{i:02} · {name}]({file}.md) | [Map]({file}.svg) | {tag} |')
 prose=lines[5*i-4:5*i]
 Path(file+'.md').write_text(f'# {i:02} · {name}\n\n[County atlas](README.md) · [Full sheet]({file}.svg)\n\n![{name}]({file}.svg)\n\n## {tag}\n\n'+prose[0]+''.join(f'\n\n## {t}\n\n{p}' for t,p in zip(['A day here','Driving choices','Blockout test'],prose[1:]))+'\n\n## Connections\n\n'+' · '.join(exits)+'\n\n| ID | Place | East m | South m |\n|---|---|---:|---:|\n'+''.join(f'| {k} | {p} | {a} | {b} |\n' for k,(p,(a,b)) in data['regions'][i]['places'].items()))
assert len(ports)==17 and all(len(v)==2 and v[0]==v[1] for v in ports.values())
nodes={k:pt for r in data['regions'].values() for k,(_,pt) in r['places'].items()}
nodes.update({'G'+k:v[0] for k,v in ports.items()})
for a,b,t,p in data['edges']:
 assert nodes[a]==p[0] and nodes[b]==p[-1]
for allowed in ['phg','phgtw']:
 seen={'01A'}
 for _ in nodes:
  for a,b,t,p in data['edges']:
   if t in allowed and (a in seen or b in seen):seen.update([a,b])
 assert seen==set(nodes),set(nodes)-seen
Path('roads.json').write_text(json.dumps(data,ensure_ascii=False,indent=1)+'\n')
Path('README.md').write_text(Path('guide.txt').read_text().replace('@INDEX@','\n'.join(summary)))
print(len(nodes),len(data['edges']),len(ports))
