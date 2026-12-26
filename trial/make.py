import sys; sys.path.insert(0,'E:/Claude/Plucked Sound/trial'); from trial import *
B=60/116/4 # a semiquaver
# Our own line, in D minor, in fours: (step, note, length in steps)
line=[(0,38,3),(3,38,1),(4,45,2),(6,41,2),(8,38,3),(11,36,1),(12,38,4), (16,34,3),(19,34,1),(20,41,2),(22,38,2),(24,36,3),(27,36,1),(28,33,4),
      (32,38,3),(35,38,1),(36,45,2),(38,48,2),(40,46,3),(43,45,1),(44,41,4), (48,43,3),(51,43,1),(52,41,2),(54,40,2),(56,38,8)]
def play(kind,osc=0,copies=True,pre=lambda x,n:x,only=None):
    base=pluck(kind,seed=1,sec=3); k=KIND[kind]; mix=np.zeros(int((64*B+1.5)*r)); start=.1
    for i,(s,n,L) in enumerate(line):
        if only and s>=only: break
        f=hz(n); w=speed(base,f/k['base']) if copies else pluck(kind,f,seed=i,hard=.8+.4*rng.random(),at=k['at']*(1+.12*rng.normal()))
        put(mix,pre(cut(w,L*B),f),start+s*B)
        if osc and L>1: put(mix,osc*pre(tone(f,L*B*.62),f),start+s*B-.075)
    return mix
def singles(kind,notes,gap=1.5,fn=lambda x:x):
    base=pluck(kind,seed=1,sec=3.4); mix=np.zeros(int((gap*len(notes)+1)*r))
    for i,n in enumerate(notes): put(mix,cut(speed(base,hz(n)/KIND[kind]['base']),gap-.05),i*gap)
    return fn(mix)
save('1 steel wire on the plate, dry',singles('plate',(28,33,38,45,52)))
c=singles('chest',(26,31,35,38)); base=pluck('chest',seed=3,sec=2); t=np.arange(int(1.4*r))/r # and leaning on the broomstick
s=np.interp(np.cumsum(hz(31+7*np.clip((t-.12)/.35,0,1))/KIND['chest']['base']),np.arange(len(base)),base); put(c,s,4*1.5); save('2 tea-chest bass, dry, then a slide',c)
save('3 rubber band, dry',singles('band',(31,38,43,50,55),1.1))
save('4 a line, steel wire alone',play('plate'))
L=play('plate'); save('5 the line, steel wire, tape pushed hard',tape(L,3))
save('6 the line, tea-chest bass',tape(play('chest')))
save('7 the line, rubber band',tape(play('band')))
def ring(f2): 
    def do(x,f): return .25*x+x*np.sin(2*pi*f2(f)*np.arange(len(x))/r)*1.1
    return do
save('8 ring modulator, following the key',room(tape(play('plate',pre=ring(lambda f:f*1.5)))))
save('9 ring modulator, fixed at 187 cycles',room(tape(play('plate',pre=ring(lambda f:187.0)))))
save('10 the line, tape echo and room',room(echo(tape(L,2.2),3*B),1.8,.16))
save('11 backwards, plate',room(singles('plate',(40,45,50,38),1.5)[::-1],2.6,.5))
