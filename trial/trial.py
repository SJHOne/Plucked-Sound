"""Trial sounds. Everything is calculated; the recording is only measured, to compare."""
import numpy as np, soundfile as sf, librosa
from scipy.signal import butter, sosfilt, fftconvolve
r=44100; TUG=.35; rng=np.random.default_rng(1963); pi=np.pi; out='E:/Claude/Plucked Sound/trial/'
hz=lambda n:440*2**((n-69)/12); g=lambda d:10**(d/20)
def res(f,modes): return sum(a/np.sqrt(1+((f-c)/(w/2))**2) for c,w,a in modes)
KIND={ # base note, stiffness, resonances (c/s, width, how much), pluck place, how many dB a second it dies: low, per 1000 c/s, pitch fall, thud
 'plate':dict(base=81.7,B=2e-5,modes=[(326,45,2.6),(490,60,.55),(655,50,4.2),(820,60,1.2),(1145,70,.8),(1310,80,1.7),(1475,90,1.1),(1800,300,.5)],floor=.09,at=.37,slope=.35,die=(4,36),fall=.004,ftime=.03,thud=.25,tb=(900,3500),fs=.004),
 'chest':dict(base=61.7,B=0,modes=[(98,45,2.2),(178,70,1.5),(290,110,.8),(430,200,.4)],floor=.12,at=.22,slope=1.0,die=(26,75),fall=.03,ftime=.05,thud=.7,tb=(70,420),fs=.018),
 'band':dict(base=98,B=0,modes=[(240,120,1.2),(520,160,1.6),(980,260,1.3),(1900,500,.6)],floor=.35,at=.13,slope=.75,die=(20,30),fall=.10,ftime=.07,thud=.18,tb=(400,2500),fs=.006)}
def pluck(kind,f0=None,sec=2.5,hard=1,at=None,seed=0):
    k=KIND[kind]; f0=f0 or k['base']; q=np.random.default_rng(seed+7); at=at or k['at']; t=np.arange(int(sec*r))/r; x=np.zeros(len(t))
    bend=np.cumsum(1+hard*k['fall']*np.exp(-t/k['ftime']))/r
    for n in range(1,70):
        f=n*f0*np.sqrt(1+k['B']*n*n)
        if f>7000: break
        a=(abs(np.sin(n*pi*at))+.12)/n**k['slope']*(k['floor']+res(f,k['modes']))*np.exp(-f/(2600+1800*hard))*np.exp(.18*q.normal())
        if kind=='plate' and n%2 and n>1: tug=(-8 if n==3 else -3 if n<8 else -13 if n<11 else -18); a*=g(tug*TUG) # the plate sounds the tug on the wire's ends, twice a turn
        d=k['die'][0]+k['die'][1]*f/1000-(tug*(1-TUG)/.2 if kind=='plate' and n%2 and n>1 else 0)
        x+=a*g(-d*t)*(.72+.28*np.exp(-t/.05)*2)*np.sin(2*pi*f*bend+q.uniform(0,2*pi)*(n>1))
    nz=sosfilt(butter(2,k['tb'],'band',fs=r,output='sos'),q.normal(size=len(t)))*np.exp(-t/k['fs']); x=x/abs(x).max()
    x+=k['thud']*nz/abs(nz).max(); x*=np.minimum(1,t/.0012); return x/abs(x).max()
def speed(x,s): # a tape copied at another speed
    return np.interp(np.arange(0,len(x)-1,s),np.arange(len(x)),x)
def tone(f,dur,lead=.075,below=.88,rise=.012,lp=170): # the oscillator: starts early and low, climbs to the note, cut by the blade
    t=np.arange(int((lead+dur)*r))/r; fr=f*(1-(1-below)/(1+np.exp((t-lead)/rise*1.0))); ph=np.cumsum(fr)/r
    x=sum(np.sin(2*pi*n*ph)/n/np.sqrt(1+(n*f/lp)**2)*np.sqrt(1+(f/lp)**2) for n in range(1,24,2)); e=np.where(t<lead,.42,1.0); e=np.convolve(np.pad(e,150,'edge'),np.hanning(301)/np.hanning(301).sum(),'valid')
    c=int(.004*r); e[:c]*=np.linspace(0,1,c); e[-c:]*=np.linspace(1,0,c); return x*e
def put(mix,x,t):
    i=int(t*r); n=min(len(x),len(mix)-i); mix[i:i+n]+=x[:n]
def cut(x,d):
    n=min(len(x),int(d*r)); x=x[:n].copy(); c=int(.004*r); x[-c:]*=np.linspace(1,0,c); return x
def tape(x,d=1.6): return np.tanh(d*x)/np.tanh(d)
def low(x,f,o=2): return sosfilt(butter(o,f,fs=r,output='sos'),x)
def room(x,sec=1.6,wet=.2):
    n=int(sec*r); t=np.arange(n)/r; h=low(rng.normal(size=n)*np.exp(-t*6.9/sec),3200); h/=np.sqrt((h**2).sum()); y=np.pad(x,(0,n)); return y+wet*np.pad(fftconvolve(x,h),(0,1))[:len(y)]
def echo(x,d,fb=.45,wet=.45,n=6):
    y=np.pad(x,(0,int(d*n*r))); e=x
    for i in range(1,n): e=low(e,2600,1)*(1 if i==1 else fb); a=int(i*d*r); y[a:a+len(x)]+=wet*e[:len(y)-a]
    return y
def save(name,x,p=.8): x=x/abs(x).max()*p; sf.write(out+name+'.wav',np.pad(x,(int(.1*r),int(.3*r))),r,subtype='PCM_24'); print(name,round(len(x)/r,1),'s')
