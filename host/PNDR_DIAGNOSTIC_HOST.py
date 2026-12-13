#!/usr/bin/env python3
"""PNDR v2 diagnostic host. It prepares experiments but never runs one by default."""
from __future__ import annotations
import argparse, csv, hashlib, json, struct, time
from pathlib import Path
import zlib

MAGIC=b'PNDR'; VERSION=2; PAGE=2048; OOB=128; PAGE_BYTES=2176
HELLO,READ_ID,GET_FEATURE,SET_FREQ=1,2,3,4
READ_PAGE,READ_WINDOW,LOAD_PAGE,CACHE_READ=0x10,0x11,0x12,0x13
FRAGMENTED,CONTINUOUS=0,1
def crc(x): return zlib.crc32(x)&0xffffffff
def request(cmd,seq,payload=b'',flags=0):
    h=struct.pack('<4sBBHII',MAGIC,VERSION,cmd,flags,seq,len(payload)); return h+payload+struct.pack('<I',crc(h+payload))
def parse_response(frame):
    if len(frame)<40: raise ValueError('response too short')
    magic,ver,cmd,flags,seq,page,n,hz=struct.unpack_from('<4sBBHIIII',frame,0)
    b0,c0,status=frame[24],frame[25],struct.unpack_from('<H',frame,26)[0]; load_id=struct.unpack_from('<I',frame,28)[0]; hc=struct.unpack_from('<I',frame,32)[0]
    if magic!=MAGIC or ver!=VERSION: raise ValueError('bad magic/version')
    if crc(frame[:32])!=hc: raise ValueError('bad header CRC')
    if len(frame)!=36+n+4: raise ValueError('bad response length')
    data=frame[36:36+n]
    if crc(data)!=struct.unpack_from('<I',frame,36+n)[0]: raise ValueError('bad data CRC')
    return {'cmd':cmd,'flags':flags,'seq':seq,'page':page,'length':n,'frequency_hz':hz,'b0':b0,'c0':c0,'status':status,'load_id':load_id,'data':data}
def split(data):
    if len(data)!=PAGE_BYTES: raise ValueError('expected 2176 bytes')
    return data[:PAGE],data[PAGE:]
def save_capture(out, r, label):
    out=Path(out); out.parent.mkdir(parents=True,exist_ok=True); data=r['data']; out.with_suffix('.main').write_bytes(data[:PAGE]); out.with_suffix('.oob').write_bytes(data[PAGE:]); meta={k:(v.hex() if isinstance(v,bytes) else v) for k,v in r.items() if k!='data'}; meta['label']=label; meta['main_sha256']=hashlib.sha256(data[:PAGE]).hexdigest(); meta['oob_sha256']=hashlib.sha256(data[PAGE:]).hexdigest(); out.with_suffix('.json').write_text(json.dumps(meta,indent=2),encoding='utf-8'); return meta
class Client:
    def __init__(self,ser): self.ser=ser; self.seq=0
    def tx(self,cmd,payload=b'',timeout=3):
        self.seq+=1; self.ser.write(request(cmd,self.seq,payload)); self.ser.flush(); self.ser.timeout=timeout; h=self.ser.read(36)
        if len(h)!=36: raise TimeoutError('PNDR diagnostic response header timeout')
        n=struct.unpack_from('<I',h,16)[0]; tail=self.ser.read(n+4)
        if len(tail)!=n+4: raise TimeoutError('PNDR diagnostic payload timeout')
        r=parse_response(h+tail)
        if r['seq']!=self.seq: raise ValueError('sequence mismatch')
        return r
    def set_freq(self,hz): return self.tx(SET_FREQ,struct.pack('<I',hz))
    def load(self,page,raw_ecc=False): return self.tx(LOAD_PAGE,struct.pack('<IB',page,int(raw_ecc)))
    def cache(self,load_id,col,n,engine): return self.tx(CACHE_READ,struct.pack('<IHHB',load_id,col,n,engine))
    def page(self,page,engine,raw_ecc=False): return self.tx(READ_PAGE,struct.pack('<IBB',page,engine,int(raw_ecc)))
def experiment_a(client,out,page=19477,hz=500000):
    client.set_freq(hz); load=client.load(page); rows=[]
    for engine,name in ((FRAGMENTED,'A'),(CONTINUOUS,'B')):
        for rep in range(1,4): rows.append(save_capture(Path(out)/f'expA_motor{name}_r{rep}',client.cache(load['load_id'],0,PAGE_BYTES,engine),f'expA-{name}-{rep}'))
    return rows
def experiment_b(client,out,page=19477,hz=500000):
    client.set_freq(hz); rows=[]
    for engine,name in ((FRAGMENTED,'A'),(CONTINUOUS,'B')):
        for rep in range(1,4):
            load=client.load(page); rows.append(save_capture(Path(out)/f'expB_motor{name}_r{rep}',client.cache(load['load_id'],0,PAGE_BYTES,engine),f'expB-{name}-{rep}'))
    return rows
def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--port',required=True); ap.add_argument('--baud',type=int,default=115200); ap.add_argument('--out',type=Path,default=Path('analysis/phase3q')); sub=ap.add_subparsers(dest='op',required=True)
    sub.add_parser('experiment-a'); sub.add_parser('experiment-b'); q=sub.add_parser('column-test'); q.add_argument('--page',type=int,default=19477)
    args=ap.parse_args(); import serial
    with serial.Serial(args.port,args.baud,timeout=3,write_timeout=3) as ser:
        c=Client(ser)
        if args.op=='experiment-a': experiment_a(c,args.out)
        elif args.op=='experiment-b': experiment_b(c,args.out)
        else:
            c.set_freq(500000); load=c.load(args.page); rows=[]
            for col,n in ((0,256),(128,256),(256,256),(1024,256),(1920,256),(2048,128)):
                for engine,name in ((FRAGMENTED,'A'),(CONTINUOUS,'B')):
                    r=c.cache(load['load_id'],col,n,engine); rows.append({'page':args.page,'column':col,'length':n,'engine':name,'load_id':r['load_id'],'sha256':hashlib.sha256(r['data']).hexdigest()})
            args.out.mkdir(parents=True,exist_ok=True); (args.out/'column-test.json').write_text(json.dumps(rows,indent=2),encoding='utf-8'); print(json.dumps(rows,indent=2))
if __name__=='__main__': main()
