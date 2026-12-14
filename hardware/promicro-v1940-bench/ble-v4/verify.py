"""Verify application-only UF2 and serial DFU against the same build."""
import hashlib, json, struct, zipfile
from pathlib import Path

image = "v1940-ble-raw-v4"
root = Path(".pio/build/v1940-ble")
binary = (root/"firmware.bin").read_bytes()
uf2 = (root/(image+'.uf2')).read_bytes()
assert len(uf2)%512 == 0 and len(binary)>0
payload=bytearray()
for i in range(len(uf2)//512):
    block=uf2[i*512:(i+1)*512]
    h=struct.unpack_from('<8I',block)
    assert h[:3]==(0x0a324655,0x9e5d5157,0x2000),h
    assert h[3:]==(0x26000+len(payload),256,i,len(uf2)//512,0x239a00b3),h
    assert struct.unpack_from('<I',block,508)[0]==0x0ab16f30
    payload.extend(block[32:288])
sp,reset=struct.unpack_from('<II',binary)
assert 0x20006000<=sp<=0x20040000 and 0x26000<=reset<0x26000+len(binary) and reset&1
assert 0x26000+len(payload)<=0xed000 and payload[:len(binary)]==binary
assert len(payload)-len(binary)<256 and not any(payload[len(binary):])
with zipfile.ZipFile(root/'firmware.zip') as z:
    meta=json.loads(z.read('manifest.json'))['manifest']
    assert set(meta)=={'application','dfu_version'}
    app=meta['application']
    assert app['init_packet_data']['softdevice_req']==[0xb6]
    assert z.read(app['bin_file'])==binary
    assert z.read(app['dat_file'])
assert b'EL50448 USB PWM 4' in binary and b'EL50448-LF' in binary
print('Verified application at 0x26000,',len(binary),'bytes,',len(uf2)//512,'UF2 blocks, S140 FWID 0xB6')
print('UF2 SHA-256',hashlib.sha256(uf2).hexdigest())
