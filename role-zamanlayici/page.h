#pragma once
// Tek sayfalık panel. Veriyi /api/state adresinden JSON olarak okur.
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="tr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Röle Zamanlayıcı</title>
<style>
body{font:16px system-ui;max-width:640px;margin:24px auto;padding:0 16px;color:#1c2420;background:#f6f7f5}
section{background:#fff;border:1px solid #d9dfda;border-radius:8px;padding:12px 16px;margin:12px 0}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap;padding:8px 0}
.row b{min-width:72px}.on{color:#0b7a43}.off{color:#6b746e}.grow{flex:1}
button,input{font:inherit;padding:6px 12px;border:1px solid #aab4ad;border-radius:6px;background:#fff}
#msg{color:#a5271b;min-height:1.4em}
</style>
<h1>Röle Zamanlayıcı</h1><div id="clock"></div><div id="msg" role="status"></div>
<section id="relays"></section>
<section><h2>Plan</h2><div id="rules"></div>
<form id="f"><label>Yeni kural <input id="rule" placeholder="1111100,08:30,45,1" required></label> <button>Ekle</button>
<p>Biçim: günler (Pzt'den Paz'a 1/0), saat, süre (dk), röle</p></form></section>
<script>
const $=i=>document.getElementById(i);
const post=async(u,d)=>{const r=await fetch(u,{method:'POST',body:new URLSearchParams(d)});$('msg').textContent=r.ok?'':await r.text();load()};
const btn=(t,f)=>{const b=document.createElement('button');b.textContent=t;b.onclick=f;return b};
const row=(...c)=>{const d=document.createElement('div');d.className='row';d.append(...c);return d};
const el=(t,x,c)=>{const e=document.createElement(t);e.textContent=x;e.className=c||'';return e};
const left=s=>s<3600?Math.ceil(s/60)+' dk':s<86400?Math.round(s/3600)+' sa':Math.round(s/86400)+' gün';
async function load(){
 const s=await(await fetch('/api/state')).json();
 $('clock').textContent=s.clock||'Saat henüz alınmadı, plan beklemede';
 $('relays').replaceChildren(...s.relays.map((r,i)=>row(el('b','Röle '+(i+1)),
  el('span',(r.on?'Açık':'Kapalı')+(r.manual?' (elle)':r.next?', '+left(r.next)+' sonra değişir':''),(r.on?'on':'off')+' grow'),
  btn('Aç',()=>post('/api/relay',{id:i+1,mode:'on'})),btn('Kapat',()=>post('/api/relay',{id:i+1,mode:'off'})),
  btn('Plana dön',()=>post('/api/relay',{id:i+1,mode:'auto'})))));
 $('rules').replaceChildren(...s.rules.map((t,i)=>row(el('span',t,'grow'),btn('Sil',()=>post('/api/rules/delete',{index:i})))));
}
$('f').onsubmit=e=>{e.preventDefault();post('/api/rules',{rule:$('rule').value.trim()});$('rule').value=''};
load();setInterval(load,3000);
</script></html>)HTML";
