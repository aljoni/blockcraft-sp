// Offline behaviour checks for our own static gallery. No external DOM package.
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict')
const root = process.argv[2]
const load = name=>fs.readFileSync(path.join(root,name),'utf8')
const page=process.argv[3]?fs.readFileSync(process.argv[3],'utf8'):load('index.html'), report=load('Report.html')
function file(name){
  if(name.startsWith('data:')){
    const bytes=Buffer.from(name.split(',')[1],'base64')
    assert(bytes.length>0)
    if(name.startsWith('data:application/json')) JSON.parse(bytes)
    return
  }
  assert(fs.statSync(path.join(root,name)).size>0, name)
}
for (const html of [page,report]){
  for (const [,url] of html.matchAll(/(?:href|src)="([^"]+)"/g)){
    if(url.startsWith('#'))assert(html.includes('id="'+url.slice(1)+'"'))
    else if(!url.startsWith('https://'))file(url)
  }
}
assert(report.includes('<table>') && !report.includes('__DATA__'))
class Element{
  constructor(){ this.children=[];this.style={setProperty(k,v){this[k]=v}};this.value='0' }
  setAttribute(k,v){this[k]=v}
  replaceChildren(...x){this.children=x}
  append(...x){this.children.push(...x)}
  scrollIntoView(){}
}
class Option{constructor(text,value){this.text=text;this.value=value}}
let ids={}
for(const [,id] of page.matchAll(/\sid="([^"]+)"/g))ids[id]=new Element()
ids.records.textContent=page.split('id="records" type="application/json">')[1].split('</script>')[0]
ids.split.hidden=true
const document={getElementById:k=>ids[k],createElement:()=>new Element()}
const window={addEventListener(k,cb){this[k]=cb}}
const script=page.split('<script>')[1].split('</script>')[0]
new Function('document','window','Option',script)(document,window,Option)
const list=JSON.parse(ids.records.textContent)
assert.equal(list.length,11)
let n=0
for(let i=0;i<list.length;i++){
  const item=list[i]
  ids.rail.children[i].onclick()
  assert.equal(ids.title.textContent,item.title)
  assert.equal(ids.quality.children.length,item.takes.length)
  assert.equal(ids.split.hidden,true)
  ids.compare.onclick()
  assert.equal(ids.split.hidden,false)
  ids.slide.value='68';ids.slide.oninput()
  assert.equal(ids.print.style['--position'],'68%')
  for(let j=0;j<item.takes.length;j++){
    ids.quality.value=String(j);ids.quality.onchange()
    assert.equal(ids.rgb.textContent,item.takes[j].framebuffer_checksum)
    assert.equal(ids.image.src,ids.native.href)
    for(const id of ['native','large','raw','receipt']){
      const link=ids[id]
      file(link.href)
      if(process.argv[3])assert(fs.readFileSync(path.join(root,'photographs',link.download)).equals(Buffer.from(link.href.split(',')[1],'base64')))
    }
    if(process.argv[3])assert.equal(ids.proof.src.split(',')[1],fs.readFileSync(path.join(root,'photographs',item.takes[0].file+'.png')).toString('base64'))
    assert.equal(ids.compare.hidden,j===0)
    n++
  }
}
ids.mag.value='4';ids.mag.onchange()
assert.equal(ids.print.style.width,'960px')
ids.next.onclick();assert.equal(ids.title.textContent,list[0].title)
window.keydown({target:{tagName:'BUTTON'},key:'ArrowLeft'})
assert.equal(ids.title.textContent,list.at(-1).title)
console.log('PASS offline controls, all report file links, split view, magnification, navigation and',n,'exposure links')
