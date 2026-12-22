import sys,os
from hl import *
def sheet(get,out,z=4,bodies=True,sel=None):
    rows=[]
    for n,gs,b,box in groups():
        W=[]
        for g in gs:
            c=get(g); 
            if c is None: continue
            p=Image.new('RGBA',c.size,(24,26,30,255)); 
            if bodies: p.alpha_composite(body(b))
            p.alpha_composite(c); W.append(p.crop(box).resize(((box[2]-box[0])*z,(box[3]-box[1])*z),0))
        for i in range(0,len(W),9): rows.append(W[i:i+9])
    H=sum(r[0].height+4 for r in rows); o=Image.new('RGB',(max(sum(w.width+4 for w in r) for r in rows),H)); y=0
    for r in rows:
        x=0
        for w in r: o.paste(w,(x,y)); x+=w.width+4
        y+=r[0].height+4
    o.save(out); print(o.size)
if __name__=='__main__': sheet(cur,'a.png',3)
