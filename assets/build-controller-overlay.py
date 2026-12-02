#!/usr/bin/env python3
"""Compile a code-drawn START+XYZ sprite into the atlas's unused last cell.
Only Python's standard library is needed; existing controls remain pixel-identical.
"""
import hashlib, math, pathlib, struct, sys, zlib
ORIGINAL = '810fb48f7390f67cd8e73424517797f778524592b6626712cd587b02f0f47590'
GENERATED = 'c23c70e5f01f025c5972cca4317c4ccf98c37593507eb344d4dfb5d22f3578cc'
def chunk(kind, data):
 return struct.pack('>I', len(data))+kind+data+struct.pack('>I', zlib.crc32(kind+data)&0xffffffff)
def build(data):
 assert data[:8] == b'\x89PNG\r\n\x1a\n'
 pos=8; compressed=b''; ihdr=None
 while pos<len(data):
  n=struct.unpack('>I',data[pos:pos+4])[0];kind=data[pos+4:pos+8];body=data[pos+8:pos+8+n];pos+=n+12
  if kind==b'IHDR': ihdr=body
  if kind==b'IDAT': compressed+=body
 assert struct.unpack('>IIBBBBB',ihdr)==(256,256,8,4,0,0,0)
 raw=zlib.decompress(compressed);rows=[];prev=bytearray(512)
 for y in range(256):
  f=raw[y*513]; row=bytearray(raw[y*513+1:y*513+513])
  for x in range(512):
   a=row[x-2] if x>=2 else 0;b=prev[x];c=prev[x-2] if x>=2 else 0
   p=a+b-c;pa=abs(p-a);pb=abs(p-b);pc=abs(p-c)
   predictor=(0,a,b,(a+b)//2,a if pa<=pb and pa<=pc else b if pb<=pc else c)[f]
   row[x]=(row[x]+predictor)&255
  rows.append(row);prev=row
 before=[bytes(r) for r in rows]
 # The last 64x64 cell is unused by every existing controller asset.
 for y in range(64):
  for x in range(64):
   d=math.hypot(x-31.5,y-31.5)
   alpha=255 if d<=29 else max(0,int((31-d)*127))
   gray=150 if 28<=d<=30 else int(34+18*(1-d/32))
   rows[192+y][(192+x)*2:(193+x)*2]=bytes((max(0,gray),alpha))
 font={
 'S':['11111','10000','10000','11111','00001','00001','11111'],
 'T':['11111','00100','00100','00100','00100','00100','00100'],
 'A':['01110','10001','10001','11111','10001','10001','10001'],
 'R':['11110','10001','10001','11110','10100','10010','10001'],
 'X':['10001','10001','01010','00100','01010','10001','10001'],
 'Y':['10001','10001','01010','00100','00100','00100','00100'],
 'Z':['11111','00001','00010','00100','01000','10000','11111'],
 '+':['00000','00100','00100','11111','00100','00100','00000']}
 def text(label,top):
  scale=1;left=192+(64-(len(label)*6-1))//2
  for i,ch in enumerate(label):
   for y,line in enumerate(font[ch]):
    for x,v in enumerate(line):
     if v=='1': rows[192+top+y][2*(left+i*6+x):2*(left+i*6+x)+2]=bytes((235,255))
 text('START',20);text('+XYZ',34)
 for y in range(256):
  limit=384 if y>=192 else 512
  assert rows[y][:limit]==before[y][:limit]
 payload=b''.join(b'\0'+bytes(r) for r in rows)
 return data[:8]+chunk(b'IHDR',ihdr)+chunk(b'IDAT',zlib.compress(payload,9))+chunk(b'IEND',b'')
if __name__=='__main__':
 target=pathlib.Path(sys.argv[1]);data=target.read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest==GENERATED: print('Controller combo sprite already compiled')
 else:
  assert digest==ORIGINAL, 'Unexpected upstream controller atlas'
  result=build(data)
  if GENERATED!='PENDING': assert hashlib.sha256(result).hexdigest()==GENERATED
  target.write_bytes(result)
  print('Controller combo sprite compiled:',hashlib.sha256(result).hexdigest())
