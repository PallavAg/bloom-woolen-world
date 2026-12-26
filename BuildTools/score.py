"""Bloom sound effects, synthesized locally without audio samples."""
import numpy as np, soundfile as sf
from scipy import signal as sig
from pathlib import Path
import sys
from functools import lru_cache

out=Path(__file__).resolve().parent.parent/'Art'/'Sound'
out.mkdir(exist_ok=True)
S=48000
pi=np.pi
tau=2*pi
rng=np.random.default_rng(231568)
u=rng.uniform
def samples(s): return int(round(S*s))
def line(sec): return np.arange(samples(sec),dtype='float64')/S
def stereo(sec): return np.zeros((samples(sec),2),dtype='float32')
def unit(x): return x/max(1e-7,float(np.abs(x).max()))
def norm(x,rms=1.): return x*(rms/float((np.mean(x*x)+1.e-14)**.5))
def color(x,lo,hi,order=2):
    return sig.sosfilt(sig.butter(order,[lo,hi],fs=S,output='sos',btype='bandpass'),x,axis=0)
def noise(t,lo,hi,order=2):
    return norm(color(rng.standard_normal(len(t)),lo,hi,order))
def ease(x):
    x=np.clip(x,0.,1.)
    return x*x*(3.-2.*x)
def bell(t,start,attack,decay):
    x=np.maximum(t-start,0.)
    return (1.-np.exp(-x/attack))*np.exp(-x/decay)
def pan(signal,x):
    x=.5+.49*x
    return np.column_stack((signal*np.sqrt(2*(1.-x)),signal*np.sqrt(2*x)))
def place(dest,at,sound,gain=1.,pos=0.,loop=False):
    if sound.ndim==1:sound=pan(sound,pos)
    a=samples(at); b=a+len(sound)
    if loop:
        a%=len(dest);b=a+len(sound)
        if b>len(dest):dest[:b-len(dest)]+=sound[len(dest)-a:]*gain
    i=max(0,a);j=min(b,len(dest))
    if i<j:dest[i:j]+=sound[i-a:j-a]*gain
def save(name,x,rms,peak=.91):
    # Only a safety ceiling. Keep the dynamics within each piece.
    x=color(x,37.,17300.,2)
    x=norm(x,rms)
    x*=min(1.,peak/np.abs(x).max())
    sf.write(out/(name+'.wav'),x,S,subtype='PCM_16')
    print('%-12s %6.2fs   %5.1f dB RMS  %5.1f dB peak'%(name,len(x)/S,20*np.log10(np.mean(x*x)**.5),20*np.log10(abs(x).max())),flush=True)
def close_ring(x,dur=.92):
    # Equal-power overlap in the field textures.
    n=samples(dur)
    y=x[n:].copy()
    a=np.linspace(0.,pi*.5,n)[:,None]
    y[-n:]=y[-n:]*np.cos(a)+x[:n]*np.sin(a)
    return y
@lru_cache(None)
def chamber(decay):
    t=line(decay*1.45)
    space=stereo(decay*1.45)
    for j in range(2):
        r=noise(t,156.,5432.)*.66+noise(t,125.,1727.)*.68
        r*=np.exp(-t*(6.71/decay))*ease((t-.021)/.044)
        r/=np.linalg.norm(r)
        for delay,loud in [(22,.22),(33,.31),(49,.24),(69,.23),(105,.19)]:
            r[samples(.001*(delay+u(-2.5,2.5)))]+=loud
        space[:,j]=r
    return space
def room(x,wet=.23,decay=1.7,loop=False):
    ir=chamber(decay)
    mono=x.mean(axis=1).astype('float32')
    y=x.copy()
    for j in range(2):
        v=sig.oaconvolve(mono,ir[:,j])
        y[:,j]+=wet*v[:len(x)]
        if loop:y[:len(v)-len(x),j]+=wet*v[len(x):]
    return y
def hz(note): return 440.*2.**((note-69)/12.)
@lru_cache(None)
def hammer(note,soft):
    # Slightly mismatched strings, a felt attack and a short wooden bloom.
    freq=hz(note)
    length=min(5.6,max(2.02,3.57*440/freq))
    t=line(length)
    sustain=1./(1.+(freq/750.)**.78)
    base=1.56*sustain
    phase=tau*freq*(t+.00006*(1.-np.exp(-t*22)))
    s=np.zeros_like(t)
    bright=(1.,.57,.27,.092,.097,.043,.028,.013,.017,.008,.004) if not soft else (1.,.42,.207,.053,.036,.02,.009,.006)
    bend=.000046+.000049*(freq/530.)**1.78
    for i,weight in enumerate(bright,1):
        k=i*np.sqrt(1.+i*i*bend)
        if k*freq>14600:break
        angle=phase*k+u(-.46,.46)
        pair=(.54*np.sin(angle)+.33*np.sin(angle*1.00129)+.13*np.sin(angle*.99811+.53))
        d=base/(i**.47)
        env=.68*np.exp(-t/d)+.32*np.exp(-t*(7.+i**.9))
        s+=pair*env*weight
    s+=.057*np.sin(phase*.502)*np.exp(-t*18.)
    s+=.032*noise(t,340.,2280.)*np.exp(-t*47.)+.048*noise(t,137.,460.)*np.exp(-t*27.)
    return (s*ease(t/(.014 if soft else .007))*ease((length-t)/.23)).astype('float32')
@lru_cache(None)
def tine(note):
    f=hz(note);t=line(3.64); a=t*tau*f
    s=np.zeros_like(a)
    for ratio,weight,fall in ((1.,1.,.694),(1.0017,.37,.473),(2.002,.23,.421),(3.026,.083,.252),(4.17,.15,.151),(5.321,.073,.11),(8.14,.034,.102),(11.71,.021,.03)):
        if f*ratio>15000:continue
        s+=weight*np.sin(a*ratio+u(-.24,.24))*np.exp(-t/fall)
    s=s+.049*noise(t,1200.,4400.)*np.exp(-t*72.)
    return (s*ease(t/.0055)*ease((3.64-t)/.11)).astype('float32')
@lru_cache(None)
def bow(note,n):
    # Air from a bellows and a small chorus of slowly bowed strings.
    t=line(n/100.);f=hz(note)
    chord=np.zeros_like(t)
    for j,detune in enumerate([-.0029,.00005,.0031]):
        w=t*tau*f*(1+detune)+u(0,tau)
        w+=.031*f/220.*np.sin(t*tau*u(4.15,5.3)+u(0,tau))+.146*f/220.*np.sin(t*tau*u(.52,.98)+j)
        tone=(np.sin(w)+.44*np.sin(2*w+.3)+.194*np.sin(3*w)+.131*np.sin(4*w+1.12)+.068*np.sin(w*5)+.042*np.sin(w*6)+.013*np.sin(w*9))
        chord+=tone*(.92+.081*np.sin(t*3.+2.*j))
    chord+=.04*noise(t,271,2521)+.016*noise(t,3210,5888)
    x=t/t[-1]
    return (norm(chord)*ease(x/.339)*ease((1.-x)/.533)*(.73+.27*np.sin(4.6*x-.54))).astype('float32')

def fields():
    dur=23.;t=line(dur)
    y=stereo(dur)
    # Wind carries a soft hush of loose carded fibres. A little corner of the
    # set flutters, dies down and catches again. The channels move separately.
    for k in (0,1):
        breeze=.81+.242*np.sin(.566*t+k*.73)+.13*np.sin(1.779*t+.5*k+.89)
        y[:,k]+=(noise(t,88.,361.,3)*.52+.23*noise(t,360.,950.)+.081*noise(t,2251.,6571.))*breeze
        for _ in range(28):
            a=u(0.,dur);i=samples(a);s=line(u(.15,.92));c=s[:len(t)-i]
            if len(c)>12:
                y[i:i+len(c),k]+=ease(c/.11)*np.exp(-c*4.6)*noise(c,1200.,u(2600.,7600.))*u(.04,.284)
    save('Air',close_ring(y,1.),.101)
    dur=17.;t=line(dur);y=stereo(dur)
    for k in (0,1):
        flow=1.+.096*np.sin(t*1.895+k*.91)+.054*np.sin(t*2.959-.262*k)
        y[:,k]+=(.29*noise(t,87,379)+.279*noise(t,365,1780)+.273*noise(t,1944,7235)+.131*noise(t,7128,11152))*flow
    # Small rising resonances within the soft rush of the yarn.
    for _ in range(2360):
        p=u(0.,dur); f=np.exp(u(np.log(285.),np.log(2811.)))
        s=line(u(.041,.25));b=s*u(8.,14.)
        g=f*s*tau+f*.0039*b*b
        a=(np.sin(g)+.23*np.sin(1.988*g)+.049*np.sin(3.12*g))*bell(s,0.,u(.0005,.0031),u(.009,.023))
        place(y,p,a,u(.052,.671)*(572/f)**.13,u(-1.,1.))
    save('Brook',close_ring(y,1.),.127)
    dur=14.4;t=line(dur)
    y=stereo(dur)
    for k in range(8):
        d=u(.37,.91); q=line(1.39)
        at=k*1.8+u(-.06,.11)
        a=q/d; motion=np.sin(np.pi*np.clip(a,0,1))
        teeth=np.sin(112.*q+5.*np.sin(18*q)+u(0,2*pi))
        v=(.71+.15*teeth+.23*noise(q,19,72))*motion**1.37
        pitch=u(119,165)+np.cos(a*3.48)*u(21,35)+4.33*noise(q,5.,20.)
        phase=tau/S*np.cumsum(pitch)
        b=(.34*np.sin(phase)+.128*np.sin(phase*2.)+.067*np.sin(phase*3.)+.039*np.sin(phase*4.))+.118*noise(q,154,571)+.05*noise(q,475,1982)
        place(y,at,v*b,u(.6,1.),.33,True)
        for beat in [d,d+.09]:
            w=noise(q,184.,453.)*.26+.083*noise(q,64.,162.)+.026*noise(q,1301.,3339.)
            place(y,at+beat,w*bell(q,0.,.004,.046),u(.41,1.),.26,True)
    save('Axle',room(y,.28,1.6,True),.088,.73)

def touches():
    for i in range(5):
        t=line(.407);k=u(.85,1.14)
        a=noise(t,76*k,242*k)*bell(t,0.,.006,.039)
        a+=noise(t,316.,986.)*bell(t,.006,.009,.035)*.29
        a+=noise(t,1314.,4321.)*bell(t,.009,.014,.054)*.119
        a+=noise(t,900.,3708.)*bell(t,.072,.041,.036)*.148
        a+=.11*np.sin(tau*t*123.)*bell(t,0.,.009,.042)
        save('Pad'+str(i),room(pan(a,-.14 if i%2 else .14),.079,.42),.148,.80)
    t=line(.62)
    s=noise(t,82.,331.)*.79+noise(t,452.,931.)*.46+noise(t,946.,3202.)*.255
    s=s*bell(t,.029,.124,.097)*ease((.615-t)/.19)
    s+=noise(t,106.,188.)*bell(t,.028,.022,.031)*.20
    s+=noise(t,1249.,3949.)*bell(t,.149,.046,.079)*.156
    save('Hop',room(pan(s,0.),.164,.57),.109)
    t=line(1.31)
    a=np.sin(tau*(63.*t-1.83*np.exp(-t*42.)))*bell(t,0.,.006,.061)
    a+=noise(t,91.,273.)*bell(t,.015,.013,.054)*.541
    a+=noise(t,271.,724.)*bell(t,0.,.011,.071)*.232
    a+=noise(t,715.,3271.)*bell(t,.005,.007,.053)*.161
    y=pan(a,0.)
    for n in range(47):
        q=line(.29)
        place(y,u(.063,.52),noise(q,u(970.,3000.),5400.)*bell(q,0.,u(.001,.019),u(.008,.039)),u(.006,.052),u(-.91,.91))
    save('Land',room(y,.17,.85),.121)
    for j,n in enumerate((74,78,81,83,76,86,90,71)):
        y=stereo(4.27)
        place(y,.044,hammer(n-12,True),.38,-.113)
        place(y,.064,tine(n),.621,.022)
        place(y,.251,tine(n+12),.093,.292)
        # A tiny peal as the farthest ring uncurls.
        place(y,.432,tine(n+19),.031,-.326)
        save('Bell'+str(j),room(y,.33,2.16),.085,.67)
if __name__=='__main__':
    rng=np.random.default_rng(7734)
    u=rng.uniform
    fields()
    touches()
