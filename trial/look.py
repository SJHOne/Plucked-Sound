import librosa, numpy as np, soundfile as sf, sys
f='E:/Claude/Plucked Sound/01 - Bassline.mp3'
i=sf.info(f); print(i.samplerate,i.channels,round(i.duration,2))
y,r=librosa.load(f,sr=None,mono=False); y=np.atleast_2d(y)
if len(y)>1: print('sides/mid dB',round(20*np.log10(np.std(y[0]-y[1])/np.std(y[0]+y[1])+1e-9),1))
m=y.mean(0); print('peak',abs(m).max())
S=np.abs(librosa.stft(m,n_fft=4096)); 
b=[0,60,125,250,500,1000,2000,4000,8000,12000,16000,22000]; fr=librosa.fft_frequencies(sr=r,n_fft=4096)
P=(S**2).mean(1); print('bands dB',[(b[k],round(10*np.log10(P[(fr>=b[k])&(fr<b[k+1])].sum()/P.sum()+1e-12),1)) for k in range(len(b)-1)])
on=librosa.onset.onset_detect(y=m,sr=r,hop_length=256,backtrack=False,units='time'); print(len(on),'onsets')
f0,v,_=librosa.pyin(m,fmin=35,fmax=500,sr=r,frame_length=4096,hop_length=512)
t=librosa.times_like(f0,sr=r,hop_length=512)
for k,a in enumerate(on[:70]):
    e=on[k+1] if k+1<len(on) else len(m)/r
    s=f0[(t>=a+.02)&(t<e)]; s=s[~np.isnan(s)]
    seg=m[int(a*r):int(e*r)]
    print(f'{a:.3f} len {e-a:.3f} f0 {np.median(s) if len(s) else 0:.1f} start {s[0] if len(s) else 0:.1f} {librosa.hz_to_note(np.median(s)) if len(s) else "-"} pk {abs(seg).max():.2f}')
