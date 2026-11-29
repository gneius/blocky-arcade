#!/usr/bin/env python3
"""Preview images use the production C++ Renderer via a local pixel framebuffer.
Font overlay approximates the LCD font; these are NOT actual hardware captures.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import subprocess
root=Path(__file__).resolve().parents[2]
out=root/'docs'
out.mkdir(exist_ok=True)
exe=Path('/tmp/blocky-arcade-v6-preview')
subprocess.run(['g++','-std=c++17','-O2','-I'+str(root/'include'),
                '-I'+str(root/'test/native/stubs'),
                str(root/'src/BirdGame.cpp'),str(root/'src/DinoGame.cpp'),
                str(root/'src/StackGame.cpp'),
                str(root/'src/Renderer.cpp'),str(root/'src/BatteryGauge.cpp'),str(root/'test/native/preview.cpp'),
                '-o',str(exe)],check=True)
subprocess.run([str(exe),str(out)],check=True)
font_path='/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf'
for p in sorted(out.glob('*.ppm')):
    im=Image.open(p).convert('RGB')
    draw=ImageDraw.Draw(im)
    # Battery status is present on every game frame, not only Bird's HUD.
    labels = p.with_suffix('.txt').read_text().splitlines()
    if p.stem.startswith('world_'):
        assert any(row.endswith('|56%') for row in labels), f'Missing battery percentage in {p.stem}'
    if p.stem == 'game_menu_foundry':
        assert any(row.endswith('|5  STACK / FOUNDRY') for row in labels), 'Foundry entry missing from menu'
        assert any(row.endswith('|TOP: NEXT    BOTTOM: PLAY') for row in labels), 'Menu action labels missing'
    if p.stem == 'oscar_screensaver':
        assert any(row.endswith('|Oscar') and row.split('|')[3]=='4' for row in labels), 'Expected bigger Oscar text' 
    for line in labels:
        align,x,y,size,c,text=line.split('|',5)
        align,x,y,size,c=map(int,(align,x,y,size,c))
        rgb=(((c>>11)&31)*255//31,((c>>5)&63)*255//63,(c&31)*255//31)
        font=ImageFont.truetype(font_path,{1:8,2:13,4:22}.get(size,13))
        anchor=('la','ma','ra')[align]
        draw.text((x,y),text,font=font,fill=rgb,anchor=anchor)
    im.resize((960,540),Image.Resampling.NEAREST).save(p.with_suffix('.png'),optimize=True)
    p.with_suffix('.txt').unlink()
    p.unlink()

labels=['BLOCKY BIRD / MEADOW','BLOCKY BIRD / NETHER',
        'DINO DASH / BADLANDS','DINO DASH / MOONBASE',
        'TOWER / VIOLET FOUNDRY','TOWER / SOLAR TEMPLE']
colors=['#8de873','#ff8658','#f9b56a','#95ecb6','#f781e6','#fff0a3']
cellw,cellh=450,253
panel=Image.new('RGB',(3*(cellw+20)+30,2*(cellh+62)+105),'#111827')
draw=ImageDraw.Draw(panel)
title=ImageFont.truetype(font_path,31)
small=ImageFont.truetype(font_path,19)
draw.text((34,18),'BLOCKY ARCADE  /  ESP32 T-DISPLAY',font=title,fill='#f7f6f1')
draw.text((34,58),'3 GAMES  ·  6 WORLDS  ·  HOLD BOTH 1s FOR MENU',font=ImageFont.truetype(font_path,16),fill='#b3c5d5')
for i,label in enumerate(labels):
    x=34+(i%3)*(cellw+20)
    y=109+(i//3)*(cellh+62)
    im=Image.open(out/f'world_{i+1}.png').convert('RGB').resize((cellw,cellh),Image.Resampling.NEAREST)
    panel.paste(im,(x,y))
    draw.rectangle((x-2,y-2,x+cellw+2,y+cellh+2),outline=colors[i],width=2)
    draw.text((x,y+cellh+9),label,font=small,fill=colors[i])
panel.save(out/'six-worlds-preview.png',optimize=True)
print('Created six code-rendered gameplay PNGs, ready menus, Oscar screensaver and montage')
