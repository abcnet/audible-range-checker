# Generates app.ico (16/24/32/48/256) : blue rounded square with a white sine wave.
import math, struct, sys, zlib
def render(n):
    ss=4; px=[]
    r=n*0.2
    for y in range(n):
        for x in range(n):
            acc=[0,0,0,0]
            for sy in range(ss):
                for sx in range(ss):
                    fx=(x+(sx+.5)/ss); fy=(y+(sy+.5)/ss)
                    # rounded square
                    dx=max(r-fx,fx-(n-r),0); dy=max(r-fy,fy-(n-r),0)
                    if dx*dx+dy*dy>r*r: continue
                    t=fy/n
                    col=(int(40+20*t),int(110-30*t),int(200-40*t))
                    # sine wave whose frequency rises left->right
                    u=fx/n
                    wy=n*0.5 - n*0.27*math.sin(2*math.pi*(1.2*u+1.6*u*u))
                    th=max(n*0.06,1.0)
                    if abs(fy-wy)<th: col=(255,255,255)
                    acc[0]+=col[0];acc[1]+=col[1];acc[2]+=col[2];acc[3]+=255
            k=ss*ss
            a=acc[3]/k
            if a>0: px.append((acc[2]//(acc[3]//255) if acc[3] else 0,acc[1]//(acc[3]//255),acc[0]//(acc[3]//255),int(a)))
            else: px.append((0,0,0,0))
    return px
def png(n,px):
    raw=b''.join(b'\0'+b''.join(bytes((p[2],p[1],p[0],p[3])) for p in px[y*n:(y+1)*n]) for y in range(n))
    def ch(t,d): return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    return b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',n,n,8,6,0,0,0))+ch(b'IDAT',zlib.compress(raw,9))+ch(b'IEND',b'')
def dib(n,px):
    hdr=struct.pack('<IiiHHIIiiII',40,n,n*2,1,32,0,0,0,0,0,0)
    rows=b''.join(b''.join(bytes(p) for p in px[y*n:(y+1)*n]) for y in reversed(range(n)))
    mask=b'\0'*(((n+31)//32)*4*n)
    return hdr+rows+mask
sizes=[16,24,32,48,256]
imgs=[]
for n in sizes:
    px=render(n); imgs.append(png(n,px) if n==256 else dib(n,px))
out=struct.pack('<HHH',0,1,len(sizes)); off=6+16*len(sizes)
for n,d in zip(sizes,imgs):
    out+=struct.pack('<BBBBHHII',n%256,n%256,0,0,1,32,len(d),off); off+=len(d)
open(sys.argv[1],'wb').write(out+b''.join(imgs))
