import pickle,collections,sys
r=pickle.load(open('ident.pkl','rb')); by=collections.defaultdict(list)
for inst,key,got,gk,place,b0,own in r: by[inst].append((got==inst,(gk==key) if key>=0 else None,got,place))
rows=[]
for inst,v in by.items():
    n=len(v); ok=sum(a for a,b,c,d in v); kk=[b for a,b,c,d in v if b is not None]; conf=collections.Counter(c for a,b,c,d in v if not a and c).most_common(2)
    top3=sum(d<3 for a,b,c,d in v); rows.append((ok/n,top3/n,inst,n,ok,(sum(kk)/len(kk) if kk else None),conf))
rows.sort(key=lambda x:(-x[0],-x[1],x[2]))
tot=sum(x[3] for x in rows); print('notes',tot,'named right',sum(x[4] for x in rows))
kall=[b for v in by.values() for a,b,c,d in v if b is not None]; print('key right (whoever was named): %d of %d'%(sum(kall),len(kall)))
out=['| # | instrument | notes | named right | among the first three | key right | named instead |','|---|---|---|---|---|---|---|']
for i,(p,t3,inst,n,ok,kp,conf) in enumerate(rows): out.append('| %d | %s | %d | %d %% | %d %% | %s | %s |'%(i+1,inst,n,round(100*p),round(100*t3),'-' if kp is None else '%d %%'%round(100*kp),', '.join('%s (%d)'%c for c in conf)))
open('identtab.md','w').write('\n'.join(out)+'\n'); print('\n'.join(out[:42])); print('...'); print('\n'.join(out[-25:]))
import numpy as np; ps=[x[0] for x in rows]; print('instruments named right at >=90 %%: %d, 50-90: %d, 10-50: %d, <10: %d'%(sum(p>=.9 for p in ps),sum(.5<=p<.9 for p in ps),sum(.1<=p<.5 for p in ps),sum(p<.1 for p in ps)))
