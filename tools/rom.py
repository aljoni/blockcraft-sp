"""ELF32 little-endian PT_LOAD LMA packer, cartridge header writer and independent checks."""
from pathlib import Path
import struct,sys,hashlib,zlib
# Fixed interoperability field per GBATEK and the public devkitPro gbafix header.
boot=bytes.fromhex("""
24ffae51699aa2213d84820a84e409ad11248b98c0817f21a352be199309ce20
10464a4af82731ec58c7e83382e3cebf85f4df94ce4b09c194568ac01372a7fc
9f844d73a3ca9a615897a327fc039876231dc7610304ae56bf38840040a70efd
ff52fe036f9530f197fbc08560d68025a963be03014e38e2f9a234ffbb3e0344
780090cb88113a9465c07c6387f03cafd625e48b380aac7221d4f807""")
def pack(elf):
    assert elf[:6]==b'\x7fELF\x01\x01' and struct.unpack_from('<H',elf,18)[0]==40
    start,off=struct.unpack_from('<II',elf,24)
    size,num=struct.unpack_from('<HH',elf,42)
    assert start==0x08000000
    rom=bytearray()
    for i in range(num):
        t,src,addr,lma,n,mem,flags,align=struct.unpack_from('<8I',elf,off+i*size)
        if t!=1: continue
        print('VMA %08x LMA %08x file %d memory %d'%(addr,lma,n,mem))
        if not n: continue
        pos=lma-start
        assert len(rom)<=pos and pos+n<=32*1024**2
        rom.extend(b'\xff'*(pos-len(rom))+elf[src:src+n])
    assert rom[4:192]==bytes(188)
    rom[4:160]=boot
    rom[160:179]=b'OPENSP      2OSP00\x96'
    rom[189]=(-25-sum(rom[160:189]))%256
    rom.extend(b'\xff'*((1<<max(15,(len(rom)-1).bit_length()))-len(rom)))
    return rom
def verify(r):
    assert r[:4]==bytes.fromhex('2e0000ea') and len(r)>=32768
    assert zlib.crc32(r[4:160])==0xd0beb55e
    assert r[160:179]==b'OPENSP      2OSP00\x96'
    assert r[192:196]==bytes.fromhex('04f08fe2')
    assert r[196:202]==bytes(6)
    assert r[179:189]==bytes(10) and r[190:192]==bytes(2)
    assert (sum(r[160:190])+0x19)&255==0 and len(r)&(len(r)-1)==0
    assert r.count(b'SRAM_V113')==1 and r.index(b'SRAM_V113')%4==0
    assert not any(k in r for k in (b'FLASH_V',b'FLASH512_V',b'FLASH1M_V',b'EEPROM_V'))
    print('ID 2OSP / SRAM_V113 offset %08x'%r.index(b'SRAM_V113'))
    print('header OK, complement %02x, %d bytes, SHA-256 %s'%(r[189],len(r),hashlib.sha256(r).hexdigest()))
if __name__=='__main__':
    target=Path(sys.argv[-1])
    if len(sys.argv)==4 and sys.argv[1]=="--loader":
        r=pack(Path(sys.argv[2]).read_bytes())
        if len(r)>393216:
            used=max(i for i,b in enumerate(r) if b!=255)+1
            if used>393216-48: sys.exit("oversized engine")
            del r[393216:]
        r.extend(b'\xff'*(393216-len(r)))
        if r[-48:]!=b'\xff'*48:
            sys.exit("engine exceeds the reserved cartridge area")
        r[-48:-32]=b"OpenSP/ROMBANK/3"
        r[-32:]=hashlib.sha256(r[:-32]).digest()
        r.extend(b'\xff'*655360)
        target.write_bytes(r)
    elif len(sys.argv)==3: target.write_bytes(pack(Path(sys.argv[1]).read_bytes()))
    verify(target.read_bytes())
