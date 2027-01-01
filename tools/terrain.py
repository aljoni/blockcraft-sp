#!/usr/bin/env python3
"""Compile OSHM landscapes for OpenSP 0.3. No user source is executed."""
import argparse
import ast
import functools
import hashlib
import math
from pathlib import Path
import re
import struct
import sys
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
import modpack as mp
from modpack import require

SIZE = 256
MATERIALS = ("air grass loam stone sand water cedar leaves planks brick snow "
             "lantern bloom clay pine basalt").split()
EDGES = ["clamp", "wrap", "ocean"]
DEFAULTS = dict(boundary="ocean", seaLevel=5, surface="grass", rock="stone",
                water=True, trees=55, caves=True, seed=4217, cliff=15, snow=19,
                beach=2, soil="loam", originX=128, originZ=128, scale=20,
                offset=1, smoothing=0, terrace=1)


def integer(v, low, high, name):
    require(type(v) is int and low <= v <= high, f"{name} must be an integer in {low}..{high}")
    return v


def material(v):
    require(v in MATERIALS and v not in ("air", "water"), "expected a solid material name")
    return MATERIALS.index(v)


def read(folder, name, limit):
    require(type(name) is str and re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_.-]{0,62}", name),
            "expected a simple filename without directories")
    path = Path(folder)/name
    require(not path.is_symlink() and path.is_file(), f"{path}: expected a regular local file")
    return mp.read(path, limit)


def neighbours(a,b,c):
    # Paeth, with PNG's required tie-breaking order.
    p = a+b-c
    da,db,dc = abs(p-a),abs(p-b),abs(p-c)
    return a if da <= db and da <= dc else b if db <= dc else c


def png(data):
    require(data[:8] == b"\x89PNG\r\n\x1a\n", "invalid PNG magic")
    pos, compressed, w, h = 8, bytearray(), 0, 0
    while True:
        require(pos+12 <= len(data), "truncated PNG")
        n, kind = struct.unpack_from(">I4s",data,pos)
        pos += 8
        require(pos+n+4 <= len(data), "truncated PNG chunk")
        content = data[pos:pos+n]
        require(zlib.crc32(content,zlib.crc32(kind)) == struct.unpack_from(">I",data,pos+n)[0],
                "PNG chunk checksum mismatch")
        pos += n+4
        if not w:
            require(kind == b"IHDR" and n==13 and content[8:]==bytes([8,0,0,0,0]),
                    "expected non-interlaced 8-bit greyscale PNG")
            w,h = struct.unpack_from(">II",content)
            require(0<w<=1024 and 0<h<=1024, "PNG dimensions must be 1..1024")
        elif kind == b"IDAT":
            compressed.extend(content)
        elif kind == b"IEND":
            require(not n and pos == len(data), "invalid PNG end marker")
            break
        else:
            require(kind[0]&32, "unsupported PNG chunk")
    expected = (w+1)*h
    z = zlib.decompressobj()
    raw = z.decompress(compressed,expected+1)
    require(z.eof and not z.unused_data and len(raw)==expected, "bad or oversized PNG image data")
    pixels = bytearray(w*h)
    for j in range(h):
        i = j*(w+1)
        mode = raw[i]
        require(mode<=4,"invalid PNG row filter")
        for x in range(w):
            k = j*w+x
            a = pixels[k-1] if x else 0
            b = pixels[k-w] if j else 0
            c = pixels[k-w-1] if x and j else 0
            add = 0 if mode==0 else a if mode==1 else b if mode==2 else (a+b)//2 if mode==3 else neighbours(a,b,c)
            pixels[k]=(raw[i+x+1]+add)&255
    return w,h,pixels


@functools.lru_cache(maxsize=4096)
def lattice(seed,x,z):
    n = (seed+0x9e3779b9*x+0x632be5ab*z)&0xffffffff
    n = ((n^(n>>16))*0x7feb352d)&0xffffffff
    n = ((n^(n>>15))*0x846ca68b)&0xffffffff
    return (n>>24)-128


def noise(seed,x,z,scale):
    integer(scale,1,256,"noise period")
    u,s = divmod(x,scale)
    v,t = divmod(z,scale)
    a = (scale-s)*lattice(seed,u,v)+s*lattice(seed,u+1,v)
    b = (scale-s)*lattice(seed,u,v+1)+s*lattice(seed,u+1,v+1)
    return (a*(scale-t)+b*t)//(scale*scale)


def expression(text,seed):
    """Small straight-line integer grammar. AST allowlist, no eval/exec."""
    names = {"x":0,"z":1}
    ops = {ast.Add:lambda a,b:a+b,ast.Mult:lambda a,b:a*b,
           ast.Sub:lambda a,b:a-b,ast.FloorDiv:lambda a,b:a//b}
    funcs = {"abs":(1,abs),"min":(2,min),"max":(2,max),
             "radius":(2,lambda x,z:math.isqrt(x*x+z*z)),
             "noise":(3,lambda x,z,s:noise(seed,x,z,s))}
    plan = []
    def bind(node,depth=0):
        require(depth<16 and len(plan)<128,"formula exceeds depth 16 or 128 operations")
        if isinstance(node,ast.Name) and node.id in names:
            return names[node.id]
        if isinstance(node,ast.Constant):
            n=integer(node.value,0,65535,"literal")
            plan.append((None,n))
        elif isinstance(node,ast.UnaryOp) and isinstance(node.op,ast.USub):
            plan.append((lambda a:-a,(bind(node.operand,depth+1),)))
        elif isinstance(node,ast.BinOp) and type(node.op) in ops:
            plan.append((ops[type(node.op)],(bind(node.left,depth+1),bind(node.right,depth+1))))
        elif isinstance(node,ast.Call) and isinstance(node.func,ast.Name) and node.func.id in funcs:
            arity,call=funcs[node.func.id]
            require(not node.keywords and len(node.args)==arity,"wrong formula arguments")
            plan.append((call,tuple(bind(k,depth+1) for k in node.args)))
        else:
            raise ValueError("unsupported formula expression or unknown name")
        return len(plan)+1
    output = None
    for line,raw in enumerate(text.splitlines(),1):
        source=raw.split("--",1)[0].strip()
        if not source: continue
        require(output is None,"expression after return")
        stmt=re.fullmatch(r"(?:local\s+([a-z][a-z0-9_]*)\s*=|return\s+)\s*(.+)",source)
        require(stmt,f"line {line}: expected local or return")
        key,rhs=stmt.groups()
        require(key not in names and len(names)<32,f"line {line}: duplicate or excess name")
        try:
            index=bind(ast.parse(rhs,mode="eval").body)
        except (ValueError,SyntaxError,RecursionError) as e:
            raise ValueError(f"line {line}: invalid expression ({e})") from None
        if key: names[key]=index
        else: output=index
    require(output is not None and len(plan)<=128,"need final return and at most 128 operations")
    samples=bytearray()
    for z in range(-128,128):
        for x in range(-128,128):
            values=[x,z]
            for fun,args in plan:
                if fun is None: val=args
                elif len(args)==1: val=fun(values[args[0]])
                elif len(args)==2:
                    try: val=fun(values[args[0]],values[args[1]])
                    except ZeroDivisionError: raise ValueError(f"division by zero at ({x},{z})") from None
                else: val=fun(values[args[0]],values[args[1]],values[args[2]])
                require(-(1<<31)<=val<(1<<31),"formula overflow")
                values.append(val)
            samples.append(max(0,min(255,values[output])))
    return samples


def samples(folder,config):
    source=config.get("source")
    raw=read(folder,source,2**21)
    if source.endswith(".raw"):
        w,h=[integer(config.get(key),1,1024,key) for key in ("width","height")]
        require(len(raw)==w*h,"raw dimensions do not match bytes")
    elif source.endswith(".png"):
        w,h,raw=png(raw)
    elif source.endswith(".terrain"):
        require(len(raw)<=2048,"terrain expression exceeds 2048 bytes")
        return expression(raw.decode("ascii"),config["seed"])
    else:
        raise ValueError("expected .png, .raw or .terrain source")
    if (w,h)==(256,256): return raw
    result=bytearray()
    for j in range(256):
        z,t=divmod((h-1)*j,255)
        z1=min(h-1,z+1)
        for i in range(256):
            x,s=divmod((w-1)*i,255)
            x1=min(w-1,x+1)
            a=raw[w*z+x]*(255-s)+raw[w*z+x1]*s
            b=raw[w*z1+x]*(255-s)+raw[w*z1+x1]*s
            result.append((a*(255-t)+b*t+32512)//65025)
    return result


def field(folder,c):
    scale=integer(c["scale"],1,64,"scale")
    offset=integer(c["offset"],-64,64,"offset")
    step=integer(c["terrace"],1,8,"terrace")
    pixels=samples(folder,c)
    for _ in range(integer(c["smoothing"],0,4,"smoothing")):
        tmp=bytearray(65536)
        for i,p in enumerate(pixels):
            a=i-1 if i%256 else i
            b=i+1 if i%256!=255 else i
            u=i-256 if i>=256 else i
            d=i+256 if i<65280 else i
            tmp[i]=(4*p+pixels[a]+pixels[b]+pixels[u]+pixels[d]+4)//8
        pixels=tmp
    return bytes(max(1,min(21,offset+((p*scale+127)//255//step)*step)) for p in pixels)


def five(data):
    out=bytearray()
    for i in range(0,len(data),8):
        word=sum(v<<(5*j) for j,v in enumerate(data[i:i+8]))
        out.extend(word.to_bytes(5,"little"))
    return out


def header(m,n):
    require(m.keys()==mp.FIELDS and m["type"]=="terrain" and type(m["api"]) is int and m["api"]==3,
            "expected api 3 terrain manifest")
    ver=mp.check(dict(m,api=1,type="palette"))
    strings=[m[k].encode("ascii") for k in ("id","name","author")]
    return mp.HEADER.pack(b"OSPK",1,128,3,3,n,0,0,*ver,*strings,0)


def verify(data):
    require(len(data)==128+64+40960,"wrong terrain pack length")
    a=mp.HEADER.unpack_from(data)
    m=dict(api=3,type="terrain",version=".".join(map(str,a[8:11])))
    for k,value in zip(("id","name","author"),a[11:14]):
        m[k]=value.rstrip(b"\0").decode("ascii")
    p=data[128:]
    require(header(m,len(p))[:124]==data[:124] and mp.checksum(data)==a[-1],"bad terrain header or CRC")
    require(p[:5]==b"OSHM\1" and p[5]<=2 and p[6]<=20 and p[9]<=1 and p[10]<=100 and
            p[11]<=1 and p[16]<=22 and p[17]<=22 and p[18]<=2 and not any(p[22:24]),
            "invalid terrain metadata")
    require(all(0<v<16 and v!=5 for v in (p[7],p[8],p[19])),"invalid terrain materials")
    desc=p[24:56].rstrip(b"\0").decode("ascii")
    require(1<=len(desc)<=31 and desc.strip()==desc and mp.LABEL.fullmatch(desc)
            and not any(p[56:64]),"invalid terrain description")
    return m


def compile_pack(folder):
    folder=Path(folder)
    for f in ("manifest.json","terrain.json"): read(folder,f,4096)
    m=mp.source(folder/"manifest.json",4096)
    h=header(m,41024)
    c=mp.source(folder/"terrain.json",4096)
    require(set(c)<=set(DEFAULTS)|{"description","source","width","height"},"unknown terrain key")
    c={**DEFAULTS,**c}
    require(type(c.get("description")) is str and 1<=len(c["description"])<=31,"expected short description")
    require(c["boundary"] in EDGES and type(c["water"]) is bool and type(c["caves"]) is bool,
            "invalid edge, water or caves setting")
    for key,limit in [("seaLevel",20),("trees",100),("seed",2**32-1),("cliff",22),
                      ("snow",22),("beach",2),("originX",255),("originZ",255)]:
        integer(c[key],0,limit,key)
    meta=struct.pack("<4s8BI6B2x32s8x",b"OSHM",1,EDGES.index(c["boundary"]),c["seaLevel"],
                     material(c["surface"]),material(c["rock"]),c["water"],c["trees"],c["caves"],
                     c["seed"],c["cliff"],c["snow"],c["beach"],material(c["soil"]),
                     c["originX"],c["originZ"],c["description"].encode("ascii"))
    data=bytearray(h+meta)+five(field(folder,c))
    struct.pack_into("<I",data,124,mp.checksum(data))
    verify(data)
    return bytes(data)


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("operation",choices=["compile"])
    cli.add_argument("folder")
    cli.add_argument("-o","--output",required=True)
    cli.add_argument("--force",action="store_true")
    args=cli.parse_args()
    try:
        pack=compile_pack(args.folder)
        mp.write(args.output,pack,[],args.force,".ospk")
        print(verify(pack)["id"],"256x256 five-bit height field,",len(pack),"bytes",hashlib.sha256(pack).hexdigest())
    except (OSError,ValueError,zlib.error) as e:
        cli.error(f"{args.folder}: {e}")


if __name__=="__main__":
    main()
