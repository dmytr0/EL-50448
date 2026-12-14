"""Detect bursts by spectral concentration, then require full sync, Manchester and CRC. No ID filter."""
import sys,numpy as np
from pathlib import Path
from collections import Counter
import json
def crc(seq):
    c=0xaa
    for b in seq:
        c^=b
        for _ in range(8): c=((c<<1)^(7 if c&128 else 0))&255
    return c
file=Path(sys.argv[1])
cu8=file.suffix=='.cu8'
q=np.memmap(file,mode='r',dtype='u1' if cu8 else '<i2')
def iq(lo,hi):
    u=q[2*lo:2*hi].astype('f')-(127.5 if cu8 else 0)
    return u[::2]+1j*u[1::2]
scores=[]
for i in range(0,len(q)//2,1000000):
    z=iq(i,i+1000000)
    p=abs(np.fft.fft(z[:len(z)//1000*1000].reshape(-1,1000),axis=1))**2
    scores.extend((p[:,15:76].mean(axis=1)+p[:,-75:-14].mean(axis=1))/np.maximum(.01,p[:,150:350].mean(axis=1)+p[:,-349:-149].mean(axis=1)))
db=10*np.log10(np.maximum(.0001,scores))
ix=np.flatnonzero(np.convolve(db,np.ones(6)/6,mode='same')>3.0)
groups=np.split(ix,np.flatnonzero(np.diff(ix)>5)+1) if len(ix) else []
print('candidate groups',len(groups))
frames=[];near=[]
syncs=[bytes(int(bit)^flip for bit in f"{0x55555556:032b}") for flip in [0,1]]
for g in groups:
    lo=max(0,(int(g[0])-13)*1000)
    z=iq(lo,(int(g[-1])+14)*1000)
    for pos,neg in [(45,-31),(41,-39),(37,-44),(49,-26)]+[(7+d+s,7+d-s) for d in (-3,0,3) for s in (36,39,42)]:
        def wave(f):
            return np.r_[0,np.cumsum(z*np.exp(-2j*np.pi*f*np.arange(len(z))/1000))]
        a,b=wave(pos),wave(neg)
        for rate in [19200,19100,19300]+list(range(19140,19261,10)):
            k=np.rint(np.arange(0,len(z)-54,1e6/rate)).astype(int)
            sh=np.arange(0,52,4)[:,None]+k
            m=abs(np.diff(a[sh]))-abs(np.diff(b[sh]))
            for idx,v in enumerate(m):
                chips=(v>0).astype('u1').tobytes()
                for flip in [0,1]:
                    sync=syncs[flip]
                    at=chips.find(sync)
                    while at>=0 and at+192<=len(chips):
                        t=(lo+int(sh[idx,at]))/1e6
                        bits=np.frombuffer(chips[at+32:at+192],dtype='u1')^flip
                        bad=int((bits[::2]==bits[1::2]).sum())
                        packet=np.packbits(bits[::2]).tobytes()
                        if bad==0 and crc(packet[:-1])==packet[-1]:
                            if not any(abs(t-r['time'])<.0005 for r in frames):
                                frames.append(dict(time=t,raw=packet.hex(),id=packet[1:5].hex(),temp=packet[7]-50,kPa=packet[6]*1.375,tones=[pos,neg],rate=rate))
                        elif bad<=4:
                            near.append((round(t,4),bad,packet.hex()))
                        at=chips.find(sync,at+1)
frames.sort(key=lambda r:r['time'])
print('strict',len(frames),Counter(r['id'] for r in frames),frames[:3])
print('near',len(near),Counter(s[2][2:10] for s in near).most_common(5))
Path(sys.argv[2]).write_text(json.dumps(dict(frames=frames,groups=len(groups),near_examples=sorted(set(near))[:80]),indent=2)+'\n')
