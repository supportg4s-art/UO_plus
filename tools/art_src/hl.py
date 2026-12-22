from lib import *
import numpy as np
SM=[50700,50701,50702,50703,50710,50712,50900,50901,50902,50903]; SF=[g+10000 for g in SM]
BS=[50801,50802,50800,50803,50904,50905,50906]
LF=list(range(0x72c,0x738)); LM=list(range(0x74e,0x759)); BL=list(range(0x759,0x760))
def body(g):
    import os; p=f'new/0x{g:04X}.png'; return Image.open(p).convert('RGBA')
def groups(): return [('м мал',SM+BS,0xc,(60,45,120,110)),('ж мал',SF,0xd,(60,45,120,110)),('м бол',LM+BL,0x761,(80,55,145,135)),('ж бол',LF,0x760,(80,55,145,135))]
