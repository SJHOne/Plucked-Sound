"""The engine's sounds (build/engine) against the approved trials: average difference in dB over pitch and time, levels matched."""
import glob, numpy as np, librosa
d='E:/Claude/Plucked Sound/'
S=lambda y:librosa.power_to_db(librosa.feature.melspectrogram(y=y/np.sqrt((y**2).mean()),sr=44100,n_fft=4096,hop_length=1024,n_mels=48,fmin=40,fmax=6000),ref=1,top_db=None)
for n in range(1,12):
    a,_=librosa.load(glob.glob(f'{d}trial/{n} *.wav')[0],sr=44100); b,_=librosa.load(f'{d}build/engine/{n}.wav',sr=44100); A,B=S(a),S(b); m=min(A.shape[1],B.shape[1]); A,B=A[:,:m],B[:,:m]
    f=A.max()-55; e=np.maximum(B,f)-np.maximum(A,f); k=np.maximum(A,B)>f; v=np.array([e[i:i+8][k[i:i+8]].mean() if k[i:i+8].any() else 0 for i in range(0,48,8)]); print(n,'apart',round(abs(e[k]).mean(),1),'tilt low to high',v.round(1),'peak',round(float(abs(b).max()),2))
