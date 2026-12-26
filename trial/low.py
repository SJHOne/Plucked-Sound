import librosa,numpy as np, matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as p
from scipy.signal import butter,sosfiltfilt,hilbert
m,r=librosa.load('E:/Claude/Plucked Sound/01 - Bassline.mp3',sr=None,mono=True)
db=lambda x:20*np.log10(np.asarray(x)+1e-9)
def spec(a,b,top,name):
    x=m[int(a*r):int(b*r)]; X=np.abs(np.fft.rfft(x*np.hanning(len(x)),1<<18))/np.hanning(len(x)).sum()*2; F=np.fft.rfftfreq(1<<18,1/r)
    j=[i for i in range(1,len(F)-1) if F[i]<top and F[i]>15 and X[i]>X[i-1] and X[i]>X[i+1]]; j=sorted(j,key=lambda i:-X[i])[:14]
    print(name,' '.join(f'{F[i]:.1f}:{db(X[i]):.0f}' for i in sorted(j)))
spec(.12,.36,700,'E, both    '); spec(.60,.84,700,'E, tail    '); spec(2.68,2.94,700,'G, both    '); spec(3.17,3.41,700,'G, tail    ')
def band(lo,hi): return sosfiltfilt(butter(4,[lo,hi],'band',fs=r,output='sos'),m[:int(14*r)])
fig,ax=p.subplots(5,1,figsize=(15,18)); t=np.arange(int(14*r))/r; w=(t>0)&(t<1.8)
for a,(lo,hi) in zip(ax,[(25,58),(62,115),(125,210),(1000,2600)]):
    b=band(lo,hi); e=np.abs(hilbert(b)); a.plot(t[w],b[w],lw=.5); a.set_title(f'{lo}-{hi}')
    print((lo,hi),'level dB each 50 ms from 0:',' '.join('%d'%db(e[int(s*r):int((s+.05)*r)].mean()) for s in np.arange(0,1.0,.05)))
x=sosfiltfilt(butter(4,130,'low',fs=r,output='sos'),m[:int(14*r)]); z=(t>.8)&(t<1.05); ax[4].plot(t[z],x[z]); ax[4].plot(t[z],m[:len(t)][z],lw=.4); ax[4].set_title('grace, below 130')
p.tight_layout(); p.savefig('trial/low.png',dpi=60)
z=np.where(np.diff(np.signbit(x))&(x[1:]>0))[0]/r; z=z[(z>.84)&(z<1.1)]
print('grace: instantaneous c/s', ' '.join(f'{a:.3f}:{1/d:.0f}' for a,d in zip(z,np.diff(z))))
# pluck starts, from the band the low tone does not reach
from scipy.signal import find_peaks
e=np.abs(hilbert(band(1000,2600))); e=np.convolve(e,np.ones(int(.004*r))/int(.004*r),'same'); d=np.maximum(0,np.log(e[int(.01*r):]+1e-3)-np.log(e[:-int(.01*r)]+1e-3)); q,_=find_peaks(d,height=.5,distance=int(.05*r)); print('plucks at',np.round(q/r+.005,3)[:26])
