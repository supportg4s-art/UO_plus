"""Тела персонажа (0x000C/0x0761 муж., 0x000D/0x0760 жен.): чище контур, рельеф, лицо, лесная ткань.
Кожа остаётся строго серой (клиент красит серые точки в цвет персонажа) и той же средней яркости; силуэт точка в точку."""
from lib import *
import numpy as np, cv2, os
from PIL import ImageDraw, ImageFilter
K=8
def inpaint(L,bad):           # заполнить контур продолжением кожи изнутри
    return cv2.inpaint(L.astype(np.uint8),bad.astype(np.uint8)*255,3,cv2.INPAINT_TELEA).astype(np.float32)
def lines(sz,segs,blur):      # мягкие тени/света по ломаным, координаты в точках исходника
    im=Image.new('L',(sz[0]*K,sz[1]*K),0); d=ImageDraw.Draw(im)
    for pts,w,a in segs: d.line([(x*K,y*K) for x,y in pts],fill=a,width=max(1,int(w*K)),joint='curve')
    return cv2.GaussianBlur(np.array(im).astype(np.float32)/255,(0,0),blur*K)
def ell(sz,items,blur):
    im=Image.new('L',(sz[0]*K,sz[1]*K),0); d=ImageDraw.Draw(im)
    for x,y,rx,ry,a in items: d.ellipse([(x-rx)*K,(y-ry)*K,(x+rx)*K,(y+ry)*K],fill=a)
    return cv2.GaussianBlur(np.array(im).astype(np.float32)/255,(0,0),max(blur*K,.01))
def arc(x0,y0,x1,y1,sag,n=9): return [(x0+(x1-x0)*t/n, y0+(y1-y0)*t/n+sag*4*(t/n)*(1-t/n)) for t in range(n+1)]
def big(sex,g):
    lg=cur(0x761 if sex=='m' else 0x760); lg=lg.crop(lg.getbbox()); c=cur(g); c=c.crop(c.getbbox())
    if c.size!=lg.size:      # маленькое тело — из него самого (руки и ступни ложатся точно)
        z=np.array(c).astype(np.float32); mm=(z[...,3]>0).astype(np.float32); rs=lambda q: cv2.resize(q,lg.size,interpolation=cv2.INTER_CUBIC)
        w=np.maximum(rs(mm),1e-3); z=np.stack([rs(z[...,i]*mm)/w for i in range(3)]+[(w>.5)*255.],2); z[...,:3]*=(z[...,3:]>0); c=Image.fromarray(np.clip(z,0,255).astype(np.uint8),'RGBA')
    a=np.array(c).astype(np.float32); W,H=c.size; sz=(W,H)
    m=a[...,3]>0; rgb=a[...,:3]; L=rgb.mean(2); cloth=m&((rgb.max(2)-rgb.min(2))>9)
    cloth=cv2.morphologyEx(cloth.astype(np.uint8),cv2.MORPH_CLOSE,np.ones((3,3)))>0
    if sex=='f':   # верх — ровной формой по прежней ткани
        poly=np.array(arc(45.2,49.6,69.3,52.6,-1.9)+arc(69.3,52.6,86.2,49.2,-1.9)+arc(86.2,49.2,85.2,62.4,0)+arc(85.2,62.4,47.6,62.6,.9)+arc(47.6,62.6,45.2,49.6,0))
        pm=np.zeros((H,W),np.uint8); cv2.fillPoly(pm,[np.round(poly*16).astype(np.int32)],1,shift=4); cloth[:72]|=pm[:72]>0; cloth&=m
    dist=cv2.distanceTransform(m.astype(np.uint8),cv2.DIST_L2,5)
    skin=m&~cloth; mean0=L[skin&(dist>2)].mean(); p0=np.percentile(L[skin&(dist>2)],[5,50,95])
    line=m&(dist<=2.0)
    L1=inpaint(np.where(m,L,0),(~m)|line|cloth)
    L1=cv2.bilateralFilter(L1,5,14,2)
    U=cv2.resize(L1,(W*K,H*K),interpolation=cv2.INTER_CUBIC)
    U=cv2.GaussianBlur(U,(0,0),.35*K)
    mu=cv2.GaussianBlur(cv2.resize(m.astype(np.float32),(W*K,H*K),interpolation=cv2.INTER_NEAREST),(0,0),.45*K)
    D=cv2.distanceTransform((mu>.5).astype(np.uint8),cv2.DIST_L2,5)/K
    # рельеф: усилить средние формы, свет сверху-слева
    hy=(eyes0:=(14.8 if sex=='m' else 10.2)); yy0,xx0=np.mgrid[0:H*K,0:W*K].astype(np.float32)/K
    fc=np.exp(-(((xx0-(62 if sex=='m' else 64.5))/11)**2+((yy0-hy-1)/14)**2)**2)   # лицо: рельеф мягче
    for s,k in((1.1,.38),(3.2,.42),(8,.2)): U=U+k*(1-.75*fc)*(U-cv2.GaussianBlur(U,(0,0),s*K))
    if sex=='m':
        dark=lines(sz,[(arc(67.5,46,68,86,.5),.7,150),(arc(60,67,67,68.5,1),.7,120),(arc(68,68.5,76,66.5,1),.7,120),(arc(60,74.5,67,75.5,1),.7,115),(arc(68,75.5,76,74,1),.7,115),
              (arc(60.5,81,67,81.8,.8),.6,85),(arc(68,81.8,75.5,80.5,.8),.6,85),(arc(45,56,65,59,3.2),.9,165),(arc(69,59.5,84,56.5,2.6),.9,165),(arc(57,65,58.5,88,-2),.8,95),(arc(78,65,78.5,88,2),.8,95),
              (arc(47,38,62,37,1.5),.7,90),(arc(66,37,84,38,1.5),.7,90)],.75)
        lite=lines(sz,[(arc(48,50,62,53,2),3,70),(arc(71,53,82,51,2),3,60),(arc(62,71.6,65.5,72,0),2.4,75),(arc(70,72,74,71,0),2.4,75),(arc(62,78.5,65.5,79,0),2.2,65),(arc(70,79,74,78,0),2.2,65)],1.2)
        eyes=[(58,14.8),(65.2,14.8)]; mouth=(62,22.4); nose=(61,18.8)
    else:
        dark=lines(sz,[(arc(43,34.5,60,34.5,1.6),.6,95),(arc(69,34.5,84,35,1.6),.6,95),(arc(68.7,64,69.2,76,0),.6,80),(arc(56,64,59,80,2),.8,60),(arc(80,64,79,80,-1.5),.8,60)],.75)
        lite=lines(sz,[(arc(46,33,59,33,1.4),1,60),(arc(70,33,82,33.4,1.4),1,55),(arc(63.5,65,64.5,76,0),2.6,50),(arc(73,65,73,76,0),2.4,45)],1.0)
        eyes=[(60.6,10.2),(68.2,10.2)]; mouth=(65,17.4); nose=(64.4,14.4)
    U=U*(1-.42*dark)+lite*58
    # лицо: глаза, брови, губы
    ew=1.9; sk=float(np.median(U[int((mouth[1]-10)*K):int(mouth[1]*K),int((mouth[0]-4)*K):int((mouth[0]+4)*K)]))
    face=ell(sz,[(x,y-.1,2.6,1.7,120) for x,y in eyes],.55); U=U*(1-.22*face)
    white=ell(sz,[(x,y,ew*.86,.72,255) for x,y in eyes],.1); U=U*(1-white)+215*white
    iris=ell(sz,[(x+.1,y,.66,.72,255) for x,y in eyes],.1); U=U*(1-iris)+30*iris
    lash=lines(sz,[(arc(x-ew,y+.05,x+ew,y-.05,-.85),.62 if sex=='f' else .45,255) for x,y in eyes],.12); U=U*(1-.8*lash)
    brow=lines(sz,[(arc(x-2.1,y-2.0,x+2.1,y-2.1,-.8 if sex=='f' else -.35),.55 if sex=='f' else .95,255) for x,y in eyes],.22); U=U*(1-(.45 if sex=='f' else .5)*brow)
    lip=ell(sz,[(mouth[0],mouth[1],2.0 if sex=='f' else 2.3,.85 if sex=='f' else .55,255)],.28); U=U*(1-(.2 if sex=='f' else .15)*lip)
    U=U*(1-.28*lines(sz,[(arc(mouth[0]-1.9,mouth[1]-.05,mouth[0]+1.9,mouth[1]-.05,.25),.3,255)],.1))
    U=U+28*lines(sz,[([(nose[0]+.4,nose[1]-3.2),(nose[0]+.4,nose[1]-.4)],.6,255)],.35); U=U*(1-.12*ell(sz,[(nose[0]+.2,nose[1]+.7,1.5,.4,255)],.25))
    # край: мягкое затемнение вместо чёрной лесенки, лёгкий контровой свет слева
    e=np.clip((D-.7)/2.0,0,1); e=e*e*(3-2*e); U=U*(1+.10*fc); OE=cv2.GaussianBlur(cv2.resize(np.where(m,np.where(cloth,L1,L),0),(W*K,H*K),interpolation=cv2.INTER_CUBIC),(0,0),.4*K); OE=np.minimum(OE,U); U=OE*(1-e)+U*e; U=np.where(D<.05,np.minimum(U,24),U)
    # яркость кожи — как была
    ss=cv2.resize((skin&(dist>2)).astype(np.uint8),(W*K,H*K),interpolation=cv2.INTER_NEAREST)>0
    q=np.percentile(U[ss],[5,50,95]); U=np.interp(U,[0,q[0],q[1],q[2],255],[0,p0[0]*.95,p0[1],min(p0[2]*1.04,216),238]).astype(np.float32); U*=mean0/U[ss].mean(); U=np.clip(U,14,240)
    # ткань: мох с кожаной каймой
    cu=cv2.GaussianBlur(cv2.resize(cloth.astype(np.float32),(W*K,H*K),interpolation=cv2.INTER_NEAREST),(0,0),1.15*K)>.5
    CL=cv2.resize(cv2.GaussianBlur(inpaint(np.where(cloth,L,0),~cloth),(0,0),.5),(W*K,H*K),interpolation=cv2.INTER_CUBIC)
    CL=CL+.8*(CL-cv2.GaussianBlur(CL,(0,0),2*K)); lo,hi=np.percentile(CL[cu],[3,97]); t=np.clip((CL-lo)/(hi-lo),0,1)
    cd=cv2.distanceTransform(cu.astype(np.uint8),cv2.DIST_L2,5)/K
    yy,xx=np.mgrid[0:H*K,0:W*K].astype(np.float32)/K
    if sex=='m': f=.5+.5*np.sin(xx*1.75+np.sin(yy*.16)*1.4)
    else: f=np.where(yy<72,.5+.5*np.sin(yy*1.75+np.sin(xx*.22)*1.8+xx*.12),.5+.5*np.sin(xx*1.7+(yy-85)*.10*np.sign(xx-69)))
    t=np.clip(t*.72+f*.34-.04,0,1)
    ramp=lambda t,st: np.stack([np.interp(t,[0,.35,.7,1],[s[i] for s in st]) for i in range(3)],2)
    cloc=ramp(t,[(16,22,10),(44,58,28),(84,102,52),(136,150,88)])
    trim=ramp(np.clip(t*.6+.45*np.clip(1.5-abs(cd-.75)*2,0,1),0,1),[(34,20,10),(82,52,26),(132,92,50),(190,152,96)])
    k=np.clip((1.15-cd)*3,0,1)[...,None]; cloc=cloc*(1-k)+trim*k
    out=np.repeat(U[...,None],3,2)
    sh=cv2.GaussianBlur(cu.astype(np.float32),(0,0),.9*K); sh=np.roll(sh,int(.8*K),0)*(~cu); out*=1-.55*sh[...,None]
    out=np.where(cu[...,None],cloc*np.clip(.45+.55*e,0,1)[...,None],out)
    # пряжка с синим камнем
    bx,by=((66,97.6) if sex=='m' else (69.2,86.2)); 
    for r,col in((2.1,(70,42,14)),(1.75,(232,186,96)),(1.15,(24,66,110)),(.8,(70,170,235))):
        b=ell(sz,[(bx,by,r*1.05,r,255)],.08)[...,None]; out=out*(1-b)+np.array(col)*b; cu|=b[...,0]>.5
    b=ell(sz,[(bx-.3,by-.35,.3,.3,255)],.05)[...,None]; out=out*(1-b)+np.array((225,245,255))*b
    return c,m,out,cu,mean0
def down(out,cu,maskimg):
    w,h=maskimg.size; sharp=.75 if w<110 else .35; a=np.array(maskimg); m=a[...,3]>0
    s=np.stack([cv2.resize(out[...,i].astype(np.float32),(w,h),interpolation=cv2.INTER_AREA) for i in range(3)],2)
    k=cv2.resize(cu.astype(np.float32),(w,h),interpolation=cv2.INTER_AREA)>.5
    g=s.mean(2); s2=s+sharp*(s-cv2.GaussianBlur(s,(0,0),.8)); g=np.clip(s2.mean(2),10,250)
    q=np.round(g*31/255); gr=np.repeat((q*255//31)[...,None],3,2)
    col=np.clip(s2,9,250); c5=np.round(col*31/255)
    same=(c5.max(2)==c5.min(2)); c5[...,1][same]+=1                   # ткань не должна стать серой: иначе её покрасит в цвет кожи
    col=np.clip(c5,0,31)*255//31
    r=np.where(k[...,None],col,gr); r=np.where(m[...,None],r,0)
    return Image.fromarray(np.dstack([r,m*255]).astype(np.uint8),'RGBA'),k&m
os.makedirs('new',exist_ok=True)
for sex,sm,lg in(('m',0xc,0x761),('f',0xd,0x760)):
    for g in(sm,lg):
        c,m,out,cu,mean0=big(sex,g)
        o=cur(g); bb=o.getbbox(); r,k=down(out,cu,o.crop(bb))
        def mn(i): 
            z=np.array(i).astype(float); mm=(z[...,3]>0); mm=cv2.erode(mm.astype(np.uint8),np.ones((5,5)))>0; mm&=~cv2.dilate(k.astype(np.uint8),np.ones((3,3))).astype(bool); return z[mm][:,:3].mean()
        A,B=mn(o.crop(bb)),mn(r)
        z=np.array(r).astype(float); sk=~k&(z[...,3]>0); z[sk,:3]=np.clip(np.round(z[sk,:3]*A/B*31/255),1,31)*255//31; r=Image.fromarray(z.astype(np.uint8),'RGBA')
        n=Image.new('RGBA',o.size,(0,0,0,0)); n.paste(r,bb[:2]); n.save(f'new/0x{g:04X}.png'); print(hex(g),'яркость кожи %.1f -> %.1f'%(A,mn(r)), 'силуэт тот же:',(np.array(n)[...,3]>0).tolist()==(np.array(o)[...,3]>0).tolist())
