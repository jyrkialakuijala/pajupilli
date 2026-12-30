#!/usr/bin/env python3
"""Learns three small networks (one hidden layer) from the tables of tables.py and checks them on works that were kept out:
    fit.py signs SCORES.npz        which ornament sign a composer or editor writes at a note
    fit.py slurs SCORES.npz        whether a note is slurred to the next, given whether the one before was
    fit.py playing PERF.npz        how pianists time, join and weigh the notes of Bach (against the smooth line of their own playing)
Each writes model_NAME.json beside this file: the weights that players.js reads, and how well it did against simpler guesses."""
import json, os, sys, time
import numpy as np, torch
from tables import NAMES, PHRASE
torch.set_num_threads(1); torch.manual_seed(1)
HERE = os.path.dirname(os.path.abspath(__file__))


def net(X, Y, train, loss, outs, hidden=24, decay=1e-4, passes=6, batch=4096, lr=3e-3):
    mean, sd = X[train].mean(0), X[train].std(0) + 1e-3
    Z = (X - mean) / sd
    m = torch.nn.Sequential(torch.nn.Linear(X.shape[1], hidden), torch.nn.Tanh(), torch.nn.Linear(hidden, outs))
    o = torch.optim.AdamW(m.parameters(), lr=lr, weight_decay=decay * 100)
    idx = np.nonzero(train)[0]; steps = passes * (len(idx) // batch + 1); s = 0
    sched = torch.optim.lr_scheduler.OneCycleLR(o, lr * 3, total_steps=steps)
    gen = torch.Generator().manual_seed(2)
    for _ in range(passes):
        p = idx[torch.randperm(len(idx), generator=gen).numpy()]
        for i in range(0, len(p), batch):
            j = p[i:i + batch]; o.zero_grad(); l = loss(m(Z[j]), Y[j]); l.backward(); o.step()
            if s < steps - 1: sched.step()
            s += 1
    with torch.no_grad(): out = torch.cat([m(z) for z in Z.split(65536)])
    r = lambda t: [round(float(v), 4) for v in t.flatten()]
    return out, dict(inputs=X.shape[1], hidden=hidden, outputs=outs, mean=r(mean), sd=r(sd), w1=r(m[0].weight.detach()), b1=r(m[0].bias.detach()), w2=r(m[2].weight.detach()), b2=r(m[2].bias.detach()))


def held(groups, share=0.2):
    u = np.unique(groups); g = np.random.Generator(np.random.PCG64(7)); return np.isin(groups, g.permutation(u)[:int(share * len(u))])


def save(name, model, **more):
    model.update(more); json.dump(model, open(f"{HERE}/model_{name}.json", "w"), separators=(",", ":")); print("wrote", f"model_{name}.json", os.path.getsize(f"{HERE}/model_{name}.json"), "bytes")


def load(paths):
    d = [np.load(p) for p in paths]; return (np.concatenate([x[k] for x in d]) for k in ("X", "Y", "M"))


def kinds(M):
    return np.eye(4, dtype=np.float32)[M[:, 2]]  # strings, winds, basses, voices


def auc(p, y):
    o = np.argsort(p); r = np.empty(len(p)); r[o] = np.arange(1, len(p) + 1); n = y.sum(); return (r[y].sum() - n * (n + 1) / 2) / (n * (len(y) - n))


def signs(*paths):
    X, Y, M = load(paths); keep = M[:, 3] == 1; X, Y, M = X[keep].astype(np.float32), Y[keep], M[keep]; y = Y[:, 0].astype(np.int64); X = np.column_stack([X, kinds(M)]); test = held(M[:, 0])
    T, L = torch.tensor(X), torch.tensor(y); out, model = net(T, L, ~test, torch.nn.functional.cross_entropy, 6)
    lp = torch.log_softmax(out, 1).numpy(); p = np.exp(lp); base = np.log(np.bincount(y[~test], minlength=6) / (~test).sum() + 1e-9)
    ce, cb = -lp[test, y[test]].mean(), -base[y[test]].mean(); any_ = 1 - p[test, 0]; n = test.sum()
    print(f"{len(y)} notes in parts that have signs, {test.sum()} of them in works kept out; signs by class {np.bincount(y)}")
    print(f"surprise a note: {ce:.4f} nats against {cb:.4f} by the shares alone; area under the curve, any sign: {auc(any_, y[test] > 0):.3f}")
    res = dict(notes=int(len(y)), heldOut=int(n), nats=round(float(ce), 4), natsByShares=round(float(cb), 4), auc=round(float(auc(any_, y[test] > 0)), 3))
    q = np.quantile(any_, [0, .5, .8, .9, .97, .99, 1]); print("calibration (said, was):", [(round(float(any_[(any_ >= a) & (any_ <= b)].mean()), 3), round(float((y[test] > 0)[(any_ >= a) & (any_ <= b)].mean()), 3)) for a, b in zip(q, q[1:])])
    for c, name in enumerate(["none", "trill", "prall or mordent", "appoggiatura above", "appoggiatura below", "slide, turn"]):
        if c: print(f"  {name}: AUC {auc(p[test, c], y[test] == c):.3f};", "most for:", sorted(((round(float((X[y == c, k].mean() + 1e-3) / (X[:, k].mean() + 1e-3)), 1), NAMES[k]) for k in range(4, len(NAMES)) if X[:, k].min() >= 0 and X[y == c, k].mean() > 0.1), reverse=True)[:6])
    save("signs", model, classes=["none", "trill", "prall", "above", "below", "slide"], check=res, baseLog=[round(float(b), 3) for b in base])


def slurs(*paths):
    X, Y, M = load(paths); keep = M[:, 4] == 1; X, Y, M = X[keep].astype(np.float32), Y[keep], M[keep]; y = (Y[:, 1] > 0); before = np.concatenate([[0], y[:-1]]).astype(np.float32) * (X[:, 18] == 0)
    X = np.column_stack([X, kinds(M), before]); test = held(M[:, 0]); T, L = torch.tensor(X), torch.tensor(y.astype(np.float32))[:, None]
    out, model = net(T, L, ~test, torch.nn.functional.binary_cross_entropy_with_logits, 1); p = torch.sigmoid(out[:, 0]).numpy(); t = y[test]; b0 = [y[~test][before[~test] == k].mean() for k in (0, 1)]; pb = np.where(before[test] == 1, b0[1], b0[0]); ce = lambda q: -(np.log(np.where(t, q, 1 - q) + 1e-9)).mean()
    print(f"{len(y)} notes in parts that have slurs; slurred on: {y.mean():.3f}; surprise {ce(p[test]):.4f} nats against {ce(pb):.4f} knowing only the note before; AUC {auc(p[test], t):.3f} against {auc(pb + 1e-6 * np.random.Generator(np.random.PCG64(3)).random(len(pb)), t):.3f}")
    start = (before == 0) & y; print("first notes of slurs: on the bar or a strong beat %.2f, on a beat %.2f, on a half beat %.2f, elsewhere %.2f; to the next note by step %.2f" % ((X[start, 4] + X[start, 5]).mean(), X[start, 6].mean(), X[start, 7].mean(), 1 - X[start, 4:8].sum(1).mean(), (X[start, 14] + X[start, 15]).mean()))
    n, L_, c = 0, np.zeros(20, int), 0
    for a in y: 
        if a: c += 1
        elif c: L_[min(c + 1, 19)] += 1; c = 0
    print("notes under a slur:", {k: round(v / L_.sum(), 3) for k, v in enumerate(L_) if v / L_.sum() > 0.005}); save("slurs", model, check=dict(notes=int(len(y)), heldOut=int(test.sum()), nats=round(float(ce(p[test])), 4), natsByNoteBefore=round(float(ce(pb)), 4), auc=round(float(auc(p[test], t)), 3)), lengths={str(k): round(v / L_.sum(), 3) for k, v in enumerate(L_) if v})


def playing(path, columns=48):
    # (columns 54: with tables.phrases too; no better on pieces kept out: 26.0, 12.3 and 17.4 % against 26.9, 11.9 and 17.5 %)
    d = np.load(path); X, Y, M = d["X"][:, :int(columns)], d["Y"].copy(), d["M"]; Y[:, 0] = np.clip(Y[:, 0], -.6, .6); Y[:, 1] = np.clip(Y[:, 1], -.08, .08); have = np.isfinite(Y); sd = np.array([Y[have[:, k], k].std() for k in range(4)]); mu = np.array([Y[have[:, k], k].mean() for k in range(4)])
    # (each performer's own mean of touch and level is left out: only what changes from note to note is learned)
    for f in np.unique(M[:, 1]):
        j = M[:, 1] == f
        for k in (2, 3): Y[j, k] -= np.nanmean(Y[j, k])
    Z = np.where(have, Y / sd, 0).astype(np.float32); test = held(M[:, 0]); H = torch.tensor(have.astype(np.float32)); T, L = torch.tensor(X), torch.tensor(np.column_stack([Z, have]).astype(np.float32))
    loss = lambda o, y: (torch.nn.functional.huber_loss(o * y[:, 4:], y[:, :4], delta=1.0))
    out, model = net(T, L, ~test, loss, 4, hidden=16, passes=8, batch=1024, decay=1e-3); o = out.numpy(); names = ["tempo (log seconds a quarter)", "onset (s)", "length over time to the next (log)", "level (velocity)"]; res = {}
    for k in range(4):
        j = test & have[:, k]; r = np.corrcoef(o[j, k], Z[j, k])[0, 1]; r2 = 1 - ((o[j, k] - Z[j, k]) ** 2).mean() / ((Z[j, k] - Z[~test & have[:, k], k].mean()) ** 2).mean(); res[names[k]] = dict(correlation=round(float(r), 3), explained=round(float(r2), 3), spread=round(float(sd[k]), 4))
        if k in (0, 3):
            w = j & (X[:, 46] < 0.5); print(f"    without a piece's last 5 quarters: correlation {np.corrcoef(o[w, k], Z[w, k])[0, 1]:.3f}")
        # What pianists agree on with each other bounds what can be learned: the same note of the same piece in another performance.
        print(f"{names[k]}: spread {sd[k]:.4f}; on pieces kept out: correlation {r:.3f}, explains {100 * r2:.1f} %")
        b = [(float(Y[have[:, k] & (X[:, c] > 0.5), k].mean() - Y[have[:, k] & (X[:, c] <= 0.5), k].mean()), n) for c, n in list(enumerate(NAMES)) + [(45, "last 2 quarters"), (46, "last 5 quarters"), (47, "top voice")] + [(48 + i, p) for i, p in enumerate(PHRASE) if 48 + i < X.shape[1]] if 0.004 < ((X[:, c] > 0.5) & have[:, k]).mean() < 0.9]; b.sort(key=lambda x: -abs(x[0])); print("    differs most:", ", ".join(f"{n} {v:+.3f}" for v, n in b[:9]))
    print("mean", mu.round(3)); save("playing", model, outputs_=names, sdOut=[round(float(s), 5) for s in sd], meanArticulation=round(float(np.exp(mu[2])), 3), check=dict(pieces=int(len(np.unique(M[:, 0]))), notes=int(len(X)), **res))


if __name__ == "__main__":
    t = time.time(); globals()[sys.argv[1]](*sys.argv[2:]); print(f"{time.time() - t:.0f} s")
