import struct
def render(n):
    px=[]
    ss=4
    for y in range(n-1,-1,-1):  # bottom-up
        for x in range(n):
            acc=[0,0,0,0]
            for sy in range(ss):
                for sx in range(ss):
                    u=(x+(sx+.5)/ss)/n; v=(y+(sy+.5)/ss)/n
                    c=0.27; m=0.04
                    inside = m<u<1-m and m<v<1-m and (u+v)>m*2+c*0.9 and (u+v)<2-m*2-c*0.9
                    col=None
                    if inside:
                        col=(10,238,252)  # BGR yellow
                        for ok in (0.42,0.66):
                            d=u-ok+(v-0.5)*0.55
                            if abs(d)<0.075 and 0.2<v<0.8: col=(14,10,10)
                        if 0.72<v<0.78 and 0.12<u<0.3: col=(255,240,0)  # cyan bar
                    elif m*0.2<u<1-m*0.2 and m*0.2<v<1-m*0.2 and abs((u+v)-(m*2+c*0.9))<0.05:
                        col=(60,0,255)  # red edge
                    if col:
                        acc[0]+=col[0];acc[1]+=col[1];acc[2]+=col[2];acc[3]+=255
            k=ss*ss; a=acc[3]//k
            if a: px.append(bytes([acc[0]//(acc[3]//255) if acc[3] else 0, acc[1]//(acc[3]//255), acc[2]//(acc[3]//255), a]))
            else: px.append(b'\0\0\0\0')
    xor=b''.join(px)
    rowbytes=((n+31)//32)*4
    andm=b'\0'*rowbytes*n
    hdr=struct.pack('<IiiHHIIiiII',40,n,n*2,1,32,0,len(xor)+len(andm),0,0,0,0)
    return hdr+xor+andm
sizes=[16,24,32,48,64,256]
imgs=[render(s) for s in sizes]
out=struct.pack('<HHH',0,1,len(sizes))
off=6+16*len(sizes)
for s,im in zip(sizes,imgs):
    out+=struct.pack('<BBBBHHII',s%256,s%256,0,0,1,32,len(im),off); off+=len(im)
open('app.ico','wb').write(out+b''.join(imgs))
