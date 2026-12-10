"""Regenerate original 8-beat PCM loops and XMB artwork (NumPy, Pillow)."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
ROOT=Path(__file__).resolve().parents[1]
SR=44100
for track,bpm in enumerate([120,140,150]):
    beat=SR*60//bpm; n=beat*8; out=np.zeros(n); rng=np.random.default_rng(2026+track)
    def add(at,signal):
        idx=(at+np.arange(len(signal)))%n
        np.add.at(out,idx,signal)
    def time(seconds):return np.arange(int(SR*seconds))/SR
    # Original four-note progressions, contrasting lead and drum timbres.
    notes=[[45,48,52,43],[40,43,47,45],[42,45,49,47]][track]
    for b in range(8):
        t=time(.22);add(b*beat,.70*np.sin(2*np.pi*(44*t+8*(1-np.exp(-36*t))))*np.exp(-22*t))
        if b%2==1:
            t=time(.16);add(b*beat,.22*rng.uniform(-1,1,len(t))*np.exp(-35*t)+.13*np.sin(2*np.pi*175*t)*np.exp(-32*t))
        for h in range(4):
            t=time(.055 if h%2==0 else .09);noise=rng.uniform(-1,1,len(t));noise=np.diff(noise,prepend=0);add(b*beat+h*beat//4,.075*noise*np.exp(-55*t))
        for h in range(2):
            midi=notes[b//2]+(12 if h else 0);f=440*2**((midi-69)/12);t=np.arange(int(beat*.43))/SR;env=np.minimum(t/.008,1)*np.exp(-10*t)*np.minimum((len(t)/SR-t)/.018,1);add(b*beat+h*beat//2,.21*(np.sin(2*np.pi*f*t)+.22*np.sin(4*np.pi*f*t))*env)
        for h in range(4):
            midi=notes[b//2]+[24,31,36,31][(h+track)%4];f=440*2**((midi-69)/12);t=np.arange(int(beat*.20))/SR;env=np.minimum(t/.006,1)*np.exp(-(18+track*6)*t)*np.minimum((len(t)/SR-t)/.012,1);add(b*beat+h*beat//4,.11*(np.sin(2*np.pi*f*t)+.3*np.sin(2*np.pi*f*2*t))*env)
    pcm=np.int16(np.tanh(out)*28000).astype('<i2');(ROOT/'assets/music'/f'track{track}.pcm').write_bytes(pcm.tobytes())
# Original geometric XMB art, generated at the native asset dimensions.
fontpath=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')
def font(size):return ImageFont.truetype(str(fontpath),size) if fontpath.exists() else ImageFont.load_default()
for name,w,h in [('ICON0.PNG',144,80),('PIC1.PNG',480,272)]:
    im=Image.new('RGB',(w,h),(11,17,34));d=ImageDraw.Draw(im);s=w/480
    for y in range(h):d.line((0,y,w,y),fill=(11+int(y/h*7),17+int(y/h*13),34+int(y/h*20)))
    for i in range(-1,9):
        x=int(i*72*s);d.polygon([(x,h*.79),(x+50*s,h*.32),(x+110*s,h*.79)],fill=(25,40,64))
    d.line((0,h*.79,w,h*.79),fill=(44,238,230),width=max(1,int(2*s)))
    x,y=int(w*.72),int(h*.50);q=max(8,int(23*s));d.polygon([(x,y-q),(x+q,y),(x,y+q),(x-q,y)],fill=(44,238,230));d.polygon([(x,y-q*.65),(x+q*.65,y),(x,y+q*.65),(x-q*.65,y)],fill=(11,17,34))
    d.text((int(w*.06),int(h*.12)),'PULSE//SHIFT',font=font(max(12,int(32*s))),fill=(236,245,255));d.text((int(w*.06),int(h*.28)),'RHYTHM PLATFORMER',font=font(max(7,int(13*s))),fill=(125,151,183));im.save(ROOT/'assets'/name)
