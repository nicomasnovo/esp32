#!/usr/bin/env python3
"""Prueba el Bluetooth en la Mac: QEMU emula la Pi Zero y este script hace de chip y de parlante "5775".

  make && ./simular.py [segundos]      muestra los pasos de la pantalla y deja lo que sonó en sonido.wav
  FALLAS=1 ./simular.py                el parlante rechaza el primer emparejamiento (prueba el reintento)

Requiere qemu-system-arm y ffmpeg. No reemplaza a la Pi real: no mide si el procesador alcanza ni la radio.
"""
import os, socket, struct, subprocess, sys, tempfile, time

AQUI = os.path.dirname(os.path.abspath(__file__))
elf = AQUI + "/kernel.elf"
prefijo = [l.split("=")[1].strip() for l in open(AQUI + "/../../circle/Config.mk") if l.startswith("PREFIX")][0]
nm, D = prefijo + "nm", tempfile.mkdtemp()
LIM = float(sys.argv[1]) if len(sys.argv) > 1 else 20
sy={}
for l in subprocess.check_output([nm,'-C','-S',elf],text=True).splitlines():
    f=l.split(None,3)
    if len(f)==4: sy[f[3]]=(int(f[0],16),int(f[1],16))
srv=socket.socket(); srv.bind(('127.0.0.1',0)); srv.listen(1); port=srv.getsockname()[1]
q=subprocess.Popen(['qemu-system-arm','-M','raspi0','-kernel',elf,'-display','none','-serial',f'tcp:127.0.0.1:{port}','-monitor','stdio'],stdin=subprocess.PIPE,stdout=open(D+'/mon','w'),stderr=subprocess.STDOUT)
srv.settimeout(10); c,_=srv.accept(); c.settimeout(0.05); t0=time.time()
def L(*a): print('%5.2f'%(time.time()-t0),*a)
tx=lambda p:c.sendall(p); H=0x0b; P=struct.pack; A=bytes([6,5,4,3,2,0xaa]); W=bytes(range(16,22)); pend=[0]; fallas=[int(os.environ.get('FALLAS','0'))]
def ev(e,p): tx(bytes([4,e,len(p)])+p)
def cc(op,par): ev(0x0e,b'\1'+P('<H',op)+par)
def cs(op): ev(0x0f,b'\0\1'+P('<H',op))
def l2(cid,p): tx(b'\2'+P('<HHHH',H|0x2000,len(p)+4,len(p),cid)+p)
def sig(code,i,p): l2(1,bytes([code,i])+P('<H',len(p))+p)
chan={}; nxt=[0x40]; sbc=bytearray(); med=[0,0]; seen=set(); idn=[1]
def sdp(p,rem):
    L('SDP pdu %02x'%p[0], p.hex()[:80])
    # lista: { {0x0001:{110b}, 0x0004:{{0100,0019},{0019,0103}}, 0x0009:{{110d,0103}}} }
    u=lambda x:b'\x19'+P('>H',x); n=lambda x:b'\x09'+P('>H',x); s=lambda b:b'\x35'+bytes([len(b)])+b
    at=s(n(1)+s(u(0x110b))+n(4)+s(s(u(0x100)+n(0x19))+s(u(0x19)+n(0x103)))+n(9)+s(s(u(0x110d)+n(0x103)))); lst=s(at)
    r=P('>H',len(lst))+lst+b'\0'; l2(rem,b'\7'+p[1:3]+P('>H',len(r))+r)
def avd(p,rem):
    tl,s=p[0]>>4,p[1]&63; L('AVDTP señal',s,p.hex()); ok=bytes([tl<<4|2,s])
    if s==1: l2(rem,ok+bytes([1<<2,0<<4|1<<3]))
    elif s in(2,12): l2(rem,ok+bytes([1,0,7,6,0,0,0xff,0xff,2,53]))
    else: l2(rem,ok)
def acl(d):
    global sbc
    ev(0x13,b'\1'+P('<HH',H,1)); ln,cid=struct.unpack('<HH',d[:4]); p=d[4:4+ln]
    if cid==1:
        while len(p)>=4:
            code,i,n=p[0],p[1],p[2]|p[3]<<8; b=p[4:4+n]; p=p[4+n:]; L('L2CAP',hex(code),b.hex())
            if code==2:
                psm,scid=struct.unpack('<HH',b); my=nxt[0]; nxt[0]+=1; k=(psm,sum(v[0]==psm for v in chan.values())); chan[my]=(psm,scid,k[1])
                sig(3,i,P('<HHHH',my,scid,0,0)); idn[0]+=1; sig(4,idn[0],P('<HH',scid,0)+b'\1\2'+P('<H',895))
            elif code==4: d1=b[0]|b[1]<<8; sig(5,i,P('<HHH',chan[d1][1],0,0))
            elif code==6: d1,s1=struct.unpack('<HH',b); sig(7,i,b); chan.pop(d1,0)
            elif code==0xa: t=b[0]|b[1]<<8; sig(0xb,i,P('<HH',t,0)+(P('<I',0x2a0) if t==2 else P('<Q',2) if t==3 else b''))
    elif cid in chan:
        psm,rem,k=chan[cid]
        if psm==1: sdp(p,rem)
        elif psm==0x19 and k==0: avd(p,rem)
        elif psm==0x19: med[0]+=1; med[1]=max(med[1],len(p)); sbc+=p[13:]
def cmd(op,par):
    if op not in(0xfc4c,) and op not in seen: L('cmd %04x'%op) if op in range(0x401,0x500) else None; seen.add(op)
    if op==0x1001: cc(op,bytes([0,7,0,0,7,15,0,9,0x22]))
    elif op==0x0c14: cc(op,b'\0'+b'BCM43430A1'.ljust(248,b'\0'))
    elif op==0x1002: cc(op,b'\0'+b'\xff'*64)
    elif op==0x1009: cc(op,b'\0'+W)
    elif op==0x1005: cc(op,b'\0'+P('<HBHH',1021,64,8,1))
    elif op==0x1003: cc(op,b'\0'+b'\xff\xff\xff\xfe\xdb\xff\x7b\x87')
    elif op==0x0401: cs(op); ev(0x2f,b'\1'+A+b'\1\0'+bytes([0x18,4,0x24])+b'\0\0\xc4'+(b'\5\x095775').ljust(240,b'\0'))
    elif op==0x0405: cs(op); ev(3,b'\0'+P('<H',H)+A+b'\1\0')
    elif op==0x041b: cs(op); ev(0x0b,b'\0'+P('<H',H)+b'\xff\xff\xff\xfe\xdb\xff\x7b\x87')
    elif op==0x041c: cs(op); ev(0x23,b'\0'+P('<H',H)+bytes([par[2],1])+b'\1'+b'\0'*7)
    elif op==0x0411: cs(op); ev(0x17,A)
    elif op==0x040c: cc(op,b'\0'+A); ev(0x31,A)
    elif op==0x042b: L('  io',par[6:].hex()); cc(op,b'\0'+A); ev(0x32,A+b'\3\0\2'); ev(0x33,A+b'\1\2\0\0'); pend[0]=time.time()+2
    elif op==0x042c and fallas[0]: fallas[0]-=1; cc(op,b'\0'+A); pend[0]=time.time()+.5
    elif op==0x042c: pend[0]=0; cc(op,b'\0'+A); ev(0x36,b'\0'+A); ev(0x18,A+b'K'*16+b'\4'); ev(6,b'\0'+P('<H',H))
    elif op==0x0413: cs(op); ev(8,b'\0'+P('<H',H)+b'\1')
    elif op==0x1408: cc(op,b'\0'+P('<H',H)+b'\x10')
    elif op in(0x0406,): cs(op); ev(5,b'\0'+P('<H',H)+b'\x16')
    elif op in(0x080b,0x0419,0x040f,0x041f,0x041d,0x041a): cs(op)
    else: cc(op,b'\0')
b=b''; ac=b''
try:
  while time.time()<t0+LIM:
    if pend[0] and time.time()>pend[0]: pend[0]=0; L('nadie confirmo: falla'); ev(0x36,b'\5'+A); ev(6,b'\5'+P('<H',H))
    try: d=c.recv(65536)
    except socket.timeout: continue
    if not d: break
    b+=d
    while len(b)>=4:
        if b[0]==1:
            if len(b)<4+b[3]: break
            n=4+b[3]; cmd(b[1]|b[2]<<8,b[4:n]); b=b[n:]
        elif b[0]==2 and len(b)<5: break
        elif b[0]==2:
            n=5+(b[3]|b[4]<<8)
            if len(b)<n: break
            pb=b[2]>>4&3; f=b[5:n]; b=b[n:]
            if pb==1: ac+=f; ev(0x13,b'\1'+P('<HH',H,1)) if len(ac)<4+(ac[0]|ac[1]<<8) else None
            else: ac=f
            if len(ac)>=4+(ac[0]|ac[1]<<8): acl(ac)
        else: L('BASURA',b[:8].hex()); b=b[1:]
finally:
  for k in ('s_Paso','s_Log','s_nLog'): q.stdin.write(f'pmemsave {sy[k][0]} {sy[k][1]} "{D}/{k}.bin"\n'.encode())
  q.stdin.write(('info registers\n').encode()); q.stdin.write(b'quit\n'); q.stdin.flush(); q.wait(10)
  L('paquetes de audio',med,'bytes sbc',len(sbc)); open(D+'/a.sbc','wb').write(sbc)
  r=open(D+'/s_Paso.bin','rb').read(); print('--- PASOS'); [print(r[i:i+61].split(b'\0')[0].decode('latin1')) for i in range(0,len(r),61)]
  r=open(D+'/s_Log.bin','rb').read(); n=int.from_bytes(open(D+'/s_nLog.bin','rb').read(),'little'); print('--- LOG'); [print(r[(i%64)*100:(i%64)*100+100].split(b'\0')[0].decode('latin1')) for i in range(max(0,n-40),n)]
  if sbc:
    subprocess.run(['ffmpeg','-v','error','-y','-f','sbc','-i',D+'/a.sbc',AQUI+'/sonido.wav']); print('--- sonido.wav')
  __import__('shutil').rmtree(D)
