"""Rebuild the speaker-ID artwork and printable list using librsvg, Pillow and ReportLab."""
import ctypes as c
import json
from pathlib import Path
import random
from PIL import Image
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.utils import ImageReader

project=Path(__file__).resolve().parents[1]
android=project.parent/'app/src/main'
res=project/'client/res'
groups=(android/'res/raw/speakers.txt').read_text().strip()
data=json.loads((project.parent/'coredata/voice/en_US-libritts-high.onnx.json').read_text())
labels={v:k for k,v in data['speaker_id_map'].items()}
assert set(labels)==set(range(len(groups)))==set(range(904))
profiles=(res/'voice_profiles.txt').read_text()
assert profiles[::2]==groups
ages=profiles[1::2]
age_label={'T':'Teen','A':'Adult','S':'Senior','U':'Unknown'}
size=64
sheet=Image.new('RGBA',(32*size,29*size))
lib=c.CDLL('librsvg-2.so.2')
ptr=c.c_void_p
def function(name,ret,*args):
    f=getattr(lib,name)
    f.restype=ret
    f.argtypes=args
    return f
read=function('rsvg_handle_new_from_data',ptr,c.c_char_p,c.c_size_t,ptr)
render=function('rsvg_handle_get_pixbuf',ptr,ptr)
pixels=function('gdk_pixbuf_get_pixels',ptr,ptr)
release=function('g_object_unref',None,ptr)
templates={n:(res/(n+'.svg')).read_text() for n in ('anna','ben','clara')}
base={0:'anna',4:'clara',66:'ben'}
glasses=templates['clara'].split('<g fill="none"')[1].split('</g>')[0]
def portrait(i,attempt):
    rng=random.Random(i+attempt*904)
    name=base.get(i,'ben' if groups[i]=='M' else rng.choice(['anna','clara']))
    art=templates[name]
    if i not in base:
        colors=[
            (['#ace9de','#ffdd8d','#d9c6ff'],'#aecaff #fdc8bf #ffd98f #a8e7d0 #c6ecff #f8c3d6 #c7c2ff #dbeba3'.split()),
            (['#502640','#242439','#923830'],'#312137 #633d27 #923a21 #c87c37 #192238 #47526a #784453 #352b29'.split()),
            (['#087471','#3b479a','#bb3662'],'#126b72 #364586 #b83956 #9543a3 #c55419 #28364d #317747'.split())]
        for old,choices in colors:
            art=art.replace(old[['anna','ben','clara'].index(name)],rng.choice(choices))
        skin,shadow=rng.choice([('#ffcca4','#eb936f'),('#e59b65','#ad603d'),('#bc7351','#834133'),('#ffdbc0','#ec9e78'),('#a8644a','#78402e')])
        for old in ['#ffcca4','#bc7351','#ffdbc0']:
            art=art.replace(old,skin)
        for old in ['#eb936f','#834133','#ec9e78']:
            art=art.replace(old,shadow)
        if name!='clara' and rng.randrange(3)==0:
            art=art.replace('</svg>','<g fill="none"'+glasses+'</g></svg>')
    # Illustrate the listening category. Keep the ID-specific palette and hairstyle.
    age=ages[i]
    hair=art.split('<g fill="')[1].split('"')[0]
    extra=''
    if age=='S':
        silver=rng.choice(['#f4f4ef','#d9dde1','#bfc9d3','#a3acbb','#ede6d9'])
        art=art.replace(hair,silver)
        extra='<path d="M31 59l-3 2M69 59l3 2M42 61l-3 5M58 61l3 5" stroke="#743e39" stroke-width="1.4" opacity=".65"/>'
        if groups[i]=='M':
            extra+=f'<path fill="{silver}" d="M50 59Q43 56 39 64L50 62L61 64Q57 56 50 59"/>'
        else:
            extra+='<g fill="#fffdf3"><circle cx="24" cy="61" r="3"/><circle cx="76" cy="61" r="3"/></g>'
    elif age=='T':
        art=art.replace('rx="2.3" ry="3.1"','rx="3" ry="4"')
        extra='<path d="M25 86Q20 76 35 78L50 89L65 78Q80 76 75 86L59 95H41Z" fill="#ffffff" opacity=".72"/><path d="M45 91v9M55 91v9" stroke="#ffffff" stroke-width="2"/>'
        extra+='<path d="M34 59h2m2 1h2m20 0h2m2-1h2" stroke="#a64a34" stroke-width="2" opacity=".7"/>'
    elif age=='A':
        art=art.replace('height="54" rx="24"','height="55" rx="20"')
        extra='<path d="M29 81L41 77L50 86L59 77L71 81L59 94L50 86L41 94Z" fill="#fff" opacity=".85"/>'
        if groups[i]=='M' and (i==66 or rng.randrange(3)==0):
            extra+=f'<path fill="{hair}" opacity=".88" d="M25 53L32 62Q50 79 68 62L75 53Q74 79 50 79Q26 79 25 53"/>'
    art=art.replace('</svg>',extra+'</svg>')
    raw=art.encode()
    handle=read(raw,len(raw),None)
    buf=render(handle)
    img=Image.frombytes('RGBA',(256,256),c.string_at(pixels(buf),256*256*4))
    release(buf)
    release(handle)
    return img.resize((size,size),Image.LANCZOS)

pdf=Canvas(str(project/'Piper-Speaker-Catalog.pdf'),pagesize=(595,842))
pdf.setTitle('English Practice | Piper speaker IDs and avatars')
seen=set()
for i in range(len(groups)):
    for attempt in range(100):
        tile=portrait(i,attempt)
        if tile.tobytes() not in seen: break
    else: raise ValueError(i)
    seen.add(tile.tobytes())
    sheet.paste(tile,(i%32*size,i//32*size))
    if i%80==0:
        if i: pdf.showPage()
        title='Piper voices     /     IDs %d to %d'%(i,min(i+79,903))
        pdf.bookmarkPage(str(i))
        pdf.addOutlineEntry(title,str(i))
        pdf.setFillColorRGB(.08,.15,.28)
        pdf.setFont('Helvetica-Bold',19)
        pdf.drawString(34,798,title)
        pdf.setFont('Helvetica',10)
        pdf.drawString(34,776,'Fictional portraits by Piper ID. Age groups describe how the source voice sounded to listeners.')
        pdf.drawString(34,29,'LibriTTS reader codes   /   Perceived age from DreamVoiceDB (Hai et al., 2024)   /   %d of 12'%(i//80+1))
    x=33+(i%8)*67
    y=723-(i%80//8)*70
    pdf.drawImage(ImageReader(tile),x+13,y,34,34,mask='auto')
    pdf.setFillColorRGB(.08,.15,.28)
    pdf.setFont('Helvetica-Bold',11)
    pdf.drawCentredString(x+30,y-12,'ID '+str(i))
    pdf.setFont('Helvetica',9)
    pdf.setFillColorRGB(.1,.38,.38)
    pdf.drawCentredString(x+30,y-22,groups[i]+' / '+age_label[ages[i]])
    pdf.drawCentredString(x+30,y-32,labels[i])
pdf.save()
sheet.save(res/'speaker_grid.png')
(android/'res/drawable-nodpi/speaker_grid.png').write_bytes((res/'speaker_grid.png').read_bytes())
