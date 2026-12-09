#!/usr/bin/env python3
"""Compose PebbleGroove's original vector-style icon and listing banner."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import re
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
    for x in range(0,720,24):d.line((x,0,x,320),fill='#0b1a26')
    for y in range(0,320,24):d.line((0,y,720,y),fill='#0b1a26')
    display='/System/Library/Fonts/Supplemental/DIN Condensed Bold.ttf'
    body='/System/Library/Fonts/Supplemental/DIN Alternate Bold.ttf'
    def fit(text,path,size,width):
        f=ImageFont.truetype(path,size)
        while d.textlength(text,font=f)>width:
            size-=1;f=ImageFont.truetype(path,size)
        return f
    banner.paste(glyph(46),(30,22))
    tagline='A full-featured groovebox on your wrist'
    d.text((88,31),tagline,font=fit(tagline,body,20,372),fill='white')
    title=fit('PebbleGroove',display,96,430)
    d.text((30,76),'Pebble',font=title,fill='white')
    d.text((30+d.textlength('Pebble',font=title),76),'Groove',font=title,fill='#55ffff')
    for step in range(16):
        x=30+step*26;d.rectangle((x,181,x+16,186),fill='#55ffff' if step%4==0 else '#235068')
    tracks=int(re.search(r'#define TRACKS (\d+)',(ROOT/'src/c/groove.h').read_text()).group(1))
    presets=(ROOT/'resources/data/preset-names.bin').stat().st_size//17
    counts=f'8 synth engines, {tracks} tracks, {presets} presets'
    features='Seq, Chords, Arp, Drums, Effects, LFOs, Filters, Mixer'
    d.text((30,207),counts,font=fit(counts,body,25,430),fill='white')
    d.text((30,251),features,font=fit(features,display,23,430),fill='#b9cbd5')
    d.rounded_rectangle((481,37,699,283),radius=12,fill='#102734',outline='#315569',width=2)
    banner.paste(Image.open(home).convert('RGB'),(490,46))
    banner.save(ROOT/'screenshots/banner.png')

if __name__=='__main__':main()
