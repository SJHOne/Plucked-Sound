import librosa, numpy as np
f='E:/Claude/Plucked Sound/01 - Bassline.mp3'
m,r=librosa.load(f,sr=None,mono=True)
db=lambda x:20*np.log10(np.asarray(x)+1e-9)
# are repeats copies?
def seg(a,d): return m[int(a*r):int((a+d)*r)]
def same(a,b,d=.13):
    x=seg(a,d); best=-1
    y=m[int((b-.02)*r):int((b+d+.02)*r)]
    c=np.correlate(y,x,'valid'); n=np.sqrt(np.convolve(y**2,np.ones(len(x)),'valid')*np.sum(x**2)); return round(float((c/n).max()),4)
print('E copies (same slot, next bar):',same(.093,.946),same(.517,1.370),same(.517,11.668),'| differing slots',same(.093,.377),same(.093,.517),same(6.937,7.082))
print('G copies',same(2.653,6.078),same(2.949,6.368),same(2.949,3.082))
print('graces',same(.871,1.724,.07),same(.871,.946,.07))
# harmonics fitted by least squares in successive windows
def harm(a,f0,wins,K=24,B=0):
    out=[]
    for t0,L in wins:
        x=seg(a+t0,L); n=np.arange(len(x))/r; w=np.hanning(len(x))
        ks=np.arange(1,K+1); F=f0*ks*np.sqrt(1+B*ks**2)
        A=np.concatenate([np.cos(2*np.pi*np.outer(n,F)),np.sin(2*np.pi*np.outer(n,F))],1)
        c=np.linalg.lstsq(A*w[:,None],x*w,rcond=None)[0]; out.append(np.hypot(c[:K],c[K:]))
    return np.array(out)
def tune(a,L,f0):
    g=np.arange(f0*.97,f0*1.03,.05); res=[]
    x=seg(a+.03,L); n=np.arange(len(x))/r; w=np.hanning(len(x))
    for f in g:
        F=f*np.arange(1,13); A=np.concatenate([np.cos(2*np.pi*np.outer(n,F)),np.sin(2*np.pi*np.outer(n,F))],1)*w[:,None]
        c,_,_,_=np.linalg.lstsq(A,x*w,rcond=None); res.append(np.sum((x*w-A@c)**2))
    return g[int(np.argmin(res))], round(min(res)/np.sum((x*w)**2),3)
notes={'E long':(.517,.33,81.9),'E 2nd':(7.082,.12,81.9),'E 1st':(.093,.26,82.2),'G1':(2.653,.26,97),'G2':(2.949,.12,97.2),'G long':(3.082,.33,97.3),'D':(10.246,.12,72.9),'F':(10.095,.13,87.2)}
for n,(a,L,f0) in notes.items():
    f,q=tune(a,min(L-.04,.2),f0); 
    w=[(.015,.06),(.05,.06)]+([(.15,.06),(.25,.06)] if L>.3 else [])
    h=harm(a,f,w)
    print(n,'f0',round(f,2),'left',q); 
    for (t,_),row in zip(w,h): print('  t%.3f'%t,' '.join('%4d'%v for v in db(row/h.max())))
# exact peaks of the long E, for stiffness
x=seg(.56,.28); X=np.abs(np.fft.rfft(x*np.hanning(len(x)),1<<18)); F=np.fft.rfftfreq(1<<18,1/r)
print('peaks long E');
for k in range(1,25):
    i=(F>81.9*(k-.4))&(F<81.9*(k+.4)); j=np.argmax(X*i); print(k,round(F[j],1),round(F[j]/k,2),int(db(X[j]/X.max())),end=' | ')
print()
# whole-track inventory of pitches
