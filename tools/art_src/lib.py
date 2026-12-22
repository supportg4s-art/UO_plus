import struct,sys
sys.path.insert(0,'/home/claude/uo_plus/tools')
import verdata_gumps as vg
from PIL import Image
U='/mnt/user-data/uploads/UoAoP/'
ix=open(U+'GUMPIDX.MUL','rb').read(); gm=open(U+'GUMPART.MUL','rb').read()
f,E=vg.read_entries('/home/claude/uo_plus/files/verdata.mul')
V={e[1]:e for e in E if e[0]==12}
def base(g):
    o,l,x=struct.unpack_from('<iiI',ix,g*12)
    if o<0 or l<=0: return None
    return vg.decode(gm[o:o+l],x>>16,x&0xffff)
def cur(g):
    if g in V: e=V[g]; return vg.decode(f[e[2]:e[2]+e[3]],(e[4]>>16)&0xffff,e[4]&0xffff)
    return base(g)
hd=open(U+'HUES.MUL','rb').read()
def hue(h):  # h 1-based
    h=(h&0x3fff)-1; b,i=divmod(h,8); o=b*(4+8*88)+4+i*88
    return struct.unpack_from('<32H',hd,o)
