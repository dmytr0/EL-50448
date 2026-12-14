#!/opt/homebrew/bin/python3
"""Run one command on the V1940 LF controller over BLE or USB."""
import argparse
import asyncio
import sys
import time
import zlib

NAME = 'EL50448-LF'
SERVICE = '6e400001-b5a3-f393-e0a9-e50e24dcca9e'
RX = '6e400002-b5a3-f393-e0a9-e50e24dcca9e'
TX = '6e400003-b5a3-f393-e0a9-e50e24dcca9e'
ID = 'EL50448 USB PWM 4'
SIMPLE = ('id', 'caps', 'status', 'stop', 'wake', 'exit_ship', 'scan', 'burst', 'pin')
CUSTOM = ('data', 'raw', 'bits', 'hex')


def encode(args):
    kind = args.command.upper()
    if args.command in SIMPLE:
        if args.values or args.repeat is not None or args.slot is not None:
            raise ValueError('Preset commands do not take waveform parameters')
        return kind
    if args.slot is not None and kind not in ('BITS', 'HEX'):
        raise ValueError('--slot is only for bits or hex')
    repeat = 1 if args.repeat is None else args.repeat
    if not 1 <= repeat <= 65535:
        raise ValueError('Repeat must be 1..65535')
    body = f'{kind} {repeat} '
    if kind == 'RAW':
        tokens = ' '.join(args.values).replace(',', ' ').split()
        if not tokens or not all(t.isascii() and t.isdecimal() for t in tokens):
            raise ValueError('Expected a list of positive ON, OFF, ... durations in us')
        runs = list(map(int, tokens))
        body += ','.join(str(d) for d in runs)
    else:
        value = ''.join(''.join(args.values).split()).upper()
        if not value or len(value)>4096:
            raise ValueError('Empty or oversized data')
        if kind == 'BITS':
            if set(value) - set('01'):
                raise ValueError('Expected 0 and 1')
            bits = value
        else:
            bits = ''.join(f'{byte:08b}' for byte in bytes.fromhex(value))
        if kind == 'DATA':
            # 88 header slots, two Manchester slots per payload bit.
            runs = [2048, (88+2*len(bits))*128, 8000]
        else:
            slot = 128 if args.slot is None else args.slot
            body += f'{slot} '
            if '1' not in bits:
                raise ValueError('No active slots')
            runs = [slot]*len(bits)
        body += value
    if any(d<=0 or d%8 for d in runs) or sum(runs)>32767*8 or sum(runs)*repeat>10012800:
        raise ValueError('Use 8 us steps, frame <=262136 us, total <=10012800 us')
    if kind != 'DATA':
        if kind == 'RAW':
            states = ''.join(('0' if i%2 else '1')*(us//8) for i,us in enumerate(runs))
        else:
            states = ''.join(bit*(slot//8) for bit in bits)
        longest = max(map(len, (states*min(repeat,2)).split('0')))
        if '0' not in states:
            longest = len(states)*repeat
        if longest>12500:
            raise ValueError('Continuous carrier exceeds 100 ms')
    line = f'!{zlib.crc32(body.encode()):08X} {body}'
    if len(line)>4096:
        raise ValueError('Line too long')
    return line


def usb_port(port):
    from serial.tools import list_ports
    if port:
        return port
    found = [p.device for p in list_ports.comports() if p.product=='EL-50448 PWM']
    if len(found)!=1:
        raise RuntimeError('Connect one EL-50448 PWM board via USB or specify --port')
    return found[0]


async def exchange(send, read, args, line):
    await send('ID')
    identity = await read(5)
    if identity != ID:
        raise RuntimeError(f'Expected v4, got {identity!r}')
    if args.command == 'id':
        print(identity)
        return
    await send(line)
    kind = args.command.upper()
    deadline = time.monotonic()+5
    accepted = False
    while True:
        response = await read(max(.01, deadline-time.monotonic()))
        print(response, flush=True)
        if response.startswith('ERR '):
            raise RuntimeError('Controller rejected the request')
        if kind in ('CAPS','STATUS','PIN'):
            return
        if kind=='STOP' and response.startswith('CANCEL '):
            continue
        if response=='OK '+kind and not accepted:
            accepted=True
            deadline=time.monotonic()+ (68 if kind=='SCAN' else 20)
        elif response=='DONE '+kind and (accepted or kind=='STOP'):
            return
        else:
            raise RuntimeError('Unexpected reply or cancelled playback')


async def usb(args, line):
    import serial
    with serial.Serial(usb_port(args.port),115200,timeout=5,write_timeout=3) as conn:
        conn.reset_input_buffer()
        async def send(msg):
            conn.write((msg+'\n').encode('ascii'))
        async def read(timeout):
            conn.timeout=timeout
            data=conn.readline()
            if not data.endswith(b'\n'):
                raise TimeoutError('USB reply timeout')
            return data.decode('ascii').strip()
        await exchange(send,read,args,line)


async def bluetooth(args,line):
    from bleak import BleakClient, BleakScanner
    devices = await BleakScanner.discover(timeout=4,return_adv=True,service_uuids=[SERVICE])
    matches = [d for d,adv in devices.values()
               if (adv.local_name==NAME or d.name==NAME)
               and (not args.address or d.address.lower()==args.address.lower())]
    if len(matches)!=1:
        raise RuntimeError(f'Found {len(matches)} {NAME} boards. Check power and BLE, or specify --address')
    queue=asyncio.Queue()
    buf=bytearray()
    def receive(_, chunk):
        buf.extend(chunk)
        while b'\n' in buf:
            msg,_,rest=buf.partition(b'\n')
            buf[:]=rest
            queue.put_nowait(msg.decode('ascii','replace').strip())
    async with BleakClient(matches[0],timeout=30,disconnected_callback=lambda _:queue.put_nowait(None)) as client:
        async def send(msg):
            data=(msg+'\n').encode('ascii')
            for pos in range(0,len(data),20):
                await asyncio.wait_for(client.write_gatt_char(RX,data[pos:pos+20],response=True),10)
        async def read(timeout):
            value=await asyncio.wait_for(queue.get(),timeout)
            if value is None:
                raise RuntimeError('BLE disconnected')
            return value
        await asyncio.wait_for(client.start_notify(TX,receive),90)
        await exchange(send,read,args,line)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command',choices=SIMPLE+CUSTOM)
    parser.add_argument('values',nargs='*',help='hex bytes, binary slots or alternating ON/OFF durations (us)')
    parser.add_argument('--slot',type=int,help='one HEX/BITS slot in us (default 128)')
    parser.add_argument('--repeat',type=int,help='exact frame count (default 1)')
    parser.add_argument('--usb',action='store_true')
    parser.add_argument('--port',help='USB serial port')
    parser.add_argument('--address',help='BLE address or macOS device UUID')
    parser.add_argument('--dry-run',action='store_true',help='only print the encoded line')
    args=parser.parse_intermixed_args()
    try:
        line=encode(args)
        if args.dry_run:
            print(line)
            return
        use_usb=args.usb or args.port or args.command=='pin'
        if use_usb and args.address:
            raise ValueError('Do not combine USB with --address')
        asyncio.run(usb(args,line) if use_usb else bluetooth(args,line))
    except KeyboardInterrupt:
        parser.exit(130,'Interrupted. Check STATUS before retrying.\n')
    except Exception as exc:
        parser.exit(1,f'{type(exc).__name__}: {exc}. No automatic retry.\n')


if __name__=='__main__':
    main()
