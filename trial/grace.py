import librosa,numpy as np, matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as p
m,r=librosa.load('E:/Claude/Plucked Sound/01 - Bassline.mp3',sr=None,mono=True)
fig,ax=p.subplots(4,1,figsize=(15,17))
x=m[int(.45*r):int(1.3*r)]; ax[0].plot(np.arange(len(x))/r+.45,x,lw=.5)
S=lambda a,b,ax,top: ax.specgram(m[int(a*r):int(b*r)],NFFT=2048,noverlap=1960,pad_to=8192,Fs=r,vmin=-130,vmax=-45,cmap='magma') and ax.set_ylim(0,top)
S(0,1.8,ax[1],2500); S(.8,1.05,ax[2],1500); S(2.4,3.6,ax[3],2500)
p.tight_layout(); p.savefig('E:/Claude/Plucked Sound/trial/look.png',dpi=65)
