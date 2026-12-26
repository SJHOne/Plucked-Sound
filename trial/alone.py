"""The pluck alone against the recording: the lone ring after the drone stops, and everything above 600 c/s."""
import fit, trial, numpy as np, librosa
r=trial.r; m=fit.m; F=librosa.mel_frequencies(48,fmin=50,fmax=4000)
def S(x): return librosa.power_to_db(librosa.feature.melspectrogram(y=x,sr=r,n_fft=4096,hop_length=1024,n_mels=48,fmin=50,fmax=4000),ref=1,top_db=None)
def cmp(a,b,lo):
    A,B=S(a),S(b); k=F>lo; n=min(A.shape[1],B.shape[1]); A,B=A[k,:n],B[k,:n]; B=B+np.median(A-B); f=A.max()-50; d=np.maximum(B,f)-np.maximum(A,f); return round(float(abs(d).mean()),1),d.mean(1).round().astype(int),d.mean(0).round().astype(int)
for tug in (0,.35,1):
    trial.TUG=tug; w=trial.pluck('plate',seed=1); b=fit.bar(1,0,w)
    print(tug,'above 600:',cmp(m[int(.862*r):int(1.718*r)],b,600)[0],' lone ring:',cmp(m[int(.60*r):int(.845*r)],w[int(.10*r):int(.345*r)],50)[0])
trial.TUG=.35; w=trial.pluck('plate',seed=1); e,d,tt=cmp(m[int(.60*r):int(.845*r)],w[int(.10*r):int(.345*r)],50); print('ring, by band',dict(zip(F.astype(int).tolist(),d.tolist()))); print('by time',tt)
