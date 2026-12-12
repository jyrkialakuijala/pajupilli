import sys, numpy as np, torch
from scipy.io import wavfile
from scipy.signal import stft, istft
dev='cpu'
def wpe(x, nfft=2048, hop=512, delay=4, taps=40, iters=4, eps=1e-8, floor=1e-3):
    """x: (n, C). Offline iterative WPE (Nakatani/Yoshioka), all channels as outputs."""
    f,t,X = stft(x.T, nperseg=nfft, noverlap=nfft-hop)          # C,F,T
    X = torch.tensor(X, dtype=torch.complex128, device=dev).permute(1,0,2)  # F,C,T
    F,C,T = X.shape
    # stacked past frames: F, C*taps, T
    Y = torch.zeros(F, C*taps, T, dtype=X.dtype, device=dev)
    for k in range(taps):
        d = delay + k
        Y[:, k*C:(k+1)*C, d:] = X[:, :, :T-d]
    Z = X.clone()
    for it in range(iters):
        lam = (Z.abs()**2).mean(1)                               # F,T
        lam = torch.clamp(lam, min=floor*lam.max())
        Yw = Y / lam[:, None, :]
        R = Yw @ Y.conj().transpose(1,2)                         # F, CK, CK
        P = Yw @ X.conj().transpose(1,2)                         # F, CK, C
        R = R + eps*torch.diagonal(R,dim1=1,dim2=2).real.mean(1)[:,None,None]*torch.eye(C*taps,device=dev)
        G = torch.linalg.solve(R, P)
        Z = X - G.conj().transpose(1,2) @ Y
    _, z = istft(Z.permute(1,0,2).cpu().numpy(), nperseg=nfft, noverlap=nfft-hop)
    return z.T[:len(x)].astype(np.float32)
if __name__=='__main__':
    fs,x = wavfile.read(sys.argv[1])
    kw = dict(a.split('=') for a in sys.argv[3:])
    z = wpe(x.astype(np.float64), **{k:(float(v) if '.' in v or 'e' in v else int(v)) for k,v in kw.items()})
    wavfile.write(sys.argv[2], fs, z)
