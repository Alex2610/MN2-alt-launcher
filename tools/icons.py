# Redraws samples/homeprova/icone.h. Run from the project folder. Needs: pip install cairosvg pillow
import cairosvg,io
from PIL import Image
I={'icoHome':(36,2,'M3 11.5 12 4l9 7.5V20h-6v-6H9v6H3z'),
'icoMappa':(36,2,'M12 3l7.5 18L12 17l-7.5 4z'),
'icoAudio':(36,2,'M9 18V5l11-2v13M9 18a3 3 0 1 1-6 0 3 3 0 0 1 6 0zM20 16a3 3 0 1 1-6 0 3 3 0 0 1 6 0z'),
'icoTel':(36,2,'M5 3h4l2 5-2.5 2a12 12 0 0 0 5.5 5.5l2-2.5 5 2v4a2 2 0 0 1-2 2A17 17 0 0 1 3 5a2 2 0 0 1 2-2z'),
'icoAuto':(36,2,'M4 17v-5l2-6h12l2 6v5zM4 12h16M6 17v2.5M18 17v2.5M7.5 14.5h1M15.5 14.5h1'),
'icoImp':(36,2,'M3 7h9M18 7h3M3 17h3M12 17h9M18 7a3 3 0 1 1-6 0 3 3 0 0 1 6 0zM12 17a3 3 0 1 1-6 0 3 3 0 0 1 6 0z'),
'icoPiu':(52,3,'M12 4v16M4 12h16')}
o='/* icone, 4 bit di trasparenza per punto */\ntypedef struct { int lato; const u8 *a; } Icona;\n'
for n,(s,w,d) in I.items():
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="{s*4}" height="{s*4}" viewBox="0 0 24 24"><path d="{d}" fill="none" stroke="#000" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/></svg>'
    a=Image.open(io.BytesIO(cairosvg.svg2png(svg.encode()))).getchannel('A').resize((s,s),Image.LANCZOS)
    p=[(v*15+127)//255 for v in a.getdata()]
    b=[p[i]<<4|p[i+1] for i in range(0,len(p),2)]
    o+=f'static const u8 {n}_d[] = {{\n'
    for i in range(0,len(b),40): o+=','.join(map(str,b[i:i+40]))+',\n'
    o+=f'}};\nstatic const Icona {n} = {{ {s}, {n}_d }};\n'
open('samples/homeprova/icone.h','w').write(o)
