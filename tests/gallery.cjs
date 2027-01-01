// Exercise the local gallery's actual script with a minimal DOM and offline URLs.
const fs = require('node:fs'), assert = require('node:assert/strict')
const text = fs.readFileSync('gallery/world.html','utf8')
class Item {
  constructor(){this.children=[];this.style={setProperty(){}}}
  append(x){this.children.push(x)}
  add(x){this.append(x)}
  setAttribute(k,v){this[k]=v}
  replaceChildren(...items){this.children=items}
  querySelector(){return this}
  getBoundingClientRect(){return {width:720,height:480,left:0,top:0}}
  scrollIntoView(){}
}
const ids = Object.fromEntries([...text.matchAll(/id="([^"]+)"/g)].map(m=>[m[1],new Item()]))
ids.loupe.append(new Item());ids.loupe.append(new Item())
const document={getElementById:k=>ids[k],createElement:()=>new Item()}
const window={},location={hash:''},Image=Item,Option=Item
// Trusted project UI code. No content pack or user input is evaluated.
const script=text.split('<script>')[1].split('</script>')[0]
const test=new Function('document','window','location','Image','Option',script+'\nreturn {all,select}')
const {all,select}=test(document,window,location,Image,Option)
for(const [i,pair] of all.entries()){
  select(i)
  assert.equal(ids.title.textContent,pair[0])
  for(const id of ['native1','native2','left','right'])assert(fs.statSync('gallery/'+ids[id].src).size)
  ids.onlyA.onclick();assert.equal(ids.drag.value,1000)
  ids.onlyB.onclick();assert.equal(ids.drag.value,0)
  ids.reset.onclick();assert.equal(ids.drag.value,500)
  ids.view.onpointermove({clientX:360,clientY:240});assert.equal(ids.xy.value,'120 / 80')
  ids.next.onclick();ids.prev.onclick();assert.equal(location.hash,'#study-'+(i+1))
}
for(const group of ids.groups.children){
  group.onclick()
  for(const item of ids.sheet.children)item.onclick()
}
console.log('PASS '+all.length+' gallery studies, links, groups, presets, navigation and 6x pixel coordinates (DOM shim)')
