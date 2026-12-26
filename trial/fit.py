import sys; sys.path.insert(0,'E:/Claude/Plucked Sound/trial'); from trial import *
m,_=librosa.load('E:/Claude/Plucked Sound/01 - Bassline.mp3',sr=r,mono=True); ref=m[int(.862*r):int(1.718*r)]
def bar(L=.55,T=.5,wire=None):
    a=wire if wire is not None else pluck('plate',seed=1); mix=np.zeros(int(1.8*r)); f=81.7
    for rep in (0,.856):
        for t,d in ((.075,.286),(.361,.137),(.498,.36)): put(mix,L*cut(a,d),rep+t)
        put(mix,T*tone(f,.49),rep)
    return mix[int(.856*r):int(1.712*r)]
S=lambda x:librosa.power_to_db(librosa.feature.melspectrogram(y=x/np.sqrt((x**2).mean()),sr=r,n_fft=4096,hop_length=1024,n_mels=48,fmin=50,fmax=4000),ref=1,top_db=None)
A=S(ref)
def dist(x): B=S(x); n=min(A.shape[1],B.shape[1]); d=np.maximum(B[:,:n],-25)-np.maximum(A[:,:n],-25); return abs(d).mean(),d
if __name__=='__main__':
    best=min(((dist(bar(1,T))[0],T) for T in (.1,.15,.2,.3,.4,.6,.9)),key=lambda v:v[0]); print('best',best)
    e,d=dist(bar(1,best[1])); f=librosa.mel_frequencies(48,fmin=50,fmax=4000); print('bias by band',' '.join(f'{a:.0f}:{b:+.0f}' for a,b in zip(f,d.mean(1))))
    y=pluck('plate',seed=1); i=int(.1*r); X=np.abs(np.fft.rfft(y[i:i+int(.24*r)]*np.hanning(int(.24*r)),1<<17)); F=np.fft.rfftfreq(1<<17,1/r)
    h=[X[(F>81.7*(k-.4))&(F<81.7*(k+.4))].max() for k in range(1,21)]; h=20*np.log10(np.array(h)/max(h)); w=[-9,-9,-31,0,-15,-13,-13,-8,-22,-13,-31,-30,-42,-19,-48,-16,-51,-20,-56,-30]; print('mine',[int(v) for v in h]); print('orig',w)
