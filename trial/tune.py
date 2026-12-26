import fit, trial
for tug in (0,.2,.35,.6,1):
    trial.TUG=tug; a=trial.pluck('plate',seed=1); print(tug,[(T,round(float(fit.dist(fit.bar(1,T,a))[0]),2)) for T in (.2,.3,.4)])
# how far apart are different parts of the original itself, for scale: bar 1 against bar 2, and against the later bars with four plucks
m=fit.m; r=trial.r
for t in (1.718,6.849): print('original against itself',round(float(fit.dist(m[int(t*r):int((t+.856)*r)])[0]),2))
