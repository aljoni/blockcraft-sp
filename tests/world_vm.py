"""Standalone OSVM2 compiler, registry, VM and event replay checks (no assets needed)."""
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'tools'))
import bytecode as bc
import modpack as mp
from ospc import compile_mod

work = root/'build/worldvm'
work.mkdir(parents=True, exist_ok=True)
os.environ["TMPDIR"] = str(work)
mask = (1 << 32)-1
def rejected(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError(f'{fn.__name__} accepted invalid fixture')

def script(name, body, capabilities=()):
    m = dict(id='test:'+name, name=name, api=2, type='script', version='0.3.0',
             description='Test script', author='OpenSP', capabilities=capabilities)
    (work/'manifest.json').write_text(json.dumps(m))
    (work/'init.lua').write_text(body)
    pack = compile_mod(work)
    assert compile_mod(work) == pack and mp.decode(pack)['api'] == 2
    return pack

queries = '''
local x=0 local y=0 local z=0 local block=0 local seed=0
local got=0 local high=0 local surf=0 local solid=false local wet=false
local submerged=false local item=0 local time=0 local calls=0
game.on("block_placed",function(e)
    x=e.x y=e.y z=e.z block=e.block
    seed=game.world.getSeed()
    got=game.world.getBlock(x,y,z)
    high=game.world.getHeight(x,z)
    surf=game.world.getSurface(x,z)
    solid=game.world.isSolid(x,y,z)
    wet=game.world.isWater(x,y,z)
    submerged=game.player.isUnderwater()
    item=game.player.selectedBlock()
    time=game.world.getTime()
    if e.block==game.blocks.clay then calls=calls+1 end
end)
'''
rng = '''
local roll = 0
local checksum = 0
local seed = 0
local seconds = 0
function draw()
    roll = game.math.random(100003)
    checksum = checksum * 3571 + roll
end
game.on("tick",draw)
game.on("second",function()
    seconds = seconds + 1
    draw()
end)
game.on("world_loaded",function()
    seed=game.world.getSeed()
    draw()
end)
'''
writer = '''
local runs=0
game.on("block_removed",function(e)
    game.world.setBlock(e.x, e.y, e.z, e.block)
    runs=runs+1
end)
'''
load = '''
local runs=0
game.on("tick",function()
    runs=runs+1
    game.world.setBlock(1023,12,1024,game.blocks.brick)
    game.world.removeBlock(1025,12,1024)
end)
'''
fault = '''
local draw = 0
game.on("tick",function()
    game.world.setBlock(1023,12,1024,game.blocks.stone)
    draw=game.math.random(game.world.getTime())
end)
'''
events = '''
local value=0
function hit(e)
    value=value*10+e.block
end
game.on("block_removed",hit)
game.on("sunset",function() value=value+100 end)
game.on("sunrise",function() value=value+200 end)
game.on("day_changed",function() value=value+300 end)
game.on("player_enter_water",function() value=value+400 end)
game.on("player_leave_water",function() value=value+500 end)
'''
rejected(script,'nocap',queries)
rejected(script,'nocap',writer,['read'])
rejected(script,'nocap',queries,['write'])
rejected(script,'nocap',queries,['read','read'])
rejected(script,'nocap',writer,['execute'])
rejected(script,'nocap',load.replace('runs=runs+1','game.world.removeBlock(1023,12,1024)'),['write'])
rejected(script,'invalid',queries.replace('e.x','e.unknown'),['read'])
rejected(script,'invalid',queries.replace('game.blocks.clay','game.blocks.unknown'),['read'])
rejected(script,'invalid','game.on("bad_event",function() end)')
rejected(script,'invalid',rng.replace('random(100003)','random(1,2)'))
rejected(script,'invalid',writer.replace('e.z, e.block','e.z, true'),['write'])
scripts = [script('reader',queries,['read']),script('writer',writer,['write']),
           script('rng',rng),script('fault',fault,['write']),script('events',events)]
for name in ('architect','terraform','tides','living-lights'):
    pack=compile_mod(root/'mods'/name)
    assert bc.verify(pack)['api']==2
    scripts.append(pack)
scripts.extend(script('busy'+str(i),load,['write']) for i in range(8))

# One binary file shared with the sanitizer process. Header CRC is repaired
# *after* changing the structure, making each rejection exercise deeper checks.
def alter(pack,offset,value):
    data=bytearray(pack)
    data[128+offset]=value
    struct.pack_into('<I',data,124,mp.checksum(data))
    return bytes(data)

malformed=[]
for pack in scripts:
    p=pack[128:]
    code=64+32*p[14]+4*(p[6]+p[7]+p[8]+p[11])
    count=int.from_bytes(p[12:14],'little')
    for n in range(len(pack)):
        rejected(bc.verify,pack[:n])
    changes=[(4,3),(5,1),(6,0),(7,33),(8,17),(9,17),(10,17),
             (12,255),(14,3),(15,65),(16,8),(26,4),(27,1),(28,p[28]^1),
             (30,1),(32,31),(32,32),(32,64),(31+len(p[32:64].rstrip(bytes(1))),32),
             (34,0),(63,1),(code-1,1),(code-2,65),
             (code,255),(code,bc.OPS.index('ADD')),(code+2*count-1,1)]
    if p[26]: changes.append((26,0))
    for j in range(code,code+2*count,2):
        op=bc.OPS[pack[128+j]]
        if op=='COORD': changes.append((j+1,3))
        if op in ('JZ','JMP','AFTER','EVERY'):
            changes.append((j+1,255))
            if op in ('JZ','JMP'): changes.append((j+1,0))
    for offset,val in changes:
        bad=alter(pack,offset,val)
        rejected(bc.verify,bad)
        malformed.append(bad)
    # Truncations with a consistent outer length, affecting both code and tables.
    for n in (32,64,len(p)-4):
        bad=bytearray(pack[:128+n])
        struct.pack_into('<I',bad,12,n)
        struct.pack_into('<I',bad,124,mp.checksum(bad))
        rejected(bc.verify,bad)
        malformed.append(bad)

with (work/'cases').open('wb') as out:
    def u(v): out.write(struct.pack('<I',v))
    for group in (scripts,malformed):
        u(len(group))
        for data in group:
            u(len(data))
            out.write(data)
    # Reference stream from the raw instruction words, independent of the C VM.
    payload=scripts[2][128:]
    start=64+sum(payload[i] for i in (6,7,8,11))*4
    count=int.from_bytes(payload[12:14],'little')
    for seed in (4217,0,mask,4217):
        u(seed)
        state=seed ^ 0x6d2b79f5
        for word, in struct.iter_unpack('<H',payload[start:start+2*count]):
            state=(state*33+word)&mask
        checksum=0
        for _ in range(720):
            state=(state*1664525+1013904223)&mask
            roll=state*100003//(1<<32)
            checksum=(checksum*3571+roll)&mask
            u(roll)
            u(checksum)
print(f'PASS Lua permissions and diagnostics, {len(scripts)} valid packs, '
      f'{len(malformed)} malformed packs with repaired CRC, {sum(map(len,scripts))} prefix cuts',flush=True)
subprocess.run(['clang','-std=c11','-O2','-g','-Wall','-Wextra','-Werror',
                '-fsanitize=address,undefined,bounds','-fno-sanitize-recover=all',
                '-fno-omit-frame-pointer','-Isrc','tests/world_vm.c','src/vm.c',
                'src/mods.c','-o',str(work/'test')],check=True,cwd=root)
subprocess.run([work/'test'],check=True,cwd=work)
