"""Optional regeneration of the original greyscale input survey."""
from pathlib import Path
import sys,struct,zlib
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root.parents[1]/"tools"))
from terrain import expression
def chunk(kind,data):
    return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data))
samples=expression((root/"ridges.terrain").read_text(),58741)
rows=b"".join(b"\0"+samples[j:j+256] for j in range(0,len(samples),256))
(root/"ridges.png").write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",256,256,8,0,0,0,0))+
                               chunk(b"IDAT",zlib.compress(rows,9))+chunk(b"IEND",b""))
