#!/usr/bin/env python3
"""Prints the text of a Windows help file (WinHelp), page by page: the games' own manuals, for names.

    python decomp/tools/hlp.py gamefiles/fury3/FURY3.HLP
    python decomp/tools/hlp.py gamefiles/hellbender/HELLBEND.HLP

The text is Microsoft's and stays out of the repository. Most of Hellbender's pages have only their titles here.
"""
import sys,struct
b=open(sys.argv[1],'rb').read()
U=lambda f,o,d=None:struct.unpack_from('<'+f,b if d is None else d,o)
def f_at(o):
    r,u,fl=U('IIB',o); return b[o+9:o+9+u]
def lz(d,lim=None):
    o=bytearray();i=0
    while i<len(d):
        c=d[i];i+=1
        for k in range(8):
            if i>=len(d):break
            if c>>k&1:
                if i+1>=len(d): i=len(d);break
                w=d[i]|d[i+1]<<8;i+=2;n=(w>>12)+3;p=len(o)-(w&4095)-1
                for _ in range(n): o.append(o[p] if p>=0 else 32);p+=1
            else:o.append(d[i]);i+=1
    return bytes(o)
magic,dirs=U('II',0); d=f_at(dirs)
ps=U('H',4,d)[0]; root,_,tot,lev=U('hhhh',26,d); 
files={}
pg=root
for _ in range(lev-1): pg=U('h',38+pg*ps+4,d)[0]
while pg!=-1:
    a=38+pg*ps;n,pr,nx=U('hhh',a+2,d);q=a+8
    for _ in range(n):
        e=d.index(b'\0',q);files[d[q:e].decode('latin1')]=U('I',e+1,d)[0];q=e+5
    pg=nx
print(len(files),[k for k in files if not k.startswith('|bm')],file=sys.stderr)
s=f_at(files['|SYSTEM']);_,minor,major,_,flags=U('HHHIH',0,s);print(minor,flags,file=sys.stderr)
comp=minor>=16 and flags in(4,8); bs=2048 if (minor<16 or flags==8) else 4096
hall='|PhrIndex' in files; ph=[]
if hall:
    x=f_at(files['|PhrIndex']);_,n,cs,isz,icz,_,bc=U('IIIIIIH',0,x);bc&=15
    img=f_at(files['|PhrImage']); img=lz(img) if isz!=icz else img
    v=int.from_bytes(x[28:],'little');pos=0;off=0
    bits=bin(v)[2:][::-1]+'0'*64
    for _ in range(n):
        l=1
        while bits[pos]=='1': l+=1<<bc;pos+=1
        pos+=1;l+=int(bits[pos:pos+bc][::-1] or '0',2);pos+=bc
        ph.append(img[off:off+l]);off+=l
elif '|Phrases' in files:
    x=f_at(files['|Phrases']);n=U('H',0,x)[0];h=8 if comp else 4
    of=U('%dH'%(n+1),h,x);z=x[h+2*(n+1):];z=lz(z) if comp else z
    ph=[z[of[i]-of[0]:of[i+1]-of[0]] for i in range(n)]
def exp(t):
    o=bytearray();i=0
    while i<len(t):
        c=t[i];i+=1
        if hall:
            if not c&1:o+=ph[c//2]
            elif c&3==1:o+=ph[c*64+64+t[i]] if i<len(t) else b'';i+=1
            elif c&7==3:o+=t[i:i+c//8+1];i+=c//8+1
            elif c&15==7:o+=b' '*(c//16+1)
            else:o+=b'\0'*(c//16+1)
        elif 0<c<16:
            k=256*(c-1)+t[i];i+=1;o+=ph[k//2]
            if k&1:o+=b' '
        else:o.append(c)
    return bytes(o)
t=f_at(files['|TOPIC']);z=b'';base=[]
for i in range(0,len(t),bs):
    c=t[i+12:i+bs];base.append(len(z));z+=lz(c)[:16372] if comp else c
size=16384 if minor>=16 else bs
def at(p):
    p-=12
    return base[p//size]+p%size if 0<=p and p//size<len(base) else -1
q=at(U('I',4,t)[0]); seen=0
while 0<=q and q+21<=len(z):
    n,l2,pv,nx,l1,ty=U('IIIIIB',q,z);seen+=1
    x=z[q+l1:q+n]
    try:
        if l2>n-l1:x=exp(x)
        x=x[:l2]
    except Exception as e:x=b'??'+repr(e).encode()
    w=[p for p in x.split(b'\0') if p.strip()]
    if ty==2:print('\n### '+b' | '.join(w).decode('cp1252','replace')[:200])
    elif w:print(b' '.join(w).decode('cp1252','replace'))
    if nx in(0,0xffffffff):break
    q=at(nx)
print(seen,'records',len(base),'blocks',file=sys.stderr)
