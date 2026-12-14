"""Run the user-facing BLE command flow against a simulated NUS peer."""
import asyncio
import sys
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import tpms_ble as ctl

def request(command,*values,repeat=None,slot=None):
    return SimpleNamespace(command=command,values=values,repeat=repeat,slot=slot,address=None)

class Scanner:
    @staticmethod
    async def discover(**opts):
        assert opts['service_uuids']==[ctl.SERVICE]
        return {'test':(SimpleNamespace(name=ctl.NAME),SimpleNamespace(local_name=ctl.NAME))}

class Client:
    requests=[]
    def __init__(self,*a,**kw):
        self.buffer=b''
    async def __aenter__(self): return self
    async def __aexit__(self,*args): pass
    async def start_notify(self,uuid,callback):
        assert uuid==ctl.TX
        self.notify=callback
    async def write_gatt_char(self,uuid,chunk,response):
        assert response and uuid==ctl.RX and 0<len(chunk)<=20
        self.buffer+=chunk
        if not self.buffer.endswith(b'\n'): return
        line=self.buffer.decode().strip()
        self.requests.append(line)
        self.buffer=b''
        if line=='ID':
            self.notify(None,b'EL50448 USB ')
            self.notify(None,b'PWM 4\r\n')
        elif line=='STOP':
            self.notify(None,b'CANCEL WAKE\nDONE STOP\n')
        elif line.startswith('!'):
            self.notify(None,b'OK DATA\nDO')
            self.notify(None,b'NE DATA\n')
        else:
            raise AssertionError(line)

async def test():
    with patch.dict(sys.modules,bleak=SimpleNamespace(BleakClient=Client,BleakScanner=Scanner)):
        for a in (request('data','9e a1 ec 39 93 c6',repeat=298),request('stop')):
            await ctl.bluetooth(a,ctl.encode(a))
    assert Client.requests==['ID','!3F4D9670 DATA 298 9EA1EC3993C6','ID','STOP']
    assert ctl.encode(request('raw','2048','128,128','8000'))=='!4C516962 RAW 1 2048,128,128,8000'
    assert ctl.encode(request('hex','aa55'))=='!43D3E95E HEX 1 128 AA55'
    for a in [request('bits','1012'),request('hex','F'),request('raw','7,8'),request('data','ff',repeat=0),
              request('data','9ea1ec3993c6',repeat=299),request('raw','60000,8,60000',repeat=2),
              request('wake','repeat'),request('bits','1',repeat=1000)]:
        try: ctl.encode(a)
        except ValueError: continue
        raise AssertionError(a)
    print('PASS BLE mock, fragmentation, acknowledgements and command validation')

asyncio.run(test())
