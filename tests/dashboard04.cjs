// Verify real desk HTML/JS offline. No browser, network, DOM package or production writes.
const fs = require('node:fs'), assert = require('node:assert/strict')
const child = require('node:child_process'), path = require('node:path')
function check(file, fixture){
  const text = fs.readFileSync(file,'utf8')
  const ids = {}
  class Item {
    constructor(tag){this.tagName=tag.toUpperCase();this.children=[];this.style={setProperty(k,v){this[k]=v}}
      this.clientWidth=760;this.offsetLeft=0;this.hidden=false}
    append(...x){this.children.push(...x)}
    add(x){this.append(x)}
    set id(k){ids[k]=this}
    setAttribute(k,v){this[k]=v}
    replaceChildren(...items){this.children=items}
  }
  class Option extends Item{constructor(s,v){super('option');this.textContent=s;this.value=v}}
  for(const m of text.matchAll(/<([a-z0-9]+)[^>]* id="([^"]+)"/g))ids[m[2]]=new Item(m[1])
  ids.manifest.textContent=text.split('id="manifest">')[1].split('</script>')[0]
  assert.equal(text.split('<script>').length,2)
  const document={getElementById:k=>ids[k],createElement:t=>new Item(t)}
  const window={innerHeight:950},location={hash:''},history={replaceState(a,b,h){location.hash=h}}
  const script=text.split('<script>')[1].split('</script>')[0]
  // Run only the project's own script, never strings from a frame record.
  function open(){
    return new Function('document','window','location','history','Option','setInterval',script+
      '\nreturn {keys,groups,paired,go,ready,total,verified,tab}')(document,window,location,history,Option,()=>{})
  }
  let page=open()
  if(fixture){
    assert.equal(page.total,8)
    assert.equal(page.ready,5)
    assert.equal(page.verified,4)
    assert.deepEqual(page.paired,[1])
    assert.equal(ids.fno.value,'00001')
    assert.match(ids.title.textContent,/<script>/)
    assert.equal(ids.errors.hidden,false)
    ids.pair.value=2;ids.pair.onchange();assert.equal(ids.fore.hidden,false)
    ids.drag.value=263;ids.drag.oninput();assert.equal(ids.photo.style['--cut'],'26.3%')
    ids.zoom.children[1].onclick();assert.equal(ids.photo.style.width,'240px')
    ids.zoom.children[5].onclick();assert.equal(ids.photo.style.height,'960px')
    ids.next.onclick();assert.equal(ids.fno.value,'00004');assert.equal(ids.fore.hidden,true)
    ids.prev.onclick();assert.equal(ids.fno.value,'00001')
    ids.fno.value='65535';ids.fno.onchange();assert.equal(ids.fno.value,'00001')
    ids.fno.value='2';ids.fno.onchange();assert.equal(ids.empty.hidden,false)
    ids.shot.value='1';ids.shot.onchange();assert.equal(ids.fno.value,'00004')
    ids.scrub.value='0';ids.scrub.oninput();assert.equal(ids.fno.value,'00000')
  }
  for(const group of page.groups)for(const f of Object.values(group.files)){
    for(const p of [f.png,f.meta,f.raw].filter(Boolean)){
      assert(!p.includes('://'))
      assert(fs.statSync(path.resolve(path.dirname(file),decodeURIComponent(p))).size)
    }
  }
  ids.boardTab.onclick();assert(!ids.board.hidden)
  for(const button of ids.shots.children)button.onclick()
  ids.queueTab.onclick();assert(!ids.queue.hidden)
  for(const opt of ['Failed','Active','Queued','Completed','Unverified','All frames']){
    ids.filter.value=opt;ids.filter.onchange();assert(ids.jobTable.children.length)
  }
  ids.more.onclick();ids.less.onclick()
  for(const btn of ids.bank.children){ids.bank.value=String(btn.value);ids.bank.onchange()}
  if(page.ready){
    ids.reviewTab.onclick()
    for(const n of page.paired.slice(0,40)){
      page.go(n);assert(ids.pair.children.length>=2)
      ids.pair.value=ids.pair.children[1].value;ids.pair.onchange();assert(!ids.drag.hidden)
    }
    for(const btn of ids.strip.children)btn.onclick()
    for(const z of ids.zoom.children)z.onclick()
  }
  console.log('PASS dashboard (DOM shim) '+page.ready+' records, '+page.paired.length+' matched positions, relative asset links, viewer, transport, shot board and queue')
}
if(process.argv[2])check(process.argv[2],false)
else{
  const root=fs.mkdtempSync('build/dashboard-test-')
  const save=(p,x)=>fs.writeFileSync(path.join(root,p),JSON.stringify(x))
  save('timing.json',{title:'A </script><script>isolated desk test',fps:[24000,1001],frames:6,
    shots:[{first:0,name:'First'},{first:4,name:'Last'}],markers:[{name:'Reveal',frame:4}]})
  for(const [dir,preset,frames] of [['a film','film',[0,1,4,5]],['b','preview',[0,2,4]],['c','depth',[1]]]){
    fs.mkdirSync(path.join(root,dir))
    save(dir+'/queue.json',{preset,frames,done:frames.length,active:preset==='film'?[5]:[],failed:preset==='preview'?1:0,
      workers:2,elapsed:21.2,throughput:1.3,eta:5,errors:preset==='preview'?{'2':'I/O halted'}:{}})
    for(const n of frames){
      if(n===5||n===2)continue
      const stem=dir+'/'+String(n).padStart(5,'0')
      save(stem+'.json',{preset,frame:n,tick:n+1,samples:1,edits:5,verified:!(n===0&&preset==='preview'),
        emulated_cycles:123000,render_seconds:3,world_state_sha256:n===1?'equal':'other'+dir})
      if(n===4&&preset==='preview')continue
      fs.copyFileSync('gallery/world/portico.png',path.join(root,stem+'.png'))
      fs.writeFileSync(path.join(root,stem+'.rgb555'),Buffer.alloc(76800))
    }
  }
  const out=path.join(root,'index.html')
  child.execFileSync('python3',['-IB','tools/dashboard.py',root,'-o',out])
  check(out,true)
}
