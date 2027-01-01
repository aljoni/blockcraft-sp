"""Bundle the R1 gallery and lossless inspection assets into one offline HTML file.
Run after lab/measure.py. Usage: python3 -IB lab/portable.py Beyond Gallery.html
"""
from pathlib import Path
import base64,json,sys
root,target=map(Path,sys.argv[1:])
html=(root/'index.html').read_text()
url='https://github.com/aljoni/blockcraft-sp/'
html=html.replace('href="Report.html"',f'href="{url}blob/beyond-the-voxel-r1/docs/research/Report.md"')
html=html.replace('href="Beyond.gba"',f'href="{url}releases/download/beyond-the-voxel-r1/Beyond.gba"')
def data(p,mime):
    return 'data:'+mime+';base64,'+base64.b64encode(p.read_bytes()).decode()
html=html.replace('href="manifest.json"','download="manifest.json" href="'+data(root/'manifest.json','application/json')+'"')
assets={}
for r in json.loads((root/'manifest.json').read_text())['exposures']:
    for ext,mime in {'.png':'image/png','-4x.png':'image/png','.rgb555':'application/octet-stream','.json':'application/json'}.items():
        key='photographs/'+r['file']+ext
        assets[key]=data(root/key,mime)
html=html.replace('let current=0','const assets='+json.dumps(assets,separators=(',',':'))+'\nlet current=0')
for path in ["p+'.png'","'photographs/'+v.takes[0].file+'.png'","'photographs/'+r.takes.find(t=>t.preset===3).file+'.png'"]:
    before='.src='+path
    assert html.count(before)==1
    html=html.replace(before,'.src=assets['+path+']')
html=html.replace('$(id).href=p+suffix','{$(id).download=r.file+suffix;$(id).href=assets[p+suffix]}')
assert html.count('.src=assets[')==3 and len(assets)==108
target.write_text(html)
