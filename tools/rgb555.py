"""Exact OpenSP export. No colour management or filtering."""
import struct,zlib
def part(k,b):
    return struct.pack('>I',len(b))+k+b+struct.pack('>I',zlib.crc32(k+b))

def expand(n):
    return (n<<3)|(n>>2)

lut=tuple(bytes((expand(c&31),expand((c>>5)&31),expand(c>>10))) for c in range(32768))

def rgb(raw):
    if len(raw)!=76800:raise ValueError('short image')
    return b''.join(map(lut.__getitem__,memoryview(raw).cast('H')))

def png(raw):
    data=rgb(raw)
    scan=b''.join(b'\0'+data[i:i+720] for i in range(0,len(data),720))
    return b'\x89PNG\r\n\x1a\n'+part(b'IHDR',struct.pack('>II5B',240,160,8,2,0,0,0))+part(b'IDAT',zlib.compress(scan,3))+part(b'IEND',b'')

if __name__=='__main__':
    from pathlib import Path
    import sys
    for name in sys.argv[1:]:
        path=Path(name)
        path.with_suffix('.png').write_bytes(png(path.read_bytes()))
