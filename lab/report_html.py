"""Small offline typesetter for the fixed research report vocabulary."""
import re, html
def inline(line):
    line=html.escape(line,quote=True)
    line=re.sub(r'!\[([^]]*)\]\(([^)]+)\)',r'<img src="\2" alt="\1">',line)
    line=re.sub(r'\[([^]]*)\]\(([^)]+)\)',r'<a href="\2">\1</a>',line)
    line=re.sub(r'\*\*([^*]+)\*\*',r'<strong>\1</strong>',line)
    tick=chr(96)
    return re.sub(tick+'([^'+tick+']+)'+tick,r'<code>\1</code>',line)
def write_report(root):
    parts=['''<!doctype html><html lang="en-GB"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Beyond the Voxel · Measurements and methods</title>
<style>
body{margin:0 auto;max-width:960px;background:#f7f5ee;padding:32px 5vw 100px;color:#17252a;font:18px/1.63 Georgia,serif}
p,ul{max-width:72ch;margin:16px auto}h1,h2,h3{font-weight:400;line-height:1.2}
h1{font-size:clamp(42px,6.8vw,76px);letter-spacing:-.04em;margin:48px auto 26px}
h2{font-size:clamp(30px,3.3vw,40px);letter-spacing:-.02em;border-top:1px solid #b9bdb6;padding-top:20px;margin:60px auto 25px}
h3{font:600 22px/1.35 system-ui;margin:36px auto 18px;max-width:59ch}
a{color:#195e65;text-decoration-thickness:1px;text-underline-offset:4px}a:hover{color:#a83800}
figure{margin:25px 0 12px;display:flex;gap:12px;justify-content:center}
img{display:block;width:calc(50% - 6px);height:auto;image-rendering:pixelated}
img:only-child{width:100%}header,figcaption{font:13px/1.6 system-ui;color:#48565b}
figcaption{text-align:center}header{display:flex;justify-content:space-between;font-weight:600;border-bottom:1px solid #b9bdb6;padding:0 0 14px}
section{overflow:auto}table{width:100%;border-collapse:collapse;font:14px/1.46 system-ui;margin:16px auto;font-variant-numeric:tabular-nums}
td,th{border-bottom:1px solid #cdd0c7;text-align:left;padding:8px 6px}th{background:#e7e9df}
tr:hover{background:#edeee7}code{font-size:14px;overflow-wrap:anywhere}
@media(max-width:640px){body{font-size:17px;padding-top:12px}figure{flex-wrap:wrap}img{width:100%}}
@media print{body{font-size:11pt;padding:0}table{font-size:8pt}h2,h3{break-after:avoid}figure,table{break-inside:avoid}h2{margin-top:18pt}}
</style><header><a href="index.html">← Photographs</a><span>OPENSP &nbsp; / &nbsp; RESEARCH 01</span></header>''']
    for block in (root/'Report.md').read_text().split('\n\n'):
        block=block.strip()
        if not block:continue
        if block.startswith('#'):
            mark,line=block.split(' ',1)
            level=len(mark)
            ident=re.sub('[^a-z0-9]+','-',line.lower()).strip('-')
            parts.append(f'<h{level} id="{ident}">{inline(line)}</h{level}>')
        elif block.startswith('|'):
            parts.append('<section><table>')
            for i,row in enumerate(block.splitlines()):
                if i==1:continue
                col='td' if i else 'th'
                parts.append('<tr>'+''.join(f'<{col}>{inline(c.strip())}</{col}>' for c in row.strip('|').split('|'))+'</tr>')
            parts.append('</table></section>')
        elif block.startswith('!['):
            label='  ·  '.join(re.findall(r'!\[([^]]+)\]',block))
            parts.append('<figure>'+inline(block)+'</figure><figcaption>'+html.escape(label)+'</figcaption>')
        elif block.startswith('- '):
            parts.append('<ul>'+''.join('<li>'+inline(p[2:])+'</li>' for p in block.splitlines())+'</ul>')
        else:
            parts.append('<p>'+inline(block).replace('\n','<br>')+'</p>')
    (root/'Report.html').write_text('\n'.join(parts)+'\n</html>\n')
