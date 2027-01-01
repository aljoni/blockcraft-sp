from pathlib import Path
import sys,zlib,struct
def u(x):return struct.pack('>I',x)
def part(k,b):return u(len(b))+k+b+u(zlib.crc32(k+b))
for name in sys.argv[1:]:
    buf=Path('build/'+name+'.rgb').read_bytes()
    assert len(buf)==115200
    d=b''.join(b'\x00'+buf[i:i+720] for i in range(0,len(buf),720))
    Path('gallery/'+name+'.png').write_bytes(b'\x89PNG\r\n\x1a\n'+part(b'IHDR',u(240)+u(160)+bytes([8,2,0,0,0]))+part(b'IDAT',zlib.compress(d))+part(b'IEND',b''))
