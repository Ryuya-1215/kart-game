"""Generate a contact sheet and compare edge differences to interior differences."""
import sys
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import numpy as np
root=Path(sys.argv[1])
sheet=Image.new('RGB',(1256,2180),'#101721')
draw=ImageDraw.Draw(sheet)
font=ImageFont.truetype('DejaVuSans.ttf',19)
title=ImageFont.truetype('DejaVuSans.ttf',32)
draw.text((24,23),'KART   /   SURFACE STUDIES      +      01',font=title,fill='#eef2f6')
for i,label in enumerate(['01   /   3 x 3   BASE COLOR','02   /   DAY','03   /   EVENING']):
    draw.text((24+406*i,84),label,font=font,fill='#84c5c6')
for j,name in enumerate(['asphalt','concrete','stone','snowwall','sanddune']):
    for i,tag in enumerate(['tile3x3','day','evening']):
        im=Image.open(root/'previews'/f'{name}_{tag}.jpg')
        x,y=24+406*i,120+410*j
        sheet.paste(im.resize((396,396),Image.Resampling.LANCZOS),(x,y))
        if not i:
            draw.rectangle((x,y,x+182,y+34),fill='#101721')
            draw.text((x+9,y+3),name.upper(),fill='white',font=font)
sheet.save(root/'overview.jpg',quality=93,subsampling=0)
with (root/'edges.csv').open('w') as f:
    print('file,axis,edge_delta,internal_delta,internal_99pct',file=f)
    for path in sorted((root/'assets').glob('*.jpg')):
        a=np.array(Image.open(path),dtype=np.int16)
        for k,axis in enumerate('yx'):
            b=np.moveaxis(a,k,0)
            edge=np.abs(b[-1]-b[0]).mean()
            dif=np.abs(np.diff(b,axis=0)).reshape(len(b)-1,-1).mean(1)
            print(path.name,axis,round(edge,3),round(dif.mean(),3),round(np.percentile(dif,99),3),sep=',',file=f)
