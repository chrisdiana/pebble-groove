"""Validate screenshots produced by compact_watch.py."""
from PIL import Image
for name in ['compact-overview','compact-grid-queued','compact-waveform-playing']:
    im=Image.open('artifacts/'+name+'.png').convert('L')
    centers=[]
    for box in [(139,0,173,28),(178,0,196,28)]:
        b=im.crop(box).point(lambda p:255 if p>40 else 0).getbbox()
        assert b
        centers.append((b[1]+b[3]-1)/2)
    assert abs(centers[0]-centers[1])<=.5,(name,centers)
    print(name, centers)
print('PASS: stopped, playing and queued pattern/icon centers within half a pixel')
