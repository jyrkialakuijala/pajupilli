#!/usr/bin/env python3
"""Has ~/oil-painting (or $PAINTER) paint a picture that is no portrait: what matters in it, what is backdrop and what is near are told, not guessed.
oil.py PICTURE GUIDE.png|flat [options of its paint.py]   GUIDE: red how much a place matters, green what is no backdrop, blue nearness."""
import os, sys
painter = os.environ.get("PAINTER", os.path.expanduser("~/oil-painting")); sys.path.insert(0, painter); sys.dont_write_bytecode = True
import cv2, numpy as np
import paint
picture, guide = sys.argv[1:3]; told = None if guide == "flat" else cv2.imread(guide).astype(np.float32) / 255
def layer(k, shape): return cv2.resize(told[..., k], (shape[1], shape[0]), interpolation=cv2.INTER_LINEAR)
paint.find_face = lambda bgr: None
paint.nearness = lambda bgr: None if told is None else layer(0, bgr.shape)
paint.refine_outline = lambda bgr, subject: subject if told is None else np.clip(layer(1, bgr.shape), 0, 1)
paint.sitter_mask = lambda bgr, face: np.ones(bgr.shape[:2], np.float32)
paint.outline = lambda bgr, subject, face=None, hairs=None: (subject, np.zeros(subject.shape, np.float32), bgr)
paint.importance_map = lambda shape, face, subject: np.full(shape, 0.5, np.float32) if told is None else layer(2, shape)
sys.argv = [os.path.join(painter, "paint.py"), picture, "--crop", "none", "--weave", "none", "--no-viewer", *sys.argv[3:]]
paint.main()
