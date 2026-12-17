from PIL import Image
import numpy as np, json, subprocess
from pathlib import Path
a=np.array(Image.open('assets/twitch.webp').convert('RGB'),dtype=float)
mask=Image.fromarray(np.uint8(np.clip((a[:,:,2]-a[:,:,1])/105,0,1)*255));im=Image.new('RGBA',mask.size,'#6441a5');im.putalpha(mask);im=im.crop(mask.getbbox());im.thumbnail((149,149),Image.Resampling.LANCZOS)
out=Image.new('RGBA',(160,160));out.alpha_composite(im,((160-im.width)//2,(160-im.height)//2))
def logo(shape,layers,box):
 svg='<svg xmlns="http://www.w3.org/2000/svg" viewBox="'+box+'" width="160" height="160">'+''.join(f'<path d="{shape}" fill="{col}" transform="translate({x} {y})"/>' for col,x,y in layers)+'</svg>'
 Path('badge.svg').write_text(svg);subprocess.run(['inkscape','badge.svg','-o','badge.png'],check=True,capture_output=True)
 return Image.open('badge.png').convert('RGBA').resize((160,160),Image.Resampling.LANCZOS)
kick,tt=json.loads(Path('paths.json').read_text());imgs=[out,logo(kick,[('#53fc19',0,0)],'-1 -1 26 26'),logo(tt,[('#25f4ee',-.9,-.8),('#fe2c55',1,.8),('white',0,0)],'-2 -2 28 28')]
with open('icons.h','w') as f:
 sizes=[(s*20+9)//18 for s in range(12,41,2)]
 offsets=[];offset=0
 for side in sizes:offsets.append(offset);offset+=side*side
 f.write('static const int badgeOffset[]={'+','.join(map(str,offsets))+'};\n')
 f.write('static const D badges[3]['+str(offset)+']={')
 for img in imgs:
  f.write('{')
  for side in sizes:
   for r,g,b,a in img.resize((side,side),Image.Resampling.LANCZOS).getdata():
    f.write(hex((a<<24)|((r*a//255)<<16)|((g*a//255)<<8)|(b*a//255))+',')
  f.write('},')
 f.write('};')
