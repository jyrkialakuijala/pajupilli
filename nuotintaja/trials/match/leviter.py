"""Levels fitted by rendering: the render's level over time (0.5 s, by semitone channels' power summed) against the
recording's, each note's level moved by the difference over its own time, repeated. Zimtohrli each round."""
import numpy as np,pickle,os,sys,lev,basics2,absyn
if __name__=='__main__':
    rec='/home/jyrki/pajupilli/listen/1209-nuotintaja-mozart40_22s-recording.wav'; Pa=absyn.picture(rec); ea=Pa.sum(0)
    notes=basics2.strings(pickle.load(open('sym/k550.harm2.pkl','rb')))
    mid=np.median([lev.calrow(n['inst'],n['key'])[6] for n in notes])-np.median([10*np.log10(n['level']+1e-30) for n in notes]); SH=mid-4
    hist=[]
    for it in range(6):
        nt=lev.assign(notes,SH); name='li%d'%it; z=lev.render_score(nt,name,room='church')[0]; hist.append(z)
        pickle.dump(nt,open('sym/%s.notes.pkl'%name,'wb')); print('round %d: Zimtohrli %.5f; velocities 10/50/90 %%: %s'%(it,z,np.round(np.percentile([n['vel'] for n in nt],[10,50,90]))),flush=True)
        f='sym/%s_chain.z.npy'%name
        if os.path.exists(f): os.remove(f)
        Pr=absyn.picture('sym/%s_chain.wav'%name); er=Pr.sum(0); n=min(len(ea),len(er))
        sm=lambda e: np.convolve(e[:n],np.ones(5)/5,'same')
        d=10*np.log10((sm(ea)+1e-9*ea.max())/(sm(er)+1e-9*ea.max())); d-=np.median(d[sm(ea)>1e-3*ea.max()])
        for m in notes:
            a=int(m['t']*10); b=max(a+1,int((m['t']+m['dur'])*10))
            if a<n: m['level']*=10**(0.8*np.clip(d[a:b].mean(),-10,10)/10)
        print('   level difference over time (recording minus render, dB, per second):',np.round(d[:220:10],0),flush=True)
