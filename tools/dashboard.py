"""Assemble a standalone local review desk from production records, without rendering images."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import struct
import tempfile
from urllib.parse import quote


def _load(path):
    return json.loads(path.read_text(encoding="utf-8"))


def _read(root, output):
    base = Path(root).resolve(strict=True)
    parent = Path(output).resolve().parent

    def relative(asset):
        return quote(os.path.relpath(asset, parent), safe="/-._~")

    t = _load(base / "timing.json")
    if not t["frames"] or not t["shots"] or len(t["fps"]) != 2 or min(t["fps"]) <= 0:
        raise ValueError("timing.json must specify frames, shots and positive rational fps")
    data = dict(clock=t, queues=[], timestamp=datetime.now(timezone.utc).isoformat(timespec="seconds"),
                timeline=relative(base / "timing.json"), warnings=[],
                films=[dict(name=p.stem, url=relative(p)) for p in sorted(base.glob("*.mp4"))
                       if not p.is_symlink()])
    # A snapshot may coincide with an interrupted run. Only list a frame
    # as inspectable when the record and its matching PNG are both present.
    for directory in sorted(base.iterdir()):
        if not directory.is_dir() or directory.is_symlink() or directory.name.startswith("."):
            continue
        bank = directory / "queue.json"
        if not bank.is_file():
            continue
        try:
            state = _load(bank)
            queue = {k: state.get(k) for k in ("preset", "frames", "done", "failed", "active",
                         "workers", "elapsed", "throughput", "eta", "paused", "errors",
                         "rom_sha256", "utilization")}
            if not isinstance(queue["frames"], list):
                raise ValueError("frame list missing")
            if not all(isinstance(f, int) and 0 <= f < t["frames"] for f in queue["frames"]):
                raise ValueError("invalid frame number")
        except (OSError, ValueError, TypeError) as exc:
            data["warnings"].append(f"{directory.name} · {exc}")
            continue
        queue.update(name=directory.name, link=relative(bank), files={})
        data["queues"].append(queue)
        for n in queue["frames"]:
            record = directory / f"{n:05}.json"
            if n in (queue["active"] or []) or str(n) in (queue["errors"] or {}):
                continue
            if not record.is_file():
                continue
            try:
                m = _load(record)
                if m.get("frame") != n or m.get("preset") != queue["preset"]:
                    raise ValueError("mismatched frame or preset")
                if queue["rom_sha256"] and queue["rom_sha256"] != m.get("rom_sha256"):
                    raise ValueError("frame from a different cartridge")
                image = record.with_suffix(".png")
                with image.open("rb") as fp:
                    png = fp.read(24)
                    if m.get("png_sha256") and hashlib.sha256(png + fp.read()).hexdigest() != m["png_sha256"]:
                        raise ValueError("PNG checksum mismatch")
                if not png.startswith(b"\x89PNG\r\n\x1a\n") or png[12:16] != b"IHDR" or \
                        png[16:24] != struct.pack(">II", 240, 160):
                    raise ValueError("expected a native 240 × 160 PNG")
                item = {k: m.get(k) for k in ("tick", "samples", "verified", "world_state_sha256",
                        "framebuffer_sha256", "timeline_sha256", "rom_sha256", "emulated_cycles",
                        "render_seconds", "edits", "shot", "image_id", "state_id", "print_id")}
                item["verified"] = item["verified"] is True
                item.update(frame=n, png=relative(image), meta=relative(record), modified=(m.get("finished_ns") or image.stat().st_mtime_ns) // 10**6)
                snapshot = record.with_suffix(".state")
                if snapshot.is_file():
                    item["state"] = relative(snapshot)
                for ext in (".rgb555", ".raw", ".bin", ".bgr555"):
                    raw = record.with_suffix(ext)
                    if raw.is_file():
                        item["raw"] = relative(raw)
                        break
                queue["files"][n] = item
            except (OSError, ValueError, TypeError, AttributeError) as exc:
                data["warnings"].append(f"{directory.name} / {n:05} · {exc}")
    return data


def write(root, out):
    dest = Path(out)
    dest.parent.mkdir(parents=True, exist_ok=True)
    data = _read(root, dest)
    payload = json.dumps(data, separators=(",", ":"), ensure_ascii=True, allow_nan=False)
    payload = payload.replace("<", r"\u003c")
    tmp = None
    try:
        with tempfile.NamedTemporaryFile("w", encoding="utf-8", dir=dest.parent, delete=False) as f:
            tmp = Path(f.name)
            f.write(PAGE.replace("%%DATA%%", payload))
        tmp.replace(dest)
    finally:
        if tmp and tmp.exists():
            tmp.unlink()
    return sum(len(q["files"]) for q in data["queues"])


PAGE = r'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<title>OpenSP · Cinema</title>
<style>
:root{--bg:#0e1014;--plate:#171a20;--rule:#31353e;--soft:#aaaebb;--text:#f0f0ed;--gold:#ffb46a;--mint:#98dfc8;--bad:#ff9894;--mono:ui-monospace,"SF Mono",Menlo,Consolas,monospace}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:14px/1.48 system-ui,-apple-system,sans-serif;font-variant-numeric:tabular-nums}
.wrap{width:min(1510px,94%);margin:auto}a{color:var(--gold);text-underline-offset:4px;text-decoration-thickness:1px}
.flex,.row,header,.logo,nav,.strip,.tools,.controls,.rail,.tab,#pairs{display:flex;align-items:center}
.flex,.tools,.controls,.rail,#pairs{gap:9px;flex-wrap:wrap}.row,header{gap:12px;justify-content:space-between;flex-wrap:wrap}
header{padding:15px 0;border-bottom:1px solid var(--rule)}.logo{gap:11px;font-weight:740;font-size:18px;letter-spacing:-.7px}
.logo svg{color:var(--gold);width:31px}.logo span{font-weight:390;color:var(--soft)}.logo i{font-style:normal;color:#565b6a;padding:0 2px}
button,select,input{font:inherit;color:inherit;accent-color:var(--gold)}button,select{cursor:pointer;border:1px solid var(--rule);border-radius:6px;padding:7px 11px;background:#1b1e25;font-size:13px;font-weight:540}
select{max-width:100%;color:var(--text)}button:hover,select:hover{background:#252930;border-color:#696d76}button:disabled{opacity:.4;cursor:default}
button[aria-pressed=true]{background:#3c2c20;color:#ffbf7f;border-color:#674b33}button:focus-visible,input:focus-visible,select:focus-visible,a:focus-visible{outline:2px solid var(--mint);outline-offset:3px}
nav{gap:4px}nav button,nav button[aria-pressed=true]{background:none;border:0;padding:7px 14px;color:var(--soft)}
nav button[aria-pressed=true]{color:var(--text);background:#282b34}
small,.micro,.status,.data,code,time,.chip{font:500 11px/1.45 var(--mono);letter-spacing:.06em}small,.micro,.status,.chip{text-transform:uppercase}
small,.soft,.micro,time,.hint{color:var(--soft)}.hint{font-size:12px}.data,code{font-size:12px;letter-spacing:0}
.gold{color:var(--gold)}.status{display:inline-flex;gap:8px;align-items:center}.status:before{content:"";width:6px;height:6px;background:currentColor;border-radius:50%}
.ok{color:var(--mint)}.bad{color:var(--bad)}.intro{margin:25px 0 20px;align-items:flex-end}
h1,h2,h3,p{margin:0}h1{font:normal clamp(32px,4.1vw,54px)/1.12 Georgia,serif;letter-spacing:-.036em}h2{font-size:16px;letter-spacing:-.02em}h3{font-size:14px}.intro .micro{display:block;margin-bottom:5px;letter-spacing:.13em}
#stamp{font:480 clamp(21px,2vw,31px)/1.2 var(--mono);letter-spacing:-.035em;text-align:right;color:var(--gold)}
.workspace{display:grid;grid-template-columns:minmax(0,1fr) minmax(310px,26%);gap:18px;align-items:start}
.plate{border-radius:10px;border:1px solid var(--rule);background:var(--plate);overflow:hidden}
.pad{padding:16px 18px}.pad+.pad,.rule{border-top:1px solid var(--rule)}#main{min-width:0}
.tools{justify-content:space-between;gap:8px;padding:11px 14px}.tools .micro{font-size:10px}
#photoWell{background:#08090b;display:flex;overflow:auto;padding:8px 0;min-height:220px;max-height:max(515px,73vh);border-block:1px solid #24272d}
#photo{position:relative;margin:auto;flex-shrink:0;isolation:isolate;background:#111;--cut:50%}
#photo img,#drag{position:absolute;inset:0;margin:0;width:100%;height:100%;display:block;image-rendering:pixelated}
#fore{clip-path:inset(0 calc(100% - var(--cut)) 0 0)}#drag{cursor:ew-resize;opacity:0;touch-action:pan-y}#photo:focus-within{outline:2px solid var(--gold)}
#split{position:absolute;top:0;bottom:0;left:var(--cut);width:1px;background:#fff;box-shadow:0 0 0 1px #1114;pointer-events:none}
#split:after{position:absolute;top:50%;left:0;content:"‹  ›";white-space:pre;transform:translate(-50%,-50%);background:#12151bd9;border:1px solid white;border-radius:50%;width:27px;height:27px;text-align:center;font:500 15px/24px system-ui}
#empty{margin:auto;color:var(--soft);padding:22px}#inspector{display:grid;gap:14px;min-width:0}
#summary{background:#191c22}.number{font-size:26px;letter-spacing:-.05em;line-height:1.1}.number small{font-size:11px}
.metrics{display:grid;grid-template-columns:1fr 1fr;gap:13px;margin-top:15px}.metric strong{display:block;font:530 17px/1.4 var(--mono);letter-spacing:-.04em}
.meter{height:5px;border-radius:8px;overflow:hidden;background:#353944;margin:12px 0 9px;display:flex}.meter span{background:var(--mint);height:100%;display:block}
#latest{display:flex;align-items:center;gap:14px;text-align:left;width:100%;background:transparent;border:0;padding:14px 16px}
#latest img{width:108px;height:72px;border-radius:4px;object-fit:contain}.stack{display:grid;gap:5px;min-width:0}
#latest:hover{background:#252930}#latest b,.link{color:var(--text)}.rail{gap:14px}#record{overflow-wrap:anywhere}.fact{display:flex;justify-content:space-between;gap:5px;margin:7px 0}
#record details{padding-top:11px;border-top:1px solid var(--rule);margin-top:13px}summary{cursor:pointer;font-size:13px}
#help{font-size:13px;margin-top:12px}#help>summary{color:var(--soft);padding:2px 0}#help[open]{padding:12px 16px;background:var(--plate);border-radius:8px}#help p{max-width:89ch;color:var(--soft);margin-top:7px}#help b{color:var(--text)}
#films a{font-size:12px;display:inline-block;padding:6px 9px;border-radius:6px;border:1px solid var(--rule);color:var(--text);text-decoration:none}
#films a:hover{color:var(--gold);border-color:var(--gold)}details code{display:block;margin:2px 0 10px;font-size:11px}
.rail a{font-size:12px}.tools button,.tools select{padding:6px 9px}.bunch{display:flex;gap:3px;align-items:center}.bunch button{min-width:30px}
#fno{width:7.6em;background:#11141a;border:1px solid var(--rule);border-radius:5px;padding:7px;text-align:center;font:13px var(--mono);letter-spacing:.06em}
#readout{padding:10px 14px}.shotName{font-size:14px;font-weight:550}.transport{border-top:1px solid var(--rule);padding:15px 16px 10px}
#track{height:27px;display:flex;gap:2px;position:relative;margin:14px 0 7px}#track button{height:24px;min-width:0;padding:0;background:#343844;border:0;border-radius:3px;font:10px var(--mono);color:#d2d5de;overflow:hidden;white-space:nowrap}
#track button:nth-child(even){background:#444a57}#track button[aria-pressed=true]{background:#7c502f;color:#ffe1c2}
#track button:hover{background:#586476}#track b{position:absolute;height:35px;top:-6px;width:2px;background:#ffcc96;pointer-events:none}
#track i{position:absolute;top:-8px;width:6px;height:6px;transform:translateX(-3px) rotate(45deg);background:var(--mint);pointer-events:none}
#scrub{display:block;width:100%;height:14px;cursor:ew-resize;margin:0}#shot{max-width:min(100%,330px)}
.strip{gap:7px;overflow:auto;align-items:flex-start;padding:12px 0 4px}.strip button{display:grid;text-align:left;gap:5px;flex:1 0 76px;min-width:0;max-width:165px;padding:4px;border-radius:5px;background:#111318}
.strip img{width:100%;aspect-ratio:3/2;display:block;border-radius:2px}.strip code{font-size:10px;padding:1px}
.strip button[aria-pressed=true]{border-color:var(--gold)}#pairs{margin:16px 0;gap:8px}.chip{padding:5px 8px;font-size:10px}
#shots{display:grid;grid-template-columns:repeat(auto-fill,minmax(232px,1fr));gap:15px}
#shots button{display:grid;text-align:left;gap:6px;padding:11px}#shots img,.placeholder{width:100%;aspect-ratio:3/2;display:block;border-radius:4px;background:#101216}
#shots b{font-size:15px}#shots .row{gap:6px}.sheet{display:grid;gap:14px}
#bankTable{margin:13px 0 20px}.scroll{overflow:auto}table{border-collapse:collapse;width:100%;text-align:left;white-space:nowrap}
td,th{padding:12px 16px;font:12px var(--mono)}th{color:var(--soft);font-size:11px;text-transform:uppercase;background:#1d2128}
td{border-top:1px solid var(--rule)}td:first-child{font:14px system-ui}td button{font:inherit;padding:5px 9px}
tbody tr:hover{background:#20252c}.listBar{margin:14px 0}.listBar select{max-width:180px}
#errors{padding:10px 14px;margin:15px 0;background:#341e22;overflow-wrap:anywhere}
footer{margin-top:28px;border-top:1px solid var(--rule);padding:19px 0 36px;color:var(--soft);font-size:12px}
#watch{cursor:pointer}#watch input{vertical-align:middle}
[hidden]{display:none!important}
@media(max-width:990px){.workspace{grid-template-columns:1fr}#inspector{grid-template-columns:repeat(auto-fit,minmax(270px,1fr))}.intro{margin:20px 0}#photoWell{padding:8px 0}.pad{padding:15px}}
@media(max-width:740px){header nav{order:3;flex-basis:100%}nav button{padding:8px 11px}.intro{align-items:start}.intro .row{gap:7px}#stamp{text-align:left}.tools{padding:10px}.tools .micro{display:none}.transport{padding:13px 10px}#photoWell{min-height:190px}.wrap{width:94%}.strip button{min-width:82px}.shotName{width:100%}#readout{padding:10px}.logo{font-size:16px}.intro .micro{font-size:10px}}
</style>
</head>
<body>
<div class="wrap">
<header>
 <div class="logo"><svg viewBox="0 0 32 28" aria-hidden="true"><g stroke="currentColor" stroke-width="2.2" fill="none" stroke-linejoin="round"><path d="m16 2 13 7-13 7L3 9zM3 14l13 7 13-7M3 19l13 7 13-7"/></g></svg>OpenSP <i>/</i> <span>Cinema</span></div>
 <nav aria-label="Production views"><button id="reviewTab">Viewer</button><button id="boardTab">Shots</button><button id="queueTab">Render queue</button></nav>
 <span id="badge" class="status"></span>
</header>
<div class="intro row"><div><span class="micro gold">Frame review &nbsp; / &nbsp; 240 × 160 &nbsp; / &nbsp; GBA</span><h1 id="title"></h1></div>
<div><div id="stamp"></div><div class="micro" id="duration"></div></div></div>
<div class="row" style="margin:-8px 0 12px"><div id="films" class="rail"></div>
<details id="help"><summary>Viewer and cartridge controls</summary>
<p><b>Explore</b> with ← and → or enter a frame number. The timeline snaps to available captures. Green diamonds mark cues. Click a shot to see its first capture. Fit uses whole-number magnification. Choose 1× for the native image.</p>
<p><b>Compare</b> with the presets available for the selected frame. Click a matched frame below the viewer, drag the divider or use its arrow keys. Only records with the same tick and simulation digest are paired.</p>
<p><b>Reproduce</b> on the Cinema ROM. Press Select at the title. Use Start to advance shots, Select to change digit, Up and Down to adjust its value, then L or R to choose quality. A renders and B cancels. On a finished frame, Select reveals the state and RGB checksums. Compare with the codes in the frame panel.</p>
<p><b>Monitor</b> in Render queue. Each queue tracks one run, so the same frame can appear at several presets. Capture counts describe the requested runs only. The desk reads a local snapshot. Refresh after the scheduler rewrites it.</p>
</details></div>
<details id="errors" hidden><summary id="warnings"></summary><div id="issues"></div></details>
<section id="review">
<div class="workspace">
 <main id="main">
  <div class="plate">
   <div class="tools">
    <div class="flex"><label class="micro" for="take">View</label><select id="take" aria-label="Primary capture"></select><label class="micro" for="pair">Compare</label><select id="pair" aria-label="Matched capture"></select></div>
    <div class="bunch" id="zoom" aria-label="Magnification"></div>
   </div>
   <div id="photoWell"><div id="photo"><img id="back" alt=""><img id="fore" alt=""><b id="split"></b><input id="drag" type="range" min="0" max="1000" value="520" aria-label="Reveal primary capture"></div>
    <p id="empty" hidden>No capture for this frame yet.</p></div>
   <div class="row" id="readout">
    <div class="flex"><span id="plateA" class="micro gold"></span><span id="plateB" class="micro ok"></span></div>
    <span class="hint" id="compareHint"></span>
   </div>
   <div class="transport">
    <div class="row">
     <select id="shot" aria-label="Go to shot"></select>
     <div class="flex">
      <button id="prev" aria-label="Previous available frame">←</button>
      <input id="fno" type="text" maxlength="6" inputmode="numeric" aria-label="Frame number">
      <button id="next" aria-label="Next available frame">→</button>
     </div>
    </div>
    <div id="track"></div><input type="range" id="scrub" min="0" aria-label="Select nearest available frame">
    <div class="row"><small>00:00</small><small id="cue"></small><small id="end"></small></div>
    <div id="strip" class="strip"></div>
   </div>
  </div>
  <div id="pairs"></div>
 </main>
 <aside id="inspector">
  <div class="plate" id="record"></div>
  <div class="plate" id="summary"></div>
 </aside>
</div>
</section>
<section id="board" hidden><div class="row listBar"><h2 id="shotCount"></h2><a id="timing">Timing data</a></div><div id="shots"></div></section>
<section id="queue" hidden>
 <div class="row"><h2>Production runs</h2><small id="global"></small></div>
 <div id="bankTable" class="plate scroll"></div>
 <div class="row listBar"><div class="flex"><select id="bank" aria-label="Filter queue"></select><select id="filter" aria-label="Frame status"><option>All frames</option><option>Completed</option><option>Active</option><option>Queued</option><option>Failed</option><option>Unverified</option></select></div>
 <div class="flex"><button id="less">←</button><span id="pagination" class="micro"></span><button id="more">→</button></div></div>
 <div class="plate scroll" id="jobTable"></div>
 <p class="hint" id="queueNote"></p>
</section>
<footer class="row"><div>OpenSP 0.4.0 &nbsp; · &nbsp; Local snapshot &nbsp; · &nbsp; <span id="updated"></span></div><label id="watch"><input type="checkbox" id="auto"> Reload snapshot every 15 seconds</label></footer>
</div>
<script type="application/json" id="manifest">%%DATA%%</script>
<script>
'use strict';
const $=id=>document.getElementById(id);
const d=JSON.parse($('manifest').textContent), t=d.clock, groups=d.queues;
const jump=new URLSearchParams(location.hash.slice(1));
const el=(tag,s,cl)=>{const e=document.createElement(tag);if(s!=null)e.textContent=s;if(cl)e.className=cl;return e};
const div=(cl,...parts)=>{const e=el('div',null,cl);e.append(...parts);return e};
const link=(s,url)=>{const a=el('a',s);a.href=url;return a};
const button=(s,cb,cl)=>{const b=el('button',s,cl);b.onclick=cb;return b};
const press=(b,x)=>b.setAttribute('aria-pressed',x?'true':'false');
const pic=(f,desc)=>{const img=el('img');img.src=f.png;img.alt=desc||'';return img};
const value=(id,s)=>$(id).textContent=s;
const optic=p=>({film:'Film',draft:'Draft',preview:'Preview',ultra:'Ultra',plus:'Experimental+',normals:'Normals',depth:'Depth',gameplay:'Gameplay'}[p]||p);
const rank=q=>['ultra','film','plus','draft','preview','gameplay','depth','normals'].indexOf(q.preset);
const pad=(n,l=2)=>String(n).padStart(l,'0'), frameId=n=>pad(n,5), number=n=>n.toLocaleString('en-US');
const seconds=n=>n*t.fps[1]/t.fps[0];
const time=(s,decimal=false)=>{s=Math.max(0,Math.floor(s*1000+.0001));return pad(Math.floor(s/60000))+':'+pad(Math.floor(s/1000)%60)+(decimal?'.'+pad(s%1000,3):'')};
const span=s=>s==null?'—':s<1?s.toFixed(2)+' s':s<60?s.toFixed(1)+' s':s<3600?Math.floor(s/60)+'m '+Math.floor(s%60)+'s':s<86400?Math.floor(s/3600)+'h '+Math.floor(s/60%60)+'m':(s/86400).toFixed(1)+' d';
const rate=v=>!v?'—':v<.1?(60*v).toFixed(2)+'/min':v.toFixed(2)+' fps';
const shotAt=n=>{let i=0;while(i+1<t.shots.length&&t.shots[i+1].first<=n)i++;return i};
const shots=t.shots,markers=t.markers||[],byFrame=new Map(),jobs=[];
let total=0,ready=0,verified=0,active=0,failed=0,cycles=0,latest=null;
for(const [id,g] of groups.entries()){
  g.id=id;g.active=g.active||[];g.failed=g.failed||0;g.errors=g.errors||{};
  g.ok=Object.keys(g.files).length;g.cycles=0;
  g.label=optic(g.preset)+(groups.some(o=>o.preset===g.preset&&o!==g)?' / '+g.name:'');
  total+=g.frames.length;active+=g.active.length;failed+=g.failed;ready+=g.ok;
  for(const n of g.frames){
    const f=g.files[n],error=g.errors[n];
    jobs.push({g,n,f,error,status:f?(f.verified?'Completed':'Unverified'):g.active.includes(n)?'Active':error?'Failed':'Queued'});
    if(!f)continue;
    f.id=id;g.cycles+=f.emulated_cycles||0;
    if(f.verified)verified++;
    if(!byFrame.has(n))byFrame.set(n,[]);
    byFrame.get(n).push(f);
    if(!latest||latest.modified<f.modified)latest=f;
  }
  cycles+=g.cycles;
}
const keys=[...byFrame.keys()].sort((a,b)=>a-b);
const captures=n=>byFrame.get(n)||[];
for(const n of keys)captures(n).sort((a,b)=>rank(groups[a.id])-rank(groups[b.id]));
const same=(a,b)=>a&&b&&a!==b&&a.tick!=null&&a.tick===b.tick&&
  a.world_state_sha256&&a.world_state_sha256===b.world_state_sha256&&
  (!a.timeline_sha256||!b.timeline_sha256||a.timeline_sha256===b.timeline_sha256);
const paired=keys.filter(n=>captures(n).some(a=>captures(n).some(b=>same(a,b))));
const opening=paired.slice().sort((i,j)=>{
  const score=n=>captures(n).length+captures(n).reduce((s,f)=>s+({ultra:8,film:6,depth:3,normals:3,plus:8}[groups[f.id].preset]||0),0);
  return score(j)-score(i);
})[0]??keys.find(n=>captures(n).some(f=>rank(groups[f.id])<=2))??keys[0]??0;
let cur=jump.has('frame')?Math.max(0,Math.min(t.frames-1,parseInt(jump.get('frame'))||0)):opening;
let preferred=jump.has('take')?Number(jump.get('take')):-1,compare=jump.has('pair')?Number(jump.get('pair')):-1;
let zoom=Number(jump.get('zoom'))||0,tab=jump.get('tab')||'review',page=0;
if(![0,1,2,3,4,6].includes(zoom))zoom=0;
if(!['board','review','queue'].includes(tab))tab='review';
let a=null,b=null;
function remember(){
  const h=new URLSearchParams({frame:cur,take:preferred,pair:compare,zoom,tab,watch:$('auto').checked?1:0});
  if(tab==='queue'){h.set('bank',$('bank').value);h.set('status',$('filter').value);h.set('page',page)}
  const url='#'+h.toString();
  try{history.replaceState(null,'',url)}catch(_){location.replace(url)}
}
function state(name,colour){return el('span',name,'status '+colour)}
function closest(n){
  if(!keys.length)return n;
  let l=0,h=keys.length;
  while(l<h){const m=(l+h)>>1;if(keys[m]<n)l=m+1;else h=m}
  return !l?keys[0]:l===keys.length||n-keys[l-1]<keys[l]-n?keys[l-1]:keys[l];
}
function lens(){
  const z=zoom||Math.max(1,Math.min(6,Math.floor($('photoWell').clientWidth/240),Math.floor((Math.max(515,window.innerHeight*.73)-18)/160)));
  $('photo').style.width=240*z+'px';$('photo').style.height=160*z+'px';
  for(const btn of $('zoom').children)press(btn,Number(btn.value)===zoom);
}
function draw(){
  const views=captures(cur);
  a=views.find(f=>f.id===preferred)||views[0];
  const choices=views.filter(f=>same(a,f));
  b=choices.find(f=>f.id===compare);
  $('take').replaceChildren(...views.map(f=>new Option(groups[f.id].label,f.id)));
  $('pair').replaceChildren(new Option(choices.length?'Compare…':'Single view',-1),...choices.map(f=>new Option(groups[f.id].label,f.id)));
  $('pair').value=b?b.id:-1;$('pair').disabled=!choices.length;
  $('take').value=a?a.id:-1;$('take').disabled=!a;
  $('photo').hidden=!a;$('empty').hidden=!!a;
  for(const id of ['fore','drag','split'])$(id).hidden=!b;
  if(a){
    $('back').src=(b||a).png;$('back').alt=groups[(b||a).id].label+' frame '+cur;
    if(b){$('fore').src=a.png;$('fore').alt=groups[a.id].label+' frame '+cur}
  }
  value('plateA',a?(b?'A  ·  ':'')+optic(groups[a.id].preset):'');
  value('plateB',b?'B  ·  '+optic(groups[b.id].preset):'');
  value('compareHint',b?'Same simulation state · Drag to compare':choices.length?choices.length+' matching views available':a?'240 × 160 · Native capture':'Select another frame');
  lens();
  let i=shotAt(cur);$('shot').value=i;
  value('stamp',time(seconds(cur),true)+'   /   '+frameId(cur));
  $('scrub').value=cur;$('fno').value=frameId(cur);
  $('head').style.left=(cur/(t.frames-1||1))*100+'%';
  shots.forEach((s,k)=>press($('chapter'+k),i===k));
  const cue=markers.filter(m=>m.frame<=cur).slice(-1)[0];
  value('cue',cue?'◆ '+cue.name:'Frame '+frameId(cur));
  $('prev').disabled=!keys.length||cur<=keys[0];$('next').disabled=!keys.length||cur>=keys[keys.length-1];
  let p=keys.indexOf(closest(cur)),start=Math.max(0,Math.min(p-4,keys.length-9));
  const tiles=keys.slice(start,start+9).map(n=>{
    const f=captures(n).find(v=>v.id===preferred)||captures(n)[0];
    const btn=button('',()=>go(n));
    btn.title=groups[f.id].label+' · '+shots[shotAt(n)].name;btn.append(pic(f),el('code',frameId(n)));press(btn,n===cur);
    return btn;
  });
  $('strip').replaceChildren(...tiles);
  const marker=tiles[p-start];
  if(marker)$('strip').scrollLeft=marker.offsetLeft-$('strip').offsetLeft-($('strip').clientWidth-marker.clientWidth)/2;
  $('pairs').replaceChildren();
  if(paired.length){
    $('pairs').append(el('small','Matched frames'));
    const idx=paired.indexOf(cur);
    const near=idx<0?paired.findIndex(n=>n>=cur):idx;
    const s=Math.max(0,Math.min((near<0?paired.length:near)-4,paired.length-10));
    for(const n of paired.slice(s,s+10)){
      const btn=button(frameId(n),()=>{
        const primary=captures(n).find(f=>captures(n).some(v=>same(f,v)));
        const left=groups[primary.id];
        const other=captures(n).filter(v=>same(primary,v));
        compare=(other.find(v=>v.id===compare)||other.find(v=>groups[v.id].preset==='depth')||other[0]).id;
        go(n,left.id);
      },'chip');
      press(btn,n===cur);$('pairs').append(btn);
    }
  }
  record();remember();
}
function shortHash(n){return typeof n==='number'?(n>>>0).toString(16).toUpperCase().padStart(8,'0'):String(n)}
function record(){
  const host=$('record');host.replaceChildren();
  const head=div('pad',div('row',el('h2','Frame '+frameId(cur)),state(!a?'No capture':a.verified?'Verified':'Unverified',a&&a.verified?'ok':'gold')));
  host.append(head);if(!a)return;
  const body=div('pad');
  const section=(t.sections||[]).filter(m=>m.frame<=cur).slice(-1)[0];
  head.append(el('p',(section?section.name+' / ':'')+shots[shotAt(cur)].name,'soft'));
  function field(k,v){body.append(div('fact',el('span',k,'soft'),el('code',v??'—')))}
  const tick=a.tick??a.simulation_tick;
  field('Simulation tick',tick==null?'—':number(tick));field('Voxel edits',a.edits);
  field('Samples per pixel',a.samples||'Raster');field('GBA time',span(a.emulated_cycles==null?null:a.emulated_cycles/16777216));
  field('Worker time',span(a.render_seconds));
  if(a.image_id!=null){
    field('State / RGB',shortHash(a.state_id)+' / '+shortHash(a.image_id));
    if(a.print_id)field('Cartridge proof',a.image_id===a.print_id?'Match':'Mismatch');
  }
  const files=div('rail',link('PNG',a.png),link('Record',a.meta));
  if(a.raw)files.append(link('RGB555',a.raw));
  if(a.state)files.append(link('State',a.state));
  if(b)files.append(link('B record',b.meta));
  const proof=el('details');proof.append(el('summary','Provenance · SHA-256'));
  for(const [title,key] of [['World state','world_state_sha256'],['Framebuffer','framebuffer_sha256'],['ROM','rom_sha256'],['Timeline','timeline_sha256']]){
    if(a[key])proof.append(el('small',title),el('code',a[key]));
  }
  body.append(proof);host.append(body,div('pad',files));
}
function go(n,id){
  if(!Number.isInteger(n)||n<0||n>=t.frames){$('fno').value=frameId(cur);return}
  cur=n;if(id!=null)preferred=id;
  if(tab!=='review')switchTo('review');else draw();
}
function move(dir){
  const n=dir>0?keys.find(n=>n>cur):keys.slice().reverse().find(n=>n<cur);
  if(n!=null)go(n);
}
function shotFrame(i){
  const start=shots[i].first,end=i+1<shots.length?shots[i+1].first:t.frames;
  return keys.find(n=>n>=start&&n<end)??start;
}
function metric(k,v){return div('metric',el('small',k),el('strong',v))}
function summary(){
  const out=$('summary'),ratio=total?ready/total:0;
  const meter=div('meter'),fill=el('span');fill.style.width=ratio*100+'%';meter.append(fill);
  const status=div('pad',div('row',el('h2','Render queue'),button('Details →',()=>switchTo('queue'))),
    div('flex',el('span',number(ready),'number'),el('small','/ '+number(total)+' captures')),
    meter,div('row',el('code',number(verified)+' verified','ok'),el('code',failed+' failed',failed?'bad':'soft')));
  const run=groups.find(g=>g.active.length)||groups.find(g=>g.paused||g.ok<g.frames.length)||groups.find(g=>latest&&g.id===latest.id);
  if(run){
    const running=groups.filter(g=>g.active.length);
    const watts=running.length?running.reduce((n,g)=>n+(g.workers||0),0):run.workers||0;
    status.append(div('metrics',metric('Workers busy',active+' / '+watts),metric('Total GBA time',span(cycles/16777216)),
      metric('Throughput',rate(run.throughput)),metric('Run ETA',run.paused?'Paused':run.ok===run.frames.length?'Done':span(run.eta))));
    status.append(el('p','Rate and ETA for '+run.name,'hint'));
  }
  out.append(status);
  if(latest){
    const btn=button('',()=>go(latest.frame,latest.id));btn.id='latest';
    btn.append(pic(latest),div('stack',el('small','Latest capture'),el('b',frameId(latest.frame)+' · '+optic(groups[latest.id].preset)),el('span',shots[shotAt(latest.frame)].name,'hint')));
    out.append(div('rule',btn));
  }
}
function storyboard(){
  value('shotCount',shots.length+' shots · '+markers.length+' cues');
  $('shots').replaceChildren(...shots.map((s,i)=>{
    const n=shotFrame(i),end=shots[i+1]?.first??t.frames,cover=closest(Math.floor((s.first+end-1)/2));
    const at=cover>=s.first&&cover<end?cover:n;
    const f=captures(at)[0],card=button('',()=>go(at,f?.id));
    card.append(div('row',el('small','Shot '+pad(i+1),'gold'),el('code',time(seconds(s.first),true))),
      f?pic(f):div('placeholder'),el('b',s.name),
      div('row',el('code',frameId(s.first)+' — '+frameId(end-1),'soft'),el('code',span(seconds(end-s.first)))));
    const cues=markers.filter(m=>m.frame>=s.first&&m.frame<end).map(m=>m.name).join(' · ');
    if(cues)card.append(el('small','◆ '+cues,'ok'));
    return card;
  }));
}
function table(names,rows){
  const tb=el('table'),h=el('thead'),r=el('tr'),b=el('tbody');
  for(const s of names)r.append(el('th',s));h.append(r);
  for(const row of rows){const tr=el('tr');for(const v of row){const c=el('td');c.append(v??'—');tr.append(c)}b.append(tr)}
  tb.append(h,b);return tb;
}
function queue(){
  const selected=$('bank').value,status=$('filter').value;
  const list=jobs.filter(j=>(selected==='*'||selected===String(j.g.id))&&(!status||status==='All frames'||j.status===status));
  const size=24;page=Math.max(0,Math.min(page,Math.ceil(list.length/size)-1));
  const start=page*size;
  $('jobTable').replaceChildren(table(['Frame','Run','Shot','State','Tick','GBA time','Worker time','Source'],
    list.slice(start,start+size).map(j=>{
      const f=j.f;
      const s=state(j.status,({Completed:'ok',Failed:'bad',Queued:'soft'})[j.status]||'gold');if(j.error)s.title=j.error;
      return [f?button(frameId(j.n)+' ↗',()=>go(j.n,j.g.id)):frameId(j.n),j.g.name,shots[shotAt(j.n)].name,s,
        f?.tick,span(f?f.emulated_cycles/16777216:null),span(f?.render_seconds),f?link('Record',f.meta):j.error||'—'];
    })));
  $('less').disabled=!page;$('more').disabled=start+size>=list.length;
  value('pagination',list.length?number(start+1)+' – '+number(Math.min(start+size,list.length))+' / '+number(list.length):'No results');
  value('queueNote','GBA time uses 16,777,216 cycles per second. Run rates are measured wall-clock rates. A capture is one requested frame at one quality setting.');
  remember();
}
function switchTo(name){
  tab=name;
  for(const id of ['review','board','queue']){$(id).hidden=tab!==id;press($(id+'Tab'),id===tab)}
  if(name==='review')draw();else if(name==='queue')queue();else storyboard();
  remember();
}
for(const movie of d.films||[])$('films').append(link('▷  '+movie.name.replaceAll('-',' '),movie.url));
document.title=t.title+' · OpenSP Cinema';value('title',t.title);
value('duration',number(t.frames)+' frames · '+t.fps[0]+(t.fps[1]!==1?'/'+t.fps[1]:'')+' fps · '+time(seconds(t.frames)));
value('end',time(seconds(t.frames)));$('timing').href=d.timeline;
const badge=failed?['Review failures','bad']:active?['Rendering','gold']:groups.some(g=>g.paused)?['Paused','gold']:total&&total===ready?['Queue complete','ok']:['Standby','soft'];
value('badge',badge[0]);$('badge').className='status '+badge[1];
value('updated',new Date(d.timestamp).toLocaleString());
value('global',number(ready)+' of '+number(total)+' captures · '+span(cycles/16777216)+' GBA time');
if(d.warnings.length){
  $('errors').hidden=false;value('warnings',d.warnings.length+' incomplete or invalid records');
  $('issues').replaceChildren(...d.warnings.slice(0,50).map(w=>el('p',w)));
}
for(const id of ['review','board','queue'])$(id+'Tab').onclick=()=>switchTo(id);
$('bank').add(new Option('All runs','*'));
groups.forEach(g=>$('bank').add(new Option(g.name,g.id)));
$('bank').value=jump.get('bank')||'*';$('filter').value=jump.get('status')||'All frames';page=Number(jump.get('page'))||0;
$('bankTable').append(table(['Run','Preset','Ready','Failed','Active / workers','Active frames','Worker utilisation','Elapsed','Rate','ETA','GBA time'],
  groups.map(g=>[link(g.name,g.link),optic(g.preset),g.ok+' / '+g.frames.length,g.failed,g.active.length+' / '+(g.workers??'—'),
    g.active.map(n=>frameId(n)).join(' · ')||'—',(g.utilization||[]).map(x=>Math.round(100*x)+'%').join(' · ')||'—',span(g.elapsed),rate(g.throughput),g.paused?'Paused':g.ok===g.frames.length?'Done':span(g.eta),span(g.cycles/16777216)])));
$('bank').onchange=$('filter').onchange=()=>{page=0;queue()};
$('less').onclick=()=>{page--;queue()};$('more').onclick=()=>{page++;queue()};
for(const [i,s] of shots.entries()){
  $('shot').add(new Option(pad(i+1)+'   /   '+s.name,i));
  const b=button(pad(i+1),()=>go(shotFrame(i)));
  b.id='chapter'+i;b.title=s.name+' · '+time(seconds(s.first),true);b.style.flex=(shots[i+1]?.first??t.frames)-s.first;
  b.setAttribute('aria-label',b.title);$('track').append(b);
}
for(const m of markers){
  const dot=el('i');dot.style.left=m.frame/t.frames*100+'%';dot.title=m.name;$('track').append(dot);
}
const head=el('b');head.id='head';$('track').append(head);
for(const z of [0,1,2,3,4,6]){
  const b=button(z?z+'×':'Fit',()=>{zoom=z;lens();remember()});
  b.value=z;$('zoom').append(b);
}
$('take').onchange=()=>go(cur,Number($('take').value));
$('pair').onchange=()=>{compare=Number($('pair').value);draw()};
$('drag').oninput=()=>$('photo').style.setProperty('--cut',$('drag').value/10+'%');
$('prev').onclick=()=>move(-1);$('next').onclick=()=>move(1);
$('fno').onchange=()=>go(Number($('fno').value));
$('fno').onkeydown=e=>{if(e.key==='Enter')$('fno').blur()};
$('shot').onchange=()=>go(shotFrame(Number($('shot').value)));
$('scrub').max=t.frames-1;$('scrub').oninput=()=>go(closest(Number($('scrub').value)));
window.onresize=lens;
window.onkeydown=e=>{
  if(tab!=='review'||e.altKey||e.ctrlKey||e.metaKey||/INPUT|SELECT/.test(e.target.tagName))return;
  if(e.key==='ArrowLeft')move(-1);else if(e.key==='ArrowRight')move(1);
};
$('auto').checked=jump.get('watch')==='1';$('auto').onchange=remember;
setInterval(()=>{if($('auto').checked&&!document.hidden)location.reload()},15000);
summary();switchTo(tab);
</script>
</body>
</html>
'''


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("media", type=Path)
    parser.add_argument("-o", "--output", type=Path)
    args = parser.parse_args()
    count = write(args.media, args.output or args.media / "index.html")
    print(f"Indexed {count} captures.")
