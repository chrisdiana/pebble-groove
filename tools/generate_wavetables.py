from pathlib import Path
import math,json
coeff=[[[1],[1,0,.7],[1,.6,.25],[1,.5,.33,.25,.2,.16,.14,.125],[1,0,.5,0,.33,0,.25]],[[1,0,.1],[1,0,.7],[1,0,.1,0,.8],[1,0,.8,0,.3,0,.5],[1,0,0,0,1,0,.8]],[[1,.1,.1],[1,.6,.15,.05],[1,.1,.7,.2],[1,.1,.2,.7,.2],[1,.1,.1,.2,.8,.2]],[[1,0,.1],[1,.1,0,.8],[1,.2,.5,0,.1,.9],[1,0,.8,0,.6,0,.5],[1,.7,.1,.8,.2,.7,.1,.6]]]
levels=[]
for maxharm in [8,2]:
 banks=[]
 for bank in coeff:
  frames=[]
  for frame in bank:
   values=[sum(c*math.sin(2*math.pi*(k+1)*i/32) for k,c in enumerate(frame[:maxharm])) for i in range(32)]
   # Normalization is shared between mips to avoid level jumps.
   rich=[sum(c*math.sin(2*math.pi*(k+1)*i/1024) for k,c in enumerate(frame)) for i in range(1024)]
   thin=[sum(c*math.sin(2*math.pi*(k+1)*i/1024) for k,c in enumerate(frame[:2])) for i in range(1024)]
   norm=max(max(abs(x) for x in rich),max(abs(x) for x in thin))
   frames.append([round(x/norm*127) for x in values])
  banks.append(frames)
 levels.append(banks)
text='#pragma once\n/* Generated from bounded harmonic frames by tools/generate_wavetables.py. */\nstatic const int8_t WAVETABLES[2][4][5][32]='+json.dumps(levels,separators=(',',':')).replace('[','{').replace(']','}')+';\n'
Path('src/c/wavetables.h').write_text(text)
