"""Assemble a portable paired-frame viewer. Screenshots are embedded unchanged."""
import base64
import json
import sys
from pathlib import Path

def build(before,after,output):
    rows=[]
    for view,label in [('Dispatch','主廊'),('Skyline','站台'),('Salvage','搜取'),('Pickup','档案室'),
                       ('Service','检修区'),('Express','列车'),('Briefing','开场')]:
        pair=[label]
        for folder in (before,after):
            raw=(folder/(view+'.png')).read_bytes()
            if not raw.startswith(b'\x89PNG') or raw[16:24] != (1280).to_bytes(4,'big')+(720).to_bytes(4,'big'):
                raise ValueError(view+' is not a 1280 x 720 screenshot')
            pair.append('data:image/png;base64,'+base64.b64encode(raw).decode('ascii'))
        rows.append(pair)
    output.write_text(PAGE.replace('/*pairs*/',json.dumps(rows,ensure_ascii=False)),encoding='utf8')

PAGE="""<!doctype html>
<html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LastLift · 货运站画面对比</title>
<style>
*{box-sizing:border-box}body{color:#e4e3da;background:#101312;margin:0;font:15px system-ui,"Microsoft YaHei",sans-serif}
main{max-width:1380px;width:94%;margin:auto;padding:3vh 0}header,footer,nav{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
header,footer{justify-content:space-between}h1{font-size:clamp(19px,2.4vw,29px);font-weight:600;letter-spacing:.025em;margin:0}
span{color:#e8b86d;font:600 13px monospace;letter-spacing:.12em}nav{margin:2vh 0}
button{font:inherit;color:#c6cac7;background:#1c211f;border:1px solid #363d3b;border-radius:3px;padding:7px 15px;cursor:pointer}
button[aria-pressed=true],button:hover{background:#e6bc80;color:#101312;border-color:#e6bc80}
figure{position:relative;aspect-ratio:16/9;overflow:hidden;margin:0;background:#181c1b;--pos:50%}
img,input{position:absolute;inset:0;width:100%;height:100%;margin:0}img{pointer-events:none}
#old{clip-path:inset(0 calc(100% - var(--pos)) 0 0)}
input{opacity:0;cursor:ew-resize}figure:focus-within{outline:2px solid #e6bc80}
i{position:absolute;left:var(--pos);top:0;bottom:0;border-left:2px solid #f3cd94;pointer-events:none}
i:before{content:'‹  ›';position:absolute;top:50%;left:-1px;transform:translate(-50%,-50%);width:42px;text-align:center;background:#f3cd94;color:#181c1b;font:600 24px/42px Arial;border-radius:50%}
footer{font-size:13px;color:#a2aca6;margin-top:15px}footer button{font-size:13px}
</style><main>
<header><h1>LastLift · 货运站</h1><span>WIN64  /  1280 × 720</span></header>
<nav aria-label="机位"></nav>
<figure><img id="now" alt="新版"><img id="old" alt="旧版"><i></i><input type="range" min="0" max="100" value="50" aria-label="旧版占比"></figure>
<footer><button data-p="100">左侧 · v0.3</button>拖动分隔线看实机画面，按左右方向键微调。两轮自动行走的位置略有差异。<button data-p="50">居中</button><button data-p="0">右侧 · v0.4</button></footer>
</main>
<script>
const pairs=/*pairs*/;
const $=s=>document.querySelector(s),slider=$('input');
function show(p){ slider.value=p; $('figure').style.setProperty('--pos',p+'%') }
slider.oninput=()=>show(slider.value);
document.querySelectorAll('[data-p]').forEach(b=>b.onclick=()=>show(b.dataset.p));
for(const [label,left,right] of pairs){
 const b=document.createElement('button');b.textContent=label;
 b.onclick=()=>{document.querySelectorAll('nav button').forEach(n=>n.setAttribute('aria-pressed',n===b));
 $('#old').src=left;$('#now').src=right;};
 $('nav').append(b)
}
$('nav button').click()
</script></html>"""

if __name__=='__main__':
    build(*map(Path,sys.argv[1:]))
