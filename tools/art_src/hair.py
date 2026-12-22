"""Причёски, бороды, усы: каждая прядь рисуется кривой, всё серое (цвет даёт клиент). Координаты — в точках большой мужской головы
(верх 0, глаза y=14.8, подбородок 27.5, центр x=62.5); для женской и маленьких тел пересчитываются."""
from hl import *
import cv2, random, math
K=8; X0,Y0,W,H=22,-16,82,96
class C:
    def __init__(s,sex,seed): s.sex=sex; s.g=np.zeros((H*K,W*K),np.float32); s.a=np.zeros((H*K,W*K),np.float32); s.r=random.Random(seed)
    def m(s,p):
        x,y=p
        if s.sex=='f': x=63.1+(x-62.5)*.92; y=float(np.interp(y,[-20,0,14.8,22.4,27.5,100],[-19,0,10.2,17.4,22.7,95.2]))
        return ((x-X0)*K,(y-Y0)*K)
def spl(P,n=28):              # гладкая кривая через точки
    P=[np.array(p,float) for p in P]; Q=[2*P[0]-P[1]]+P+[2*P[-1]-P[-2]]; o=[]
    for i in range(1,len(Q)-2):
        for t in np.linspace(0,1,n//(len(P)-1)+2,endpoint=(i==len(Q)-3)):
            a,b,c,d=Q[i-1:i+3]; o.append(.5*((2*b)+(-a+c)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t**3))
    o=np.array(o); s=np.r_[0,np.cumsum(np.hypot(*np.diff(o,axis=0).T))]; u=np.linspace(0,s[-1],n); return np.c_[np.interp(u,s,o[:,0]),np.interp(u,s,o[:,1])]
def poly(c,P,v):
    q=np.round(np.array([c.m(p) for p in P])*16).astype(np.int32); cv2.fillPoly(c.g,[q],float(v),cv2.LINE_AA,4); cv2.fillPoly(c.a,[q],1.,cv2.LINE_AA,4)
def stroke(c,P,w,L):          # прядь: сужается к концам, L(t) — яркость
    n=len(P); Q=np.array([c.m(p) for p in P])
    for i in range(n-1):
        t=i/(n-1); ww=w*(min(1,.45+t*4)*min(1,.25+(1-t)*3.2)); a=tuple(np.round(Q[i]*16).astype(int)); b=tuple(np.round(Q[i+1]*16).astype(int)); th=max(1,int(round(ww*K)))
        cv2.line(c.g,a,b,float(L(t)),th,cv2.LINE_AA,4); cv2.line(c.a,a,b,1.,th,cv2.LINE_AA,4)
def ribbon(c,A,B,n=16,w=.85,hi=(.28,.16),lum=1.,ends=.12,wave=0,under=30,lr=(1.,.72),dark_end=.35,fly=0):
    """прядь-полотно между направляющими A (первая) и B: n волосков; hi — где и насколько широк блик; lr — свет слева/справа поперёк"""
    A=spl(A);B=spl(B); ph=c.r.random()*6.28
    if under is not None: poly(c,list(A)+list(B[::-1]),under)
    o=list(range(n)); c.r.shuffle(o)
    for i in o:
        u=min(1,max(0,(i+.5)/n+c.r.uniform(-.5,.5)/n)); P=A*(1-u)+B*u; m=len(P); cut=1-c.r.random()*ends; P=P[:max(6,int(m*cut))]; m=len(P); T=np.linspace(0,1,m)
        P=P+np.c_[c.r.uniform(-.25,.25)*T+wave*np.sin(T*9+ph+u*1.2)*T,np.zeros(m)]
        if fly: P=P+np.c_[c.r.uniform(-fly,fly)*T**2,c.r.uniform(-fly,fly)*T**2]
        r=c.r.uniform(.68,1.08); side=lr[0]*(1-u)+lr[1]*u
        def L(t,r=r,side=side,e=c.r.uniform(-.05,.05)): return np.clip((88+92*math.exp(-((t-hi[0]-e)/hi[1])**2)+16*(1-t))*r*side*lum*(1-dark_end*t),14,250)
        stroke(c,P,w*c.r.uniform(.6,1.1),L)
def braid(c,P,w0,w1,n,lum=1.):   # коса: звенья ёлочкой, каждое — выпуклая долька со своим бликом
    P=spl(P,200)
    for k in range(2*n):
        sd=1 if k%2 else -1; t=k/(2*n); i=min(196,int(t*198)); p=P[i]; d=P[min(199,i+4)]-P[max(0,i-4)]; d=d/np.hypot(*d); q=np.array([-d[1],d[0]]); w=w0+(w1-w0)*t; ln=np.hypot(*(P[-1]-P[0]))/n
        ang=np.linspace(0,6.283,20); ax=d*.86+q*(-sd)*.5; ax/=np.hypot(*ax); bx=np.array([-ax[1],ax[0]]); o=p+q*sd*w*.42
        for z,v in((1.0,30),(.82,92),(.58,132),(.32,176)): poly(c,[o-(1-z)*np.array((.5,.35))*w+ax*ln*.62*z*math.cos(a)+bx*w*.62*z*math.sin(a) for a in ang],v*lum*(1.06 if sd*q[0]<0 else .84) if v>30 else v)
    e=P[-1]; d=P[-1]-P[-8]; d=d/np.hypot(*d); q=np.array([-d[1],d[0]])
    ribbon(c,[e+q*w1*.6,e+q*w1*1.1+d*2.6,e+q*.3+d*5.4],[e-q*w1*.6,e-q*w1*1.1+d*2.6,e-q*.3+d*5],7,.6,(.25,.3),lum); poly(c,[e+q*w1*.95-d*.7,e-q*w1*.95-d*.7,e-q*w1*.95+d*.7,e+q*w1*.95+d*.7],200)
def cap(c,part=(63.5,-1.6),low=(14,14),vol=0.,front=5.2,n=20,back=True,lum=1.):   # волосы на черепе от пробора вниз по сторонам
    x,y=part; v=vol
    ribbon(c,[(x,y-v*.6),(57.6-v*.3,-.5-v),(53.4-v,4),(51.8-v,9),(52.0-v,low[0])],[(x-.3,y+2.2),(58.4,front-1.6),(55.4,front+3.2),(54.9,low[0]-.5)],n,.8,(.36,.17),1.08*lum,.06,lr=(.86,1.05))
    ribbon(c,[(x,y-v*.6),(67.6+v*.3,-.5-v),(71.7+v,4),(73.2+v,9),(73.0+v,low[1])],[(x+.3,y+2.2),(66.6,front-1.6),(69.8,front+3.2),(70.4,low[1]-.5)],n,.8,(.34,.15),.86*lum,.06,lr=(.7,1.0))
S={}
def st(f): S[f.__name__]=f; return f
@st
def short(c):                 # короткие, зачёсаны набок, рваная чёлка
    if c.sex=='f':            # каре до плеч с чёлкой
        ribbon(c,[(64,-2.2),(57.4,-1),(52.4,4.5),(50.4,12),(50.6,21),(53,30.5)],[(63,-1),(57.5,2),(55.4,9),(55.0,18),(57.0,28.5)],24,.85,(.36,.13),1.08,.05,lr=(.85,1.05),dark_end=.25)
        ribbon(c,[(64,-2.2),(68.6,-1),(73,4.5),(75,12),(74.8,21),(72,30.5)],[(65,-1),(68.5,2),(70.6,9),(70.9,18),(68.6,28.5)],22,.85,(.34,.12),.84,.05,lr=(1,.7),dark_end=.25)
        ribbon(c,[(64.5,-2),(57,.5),(54.6,8.6)],[(65,-1.4),(65,3),(62.5,8.8)],16,.8,(.45,.2),1.12,.16); ribbon(c,[(64.5,-2),(66,2),(63,8.6)],[(65,-2),(70.5,1),(71,9.2)],14,.8,(.42,.2),.92,.16); return
    ribbon(c,[(66,-2.1),(58,-1.6),(53.2,2.8),(51.8,8),(52.3,12.6)],[(66,0),(59,1.6),(55.4,6.5),(54.9,12)],18,.8,(.35,.17),1.05,.1,lr=(.86,1.05))
    ribbon(c,[(65,-2),(69.4,-.4),(72.4,4),(73.2,8.6),(72.8,12.6)],[(66,0),(68.6,2),(70.2,6.5),(70.3,12)],13,.8,(.35,.16),.84,.1)
    for k,(x,y) in enumerate(((56.2,7.6),(58.6,8.3),(61.4,7.4),(64.2,7.9),(67.2,6.8))): ribbon(c,[(68,-2.6),(61.5+k,-2.6+k*.25),(x+1.2,2),(x-.6,y)],[(68.4,-1),(65+k,-.4),(x+3.2,3),(x+.5,y+.2)],8,.75,(.42,.2),1.1-.05*k,.12,fly=.3)
@st
def longh(c):                 # длинные волнистые, концы прядями
    e=57 if c.sex=='f' else 47; q=(e-22)/35.
    y=lambda v: v if v<22 else 22+(v-22)*q
    f=lambda P: [(a+(1.25*math.sin((b-12)/9.2*math.pi)*min(1,(b-12)/12) if b>12 else 0),y(b)) for a,b in P]
    # задний слой
    ribbon(c,f([(64,0),(54,4),(51.5,14),(52.5,24),(50,34),(51,46),(49.5,53)]),f([(64,0),(58,6),(56,14),(57.5,24),(56,34),(56.5,44),(54.5,51)]),14,1.,(.3,.1),.6,.1)
    ribbon(c,f([(64,0),(72,4),(74,14),(73.4,24),(76,34),(75.4,46),(77.6,53)]),f([(64,0),(68,6),(69.8,14),(68.8,24),(70.6,34),(70.2,44),(72.6,51)]),14,1.,(.3,.1),.5,.1)
    # волны: по три пряди с каждой стороны
    for (o,i_),l in ((([(63.8,-2.2),(57.4,-.9),(52.4,4),(50.3,12),(51.0,20),(47.6,29),(48.8,38),(45.0,49),(43.6,56)],[(63.8,-1.8),(58,.4),(53.6,6),(52,13),(53,21),(50.4,30),(51.4,39),(48,50),(45.4,57)]),1.0),
                     (([(63.8,-1.9),(58,.2),(53.4,6),(51.8,13),(52.8,21),(50.0,30),(51.2,39),(48.6,49),(49.4,58)],[(63.8,-1.2),(58.8,1.8),(55,8),(53.6,15),(54.6,22),(52.8,31),(54,40),(51.6,50),(50.2,59)]),1.16),
                     (([(63.8,-1.4),(58.6,1.6),(54.8,8),(53.4,15),(54.4,22),(52.6,31),(53.8,40),(52.4,47),(53.8,54)],[(63.6,.6),(60.4,4.6),(57.6,9.6),(55.8,16),(56.2,23),(55,32),(56.4,40),(55.2,47),(54.2,55)]),1.02)):
        ribbon(c,f(o),f(i_),10,.85,(.40,.10),l,.1,dark_end=.22,under=36)
        ribbon(c,f(o),f(i_),5,.6,(.16,.06),l*1.1,.1,dark_end=.3,under=None)
        m=lambda P: [(127.2-a+(1.2 if b>30 else 0),b) for a,b in P]
        ribbon(c,f(m(i_)),f(m(o)),10,.85,(.40,.10),l*.80,.1,dark_end=.22,under=36)
        ribbon(c,f(m(i_)),f(m(o)),5,.6,(.16,.06),l*.88,.1,dark_end=.3,under=None)
@st
def pony(c):                  # хвост через левое плечо
    e=54 if c.sex=='f' else 45
    ribbon(c,[(54.5,20),(50.5,25),(48.6,34),(47.4,e-3)],[(57,21),(55.6,27),(54.6,36),(51,e)],20,.95,(.42,.16),1.08,.16,wave=.5,lr=(.85,1.05),dark_end=.15)
    poly(c,[(52.6,9),(57,10),(57.4,23),(52.6,22.4)],44); poly(c,[(53.0,21.2),(57.4,22.6),(56.8,25),(51.8,23.6)],40); ribbon(c,[(52.6,21.8),(57.2,23.2)],[(52.2,23.4),(56.8,24.8)],4,.5,(.4,.3),1.25,0,under=None)
    cap(c,(64.5,-1.8),(17.5,13),.2,4.4,22); ribbon(c,[(55,9),(52.4,15),(54,21.5)],[(56.4,10),(55,16),(56,22)],8,.8,(.4,.3),.9,0)
    ribbon(c,[(65,-1.8),(60,.6),(55.6,8.4)],[(65.6,-1),(62,2.4),(58,7.4)],9,.6,(.4,.2),1.18,.2,under=None)
@st
def mohawk(c):                # ирокез шипами
    top=-9.5
    ribbon(c,[(60.6,6.4),(61.2,0)],[(65.6,6.4),(65,0)],10,.6,(.8,.4),.6,.3,under=34)
    for k,(x,h,lean) in enumerate(((60.4,5.6,-2.0),(66.2,5.8,2.2),(61.8,8.2,-1.1),(65,8.4,1.3),(63.4,9.6,.1))): ribbon(c,[(x-1.5,3.4),(x-1.4+lean*.3,-h*.4),(x+lean-.1,-h)],[(x+1.5,3.4),(x+1.4+lean*.3,-h*.4),(x+lean+.1,-h)],9,.65,(.62,.26),1.15 if k%2==0 else .92,.05,lr=(1.1,.65),dark_end=0)
@st
def pageboy(c):               # паж с подвёрнутыми концами
    for s,l in((-1,1.08),(1,.86)):
        f=lambda q:[(62.9+s*(x),y) for x,y in q]
        ribbon(c,f([(0,-2.3),(5.6,-1),(10.6,4.4),(12.8,12),(13.8,18),(11.6,22.4),(8.4,21.2)]),f([(0,-.6),(5.4,2.6),(7.6,9),(8.2,16),(8.6,19.4),(7.8,20)]),24,.85,(.3,.11),l,.03,lr=(.9,1.05),dark_end=.1)
        ribbon(c,f([(12.6,14),(14.2,18.4),(12.2,22.4),(8.4,21)]),f([(9.6,15),(11,18.4),(10.2,20.2),(8.2,19.6)]),9,.7,(.4,.2),l*1.12,.05)
    ribbon(c,[(63,-2.1),(57.4,.4),(54.8,7.2)],[(63,-1),(62,2.6),(62.6,8.6)],14,.75,(.55,.2),1.12,.06); ribbon(c,[(63,-2.1),(68.2,.4),(70.6,7.2)],[(63,-1),(64,2.6),(62.8,8.6)],13,.75,(.55,.2),.95,.06)
def curls(c,R,cx,cy,n,face,lum=1.,rr=(2.0,2.9)):   # шапка кудрей: общий объём шара, поверх завитки
    T=np.linspace(0,6.283,60); wob=[1+.045*math.sin(9*t+1)+.03*math.sin(15*t) for t in T]
    full=[(cx+R[0]*w*math.cos(t),cy+R[1]*w*math.sin(t)) for t,w in zip(T,wob)]
    g0,a0=c.g.copy(),c.a.copy()
    for z in np.linspace(1,.12,14): poly(c,[(cx-(1-z)*R[0]*.38+R[0]*z*w*math.cos(t),cy-(1-z)*R[1]*.42+R[1]*z*w*math.sin(t)) for t,w in zip(T,wob)],lum*(52+92*(1-z)**.8))
    pts=[]
    for _ in range(6000):
        a=c.r.uniform(0,6.283); q=math.sqrt(c.r.random())*.97; x=cx+R[0]*q*math.cos(a); y=cy+R[1]*q*math.sin(a)
        if any((x-u)**2+(y-v)**2<4.6 for u,v in pts): continue
        pts.append((x,y))
    for x,y in pts:
        d=math.hypot((x-cx+R[0]*.35)/R[0],(y-cy+R[1]*.4)/R[1]); sh=np.clip(1.28-.52*d,.5,1.3)*lum; rad=c.r.uniform(1.25,1.65); a0=c.r.uniform(-.5,.5)
        stroke(c,[(x+rad*math.cos(3.3+a0+t),y+rad*math.sin(3.3+a0+t)) for t in np.linspace(0,2.9,10)],.8,lambda t,sh=sh: np.clip(sh*(112+62*math.sin(3.14*t)),16,235))
        stroke(c,[(x+rad*.9*math.cos(.3+a0+t),y+rad*.9*math.sin(.3+a0+t)) for t in np.linspace(0,2.6,10)],.55,lambda t,sh=sh: np.clip(sh*52,14,200))
    yy,xx=np.mgrid[0:H*K,0:W*K]; X=(xx+.5)/K+X0; Y=(yy+.5)/K+Y0
    if c.sex=='f': X=62.5+(X-63.1)/.92; Y=np.interp(Y,[-19,0,10.2,17.4,22.7,95.2],[-20,0,14.8,22.4,27.5,100])
    cut=face(X,Y); c.a[cut]=0; c.g[cut]=0
@st
def afro(c):
    if c.sex=='f': curls(c,(13.4,11.6),62.8,6.4,90,lambda x,y: (((x-62.8)/8.6)**2+((y-18)/(11.2+.7*np.sin(x*1.9)))**2<1)|(y>18.5))
    else: curls(c,(13.2,11.8),62.8,6.0,95,lambda x,y: (((x-62.6)/8.8)**2+((y-19)/(12.2+.7*np.sin(x*1.9)))**2<1)|(y>19.5))
@st
def buns(c):                  # два пучка-ракушки
    cap(c,(63,-1.8),(11.5,11.5),0,4.2,20)
    for x,l in((50.2,1.08),(75.4,.84)):
        for q in range(26):
            a=q*2.4; r0=4.7*(1-q/30); pass
        poly(c,[(x+4.7*math.cos(t),12.8+5.4*math.sin(t)) for t in np.linspace(0,6.283,24)],30)
        for q in range(34):
            rr=4.5*(1-(q%17)/18.5); a=c.r.uniform(0,6.28); Q=[(x+rr*math.cos(a+t),12.8+rr*1.14*math.sin(a+t)) for t in np.linspace(0,2.6,12)]
            stroke(c,Q,.6,lambda t,a=a,l=l,k=c.r.uniform(.7,1.1): np.clip(l*k*(112+58*math.cos(a+t*2.6+2.35)),16,250))
@st
def receding(c):              # залысины: волосы по бокам, сверху редкие
    for s,l in((-1,1.06),(1,.84)):
        f=lambda q:[(62.7+s*x,y) for x,y in q]
        ribbon(c,f([(6.4,1.2),(9.0,3.8),(10.5,8),(10.2,14.2)]),f([(6.6,2.6),(7.4,5.4),(8.0,9),(7.8,13.4)]),15,.65,(.4,.25),l,.12)
@st
def pigtails(c):              # две косы
    d=12 if c.sex=='f' else 8
    braid(c,[(52.6,17),(51.2,26),(51.6,36),(52.4,35+d)],3.0,2.1,5,1.04); braid(c,[(72.8,17),(75.0,26),(78.6,35),(81.6,33+d)],3.0,2.1,5,.86)
    cap(c,(62.8,-1.7),(17.5,17.5),.35,4.8,22)
    ribbon(c,[(62.8,-1.4),(62.7,1.6)],[(63.1,-1.4),(63.2,1.6)],2,.4,(.5,.5),.25,0,under=None)
@st
def krisna(c):                # хвостик на макушке
    ribbon(c,[(61,-2.4),(56,-6.2),(50.4,-3.6),(47.4,3),(46.2,11)],[(62,-.8),(57.4,-3),(53.6,0),(51.4,6),(48.2,13)],15,.8,(.36,.16),1.1,.18,wave=.4,dark_end=.15)
    ribbon(c,[(61,-2),(56,-5),(51,0),(49.8,6)],[(62,-1),(58,-3),(54.4,1),(52.4,7)],8,.7,(.36,.16),.82,.2,wave=.3)
    poly(c,[(60.2,-3.0),(63.4,-1.8),(62.8,.2),(59.4,-1.0)],205); ribbon(c,[(59.4,.6),(62,-.8)],[(65.8,1.6),(63,-.8)],8,.5,(.8,.4),.7,.1)
@st
def dreads(c):                # дреды: жгуты с перетяжками
    e=[(49.6,19),(76.0,20),(47.6,24.5),(78,25.5),(51.8,27.5),(74.2,27),(55.0,17.5),(71.8,17),(57.8,9.4),(68.4,9.0),(61.0,7.4),(65.2,7.2)]
    for k,(x,y) in enumerate(e):
        s=1 if x>63 else -1; ax=abs(x-63)
        P=spl([(63+s*ax*.12,-1.4),(63+s*ax*.7,-3.6+ax*.17),(63+s*(ax+.4),max(1.5,y*.42)),(63+s*(ax+.3),y*.75),(x,y)],46); d=np.gradient(P,axis=0); d/=np.hypot(d[:,0],d[:,1])[:,None]; q=np.c_[-d[:,1],d[:,0]]; l=1.06 if s<0 else .84
        w=np.linspace(1.35,.85,46)[:,None]; poly(c,list(P+q*w*1.15)+list((P-q*w*1.15)[::-1]),26)
        side=1 if (q[20][0]<0) else -1
        for o,v,ww in((0,96,1.7),(.42*side,150,.75),(-.55*side,62,.6)): stroke(c,P+q*w*o,ww,lambda t,v=v,l=l: np.clip(l*v*(.86+.42*math.exp(-((t-.33)/.16)**2)+.16*math.sin(t*34)),16,235))
# --- борода и усы (мужские)
def must(c,w=5.6,drop=2.2,lum=1.):
    for s,l in((-1,1.14),(1,1.04)): f=lambda q:[(61.6+s*x,y) for x,y in q]; ribbon(c,f([(0,19.5),(w*.55,19.9),(w,21.6+drop)]),f([(0,21.1),(w*.5,21.8),(w*.92,22.4+drop)]),9,.55,(.35,.3),l*lum,.1,under=78,dark_end=.1)
def beard(c,L,n=26,inner=True):    # борода от висков; L — низ
    P=[(53.4,15),(54.0,21),(56.6,27),(60,L-1.5),(62,L)]; Q=[(71.8,15),(71.2,21),(68.6,27),(64.8,L-1.5),(62.6,L)]
    ribbon(c,P[:3]+[(58.2 if L>32 else 59.6,L-9 if L>32 else L-.8)],[(55.0,15),(56.0,18.6),(58.6,23.4),(61,L if L>32 else L-.2)],n//2+4,.8,(.45,.2),1.06,.1,wave=.25 if L>32 else 0,dark_end=.15)
    ribbon(c,Q[:3]+[(66.8 if L>32 else 65.4,L-9 if L>32 else L-.8)],[(70.4,15),(69.6,18.6),(66.4,23.4),(63,L if L>32 else L-.2)],n//2+2,.8,(.45,.18),.84,.1,wave=.25 if L>32 else 0,dark_end=.15)
    ribbon(c,[(57.0,24.2),(56.0 if L>32 else 57.4,30 if L>32 else 28.4),(60.0 if L>32 else 61,L-.4)],[(67.4,24.2),(68.8 if L>32 else 67.4,30 if L>32 else 28.4),(64.6 if L>32 else 63.6,L-.4)],n//2+6,.85,(.4,.22),1.05,.12,wave=.35 if L>32 else 0,lr=(1.1,.8),dark_end=.18)
@st
def b_long(c): beard(c,49,34)
@st
def b_longm(c): beard(c,49,34); must(c,5.8,2.8,1.1)
@st
def b_short(c): beard(c,30.4)
@st
def b_shortm(c): beard(c,30.4); must(c,5.6,2.2,1.1)
@st
def b_must(c): must(c,5.8,2.0)
@st
def b_goatee(c): ribbon(c,[(59.0,24.6),(59.4,27.5),(61.4,30.6)],[(65,24.6),(64.8,27.5),(62.6,30.6)],12,.6,(.35,.25),1.12,.12,lr=(1.1,.9),dark_end=.15)
@st
def b_vandyke(c): b_goatee_(c); must(c,5.0,2.4,1.08)
def b_goatee_(c): S['b_goatee'](c)
MAP={}
for g,n in zip(SM,'short longh pony mohawk pageboy afro afro receding pigtails krisna'.split()): MAP[g]=(n,'m',0)
for g,n in zip(SF,'short longh pony mohawk pageboy buns afro receding pigtails krisna'.split()): MAP[g]=(n,'f',0)
for g,n in zip(LM,'pigtails pageboy dreads afro krisna short longh mohawk receding pony receding'.split()): MAP[g]=(n,'m',1)
for g,n in zip(LF,'pigtails longh dreads afro krisna buns longh mohawk pageboy pony receding short'.split()): MAP[g]=(n,'f',1)
for g,n in zip(BS,'b_long b_short b_goatee b_must b_shortm b_longm b_vandyke'.split()): MAP[g]=(n,'m',0)
for g,n in zip(BL,'b_goatee b_longm b_long b_must b_short b_shortm b_vandyke'.split()): MAP[g]=(n,'m',1)
def finish(c,ob,scale,off,size,tgt):
    a=c.a; g=cv2.GaussianBlur(c.g*1.,(0,0),.3)
    solid=(a>.5).astype(np.uint8); d=cv2.distanceTransform(solid,cv2.DIST_L2,5)/K; g=g*(.5+.5*np.clip(d/1.3,0,1))       # мягкая тёмная кромка
    s=K/np.array(scale); ga=cv2.blur(g*a,(max(1,int(round(s[0]))),max(1,int(round(s[1]))))); aa=cv2.blur(a,(max(1,int(round(s[0]))),max(1,int(round(s[1])))))
    w,h=size; xs=((np.arange(w)+.5-off[0])/scale[0]-X0)*K-.5; ys=((np.arange(h)+.5-off[1])/scale[1]-Y0)*K-.5; mx,my=np.meshgrid(xs.astype(np.float32),ys.astype(np.float32))
    G=cv2.remap(ga,mx,my,cv2.INTER_LINEAR,borderValue=0); A=cv2.remap(aa,mx,my,cv2.INTER_LINEAR,borderValue=0); m=A>.48; v=np.where(m,G/np.maximum(A,.01),0)
    b=cv2.blur(v*m,(3,3))/np.maximum(cv2.blur(m.astype(np.float32),(3,3)),.01); v=np.where(m,v+.22*(v-b),0)
    if m.any(): v=v*(tgt/v[m].mean()); v=np.where(m,tgt+(v-tgt)*.92,0); v=np.where(v>185,185+(v-185)*.45,v)
    q=np.clip(np.round(np.clip(v,0,255)*31/255),1,31)*255//31; return Image.fromarray(np.dstack([q*m]*3+[m*255]).astype(np.uint8),'RGBA')
def make(g):
    n,sex,big=MAP[g]; o=cur(g); c=C(sex,sum(map(ord,n))); S[n](c)
    lg=cur(0x761 if sex=='m' else 0x760).getbbox(); b=cur((0xc if sex=='m' else 0xd) if not big else (0x761 if sex=='m' else 0x760)).getbbox()
    sc=((b[2]-b[0])/(lg[2]-lg[0]),(b[3]-b[1])/(lg[3]-lg[1])); z=np.array(o); t=z[z[...,3]>0][:,0].mean()
    return finish(c,None,sc,b[:2],o.size,float(np.clip(t,106,124)))
if __name__=='__main__':
    import os; os.makedirs('hair',exist_ok=True)
    for g in MAP: make(g).save(f'hair/0x{g:04X}.png')
    from hs import sheet
    sheet(lambda g: Image.open(f'hair/0x{g:04X}.png'),'b.png',3)
