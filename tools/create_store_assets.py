#!/usr/bin/env python3
"""Compose PebbleGroove's original vector-style icon and listing banner."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
ROOT=Path(__file__).resolve().parents[1]

def glyph(size, color=True):
    im=Image.new('RGB',(144,144),'black');d=ImageDraw.Draw(im)
    cyan='#55ffff' if color else 'white';blue='#0055aa' if color else 'white'
    d.rounded_rectangle((10,10,133,133),radius=18,outline=cyan,width=5)
    d.line([(23,53),(38,53),(46,32),(57,75),(68,42),(77,62),(90,53),(120,53)],fill=cyan,width=5)
    for row in range(3):
        for col in range(4):
            x=24+25*col;y=88+12*row
            d.rectangle((x,y,x+17,y+6),fill=cyan if (col+row)%3==0 else blue)
    return im.resize((size,size),Image.Resampling.LANCZOS)

def font(size,bold=False):
    return ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial'+(' Bold' if bold else '')+'.ttf',size)

def main():
    for size in (80,144):
        glyph(size).save(ROOT/f'resources/store/icon_{size}x{size}.png')
    # Launcher: crisp white waveform and sequencer pads, 25 x 25 monochrome.
    im=Image.new('1',(25,25),0);d=ImageDraw.Draw(im)
    d.line([(1,9),(5,9),(8,2),(12,16),(16,6),(19,9),(23,9)],fill=1,width=2)
    for col in range(4):
        for row in range(2):
            x=1+6*col;y=19+3*row;d.rectangle((x,y,x+3,y+1),fill=1)
    im.save(ROOT/'resources/images/launcher_icon.png')
    home=ROOT/'screenshots/emery_overview.png'
    if not home.exists():return
    banner=Image.new('RGB',(720,320),'#07121c');d=ImageDraw.Draw(banner)
    banner.paste(glyph(58),(30,24))
    d.text((103,35),'PebbleGroove',font=font(36,True),fill='white')
    d.text((30,113),'A full-featured groovebox',font=font(29,True),fill='#55ffff')
    d.text((30,150),'on your wrist.',font=font(29,True),fill='#55ffff')
    d.text((30,210),'8 tracks  /  61 presets',font=font(23),fill='white')
    d.text((30,245),'Synths, beats, chords & effects',font=font(21),fill='#b9cbd5')
    banner.paste(Image.open(home).convert('RGB'),(490,46))
    banner.save(ROOT/'screenshots/banner.png')

if __name__=='__main__':main()
