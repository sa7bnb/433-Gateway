// Genererad från web/app.html och web/setup.html. Webbgränssnittet för 433 Gateway.
#pragma once
#include <Arduino.h>

static const char APP_HTML[] PROGMEM = R"NGW(<!doctype html>
<html lang="sv">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>433 Gateway</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'%3E%3Crect width='64' height='64' rx='14' fill='%2314211E'/%3E%3Ctext x='32' y='41' text-anchor='middle' font-family='system-ui,sans-serif' font-weight='800' font-size='25' fill='%23E7ECEA'%3E433%3C/text%3E%3C/svg%3E">
<meta name="theme-color" content="#E7ECEA" media="(prefers-color-scheme:light)">
<meta name="theme-color" content="#0F1614" media="(prefers-color-scheme:dark)">
<script>try{var th=localStorage.getItem("ngw-theme");if(th)document.documentElement.dataset.theme=th}catch(e){}</script>
<style>
:root{--bg:#E7ECEA;--paper:#FBFCFB;--ink:#14211E;--mute:#5C6B66;--line:#CBD5D1;--lamp:#F5B82E;--glow:#FFF1CC;--rx:#1F9D61;--tx:#D6453B;--press:#DCE3E0;--r:14px}
@media(prefers-color-scheme:dark){:root:not([data-theme=light]){--bg:#0F1614;--paper:#18221F;--ink:#E6EEEB;--mute:#93A39D;--line:#2B3934;--glow:#3A2E0E;--press:#24322D}}
:root[data-theme=dark]{--bg:#0F1614;--paper:#18221F;--ink:#E6EEEB;--mute:#93A39D;--line:#2B3934;--glow:#3A2E0E;--press:#24322D}
*{box-sizing:border-box}
html,body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;-webkit-text-size-adjust:100%}
button,input,select{font:inherit;color:inherit}
button{cursor:pointer}
:focus-visible{outline:2.5px solid var(--ink);outline-offset:2px}
[hidden]{display:none!important}
.usr [data-v=sch],.usr [data-v=auto]{display:none}
.rpt nav{display:none}
header{position:sticky;top:0;z-index:5;display:flex;align-items:center;gap:14px;padding:14px 18px;background:var(--bg)}
.mark{font-weight:800;font-size:19px;letter-spacing:-.02em;display:flex;align-items:center;gap:9px;margin-right:auto}
.mark i{height:26px;padding:0 7px;border-radius:8px;background:var(--ink);color:var(--bg);display:grid;place-items:center;font-style:normal;font-size:14px;letter-spacing:0;font-variant-numeric:tabular-nums}
.clock{font-variant-numeric:tabular-nums;color:var(--mute);font-size:15px}
.leds{display:flex;gap:10px;font-size:11px;font-weight:600;color:var(--mute)}
.leds span{display:flex;align-items:center;gap:5px}
.leds span::before{content:"";width:9px;height:9px;border-radius:50%;background:var(--line)}
.leds .tx.f::before{background:var(--tx);box-shadow:0 0 8px var(--tx)}
.leds .rx.f::before{background:var(--rx);box-shadow:0 0 8px var(--rx)}
main{padding:4px 14px 96px;max-width:980px}
h1{font-size:27px;line-height:1.15;letter-spacing:-.025em;margin:10px 4px 16px;font-weight:750}
h2{font-size:15px;font-weight:650;margin:26px 4px 10px}
p{margin:0 4px 12px;max-width:62ch}
.hint{color:var(--mute);font-size:14.5px}
.grid{display:grid;gap:10px;grid-template-columns:repeat(auto-fill,minmax(300px,1fr))}
.list{display:grid;gap:8px}
.row{display:flex;flex-wrap:wrap;align-items:center;gap:10px 12px;padding:13px 14px;background:var(--paper);border-radius:var(--r);min-height:68px}
.row.on{background:var(--glow)}
.lamp{flex:none;width:12px;height:12px;border-radius:50%;border:1.5px solid var(--mute)}
.on>.lamp{background:var(--lamp);border-color:var(--lamp);box-shadow:0 0 10px 2px rgba(245,184,46,.65)}
.nm{flex:1;min-width:0}
.nm b{display:block;font-weight:650;line-height:1.25;overflow-wrap:break-word}
button.nm{border:0;background:none;padding:0;text-align:left}
button.nm small svg{width:13px;height:13px;vertical-align:-1px;margin-left:4px}
.nm small{display:block;color:var(--mute);font-size:13.5px}
.nm.wrap b{font-weight:500;line-height:1.4}
.nm.wrap b strong{font-weight:700}
.rk{flex:none;display:inline-grid;grid-template-columns:1fr 1fr;border:1.5px solid var(--ink);border-radius:999px;overflow:hidden;min-width:122px}
.rk button{border:0;background:transparent;font-weight:650;font-size:15px;padding:12px 0}
.rk button+button{border-left:1.5px solid var(--ink)}
.rk button:active{background:var(--press)}
.rk .sel{background:var(--ink);color:var(--paper)}
.on .rk .a.sel{background:var(--lamp);color:#14211E}
.row input[type=range]{flex-basis:100%;margin:2px 0 0;accent-color:var(--lamp)}
.ic{flex:none;border:0;background:none;width:36px;height:36px;border-radius:10px;display:grid;place-items:center;color:var(--mute)}
.ic:hover{background:var(--press);color:var(--ink)}
#alarm{display:grid;gap:10px;padding:0 14px 6px;max-width:980px}
.fire{display:flex;flex-wrap:wrap;align-items:center;gap:10px 14px;padding:14px 16px;border-radius:var(--r);background:#B3261E;color:#fff}
.fire div{flex:1;min-width:180px}
.fire b{display:block;font-size:20px;line-height:1.2}
.fire small{display:block;font-size:14px;margin-top:3px}
.fire .btn{background:#fff;border-color:#fff;color:#8C1D18}
.val{flex:none;text-align:right;font-variant-numeric:tabular-nums;font-size:21px;font-weight:700;letter-spacing:-.02em;line-height:1.2}
.val small{display:block;font-size:13.5px;font-weight:500;letter-spacing:0;color:var(--mute)}
.old .val{color:var(--mute)}
.nm small.al{color:var(--tx)}
.pick{display:grid;gap:2px;max-height:236px;overflow:auto;border:1.5px solid var(--line);border-radius:10px;padding:4px 12px}
.pick label{margin:0;padding:8px 0}
.pick small{display:block;color:var(--mute);font-size:13.5px}
.star{font-size:21px;line-height:1}
.star.is{color:var(--lamp)}
svg{width:22px;height:22px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
.sw{flex:none;appearance:none;width:44px;height:26px;border-radius:99px;background:var(--line);position:relative;margin:0;cursor:pointer;transition:background .15s}
.sw::after{content:"";position:absolute;top:3px;left:3px;width:20px;height:20px;border-radius:50%;background:var(--paper);transition:transform .15s}
.sw:checked{background:var(--ink)}
.sw:checked::after{transform:translateX(18px)}
.btn{border:1.5px solid var(--ink);background:var(--ink);color:var(--paper);font-weight:650;border-radius:999px;padding:11px 20px}
.btn.q{background:transparent;color:var(--ink)}
.btn.warn{border-color:var(--tx);background:transparent;color:var(--tx)}
.btn:disabled{opacity:.45}
.bar{display:flex;flex-wrap:wrap;gap:10px;margin:14px 4px 0}
.up{display:grid;gap:0;background:var(--paper);border-radius:var(--r);padding:4px 14px}
.up div{display:flex;gap:14px;padding:10px 0;border-bottom:1px solid var(--line)}
.up div:last-child{border:0}
.up time{font-variant-numeric:tabular-nums;font-weight:650;min-width:48px}
.box{background:var(--paper);border-radius:var(--r);padding:16px}
.box p{margin-left:0}
.kv{display:grid;grid-template-columns:auto 1fr;gap:6px 18px;margin:0;font-size:15px}
.kv dt{color:var(--mute)}
.kv dd{margin:0;font-variant-numeric:tabular-nums}
label{display:block;font-size:14px;font-weight:600;margin:14px 0 6px}
input[type=text],input[type=email],input[type=password],input[type=number],input[type=time],select{width:100%;padding:11px 12px;border:1.5px solid var(--line);border-radius:10px;background:var(--paper)}
input:focus,select:focus{border-color:var(--ink);outline:0}
.two{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.days{display:flex;gap:6px}
.days label{flex:1;margin:0}
.days input{position:absolute;opacity:0}
.days span{display:block;text-align:center;padding:9px 0;border:1.5px solid var(--line);border-radius:10px;font-weight:600;font-size:13.5px}
.days input:checked+span{background:var(--ink);border-color:var(--ink);color:var(--paper)}
.days input:focus-visible+span{outline:2.5px solid var(--ink);outline-offset:2px}
.code{display:flex;align-items:center;gap:10px;flex-wrap:wrap;padding:10px 12px;border:1.5px dashed var(--line);border-radius:10px;font-variant-numeric:tabular-nums;font-size:15px}
.code span{margin-right:auto}
.lnk{border:0;background:none;padding:4px 0;font-weight:650;text-decoration:underline;text-underline-offset:3px}
.lr{display:flex;align-items:baseline;justify-content:space-between;gap:12px}
.lr .lnk{padding:0}
input.cds{font-variant-numeric:tabular-nums;font-size:15px;letter-spacing:.01em}
details{margin-top:18px}
.box a,#df a{color:inherit;text-underline-offset:3px;overflow-wrap:anywhere}
summary{cursor:pointer;font-weight:650;padding:6px 0}
details ol{margin:6px 0 0;padding-left:22px}
details li{margin:7px 0}
.chk{display:flex;align-items:center;gap:10px;font-weight:500;font-size:15px}
dialog{border:0;padding:0;background:var(--paper);color:var(--ink);border-radius:20px;width:min(480px,100vw - 20px);max-height:92vh}
dialog::backdrop{background:rgba(10,16,14,.55)}
dialog form{padding:20px}
dialog h3{margin:0 0 4px;font-size:20px;letter-spacing:-.015em}
.dfoot{display:flex;gap:10px;margin-top:22px;align-items:center}
.dfoot .sp{margin-right:auto}
nav{position:fixed;left:0;right:0;bottom:0;z-index:6;display:flex;background:var(--paper);border-top:1px solid var(--line);padding-bottom:env(safe-area-inset-bottom)}
nav button{flex:1;border:0;background:none;color:var(--mute);font-size:11px;font-weight:600;padding:9px 0 9px;display:grid;justify-items:center;gap:3px}
nav button.cur{color:var(--ink)}
nav button.cur svg{stroke-width:2.3}
#toast{position:fixed;left:50%;bottom:84px;transform:translateX(-50%);background:var(--ink);color:var(--paper);padding:10px 16px;border-radius:12px;font-size:14.5px;z-index:9;max-width:90vw}
#net{position:fixed;left:0;right:0;top:0;z-index:20;background:var(--tx);color:#fff;text-align:center;font-size:14.5px;font-weight:600;padding:9px 14px}
#login{min-height:100vh;display:grid;place-items:center;padding:20px}
#login form{width:min(340px,100%)}
#login .mark{font-size:24px;margin-bottom:22px}
progress{width:100%;height:10px;accent-color:var(--ink)}
@media(min-width:900px){
nav{top:0;right:auto;width:212px;flex-direction:column;border-top:0;border-right:1px solid var(--line);padding:78px 12px 0;gap:2px}
nav button{flex:none;display:flex;align-items:center;gap:12px;font-size:15px;padding:11px 12px;border-radius:10px}
nav button.cur{background:var(--press)}
header,main,#alarm{margin-left:212px}
header .mark{position:fixed;left:24px;top:20px;z-index:7}
header{justify-content:flex-end}
main{padding:4px 28px 40px}
#alarm{padding:0 28px 8px}
.rpt header,.rpt main{margin-left:0}
.rpt header .mark{position:static}
#toast{bottom:24px}
}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
a.btn{text-decoration:none}
</style>
</head>
<body>
<section id="login" hidden>
<form id="lf">
<div class="mark"><i>433</i>Gateway</div>
<label for="lu">Användarnamn</label>
<input id="lu" type="text" autocomplete="username" autocapitalize="off" spellcheck="false" required>
<label for="lp">Lösenord</label>
<input id="lp" type="password" autocomplete="current-password" required>
<p class="hint" id="lerr" style="margin:10px 0 0" hidden></p>
<div class="bar" style="margin-left:0"><button class="btn">Logga in</button></div>
<p class="hint" style="margin:18px 0 0">Den här enheten förblir inloggad tills du loggar ut.</p>
</form>
</section>
<div id="app" hidden>
<header>
<div class="mark"><i>433</i><span id="who">Gateway</span></div>
<div class="leds" title="Blinkar när gatewayen sänder och tar emot"><span class="tx" id="ltx">TX</span><span class="rx" id="lrx">RX</span></div>
<div class="clock" id="clk"></div>
</header>
<div id="alarm" role="alert" hidden></div>
<main id="v"></main>
<nav id="nav">
<button data-v="home"><svg viewBox="0 0 24 24"><path d="M4 11l8-7 8 7v8a1 1 0 0 1-1 1h-4v-6H9v6H5a1 1 0 0 1-1-1z"/></svg>Hem</button>
<button data-v="dev"><svg viewBox="0 0 24 24"><path d="M9.5 18h5M10.5 21h3M12 3a6 6 0 0 0-4 10.5c.7.7 1 1.5 1 2.5h6c0-1 .3-1.8 1-2.5A6 6 0 0 0 12 3z"/></svg>Enheter</button>
<button data-v="sch"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="8.5"/><path d="M12 7.5V12l3 2"/></svg>Scheman</button>
<button data-v="auto"><svg viewBox="0 0 24 24"><path d="M5 4v7a4 4 0 0 0 4 4h10M15 11l4 4-4 4"/></svg>Automationer</button>
<button data-v="set"><svg viewBox="0 0 24 24"><path d="M4 7h9M19 7h1M4 17h1M11 17h9"/><circle cx="16" cy="7" r="2.5"/><circle cx="8" cy="17" r="2.5"/></svg><span id="nset">Inställningar</span></button>
</nav>
</div>
<dialog id="dlg"><form method="dialog" id="df"></form></dialog>
<div id="toast" hidden role="status" aria-live="polite"></div>
<div id="net" hidden role="alert">Ingen kontakt med gatewayen. Försöker igen.</div>
<script>
const $=(s,r=document)=>r.querySelector(s),$$=(s,r=document)=>[...r.querySelectorAll(s)];
const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const PEN='<svg viewBox="0 0 24 24"><path d="M4 20l1-4L16.5 4.5a2.1 2.1 0 0 1 3 3L8 19z"/></svg>';
const RPT='http://433-repeater.local',GW='http://433-gateway.local';
const DAYS=['mån','tis','ons','tors','fre','lör','sön'];
const TZ=[['CET-1CEST,M3.5.0,M10.5.0/3','Sverige, Norge, Danmark'],['EET-2EEST,M3.5.0/3,M10.5.0/4','Finland'],['GMT0BST,M3.5.0/1,M10.5.0','Storbritannien'],['UTC0','UTC']];
let S=null,view=location.hash.slice(1)||'home',seq={tx:-1,rx:-1},tT,miss=0;
const dlg=$('#dlg'),df=$('#df');

// Två missade anrop i rad visar en rad överst om att gatewayen inte svarar. Ett lyckat anrop tar bort den.
function net(ok){miss=ok?0:miss+1;$('#net').hidden=miss<2}
async function api(p,d){
let r;
try{r=await fetch(p,d?{method:'POST',body:new URLSearchParams(d)}:{})}
catch(e){net(false);if(d)toast('Ingen kontakt med gatewayen. Försök igen.');throw e}
net(true);
if(r.status==401){showLogin();throw new Error('401')}
return r.json();
}
function toast(m){const t=$('#toast');t.textContent=m;t.hidden=false;clearTimeout(tT);tT=setTimeout(()=>t.hidden=true,3200)}
function showLogin(){$('#app').hidden=true;$('#login').hidden=false;$('#lu').focus()}
$('#lf').onsubmit=async e=>{
e.preventDefault();
const r=await (await fetch('/api/login',{method:'POST',body:new URLSearchParams({user:$('#lu').value.trim(),pw:$('#lp').value})})).json();
if(r.ok){$('#lp').value='';$('#login').hidden=true;load(true)}
else{const l=$('#lerr');l.hidden=false;l.textContent=r.err||'Fel användarnamn eller lösenord.'}
};

const pct=l=>Math.round((l+1)/16*100);
const hm=m=>{m=((m%1440)+1440)%1440;return String(m/60|0).padStart(2,'0')+':'+String(m%60).padStart(2,'0')};
const toMin=s=>{const p=s.split(':');return p[0]*60+ +p[1]};
const dev=id=>S.dev.find(d=>d.id==id),inp=id=>S.inp.find(d=>d.id==id);
// Regler kan också startas av en brandvarnare: 100 + plats, eller 200 för vilken som helst
const ruleSrc=id=>id==200?{name:'Någon brandvarnare',smk:1}:id>=100?(x=>x&&{name:x.name,smk:1})(S.smk.find(x=>x.id==id-100)):inp(id);
function daysTxt(d){if(d==127)return'varje dag';if(d==31)return'vardagar';if(d==96)return'helger';return DAYS.filter((_,i)=>d>>i&1).join(', ')||'ingen dag vald'}
function schMin(s){if(s.mode==0)return s.h*60+s.m;const b=s.mode==1?S.sun.rise:S.sun.set;return b?((toMin(b)+s.off)%1440+1440)%1440:-1}   // över midnatt: nästa dygn
function schWhen(s){if(s.mode==0)return hm(s.h*60+s.m);return(s.mode==1?'Soluppgång':'Solnedgång')+(s.off?(s.off>0?' + ':' − ')+Math.abs(s.off)+' min':'')}
const actTxt=(a,l)=>a==0?'släcks':a==1?'tänds':a==2?'dimras till '+pct(l)+' %':'växlar';

async function load(force){
try{S=await api('/api/state')}catch(e){return}
$('#app').hidden=false;$('#login').hidden=true;
document.body.classList.toggle('usr',!S.admin);document.body.classList.toggle('rpt',!!S.role);$('#who').textContent=S.role?'Repeater':'Gateway';$('#nset').textContent=S.admin?'Inställningar':'Konto';
if(!S.admin&&(view=='sch'||view=='auto'))view='home';
$('#clk').textContent=S.timeOk?S.time:'--:--';
for(const k of['tx','rx']){const n=S[k+'Seq'];if(seq[k]>=0&&n!=seq[k]){const el=$('#l'+k);el.classList.add('f');setTimeout(()=>el.classList.remove('f'),700)}seq[k]=n}
alarms();
const a=document.activeElement;
if(force||(view!='set'&&!(S.role&&a&&/^(INPUT|SELECT)$/.test(a.tagName))&&!(S.role&&$$('#v input').some(i=>i.value&&i.id!='wss'))&&!dlg.open&&!(a&&a.type=='range')))render();
}
// Larm visas överst i alla vyer tills någon kvitterar.
let alHtml='';
function alarms(){
const f=S.smk.filter(x=>x.al),box=$('#alarm');
document.title=f.length?'LARM: '+f.map(x=>x.name).join(', '):S.role?'433 Repeater':'433 Gateway';
const h=f.map(x=>{const d=x.at?new Date(x.at*1000):null,day=d&&d.toDateString()==new Date().toDateString()?'i dag':d?d.toLocaleDateString('sv-SE'):'';
return `<div class="fire"><div><b>Brandvarnare larmar: ${esc(x.name)}</b><small>${d?`Larmade ${day} kl. ${d.toLocaleTimeString('sv-SE',{hour:'2-digit',minute:'2-digit'})}.`:'Klockslaget är okänt.'} ${x.age<0?'':x.age<30?'Hörs nu.':'Hördes senast för '+ago(x.age)+' sedan.'}${['',' Mejl skickas.',' Mejl skickat.',' Mejlet gick inte iväg, nytt försök görs.',' Mejlet kunde inte skickas.'][x.ml]||''}${['',' Skickas med MQTT.',' Skickat med MQTT.',' MQTT-meddelandet kom inte fram, nytt försök görs.',' MQTT-meddelandet kunde inte skickas.'][x.mq]||''}</small><small>Larm och tryck på testknappen ser likadana ut här.</small></div><button class="btn" data-ack="${x.id}">Kvittera</button></div>`}).join('');
if(h!=alHtml){alHtml=h;box.innerHTML=h}
box.hidden=!f.length;
}
$('#alarm').onclick=async e=>{const b=e.target.closest('[data-ack]');if(!b)return;b.disabled=true;try{const r=await api('/api/smk/ack',{id:b.dataset.ack});if(!r.ok)toast(r.err)}finally{b.disabled=false}load(true)};
function go(v){view=v;history.replaceState(0,'','#'+v);render();scrollTo(0,0)}
$('#nav').onclick=e=>{const b=e.target.closest('button');if(b)go(b.dataset.v)};

function devRow(d,full){
return `<div class="row ${d.on?'on':''}" data-id="${d.id}">
${full?`<button class="ic star ${d.fav?'is':''}" data-a="fav" aria-label="Visa på Hem" aria-pressed="${!!d.fav}">★</button>`:'<span class="lamp"></span>'}
${full?`<button class="nm" data-a="edit" aria-label="Ändra ${esc(d.name)}"><b>${esc(d.name)}</b><small>${d.proto?'Biltema':(d.type?'Dimmer':'Brytare')+', kanal '+(d.unit+1)}${PEN}</small></button>`:`<div class="nm"><b>${esc(d.name)}</b><small>${d.on?(d.type?'På, '+pct(d.level)+' %':'På'):'Av'}</small></div>`}
<div class="rk"><button data-a="on" class="a ${d.on?'sel':''}">På</button><button data-a="off" class="${d.on?'':'sel'}">Av</button></div>
${d.type?`<input type="range" min="0" max="15" value="${d.level}" data-a="dim" aria-label="Ljusstyrka ${esc(d.name)}">`:''}
</div>`;
}
// Sensorer. Biltemas sensor sänder ungefär en gång i minuten; efter en kvarts tystnad visas en varning.
const SEN_OLD=900;
// Uppmätt frekvens. f i kHz, 0 = inte uppmätt.
const mhz=f=>(f/1000).toFixed(3).replace('.',',')+' MHz';
const frqBox=(f,how)=>`<label>Frekvens</label><div class="code"><span id="ftx">${f?mhz(f):'Inte uppmätt'}</span>${f?'<button type="button" class="lnk" id="bfrq">Mät om</button>':''}</div>
<p class="hint" style="margin:8px 0 0" id="fhi" ${f?'hidden':''}>${how}</p>`;
function frqBtn(k,id){const b=$('#bfrq',df);if(b)b.onclick=async()=>{b.disabled=true;const r=await api('/api/frq',{k,id});if(!r||!r.ok){b.disabled=false;return toast((r&&r.err)||'Det gick inte.')}b.hidden=true;$('#ftx',df).textContent='Inte uppmätt';$('#fhi',df).hidden=false;load()}}
const degC=t=>(t/10).toFixed(1).replace('.',',').replace('-','−')+' °C';
// Telldus/Proove F007TPH: ID:t rymmer kanalen från mikrobrytarna och om det är givaren i lådan (7) eller proben (8).
const isTp=ch=>ch==16;
const senOld=x=>x.age<0?S.up>SEN_OLD:x.age>SEN_OLD;
function senRow(x,full){
const old=senOld(x);
const st=old?`${x.age<0?'Inte hörd sedan start':'Inte hörd på '+ago(x.age)}${!full?'':isTp(x.ch)?'. Kontrollera batteriet. Har du ändrat kanal? Välj Byt ID.':'. Har du bytt batteri? Välj Byt ID.'}`:x.age<0?'Väntar på första mätningen':'Uppdaterad för '+ago(x.age)+' sedan';
return `<div class="row ${old?'old':''}" data-id="${x.id}">
<div class="nm"><b>${esc(x.name)}</b><small class="${old?'al':''}">${st}</small>${x.age>=0&&!x.b?'<small class="al">Lågt batteri</small>':''}</div>
<div class="val">${x.age<0?'–':degC(x.t)}${x.age>=0&&x.h?`<small>${x.h} % fukt</small>`:''}</div>
${full?`<button class="ic" data-a="senedit" aria-label="Ändra ${esc(x.name)}">${PEN}</button>`:''}</div>`;
}
function upcoming(){
if(!S.timeOk)return[];
const now=toMin(S.time),out=[];
for(let day=0;day<2;day++)for(const s of S.sch){
const d=dev(s.dev);if(!s.en||!d)continue;
const m=schMin(s),wd=(S.wd+day)%7;
if(m<0||!(s.days>>wd&1)||(day==0&&m<=now))continue;
out.push({k:day*1440+m,t:hm(m),x:`${esc(d.name)} ${actTxt(s.act,s.lvl)}`,d:day});
}
return out.sort((a,b)=>a.k-b.k).slice(0,4);
}
const V={
home(){
const f=S.dev.filter(d=>d.fav),u=upcoming();
let h=`<h1>${S.dev.some(d=>d.on)?S.dev.filter(d=>d.on).length+' av '+S.dev.length+' är på':'Allt är släckt'}</h1>`;
if(!S.dev.length)h+=S.admin?`<p>Det finns inga enheter ännu. Lägg till din första lampa eller brytare, så kan du styra den härifrån.</p><div class="bar"><button class="btn" data-a="newdev">Lägg till enhet</button></div>`:'<p>Det finns inga enheter ännu. Be administratören lägga till dem.</p>';
else if(!f.length)h+=`<p>Inga favoriter ännu. ${S.admin?'Tryck på stjärnan vid en enhet för att få den hit.':'Alla enheter finns under Enheter.'}</p><div class="bar"><button class="btn q" data-go="dev">Öppna Enheter</button></div>`;
else h+=`<div class="grid">${f.map(d=>devRow(d)).join('')}</div>`;
if(S.dev.length>1)h+=`<div class="bar"><button class="btn q" data-a="alloff">Släck allt</button></div>`;
if(S.sen.length)h+=`<h2>Sensorer</h2><div class="grid">${S.sen.map(x=>senRow(x)).join('')}</div>`;
if(u.length)h+=`<h2>Kommande</h2><div class="up">${u.map(x=>`<div><time>${x.t}</time><span>${x.x}${x.d?' i morgon':''}</span></div>`).join('')}</div>`;
if(S.sun.rise)h+=`<p class="hint" style="margin-top:16px">Solen går upp ${S.sun.rise} och ner ${S.sun.set}.</p>`;
if(S.admin&&S.rpt.on&&!S.rpt.up&&S.up>60)h+=`<p class="hint" style="margin-top:16px;color:var(--tx)">Repeatern svarar inte${S.rpt.age<0?'':' sedan '+ago(S.rpt.age)}. Kontrollera att den har ström och WiFi.</p>`;
if(!S.radio)h+=`<p class="hint" style="margin-top:16px;color:var(--tx)">Radiomodulen svarar inte. Kontrollera att CC1101-modulen sitter rätt.</p>`;
return h;
},
dev(){
return `<h1>Enheter</h1>
${S.dev.length?`<div class="${S.admin?'list':'grid'}">${S.dev.map(d=>devRow(d,S.admin)).join('')}</div>`:'<p>En enhet är en mottagare som gatewayen styr, till exempel ett Nexa-uttag eller en dimmer.</p>'}
${S.admin?`<div class="bar"><button class="btn" data-a="newdev">Lägg till enhet</button></div>
<h2>Sensorer</h2>
<p class="hint">Temperatursensorer som stöds: Biltema art.nr 84-0815 och Telldus/Proove F007TPH. Andra sensorer med protokollet Nexus eller Fine Offset WH2 kan också fungera.</p>
${S.sen.length?`<div class="list">${S.sen.map(x=>senRow(x,true)).join('')}</div>`:''}
<div class="bar"><button class="btn q" data-a="newsen">Lägg till sensor</button></div>
<h2>Brandvarnare</h2>
<p class="hint">Brandvarnare som stöds: Biltema art.nr 21-8005. Gatewayen är ett komplement och ersätter inte att brandvarnarna hörs i hela bostaden.</p>
${S.smk.length?`<div class="list">${S.smk.map(x=>`<div class="row" data-id="${x.id}"><div class="nm"><b>${esc(x.name)}</b><small class="${x.al?'al':''}">${x.al?'Larm, inte kvitterat':x.age<0?'Inte hörd sedan gatewayen startade':'Senast hörd för '+ago(x.age)+' sedan'}</small></div><button class="ic" data-a="smkedit" aria-label="Ändra ${esc(x.name)}">${PEN}</button></div>`).join('')}</div>`:''}
<div class="bar"><button class="btn q" data-a="newsmk">Lägg till brandvarnare</button></div>`:''}`;
},
sch(){
const tm=s=>{const m=schMin(s);return m<0?1e4:m};
const r=[...S.sch].sort((a,b)=>tm(a)-tm(b)||a.id-b.id).map(s=>{const d=dev(s.dev);return `<div class="row" data-id="${s.id}">
<input type="checkbox" class="sw" data-a="schen" ${s.en?'checked':''} aria-label="Aktivt">
<div class="nm"><b>${schWhen(s)}${s.mode&&schMin(s)>=0?' ('+hm(schMin(s))+')':''}</b><small>${d?esc(d.name):'?'} ${actTxt(s.act,s.lvl)}, ${daysTxt(s.days)}</small></div>
<button class="ic" data-a="schedit" aria-label="Ändra schema">${PEN}</button></div>`}).join('');
return `<h1>Scheman</h1>
${!S.timeOk?'<p class="hint" style="color:var(--tx)">Klockan är inte synkad ännu, så scheman körs inte. Kontrollera internetanslutningen.</p>':''}
${r?`<div class="list">${r}</div>`:'<p>Ett schema tänder eller släcker en enhet vid ett klockslag, eller när solen går upp eller ner.</p>'}
<div class="bar"><button class="btn" data-a="newsch" ${S.dev.length?'':'disabled'}>Lägg till schema</button></div>`;
},
auto(){
const EV=['slår av','slår på','används'],CO=['','Bara när det är mörkt ute','Bara när det är ljust ute'];
const r=S.rule.map(x=>{const i=ruleSrc(x.inp),d=dev(x.dev);return `<div class="row" data-id="${x.id}">
<input type="checkbox" class="sw" data-a="ruleen" ${x.en?'checked':''} aria-label="Aktiv">
<div class="nm wrap"><b>När <strong>${i?esc(i.name):'?'}</strong> ${i&&i.smk?'larmar':EV[x.ev]}: <strong>${d?esc(d.name):'?'}</strong> ${actTxt(x.act,x.lvl)}${x.revert?', återställs efter '+x.revert+' min':''}</b>${x.cond?`<small>${CO[x.cond]}</small>`:''}</div>
<button class="ic" data-a="ruleedit" aria-label="Ändra regel">${PEN}</button></div>`}).join('');
const t=S.inp.map(i=>`<div class="row" data-id="${i.id}"><div class="nm"><b>${esc(i.name)}</b><small>${i.last<0?'Inte hörd sedan start':'Senast hörd för '+ago(i.last)+' sedan'}</small></div>
<button class="ic" data-a="inpedit" aria-label="Ändra ${esc(i.name)}">${PEN}</button></div>`).join('');
const sr=S.srule.map(x=>{const q=S.sen.find(y=>y.id==x.sen),d=dev(x.dev);return `<div class="row" data-id="${x.id}">
<input type="checkbox" class="sw" data-a="sren" ${x.en?'checked':''} aria-label="Aktiv">
<div class="nm wrap"><b>När <strong>${q?esc(q.name):'?'}</strong> är ${x.dir?'under':'över'} ${srVal(x.what,x.lim)}: <strong>${d?esc(d.name):'?'}</strong> ${x.act==0?'stängs av':x.act==1?'slås på':'dimras till '+pct(x.lvl)+' %'}${x.back?`, ${x.act==0?'slås på':'stängs av'} igen ${x.dir?'över':'under'} ${srVal(x.what,x.blim)}`:''}</b>${x.en&&x.active?'<small>Gränsen är passerad nu</small>':''}</div>
<button class="ic" data-a="sredit" aria-label="Ändra sensorregel">${PEN}</button></div>`}).join('');
return `<h1>Automationer</h1>
${r?`<div class="list">${r}</div>`:'<p>En regel låter en fjärrkontroll, rörelsevakt, dörrsensor eller brandvarnare styra dina enheter via gatewayen.</p>'}
<div class="bar"><button class="btn" data-a="newrule" ${(S.inp.length||S.smk.length)&&S.dev.length?'':'disabled'}>Lägg till regel</button></div>
<h2>Temperatur och luftfuktighet</h2>
${sr?`<div class="list">${sr}</div>`:`<p class="hint">${S.sen.length?'En sensorregel styr en enhet efter ett mätvärde, till exempel en fläkt när fukten är hög.':'Lägg först till en sensor under Enheter. Sedan kan den till exempel starta en fläkt när fukten är hög.'}</p>`}
<div class="bar"><button class="btn q" data-a="newsr" ${S.sen.length&&S.dev.length?'':'disabled'}>Lägg till sensorregel</button></div>
<h2>Sändare som gatewayen lyssnar på</h2>
${t?`<div class="list">${t}</div>`:'<p class="hint">Lägg till en fjärrkontrollknapp eller sensor här, så kan du använda den i en regel.</p>'}
<div class="bar"><button class="btn q" data-a="newinp">Lägg till sändare</button></div>`;
},
set(){
const pw=pwBox,look=lookBox();
if(!S.admin)return `<h1>Konto</h1><p>Inloggad som ${esc(S.user)}. Du kan tända och släcka de enheter som administratören har gett dig.</p>${look}<h2>Byt lösenord</h2>${pw}<div class="bar"><button class="btn q" data-a="logout">Logga ut</button></div>`;
return `<h1>Inställningar</h1>
<div class="box"><dl class="kv"><dt>Nätverk</dt><dd>${esc(S.ssid)} (${S.rssi} dBm)</dd><dt>Adress</dt><dd>${S.ip}, 433-gateway.local</dd><dt>Radio</dt><dd>${S.radio?'CC1101 ansluten':'Svarar inte'}<button type="button" class="lnk" data-a="radiotest" style="margin-left:12px;padding:0">Testa mottagning</button></dd><dt>Version</dt><dd>v${S.fw}${S.prevFw?' (tidigare v'+esc(S.prevFw)+')':''}</dd><dt>Byggd</dt><dd>${esc(S.build)}</dd><dt>Drifttid</dt><dd>${ago(S.up)}</dd><dt>Utvecklad med</dt><dd>Nexa LYCT-705 och MYCR-250, Biltema 35-0136, Biltema temperatursensor 84-0815, Biltema brandvarnare 21-8005</dd></dl></div>
${look}
<h2>Användare</h2>
<p class="hint">Användare kan tända, släcka och dimra enheter, men inte ändra något. Du är inloggad som ${esc(S.user)}.</p>
${S.users.filter(u=>!u.admin).length?`<div class="list">${S.users.filter(u=>!u.admin).map(u=>`<div class="row" data-id="${u.id}"><div class="nm"><b>${esc(u.name)}</b><small>${u.all?'Får styra alla enheter':'Får styra '+S.dev.filter(d=>u.devs>>>d.id&1).length+' av '+S.dev.length+' enheter'}</small></div><button class="ic" data-a="useredit" aria-label="Ändra ${esc(u.name)}">${PEN}</button></div>`).join('')}</div>`:''}
<div class="bar"><button class="btn q" data-a="newuser">Lägg till användare</button></div>
<h2>Repeater</h2>
<div class="box">${rptBox()}</div>
<h2>Mejl vid brandlarm</h2>
<div class="box"><p style="margin-top:0">${S.mail?`På. Skickas till ${esc(S.mailTo.split(',').join(', '))}.`:S.mailTo?'Avstängt.':'Inte inställt.'}</p>
<p class="hint">När en brandvarnare larmar skickas ett mejl direkt, med ämnet ”Brandlarm - ” och brandvarnarens namn.</p>
<div class="bar" style="margin-left:0"><button class="btn" data-a="mailset">${S.mailTo?'Ändra mejlkonto':'Ställ in mejl'}</button>${S.mailTo?'<button class="btn q" data-a="mailtest">Skicka testmejl</button>':''}</div>
<p id="mst" aria-live="polite" style="margin:12px 0 0" hidden></p></div>
<h2>MQTT brandvarnare</h2>
<div class="box"><p style="margin-top:0">${S.mq?`På. Skickas till ${esc(S.mqHost)}, ämnet ${esc(S.mqTopic)}.`:S.mqHost?'Avstängt.':'Inte inställt.'}</p>
<p class="hint">När en brandvarnare larmar skickas ett MQTT-meddelande direkt, med brandvarnarens namn som text. Det kan till exempel starta ett flöde i Homey.</p>
<div class="bar" style="margin-left:0"><button class="btn" data-a="mqset">${S.mqHost?'Ändra MQTT':'Ställ in MQTT'}</button>${S.mqHost?'<button class="btn q" data-a="mqtest">Skicka testmeddelande</button>':''}</div>
<p id="mqs" aria-live="polite" style="margin:12px 0 0" hidden></p></div>
<h2>Byt ditt lösenord</h2>${pw}
${wifiBox()}
<h2>Plats och tid</h2>
<div class="box"><p class="hint">Platsen används för att räkna ut soluppgång och solnedgång.</p>
<div class="two"><div><label for="slat">Latitud</label><input id="slat" type="number" step="0.01" value="${S.lat}"></div><div><label for="slon">Longitud</label><input id="slon" type="number" step="0.01" value="${S.lon}"></div></div>
<label for="stz">Tidszon</label><select id="stz">${TZ.map(t=>`<option value="${t[0]}" ${t[0]==S.tz?'selected':''}>${t[1]}</option>`).join('')}</select>
<div class="bar" style="margin-left:0"><button class="btn" data-a="saveset">Spara plats och tid</button></div></div>
${sysBox()}`;
},
rep(){
if(!S.admin)return `<h1>Repeater</h1><p>Den här enheten är en repeater. Lamporna styrs från huvudenheten.</p><div class="bar"><a class="btn" href="${GW}">Öppna huvudenheten</a><button class="btn q" data-a="logout">Logga ut</button></div>`;
const x=S.rpt;
return `<h1>${x.up?'Ansluten till huvudenheten':'Ingen kontakt med huvudenheten'}</h1>
<p>${x.up?'Det repeatern hör skickas till huvudenheten, och huvudenhetens kommandon sänds ut även härifrån.':'Kontrollera att huvudenheten är igång på samma nätverk och att koden stämmer. Repeatern försöker på nytt varannan sekund.'}</p>
${x.smk?'<p style="color:var(--tx);font-weight:650">En brandvarnare har hörts, men huvudenheten har inte svarat än.</p>':''}
<div class="bar" style="margin-bottom:16px"><a class="btn" href="${x.ip?'http://'+esc(x.ip):GW}">Öppna huvudenheten</a></div>
<div class="box"><dl class="kv"><dt>Huvudenhet</dt><dd>${x.ip?esc(x.ip)+(x.fw?', v'+esc(x.fw):''):'Inte hittad än'}</dd><dt>Nätverk</dt><dd>${esc(S.ssid)} (${S.rssi} dBm)</dd><dt>Adress</dt><dd>${S.ip}, 433-repeater.local</dd><dt>Radio</dt><dd>${S.radio?'CC1101 ansluten':'Svarar inte'}<button type="button" class="lnk" data-a="radiotest" style="margin-left:12px;padding:0">Testa mottagning</button></dd><dt>Version</dt><dd>v${S.fw}${S.prevFw?' (tidigare v'+esc(S.prevFw)+')':''}</dd><dt>Drifttid</dt><dd>${ago(S.up)}</dd></dl>${x.fw&&x.fw!=S.fw?'<p class="hint" style="margin:12px 0 0;color:var(--tx)">Enheterna har olika versioner. Uppdatera båda till samma.</p>':''}</div>
<h2>Repeater</h2>
<div class="box"><p class="hint">Stänger du av repeatern startar enheten om som vanlig gateway på 433-gateway.local. Enheter och regler som fanns i den innan kommer tillbaka. Det går bara om ingen annan enhet på nätverket har det namnet.</p>
<div class="bar" style="margin-left:0"><button class="btn" data-a="rptoff">Stäng av repeatern</button><button class="btn q" data-a="rptcode">Byt kod</button></div>
<p id="rer" role="alert" style="margin:12px 0 0;color:var(--tx);font-weight:650" hidden></p></div>
<h2>Byt ditt lösenord</h2>${pwBox}
${lookBox()}
${wifiBox()}
${sysBox()}`;
}};
const pwBox=`<div class="box"><label for="po">Nuvarande lösenord</label><input id="po" type="password" autocomplete="current-password">
<label for="pn">Nytt lösenord</label><input id="pn" type="password" autocomplete="new-password" minlength="6">
<div class="bar" style="margin-left:0"><button class="btn" data-a="savepw">Byt lösenord</button></div></div>`;
const lookBox=()=>`<h2>Utseende</h2><div class="box"><label for="sth" style="margin-top:0">Färgläge i den här webbläsaren</label><select id="sth" data-a="theme">${opts([['','Följ enhetens inställning'],['light','Ljust'],['dark','Mörkt']],document.documentElement.dataset.theme||'')}</select></div>`;
// Rutan i huvudenheten. Repeatern själv har en egen sida, V.rep.
function rptBox(){
const x=S.rpt;
if(!x.on)return `<p class="hint">En andra 433 Gateway kan bli repeater och ge täckning där den här inte når, till exempel på en annan våning. Den ansluter via WiFi. Allt styrs fortfarande härifrån.</p>
<div class="bar" style="margin-left:0"><button class="btn" data-a="rptnew">Lägg till repeater</button><button class="btn q" data-a="rptcode">Gör den här enheten till repeater</button></div>`;
const st=x.up?`<b>Ansluten.</b> ${x.ip}, WiFi ${x.rssi} dBm${x.fw?', v'+esc(x.fw):''}`:x.age<0?'<b>Väntar på repeatern.</b> Den har inte anslutit sedan start.':`<b>Ingen kontakt</b> sedan ${ago(x.age)}. Kontrollera att repeatern har ström och WiFi.`;
return `<p style="margin-top:0">${st}</p>
${x.up&&!x.radio?'<p class="hint" style="color:var(--tx)">Repeaterns radiomodul svarar inte.</p>':''}${x.up&&x.fw&&x.fw!=S.fw?'<p class="hint" style="color:var(--tx)">Enheterna har olika versioner. Uppdatera båda till samma.</p>':''}
<label class="chk"><input type="checkbox" data-a="rptrelay" ${x.relay?'checked':''}> Sänd fjärrkontrollernas tryck vidare</label>
<p class="hint" style="margin:8px 0 0">Ett tryck som ena enheten hör sänds från den andra när knappen släpps. Det gäller fjärrkontroller som är tillagda som enhet eller sändare, men inte dimrar, eftersom de kan börja ändra ljusstyrkan av ett extra tryck. Styr en fjärrkontroll en dimmer direkt, lägg till den som enhet av typen Dimmer.</p>
<div class="bar" style="margin-left:0"><a class="btn q" href="${RPT}">Öppna repeatern</a><button class="btn q" data-a="rptnew">Ny kod</button><button class="btn warn" data-a="rptdel">Ta bort</button></div>`;
}
const wifiBox=()=>`<h2>WiFi</h2>
<div class="box"><p class="hint">Byt nätverk eller WiFi-lösenord. Gatewayen startar om och ansluter. Om det misslyckas startar WiFi-nätet ${S.role?'433-Repeater':'433-Gateway'} så att du kan försöka igen.</p>
<label for="wss">Nätverkets namn</label><input id="wss" type="text" maxlength="32" value="${esc(S.ssid)}" autocapitalize="off">
<label for="wpw">WiFi-lösenord</label><input id="wpw" type="password" maxlength="64" autocomplete="off">
<div class="bar" style="margin-left:0"><button class="btn" data-a="savewifi">Spara och anslut</button></div></div>`;
const sysBox=()=>`<h2>Uppdatera firmware</h2>
<div class="box"><p>Installerad version: <b>v${S.fw}</b></p>
<p class="hint">Välj den .bin-fil som Arduino IDE skapar med Sketch, Export Compiled Binary. Enheter, scheman, regler och användare finns kvar efter uppdateringen.</p>
<input type="file" id="fw" accept=".bin" data-a="fwfile"><p id="fwi" style="margin:12px 0 0" aria-live="polite" hidden></p><progress id="fwp" max="100" value="0" hidden style="margin-top:12px"></progress>
<div class="bar" style="margin-left:0"><button class="btn" data-a="ota">Uppdatera firmware</button></div></div>
<h2>System</h2>
<div class="bar"><button class="btn q" data-a="logout">Logga ut</button><button class="btn q" data-a="reboot">Starta om</button><button class="btn warn" data-a="factory">Fabriksåterställ</button></div>
<p class="hint" style="margin-top:14px">Du kan också fabriksåterställa utan att logga in: håll BOOT-knappen på kortet intryckt i 20 sekunder.</p>`;
function ago(s){if(s<60)return s+' s';if(s<3600)return(s/60|0)+' min';if(s<86400)return(s/3600|0)+' h';return(s/86400|0)+' dygn'}
function render(){
if(!V[view]||view=='rep')view='home';
$('#v').innerHTML=S.role?V.rep():V[view]();
$$('#nav button').forEach(b=>{const c=b.dataset.v==view;b.classList.toggle('cur',c);c?b.setAttribute('aria-current','page'):b.removeAttribute('aria-current')});
}

/* ---- dialogs ---- */
function openDlg(title,body,onSave,onDel,after,delMsg){
let busy=false;
df.innerHTML=`<h3>${title}</h3>${body}<div class="dfoot">${onDel?'<button type="button" class="lnk sp" data-x="del" style="color:var(--tx)">Ta bort</button>':'<span class="sp"></span>'}<button type="button" class="btn q" data-x="no">Avbryt</button><button type="button" class="btn" data-x="ok">Spara</button></div>`;
df.onclick=async e=>{
const x=e.target.dataset.x;if(!x||busy)return;
if(x=='no')return dlg.close();
let r;
if(x=='del'&&!confirm(delMsg||'Ta bort?'))return;
if(x=='ok'&&!df.reportValidity())return;
busy=true;                                             // ett andra tryck medan gatewayen svarar ska inte spara en gång till
try{
if(x=='del')await onDel();
else{r=await onSave();if(r&&r.ok===false)return toast(r.err||'Det gick inte att spara.')}
}finally{busy=false}
dlg.close();await load(true);if(after&&r&&x=='ok')after(r);
};
dlg.showModal();
}
const val=id=>$('#'+id,df).value;
const opts=(a,sel)=>a.map(o=>`<option value="${o[0]}" ${o[0]==sel?'selected':''}>${esc(o[1])}</option>`).join('');
// p = 1 för en Biltema-sändare: c är fjärr-ID och u knappens halvbyte
const codeTxt=(p,c,u)=>p?'Biltema, fjärr-ID '+hx(c,4)+', knapp '+GTU[u][0]:'ID '+c+', kanal '+(u+1);
const codeBox=(c,u,p=0,has=!!c)=>`<label>Radiokod</label><div class="code"><span id="ctx">${has?codeTxt(p,c,u):'Ingen kod vald'}</span><input type="hidden" id="fcode" value="${c}"><input type="hidden" id="funit" value="${u}"><input type="hidden" id="fsys" value="${p}"><input type="hidden" id="fhas" value="${has?1:0}">`;
// Lyssnar efter en fjärrkontroll. bilt = ta även emot Biltema (sändare i automationer).
async function learn(bilt){
const t=$('#ctx',df);t.textContent='Lyssnar. Tryck på knappen på fjärrkontrollen eller utlös sensorn.';
const set=(p,c,u)=>{$('#fcode',df).value=c;$('#funit',df).value=u;$('#fsys',df).value=p;$('#fhas',df).value=1;
const o=bilt===true&&S.inp.find(x=>(x.proto||0)==p&&x.code==c&&x.unit==u&&x.id!=curInp);
const m=codeTxt(p,c,u)+(o?'. Finns redan som sändaren '+o.name+'.':'');t.textContent=m;return tune(p,c,m)};
// Gatewayen mäter frekvensen medan knappen hålls in. Det går att spara utan, då mäts den vid ett senare tryck.
const tune=async(p,c,m)=>{
const here=()=>dlg.open&&t.isConnected&&$('#fcode',df).value==c;
const say=x=>{t.textContent=m+(m.endsWith('.')?' ':'. ')+x};
for(let i=0;i<40&&here();i++){
const q=await api('/api/rx'),f=q&&(p?q.bfr:q.f);
if(!here())return;
if(f)return say('Frekvens '+mhz(f)+'.');
say('Håll in knappen ett par sekunder så mäts frekvensen.');
await new Promise(r=>setTimeout(r,600));
}
if(here())say('Frekvensen hann inte mätas. Du kan spara ändå, den mäts när knappen används.');
};
let r=await api('/api/rx');const s0=r.seq;let b0=r.bseq;
for(let i=0;i<50&&dlg.open;i++){
await new Promise(r=>setTimeout(r,600));
r=await api('/api/rx');
if(r.seq!=s0)return set(0,r.code,r.unit);
if(bilt===true&&r.bseq!=b0){
b0=r.bseq;const d=biltDec(r.b[r.b.length-1]),g=GTU[d.unit];
if(g&&(g[1].includes(d.n4)||g[2].includes(d.n4)))return set(1,d.sys,d.unit);
}
}
if(dlg.open)t.textContent='Hörde ingenting. Försök igen närmare gatewayen.';
}
const cds=x=>x.value.trim().split(/[\s,;]+/).filter(Boolean).map(v=>v.toUpperCase());
// Biltema 35-0136 använder protokollet GT-9000 version 1 (känt från FHEM-modulen SD_GT). Koden består av
// sex halvbytes: fjärr-ID, tre kedjade halvbytes, läge och knapp. Varje halvbyte i kedjan är nästa
// halvbyte XOR en tabell på den själv, så en hel kod går att räkna fram från fjärr-ID, knapp och läge.
// Tabellerna står i rc-switch-form; koderna i fälten är rtl_433-form, alltså inverterade.
// Protokollet finns i två varianter med olika tabeller. Enligt pilight (quigg_gt9000.c) avgör fjärr-ID:ts
// första siffra vilken som gäller: 0, 4, 8 och C är variant 2, alla andra variant 1. Biltemas fjärr är
// variant 1 (uppmätt ID 3C12), och tabellerna här är variant 1. Nya koder får därför alltid börja på 3.
const GTH=[0,9,15,4,10,13,5,11,3,2,1,7,14,6,12,8],GTI=[];GTH.forEach((v,i)=>{GTI[v]=i});
const GTU={12:['A',[10,6,1,5],[7,2,8,11]],5:['B',[15,14,0,3],[13,4,12,9]],14:['C',[7,2,8,11],[10,6,1,5]],7:['D',[13,4,12,9],[15,14,0,3]],2:['Alla',[7,2,8,11],[10,6,1,5]]};
const hx=(v,n)=>v.toString(16).toUpperCase().padStart(n,'0');
function biltEnc(sys,unit,n4){
const n3=GTI[n4^sys&15],n2=GTI[n3^sys>>4&15],n1=GTI[n2^sys>>8&15];
return ~(sys>>12<<20|n1<<16|n2<<12|n3<<8|n4<<4|unit)&0xFFFFFF;
}
function biltDec(code){
const v=~code&0xFFFFFF,n=i=>v>>20-4*i&15;
return {sys:n(0)<<12|(n(2)^GTH[n(1)])<<8|(n(3)^GTH[n(2)])<<4|n(4)^GTH[n(3)],unit:n(5),n4:n(4)};
}
const biltV2=sys=>!(sys>>12&3);
// Nästa lediga av gatewayens färdiga koder (S.bpool): först de som aldrig har delats ut, sedan de som har
// använts av en borttagen enhet (S.bused har en bit per kod). cur är koden som står i fältet nu, så att
// Ny kod går vidare till nästa. Är alla upptagna slumpas ett fjärr-ID som börjar på 3. i = -1 då.
const biltNew=(used,cur)=>{
const pool=S.bpool||[],free=pool.map((y,i)=>({y,i,old:S.bused>>>i&1})).filter(x=>!used.includes(x.y));
const c=free.filter(x=>!x.old).concat(free.filter(x=>x.old));
if(c.length)return c[(c.findIndex(x=>x.y==cur)+1)%c.length];
let y;do y=0x3000|Math.floor(Math.random()*4096);while(used.includes(y)||pool.includes(y));return {y,i:-1};
};
const biltSet=(sys,unit)=>({con:GTU[unit][1].map(x=>hx(biltEnc(sys,unit,x),6)).join(' '),coff:GTU[unit][2].map(x=>hx(biltEnc(sys,unit,x),6)).join(' ')});
// "Fjärr-ID 3C12, knapp A" om alla koder hör till samma fjärr och knapp, annars tom text
function biltInfo(con,coff){
const a=con.map(h=>[biltDec(parseInt(h,16)),1]).concat(coff.map(h=>[biltDec(parseInt(h,16)),2]));
if(!a.length||a.some(([d,k])=>d.sys!=a[0][0].sys||d.unit!=a[0][0].unit||!GTU[d.unit]||!GTU[d.unit][k].includes(d.n4)))return '';
const pn=(S.bpool||[]).indexOf(a[0][0].sys);
return `Fjärr-ID ${hx(a[0][0].sys,4)}, knapp ${GTU[a[0][0].unit][0]}.`+(pn>=0&&a[0][0].unit==12?` Kod nr ${pn+1} av ${S.bpool.length}.`:'')+(biltV2(a[0][0].sys)?` ID:t börjar på ${hx(a[0][0].sys>>12,1)} och hör till en annan variant av protokollet, så mottagaren kan missa de flesta kommandon. Tryck Ny kod, spara och para mottagaren igen.`:'');
}
let recStop=null,bgen=false;
// Biltema: samla koderna som fjärrkontrollen växlar mellan. which = 'con' (På) eller 'coff' (Av).
async function record(which){
if(recStop)return recStop();
const f=$('#f'+which,df),o=$('#f'+(which=='con'?'coff':'con'),df),st=$('#rst',df),btn=$('#b'+which,df);
const lbl=which=='con'?'På':'Av',oth=which=='con'?'Av':'På',say=t=>{st.textContent=t};
if(bgen){f.value='';o.value='';bgen=false}
let run=true,got=cds(f);recStop=()=>{run=false};
if(got.length>=4){got=[];f.value=''}
btn.textContent='Stoppa';
say(`Lyssnar. Tryck ${lbl} på fjärrkontrollen fyra gånger med ett par sekunder emellan.`);
let bf=0,seen=((await api('/api/rx'))||{}).bseq||0;const t0=Date.now();
while(run&&dlg.open&&f.isConnected&&got.length<4&&Date.now()-t0<40000){
await new Promise(r=>setTimeout(r,350));
const r=await api('/api/rx');if(!r||!r.b)continue;
if(r.bfr)bf=r.bfr;
const k=Math.min(r.bseq-seen,r.b.length);seen=r.bseq;
for(const c of k>0?r.b.slice(-k):[]){
const h=c.toString(16).toUpperCase().padStart(6,'0');
if(cds(o).includes(h)){say(`${h} är redan sparad som ${oth}. Kontrollera att du trycker ${lbl}.`);continue}
if(got.includes(h)||got.length>=4)continue;
got.push(h);f.value=got.join(' ');say(`${got.length} av 4 koder för ${lbl}.${got.length<4?' Tryck igen.':''}`);
}
}
recStop=null;
if(!dlg.open||!btn.isConnected)return;
btn.textContent='Spela in';
if(got.length>=4)say(`Alla fyra koderna för ${lbl} är inspelade. ${cds(o).length?biltInfo(cds($('#fcon',df)),cds($('#fcoff',df))):''}`);
else if(!got.length)say(run?'Hörde ingenting. Håll fjärrkontrollen någon meter från gatewayen och försök igen.':'');
else say(`${got.length} av 4 koder för ${lbl}. Det räcker för att styra, men spela in igen för att få med alla.`);
if(got.length&&bf)st.textContent+=' Frekvens '+mhz(bf)+'.';
}
function devDlg(d){
const n=!d;d=d||{id:-1,name:'',type:0,proto:0,code:1+Math.floor(Math.random()*67108862),unit:0,fav:1};
if(recStop)recStop();
openDlg(n?'Ny enhet':'Ändra enhet',`
<label for="fname">Namn</label><input id="fname" type="text" maxlength="30" required value="${esc(d.name)}" placeholder="Till exempel Fönsterlampa">
<label for="fproto">System</label><select id="fproto">${opts([[0,'Nexa och kompatibla'],[1,'Biltema 35-0136']],d.proto||0)}</select>
<div id="pnexa">
<label for="ftype">Typ</label><select id="ftype">${opts([[0,'Brytare, av och på'],[1,'Dimmer']],d.type)}</select>
${codeBox(d.code||1+Math.floor(Math.random()*67108862),d.unit)}<button type="button" class="lnk" id="bnew">Ny kod</button><button type="button" class="lnk" id="blearn">Kopiera från fjärrkontroll</button></div>
${n?'<p class="hint" style="margin:8px 0 0">En ny kod är unik för den här enheten. När du sparar får du hjälp att para mottagaren med koden. Kopierar du koden från en fjärrkontroll som redan är parad behövs ingen ny parning.</p>':''}
</div>
<div id="pbilt">
<p class="hint" style="margin:14px 0 0">Med en ny kod blir gatewayen en egen fjärrkontroll för enheten, och mottagaren paras med den. Vill du i stället följa en knapp på en riktig fjärrkontroll spelar du in dess På och Av.</p>
<button type="button" class="lnk" id="bgen" style="margin-top:6px">Ny kod</button>
<div class="lr"><label for="fcon">Koder för På</label><button type="button" class="lnk" id="bcon">Spela in</button></div>
<input id="fcon" class="cds" type="text" autocomplete="off" autocapitalize="characters" spellcheck="false" value="${esc(d.con||'')}" placeholder="Till exempel C0B4A3 C96C93">
<div class="lr"><label for="fcoff">Koder för Av</label><button type="button" class="lnk" id="bcoff">Spela in</button></div>
<input id="fcoff" class="cds" type="text" autocomplete="off" autocapitalize="characters" spellcheck="false" value="${esc(d.coff||'')}" placeholder="Till exempel C44983 C25FD3">
<p class="hint" id="rst" style="margin:8px 0 0;min-height:1.4em" aria-live="polite"></p>
</div>
${n?'':`<label>Sändfrekvens</label><div class="code"><span id="ftx">${mhz(d.tf)}</span>${d.f?'<button type="button" class="lnk" id="bfrq">Mät om</button>':''}</div>
<p class="hint" style="margin:8px 0 0">${d.f?'Uppmätt på fjärrkontrollen med samma kod.':d.tf!=433920?`Samma som dina ${d.proto?'Biltema':'Nexa'}-fjärrkontroller.`:'Standardfrekvensen. När en fjärrkontroll i samma system är uppmätt används dess frekvens.'}</p><p class="hint" id="fhi" hidden>Håll in en knapp på fjärrkontrollen ett par sekunder, så mäts frekvensen.</p>`}
${n?'':'<p class="hint" style="margin:8px 0 0"><button type="button" class="lnk" id="bpair">Para mottagaren igen</button></p>'}
<label class="chk" style="margin-top:16px"><input type="checkbox" id="ffav" ${d.fav?'checked':''}> Visa på Hem</label>`,
()=>{if(recStop)recStop();return api('/api/dev/save',{id:d.id,name:val('fname'),proto:val('fproto'),type:val('ftype'),code:val('fcode'),unit:val('funit'),con:val('fcon'),coff:val('fcoff'),fav:$('#ffav',df).checked?1:0})},
n?null:()=>api('/api/dev/del',{id:d.id}),
n?r=>{const x=dev(r.id);if(x)pairDlg(x)}:null,n?'':`Ta bort ${d.name}? Scheman och regler för enheten tas också bort.`);
const fc=$('#fcon',df),fo=$('#fcoff',df),st=$('#rst',df);
const gen=()=>{
if(recStop)recStop();
const used=S.dev.filter(x=>x.con).map(x=>biltDec(parseInt(x.con,16)).sys).concat(S.inp.filter(x=>x.proto==1).map(x=>x.code));
const cur=cds(fc)[0],n=biltNew(used,cur?biltDec(parseInt(cur,16)).sys:-1),y=n.y;
const c=biltSet(y,12);fc.value=c.con;fo.value=c.coff;bgen=true;
st.textContent=(n.i<0?`${S.bpool?'Alla färdiga koder används. ':''}Slumpad kod: fjärr-ID ${hx(y,4)}, knapp A.`:`Kod nr ${n.i+1} av ${S.bpool.length}: fjärr-ID ${hx(y,4)}, knapp A.${n.old?' Den har använts av en enhet som är borttagen.':''}`)+' Spara och para sedan mottagaren.';
};
const sys=()=>{const b=val('fproto')=='1';$('#pnexa',df).hidden=b;$('#pbilt',df).hidden=!b;if(recStop)recStop();if(b&&!fc.value.trim()&&!fo.value.trim())gen()};
bgen=false;fc.oninput=fo.oninput=()=>{bgen=false;st.textContent=biltInfo(cds(fc),cds(fo))};
$('#bgen',df).onclick=gen;
$('#fproto',df).onchange=sys;sys();
if(d.proto&&d.con)st.textContent=biltInfo(cds(fc),cds(fo));
if(!n)$('#bpair',df).onclick=()=>{dlg.close();pairDlg(d)};
$('#bnew',df).onclick=()=>{const c=1+Math.floor(Math.random()*67108862);$('#fcode',df).value=c;$('#funit',df).value=0;$('#ctx',df).textContent='ID '+c+', kanal 1'};
$('#blearn',df).onclick=()=>learn();
frqBtn('dev',d.id);
$('#bcon',df).onclick=()=>record('con');$('#bcoff',df).onclick=()=>record('coff');
}
// Felsökning av mottagningen: visar vad radion gör medan man trycker på en fjärrkontroll
function radioDlg(){
df.innerHTML=`<h3>Testa mottagning</h3>
<p class="hint" style="margin:8px 0 14px">Håll en fjärrkontroll en till tre meter från gatewayen och tryck på en knapp några gånger.</p>
<dl class="kv" id="rkv"></dl>
<p id="rtx" style="margin:16px 0 0;font-weight:600" aria-live="polite">Läser radion…</p>
<p class="hint" id="rcs" style="margin:14px 0 6px" aria-live="polite"></p>
<textarea id="rcap" class="cds" readonly hidden rows="5" style="width:100%;padding:10px 12px;border:1.5px solid var(--line);border-radius:10px;background:var(--paper);font-size:13px;resize:vertical" aria-label="Råsignal"></textarea>
<div class="dfoot"><button type="button" class="lnk sp" data-x="cap">Spela in råsignal</button><button type="button" class="btn q" data-x="copy" id="rcopy" hidden>Kopiera</button><button type="button" class="btn" data-x="no">Stäng</button></div>`;
let capBusy=false;
df.onclick=async e=>{
const x=e.target.dataset.x;if(!x)return;
if(x=='no')return dlg.close();
const ta=$('#rcap',df),cs=$('#rcs',df);
if(x=='copy'){ta.select();try{document.execCommand('copy');cs.textContent='Kopierat. Klistra in texten i ett meddelande.'}catch(_){cs.textContent='Markera texten och kopiera den för hand.'}return}
if(capBusy)return;capBusy=true;ta.hidden=true;$('#rcopy',df).hidden=true;
const r0=await api('/api/cap',{x:1});
if(!r0||r0.ok===false){cs.textContent=(r0&&r0.err)||'Det gick inte att starta.';capBusy=false;return}
cs.textContent='Väntar på signal. Tryck och håll in en knapp på fjärrkontrollen.';
while(dlg.open&&ta.isConnected){
await new Promise(r=>setTimeout(r,400));
const r=await api('/api/cap');if(!r)continue;
if(r.state==2)cs.textContent='Spelar in…';
if(r.state==4){cs.textContent=`Ingen signal kom inom 20 sekunder. Grundnivå ${r.base} dBm, högst ${r.max} dBm.`;break}
if(r.state==3){
ta.value=`433 Gateway v${S.fw} råsignal. Grundnivå ${r.base} dBm, högst ${r.max} dBm, första perioden ${r.high?'hög':'låg'}.\n${r.d.join(' ')}`;
ta.hidden=false;$('#rcopy',df).hidden=false;cs.textContent='Klar. Kopiera texten och skicka den, och skriv vilken fjärrkontroll och knapp det var.';break}
}
capBusy=false;
};
dlg.showModal();
const kv=$('#rkv',df),tx=$('#rtx',df);let b=null,mx=-200,quiet=0;
(async()=>{while(dlg.open&&kv.isConnected){
const r=await api('/api/radio');
if(r&&r.state!=null&&kv.isConnected){
b=b||r;mx=Math.max(mx,r.rssi);quiet=r.eps?0:quiet+1;
const nf=r.nf-b.nf,ns=r.ns-b.ns,bf=r.bf-b.bf,bs=r.bs-b.bs,xf=r.xf-b.xf,tp=r.tp-b.tp,sf=r.sf-b.sf;
kv.innerHTML=`<dt>Radiokrets</dt><dd>${r.ok?'Svarar, version '+r.ver:'Svarar inte'}</dd>
<dt>Läge</dt><dd>${r.state==13?'Tar emot':'Tar inte emot (läge '+r.state+')'}</dd>
<dt>Signalstyrka</dt><dd>${r.rssi} dBm, högst ${mx} dBm</dd>
<dt>Mottagare</dt><dd>${mhz(r.rf)}, bandbredd ${r.bw} kHz. Brandvarnare ${mhz(r.srf)}</dd>
<dt>Flanker på GDO2</dt><dd>${r.eps} per sekund</dd>
<dt>Nexa</dt><dd>${nf} paket, ${ns} startpulser</dd>
<dt>Biltema</dt><dd>${bf} paket, ${bs} synkpulser</dd>
<dt>Nexus</dt><dd>${xf} paket</dd>
<dt>Telldus-sensor</dt><dd>${tp} paket</dd>
<dt>Brandvarnare</dt><dd>${sf} träffar, ${r.sb-b.sb} felaktiga paket. Starkaste signal på 433,30 MHz senaste 30 s: ${r.sp} dBm</dd>
<dt>Sändare</dt><dd>${r.rmt?'Hårdvarutimer':'Programstyrd (reserv)'}, ${r.txSeq} sändningar</dd>`;
tx.textContent=!r.ok?'Radiomodulen svarar inte. Kontrollera SCK, MISO, MOSI, CSN och matningen.'
:r.state!=13?'Radion står inte i mottagningsläge.'
:nf+bf+xf+tp+sf>0?'Paket tas emot. Mottagningen fungerar.'
:quiet>=3?'Inga flanker kommer in. Kontrollera ledningen från GDO2 på radiomodulen till D4.'
:'Radion lyssnar men har inte känt igen något paket än. Tryck på en knapp på fjärrkontrollen.';
}
await new Promise(r=>setTimeout(r,500));
}})();
}
function pairDlg(d){
df.innerHTML=`<h3>Para ${esc(d.name)}</h3>
<ol style="margin:12px 0 0;padding-left:22px;display:grid;gap:10px">
${d.proto?`<li>Håll in knappen på mottagaren tills lampan börjar blinka.</li>
<li>Tryck Para. Gatewayen sänder en av de inspelade På-koderna i ett par sekunder.</li>
<li>När mottagaren har slutat blinka, prova På och Av.</li></ol>
<p class="hint" style="margin:14px 0 0">Är mottagaren redan parad med knappen du spelade in behövs ingen parning. Tryck Klar.</p>`:`<li>Sätt mottagaren i inlärningsläge. På de flesta Nexa-mottagare håller du in knappen tills lampan blinkar. Mottagare utan knapp är i inlärningsläge några sekunder efter att de fått ström.</li>
<li>Tryck Para. Gatewayen sänder enhetens kod i ett par sekunder.</li>
<li>Mottagaren bekräftar genom att slå till och från. Prova sedan På och Av.</li></ol>`}
<p class="hint" id="pst" style="margin:14px 0 0" aria-live="polite"></p>
<div class="dfoot"><button type="button" class="lnk sp" data-x="un">Ta bort parning</button><button type="button" class="btn q" data-x="no">Klar</button><button type="button" class="btn" data-x="pair" autofocus>Para</button></div>`;
df.onclick=async e=>{
const x=e.target.dataset.x;if(!x)return;
if(x=='no'){dlg.close();return load(true)}
$('#pst',df).textContent=x=='pair'?'Sänder parningskod…':'Sänder borttagning. Mottagaren måste vara i inlärningsläge.';
await api('/api/dev/pair',{id:d.id,on:x=='pair'?1:0});
setTimeout(()=>{if(dlg.open)$('#pst',df).textContent=x=='pair'?'Koden är sänd. Bekräftade inte mottagaren? Sätt den i inlärningsläge igen och tryck Para.':'Borttagningen är sänd.'},2600);
};
dlg.showModal();
}
const srVal=(w,v)=>w?String(v/10).replace('.',',')+' % fukt':degC(v);
function srDlg(x){
const n=!x;x=x||{id:-1,en:1,sen:S.sen[0].id,what:1,dir:0,lim:650,dev:S.dev[0].id,act:1,lvl:15,back:1,blim:600};
openDlg(n?'Ny sensorregel':'Ändra sensorregel',`
<div class="two"><div><label for="fsen">När sensorn</label><select id="fsen">${opts(S.sen.map(y=>[y.id,y.name]),x.sen)}</select></div>
<div><label for="fwhat">visar</label><select id="fwhat">${opts([[1,'Luftfuktighet'],[0,'Temperatur']],x.what)}</select></div></div>
<div class="two"><div><label for="fdir">som är</label><select id="fdir">${opts([[0,'Över'],[1,'Under']],x.dir)}</select></div>
<div><label for="flim" id="llim"></label><input id="flim" type="number" required value="${x.lim/10}"></div></div>
<div class="two"><div><label for="fdev">ska enheten</label><select id="fdev">${devOpts(x.dev)}</select></div>
<div><label for="fact">göra detta</label><select id="fact">${opts([[1,'Slås på'],[0,'Stängas av'],[2,'Dimras till']],x.act)}</select></div></div>
${lvlField(x.lvl,x.act==2)}
<label class="chk" style="margin-top:18px"><input type="checkbox" id="fback" ${x.back?'checked':''}> <span id="lback"></span></label>
<div id="wbl"><label for="fblim" id="lbl"></label><input id="fblim" type="number" required value="${x.blim/10}">
<p class="hint" style="margin:8px 0 0">Avståndet mellan gränserna gör att enheten inte slår av och på hela tiden. Återgången görs också om sensorn är tyst i 30 minuter.</p></div>`,
()=>api('/api/srule/save',{id:x.id,en:x.en,sen:val('fsen'),what:val('fwhat'),dir:val('fdir'),lim:Math.round(val('flim')*10),dev:val('fdev'),act:val('fact'),lvl:val('flvl'),back:$('#fback',df).checked?1:0,blim:Math.round((val('fblim')||0)*10)}),
n?null:()=>api('/api/srule/del',{id:x.id}),null,'Ta bort sensorregeln?');
const sync=()=>{
const w=val('fwhat')==1,u=val('fdir')==1,un=w?'%':'°C',b=$('#fback',df).checked;
$('#llim',df).textContent='Gräns, '+un;
$('#lback',df).textContent=(val('fact')==0?'Slå på':'Stäng av')+' igen när värdet har '+(u?'stigit':'sjunkit');
$('#lbl',df).textContent=(u?'Till över, ':'Till under, ')+un;
for(const i of['#flim','#fblim']){const e=$(i,df);e.min=w?0:-40;e.max=w?100:70;e.step=w?1:.1}
$('#wbl',df).hidden=!b;$('#fblim',df).disabled=!b;$('#lvlw',df).hidden=val('fact')!=2;
};
$('#fwhat',df).onchange=$('#fdir',df).onchange=()=>{const d=val('fwhat')==1?[[65,60],[40,45]]:[[25,23],[5,7]],y=d[val('fdir')];$('#flim',df).value=y[0];$('#fblim',df).value=y[1];sync()};
$('#fact',df).onchange=$('#fback',df).onchange=sync;sync();
}
const senTxt=(c,ch)=>!isTp(ch)?`ID ${c}, kanal ${ch+1}`:(c>>7&&((c&15)==7||(c&15)==8))?`Telldus, kanal ${(c>>4&7)+1}, ${(c&15)==7?'inbyggd givare':'prob på sladd'}`:`Telldus, ID ${c}`;
// Lägg till sensor, ändra namn och Byt ID. Listan visar det gatewayen har hört de senaste fem minuterna.
function senDlg(x){
const n=!x;x=x||{id:-1,name:'',code:-1,ch:0};
let sel=n?'':x.code+':'+x.ch;
openDlg(n?'Ny sensor':'Ändra sensor',`
<label for="fname">Namn</label><input id="fname" type="text" maxlength="30" required value="${esc(x.name)}" placeholder="Till exempel Balkongen">
${n?'<p class="hint" style="margin:8px 0 0">Stöds: Biltema art.nr 84-0815 och Telldus/Proove F007TPH. F007TPH visas som två sensorer, givaren i lådan och proben på sladden. Lägg till den du vill ha, eller båda.</p>':''}
${n?'':`<label>Sensor</label><div class="code"><span id="stx">${senTxt(x.code,x.ch)}</span><button type="button" class="lnk" id="bswap">Byt ID</button></div>`+(isTp(x.ch)?'':frqBox(x.f,'Mäts automatiskt någon av de närmaste gångerna sensorn sänder, ungefär en gång i minuten.'))}
<div id="spw" ${n?'':'hidden'}><label id="splb">${n?'Välj sensor':'Välj sensorns nya ID'}</label><div class="pick" id="sp" role="radiogroup" aria-labelledby="splb"></div>
<p class="hint" id="sph" style="margin:8px 0 0" aria-live="polite">Lyssnar. Sensorn sänder ungefär en gång i minuten, och direkt när du sätter i batterierna.</p>
<p class="hint" style="margin:8px 0 0">${n?'Grannars sensorer kan också synas. Jämför temperaturen, eller ta ur och sätt i batterierna: då hamnar den överst. En Telldus-sensor känns igen på kanalen som är ställd med mikrobrytarna.':isTp(x.ch)?'En Telldus-sensor behåller sitt ID vid batteribyte. Det ändras bara om du ställer om kanalen med mikrobrytarna. Namnet behålls.':'Sensorn får ett nytt ID vid varje batteribyte. Den som hördes senast står överst. Namnet behålls.'}</p></div>`,
()=>{if(!sel)return{ok:false,err:'Välj en sensor i listan.'};const p=sel.split(':');return api('/api/sen/save',{id:x.id,name:val('fname'),code:p[0],ch:p[1]})},
n?null:()=>api('/api/sen/del',{id:x.id}),null,n?'':`Ta bort sensorn ${x.name}? Sensorreglerna som använder den tas också bort.`);
const box=$('#sp',df),rows={};
box.onchange=e=>{sel=e.target.value;const p=sel.split(':');if(!n)$('#stx',df).textContent=senTxt(+p[0],+p[1])};
async function listen(){
while(dlg.open&&box.isConnected){
let r=null;try{r=await api('/api/sen/heard')}catch(e){}
if(!box.isConnected)return;
if(r&&r.heard){
const seen={};
r.heard.sort((a,b)=>a.age-b.age).forEach((m,i)=>{
const k=m.code+':'+m.ch,o=S.sen.find(y=>y.id!=x.id&&y.code==m.code&&y.ch==m.ch);seen[k]=1;
let l=rows[k];
if(!l){l=rows[k]=document.createElement('label');l.className='chk';l.innerHTML=`<input type="radio" name="sp" value="${k}"><span><b></b><small></small></span>`;l.firstChild.checked=k==sel}
l.firstChild.disabled=!!o;
$('b',l).textContent=degC(m.t)+(m.h?`, ${m.h} %`:'');
$('small',l).textContent=`${senTxt(m.code,m.ch)}, ${m.rssi} dBm, ${m.f?mhz(m.f)+', ':''}för ${ago(m.age)} sedan`+(o?`. Används av ${o.name}`:!n&&m.code==x.code&&m.ch==x.ch?'. Nuvarande':'');
if(box.children[i]!==l)box.insertBefore(l,box.children[i]||null);
});
for(const k in rows)if(!seen[k]&&k!=sel){rows[k].remove();delete rows[k]}
}
box.hidden=!box.children.length;
await new Promise(r=>setTimeout(r,2000));
}
}
box.hidden=true;
frqBtn('sen',x.id);
if(n)listen();else $('#bswap',df).onclick=e=>{e.target.hidden=true;$('#spw',df).hidden=false;listen()};
}
// Brandvarnare: listan visar dem som har hörts de senaste tio minuterna.
function smkDlg(x){
const n=!x;x=x||{id:-1,name:'',code:''};
let sel=x.code;
openDlg(n?'Ny brandvarnare':'Ändra brandvarnare',`
<label for="fname">Namn</label><input id="fname" type="text" maxlength="30" required value="${esc(x.name)}" placeholder="Till exempel Kök">
${n?'':`<label>Brandvarnare</label><div class="code"><span id="stx">ID ${x.code}</span><button type="button" class="lnk" id="bswap">Byt ID</button></div>`+frqBox(x.f,'Håll in testknappen tills brandvarnaren larmar, så mäts frekvensen. Då larmar även gatewayen.')}
<div id="spw" ${n?'':'hidden'}><label id="splb">Välj brandvarnare</label><div class="pick" id="sp" role="radiogroup" aria-labelledby="splb" hidden></div>
<p class="hint" style="margin:8px 0 0" aria-live="polite" id="sph">Lyssnar. Håll in testknappen på brandvarnaren tills den larmar. Den som hördes senast står överst.</p></div>
${n?'<p class="hint" style="margin:8px 0 0">Stöds: Biltema art.nr 21-8005.</p>':''}`,
()=>sel?api('/api/smk/save',{id:x.id,name:val('fname'),code:sel}):{ok:false,err:'Tryck på testknappen och välj brandvarnaren i listan.'},
n?null:()=>api('/api/smk/del',{id:x.id}),null,n?'':`Ta bort brandvarnaren ${x.name}? Reglerna som använder den tas också bort.`);
const box=$('#sp',df),rows={};
box.onchange=e=>{sel=e.target.value;if(!n)$('#stx',df).textContent='ID '+sel};
async function listen(){
while(dlg.open&&box.isConnected){
let r=null;try{r=await api('/api/smk/heard')}catch(e){}
if(!box.isConnected)return;
if(r&&r.heard)r.heard.sort((a,b)=>a.age-b.age).forEach((m,i)=>{
const o=S.smk.find(y=>y.id!=x.id&&y.code==m.code);let l=rows[m.code];
if(!l){l=rows[m.code]=document.createElement('label');l.className='chk';l.innerHTML=`<input type="radio" name="sp" value="${m.code}"><span><b></b><small></small></span>`;l.firstChild.checked=m.code==sel}
l.firstChild.disabled=!!o;
$('b',l).textContent='ID '+m.code;
$('small',l).textContent=`${m.f?mhz(m.f)+', h':'H'}örd för ${ago(m.age)} sedan`+(m.cmd==17?', ihopkoppling':'')+(o?`. Används av ${o.name}`:'');
if(box.children[i]!==l)box.insertBefore(l,box.children[i]||null);
});
box.hidden=!box.children.length;
await new Promise(r=>setTimeout(r,1500));
}
}
frqBtn('smk',x.id);
if(n)listen();else $('#bswap',df).onclick=e=>{e.target.hidden=true;$('#spw',df).hidden=false;listen()};
}
// Mejl vid brandlarm. Det sparade applösenordet skickas aldrig hit, bara uppgiften att det finns.
async function mailDlg(){
const m=await api('/api/mail'),n=!m.has,gm=!m.host||m.host=='smtp.gmail.com';
openDlg('Mejl vid brandlarm',`
<label class="chk"><input type="checkbox" id="fmon" ${n||m.on?'checked':''}> Skicka mejl när en brandvarnare larmar</label>
<label for="fmu">Gmail-adress att skicka från</label><input id="fmu" type="email" maxlength="70" required value="${esc(m.user)}" autocomplete="off" autocapitalize="off" placeholder="namn@gmail.com">
<label for="fmp">Applösenord, 16 bokstäver</label><input id="fmp" type="password" maxlength="60" autocomplete="new-password" ${n?'required':'placeholder="Sparat. Lämna tomt för att behålla"'}>
<details ${n?'open':''}><summary>Så hämtar du ett applösenord</summary>
<p class="hint">Google släpper inte in gatewayen med ditt vanliga lösenord. Du behöver ett särskilt applösenord, som du kan ta bort när du vill utan att byta ditt vanliga.</p>
<ol><li>Slå på <a href="https://myaccount.google.com/signinoptions/twosv" target="_blank" rel="noopener">tvåstegsverifiering</a> på Google-kontot, om den inte redan är på.</li>
<li>Öppna <a href="https://myaccount.google.com/apppasswords" target="_blank" rel="noopener">myaccount.google.com/apppasswords</a> och logga in med samma konto.</li>
<li>Skriv ett namn, till exempel 433 Gateway, och välj Skapa.</li>
<li>Kopiera de 16 bokstäverna och klistra in dem här ovanför. Mellanslagen spelar ingen roll. Google visar dem bara en gång.</li></ol>
<p class="hint">Finns inte sidan? Då är tvåstegsverifieringen avstängd, eller så tillåter inte kontot applösenord. Det gäller en del jobb- och skolkonton och konton med Avancerat skydd.</p></details>
<label for="fmt">Skicka till</label><input id="fmt" type="text" maxlength="190" value="${esc(m.to.split(',').join(', '))}" autocapitalize="off" placeholder="Samma adress">
<p class="hint" style="margin:8px 0 0">Flera adresser skiljs åt med komma.</p>
<details ${gm?'':'open'}><summary>Annan mejlserver än Gmail</summary><div class="two"><div><label for="fmh">Server</label><input id="fmh" type="text" maxlength="60" value="${esc(m.host||'smtp.gmail.com')}" autocapitalize="off"></div><div><label for="fmr">Port (TLS)</label><input id="fmr" type="number" min="1" max="65535" value="${m.port||465}"></div></div></details>
<p class="hint">Uppgifterna sparas okrypterat i gatewayen, och portalen använder HTTP. Använd gärna ett eget Gmail-konto för gatewayen.</p>`,
()=>api('/api/mail/save',{on:$('#fmon',df).checked?1:0,user:val('fmu'),pass:val('fmp'),to:val('fmt'),host:val('fmh'),port:val('fmr')}),
n?null:()=>api('/api/mail/del',{x:1}),()=>toast('Sparat. Skicka ett testmejl för att prova.'),'Ta bort mejlkontot och applösenordet från gatewayen?');
}
async function mailTest(b){
const t=m=>{const e=$('#mst');if(e){e.hidden=false;e.textContent=m}};
b.disabled=true;
try{
let r=await api('/api/mail/test',{x:1});if(!r.ok)return t(r.err);
t('Skickar testmejl.');
for(let i=0;i<60;i++){
await new Promise(r=>setTimeout(r,1500));
r=await api('/api/mail');
if(!r.busy)return t(r.msg+(r.ok?' Titta i inkorgen, och i skräpposten om det inte syns.':''));
}
t('Mejlservern svarar inte. Försök igen om en stund.');
}finally{b.disabled=false}
}
// MQTT vid brandlarm. Det sparade lösenordet skickas aldrig hit.
async function mqDlg(){
const m=await api('/api/mqtt'),n=!m.host;
openDlg('MQTT brandvarnare',`
<label class="chk"><input type="checkbox" id="fqon" ${n||m.on?'checked':''}> Skicka MQTT när en brandvarnare larmar</label>
<div class="two"><div><label for="fqh">Brokerns IP-adress</label><input id="fqh" type="text" maxlength="63" required value="${esc(m.host)}" autocomplete="off" autocapitalize="off" placeholder="192.168.1.20"></div><div><label for="fqr">Port</label><input id="fqr" type="number" min="1" max="65535" required value="${m.port||1883}"></div></div>
<label for="fqu">Användarnamn</label><input id="fqu" type="text" maxlength="63" value="${esc(m.user)}" autocomplete="off" autocapitalize="off" placeholder="Tomt om brokern inte kräver det">
<label for="fqp">Lösenord</label><input id="fqp" type="password" maxlength="63" autocomplete="new-password" placeholder="${m.has?'Sparat. Lämna tomt för att behålla':''}">
<label for="fqt">Ämne (topic)</label><input id="fqt" type="text" maxlength="60" required value="${esc(m.topic||'433-gateway/brandlarm')}" autocapitalize="off">
<details ${n?'open':''}><summary>Så gör du i Homey</summary>
<ol><li>Öppna inställningarna för appen MQTT Client i Homey och skriv av adress, port, användarnamn och lösenord hit. Står det localhost eller 127.0.0.1 där anger du Homeys egen IP-adress.</li>
<li>Skapa ett flöde. Under När väljer du MQTT Client och kortet som startar när ett meddelande tas emot. Skriv samma ämne där som här.</li>
<li>Under Då väljer du vad som ska hända. Taggen med meddelandet innehåller brandvarnarens namn.</li></ol></details>
<p class="hint">Uppgifterna sparas okrypterat i gatewayen och skickas okrypterat i hemnätet. Använd inte ett lösenord som du har någon annanstans.</p>`,
()=>api('/api/mqtt/save',{on:$('#fqon',df).checked?1:0,host:val('fqh'),port:val('fqr'),user:val('fqu'),pass:val('fqp'),topic:val('fqt')}),
n?null:()=>api('/api/mqtt/del',{x:1}),()=>toast('Sparat. Skicka ett testmeddelande för att prova.'),'Ta bort MQTT-inställningarna från gatewayen?');
}
async function mqTest(b){
const t=m=>{const e=$('#mqs');if(e){e.hidden=false;e.textContent=m}};
if(!confirm('Testmeddelandet skickas på samma ämne som ett larm, så flöden i Homey som lyssnar på ämnet startar. Fortsätta?'))return;
b.disabled=true;
try{
let r=await api('/api/mqtt/test',{x:1});if(!r.ok)return t(r.err);
t('Skickar testmeddelande.');
for(let i=0;i<30;i++){
await new Promise(r=>setTimeout(r,700));
r=await api('/api/mqtt');
if(!r.busy)return t(r.msg+(r.ok?' Kontrollera att flödet i Homey startade.':''));
}
t('Inget svar. Försök igen om en stund.');
}finally{b.disabled=false}
}
// Huvudenheten: skapa en kod till repeatern och visa vad som ska göras i den andra enheten.
async function rptNew(){
if(S.rpt.on&&!confirm('Skapa en ny kod? Repeatern kopplas ifrån tills den nya koden är inskriven i den.'))return;
const r=await api('/api/rpt/new',{x:1});if(!r.ok)return toast(r.err);
await load(true);
const c=r.code.match(/.{4}/g).join(' ');
df.innerHTML=`<h3>Anslut repeatern</h3>
<label>Kod till repeatern</label><div class="code" style="font-size:20px;font-weight:700;letter-spacing:.04em"><span id="rco">${c}</span></div>
<p class="hint" style="margin:8px 0 0">Koden visas bara nu. Skriv upp den. Tappar du bort den skapar du en ny.</p>
<ol style="margin:14px 0 0;padding-left:22px;display:grid;gap:10px">
<li>Installera samma version, v${S.fw}, i den andra enheten och ge den ström.</li>
<li>Är den ny: anslut telefonen till dess WiFi-nät 433-Gateway, välj ditt hemnätverk, välj Repeater och skriv koden.</li>
<li>Är den redan inställd som gateway: öppna Inställningar i den och tryck Gör den här enheten till repeater.</li></ol>
<p id="rst" style="margin:16px 0 0;font-weight:600" aria-live="polite">Väntar på repeatern…</p>
<div class="dfoot"><span class="sp"></span><button type="button" class="btn" data-x="no">Klar</button></div>`;
df.onclick=e=>{if(e.target.dataset.x=='no'){dlg.close();load(true)}};
dlg.showModal();
const t=$('#rst',df);
while(dlg.open&&t.isConnected){
await new Promise(r=>setTimeout(r,2000));
if(!t.isConnected)return;
if(S.rpt.up){t.textContent='Repeatern är ansluten.';return}
}
}
// Skriv in huvudenhetens kod: gör enheten till repeater, eller byt kod i en repeater.
function rptCode(){
openDlg(S.role?'Byt kod':'Gör den här enheten till repeater',`
${S.role?'':`<p class="hint" style="margin:8px 0 0">Enheten blir en extra antenn åt huvudenheten och får adressen 433-repeater.local. ${S.dev.length||S.smk.length||S.rule.length?'<b>Enheter, scheman, regler och brandlarm i den här enheten slutar att gälla</b>, men ligger kvar och kommer tillbaka om du stänger av repeatern.':''}</p>
<p class="hint" style="margin:8px 0 0">Skapa först koden i huvudenheten, under Inställningar, Repeater.</p>`}
<label for="frc">Kod från huvudenheten</label><input id="frc" class="cds" type="text" required maxlength="20" autocomplete="off" autocapitalize="characters" spellcheck="false" placeholder="Tolv tecken" style="font-size:18px">`,
()=>rptRole(1,val('frc')));
}
async function rptRole(role,code){
const r=await api('/api/rpt/role',{role,code:code||''});
if(!r.ok)return r;
const to=role?RPT:GW;
df.innerHTML=`<h3>Enheten startar om</h3><p style="margin:10px 0 0">Den finns snart på <a href="${to}">${to}</a>. Samma användarnamn och lösenord gäller.</p>`;
df.onclick=null;if(!dlg.open)dlg.showModal();
setTimeout(()=>location.href=to,15000);
return new Promise(()=>{});
}
let curInp=-1;
function inpDlg(d){
const n=!d;curInp=d?d.id:-1;d=d||{id:-1,name:'',code:0,unit:0,proto:0};
openDlg(n?'Ny sändare':'Ändra sändare',`
<label for="fname">Namn</label><input id="fname" type="text" maxlength="30" required value="${esc(d.name)}" placeholder="Till exempel Rörelsevakt hall">
${codeBox(d.code,d.unit,d.proto,!n)}<button type="button" class="lnk" id="blearn">Lyssna</button></div>
${n?'':frqBox(d.f,'Håll in en knapp på sändaren ett par sekunder, så mäts frekvensen.')}
<p class="hint" style="margin:8px 0 0">En sändare är en knapp med både På och Av. Lägg upp den en gång och välj Slår på eller Slår av i regeln. Fungerar med Nexa och med Biltemas fjärrkontroll 35-0136.</p>`,
()=>+val('fhas')?api('/api/inp/save',{id:d.id,name:val('fname'),proto:val('fsys'),code:val('fcode'),unit:val('funit')}):{ok:false,err:'Tryck på Lyssna och använd sändaren först.'},
n?null:()=>api('/api/inp/del',{id:d.id}),null,n?'':`Ta bort sändaren ${d.name}? Reglerna som använder den tas också bort.`);
$('#blearn',df).onclick=()=>learn(true);
frqBtn('inp',d.id);
if(n)learn(true);
}
const devOpts=sel=>opts(S.dev.map(d=>[d.id,d.name]),sel);
const lvlField=(l,show)=>`<div id="lvlw" ${show?'':'hidden'}><label for="flvl">Ljusstyrka</label><input id="flvl" type="range" min="0" max="15" value="${l}" style="width:100%;accent-color:var(--lamp)"></div>`;
function schDlg(s){
const n=!s;s=s||{id:-1,dev:S.dev[0].id,en:1,days:127,mode:0,h:18,m:0,off:0,act:1,lvl:15};
openDlg(n?'Nytt schema':'Ändra schema',`
<div class="two"><div><label for="fdev">Enhet</label><select id="fdev">${devOpts(s.dev)}</select></div>
<div><label for="fact">Händelse</label><select id="fact">${opts([[1,'Tänd'],[0,'Släck'],[2,'Dimra till']],s.act)}</select></div></div>
${lvlField(s.lvl,s.act==2)}
<div class="two"><div><label for="fmode">När</label><select id="fmode">${opts([[0,'Klockslag'],[1,'Soluppgång'],[2,'Solnedgång']],s.mode)}</select></div>
<div id="wt"><label for="ftime">Tid</label><input id="ftime" type="time" required value="${hm(s.h*60+s.m)}"></div>
<div id="wo"><label for="foff">Minuter före (−) eller efter (+)</label><input id="foff" type="number" min="-180" max="180" value="${s.off}"></div></div>
<label>Dagar</label><div class="days">${DAYS.map((d,i)=>`<label><input type="checkbox" value="${i}" ${s.days>>i&1?'checked':''}><span>${d}</span></label>`).join('')}</div>`,
()=>{const t=toMin(val('ftime')||'0:0');let days=0;$$('.days input',df).forEach(c=>{if(c.checked)days|=1<<c.value});
return api('/api/sch/save',{id:s.id,dev:val('fdev'),en:s.en,days,mode:val('fmode'),h:t/60|0,m:t%60,off:val('foff')||0,act:val('fact'),lvl:val('flvl')})},
n?null:()=>api('/api/sch/del',{id:s.id}),null,'Ta bort schemat?');
const sync=()=>{const m=val('fmode')!=0;$('#wt',df).hidden=m;$('#wo',df).hidden=!m;$('#ftime',df).required=!m;$('#lvlw',df).hidden=val('fact')!=2};
$('#fmode',df).onchange=$('#fact',df).onchange=sync;sync();
}
function ruleDlg(x){
const n=!x;x=x||{id:-1,en:1,inp:S.smk.length?(S.inp.length?S.inp[0].id:200):S.inp[0].id,ev:1,cond:0,dev:S.dev[0].id,act:1,lvl:15,revert:0};
openDlg(n?'Ny regel':'Ändra regel',`
<div class="two"><div><label for="finp" id="lsrc">När sändaren</label><select id="finp">${opts(S.inp.map(i=>[i.id,i.name]).concat(S.smk.length?[[200,'Någon brandvarnare']]:[],S.smk.map(i=>[100+i.id,'Brandvarnare: '+i.name])),x.inp)}</select></div>
<div id="wev"><label for="fev">gör detta</label><select id="fev">${opts([[1,'Slår på'],[0,'Slår av'],[2,'Används, av eller på']],x.ev)}</select></div></div>
<div class="two"><div><label for="fdev">ska enheten</label><select id="fdev">${devOpts(x.dev)}</select></div>
<div><label for="fact">göra detta</label><select id="fact">${opts([[1,'Tändas'],[0,'Släckas'],[3,'Växla'],[2,'Dimras till']],x.act)}</select></div></div>
${lvlField(x.lvl,x.act==2)}
<label for="fcond">Villkor</label><select id="fcond">${opts([[0,'Alltid'],[1,'Bara när det är mörkt ute'],[2,'Bara när det är ljust ute']],x.cond)}</select>
<label for="frev">Återställ efter antal minuter (0 = aldrig)</label><input id="frev" type="number" min="0" max="720" value="${x.revert}">
<p class="hint" style="margin:8px 0 0">Återställning passar rörelsevakter: lampan tänds vid rörelse och släcks igen efter den tid du väljer.</p>`,
()=>api('/api/rule/save',{id:x.id,en:x.en,inp:val('finp'),ev:val('fev'),cond:val('fcond'),dev:val('fdev'),act:val('fact'),lvl:val('flvl'),revert:val('frev')||0}),
n?null:()=>api('/api/rule/del',{id:x.id}),null,'Ta bort regeln?');
$('#fact',df).onchange=()=>$('#lvlw',df).hidden=val('fact')!=2;
const src=()=>{const b=+val('finp')>=100;$('#wev',df).hidden=b;$('#lsrc',df).textContent=b?'När larmet går från':'När sändaren'};
$('#finp',df).onchange=src;src();
}

function userDlg(u){
const n=!u;u=u||{id:-1,name:'',all:1,devs:0};
openDlg(n?'Ny användare':'Ändra användare',`
<label for="fname">Användarnamn</label><input id="fname" type="text" maxlength="20" required pattern="[A-Za-z0-9åäöÅÄÖ._\\-]+" value="${esc(u.name)}" autocapitalize="off" spellcheck="false">
<label for="fpw">${n?'Lösenord':'Nytt lösenord (lämna tomt för att behålla)'}</label><input id="fpw" type="password" minlength="6" ${n?'required':''} autocomplete="new-password">
<label class="chk" style="margin-top:18px"><input type="checkbox" id="fall" ${u.all?'checked':''}> Får styra alla enheter, även nya</label>
<div id="fdl" ${u.all?'hidden':''}><label>Enheter som användaren får styra</label>
${S.dev.length?S.dev.map(d=>`<label class="chk" style="margin:9px 0"><input type="checkbox" class="fd" value="${d.id}" ${u.devs>>>d.id&1?'checked':''}> ${esc(d.name)}</label>`).join(''):'<p class="hint">Det finns inga enheter ännu.</p>'}</div>
<p class="hint" style="margin:10px 0 0">Användaren kan tända, släcka och dimra sina enheter och byta sitt eget lösenord.</p>`,
()=>{let m=0;$$('.fd',df).forEach(c=>{if(c.checked)m+=2**c.value});return api('/api/user/save',{id:u.id,name:val('fname'),pw:val('fpw'),all:$('#fall',df).checked?1:0,devs:m})},
n?null:()=>api('/api/user/del',{id:u.id}),null,n?'':`Ta bort användaren ${u.name}? Användaren loggas ut överallt.`);
$('#fall',df).onchange=e=>$('#fdl',df).hidden=e.target.checked;
}

/* ---- actions ---- */
async function setDev(d,on,lvl){
d.on=on;if(lvl!=null)d.level=lvl;render();
const p={id:d.id};if(lvl!=null)p.lvl=lvl;else p.on=on?1:0;
await api('/api/dev/set',p);
}
$('#v').addEventListener('click',async e=>{
const g=e.target.closest('[data-go]');if(g)return go(g.dataset.go);
const b=e.target.closest('[data-a]');if(!b||b.type=='range'||b.type=='checkbox')return;
const row=b.closest('[data-id]'),id=row&&+row.dataset.id,a=b.dataset.a;
if(a=='on'||a=='off')return setDev(dev(id),a=='on');
if(a=='fav'){const d=dev(id);d.fav=d.fav?0:1;render();return api('/api/dev/save',{...d,id:d.id})}
if(a=='edit')return devDlg(dev(id));
if(a=='newdev')return devDlg();
if(a=='alloff'){for(const d of S.dev)d.on=0;render();return api('/api/alloff',{x:1})}
if(a=='newsch')return schDlg();
if(a=='schedit')return schDlg(S.sch.find(s=>s.id==id));
if(a=='newrule')return ruleDlg();
if(a=='ruleedit')return ruleDlg(S.rule.find(s=>s.id==id));
if(a=='newsen')return senDlg();
if(a=='senedit')return senDlg(S.sen.find(x=>x.id==id));
if(a=='newsr')return srDlg();
if(a=='sredit')return srDlg(S.srule.find(x=>x.id==id));
if(a=='newsmk')return smkDlg();
if(a=='smkedit')return smkDlg(S.smk.find(x=>x.id==id));
if(a=='newinp')return inpDlg();
if(a=='inpedit')return inpDlg(inp(id));
if(a=='saveset'){const r=await api('/api/settings',{lat:$('#slat').value,lon:$('#slon').value,tz:$('#stz').value});return toast(r.ok?'Plats och tid sparade.':r.err)}
if(a=='savepw'){const r=await api('/api/password',{old:$('#po').value,new:$('#pn').value});toast(r.ok?'Lösenordet är bytt.':r.err);if(r.ok)$('#po').value=$('#pn').value='';return}
if(a=='logout'){await api('/api/logout',{x:1});return showLogin()}
if(a=='reboot'){if(confirm('Starta om enheten?')){await api('/api/reboot',{x:1});toast('Startar om. Sidan laddas om strax.');setTimeout(()=>location.reload(),9000)}return}
if(a=='savewifi'){const ss=$('#wss').value.trim();if(!ss)return toast('Ange nätverkets namn.');if(confirm('Gatewayen startar om och ansluter till '+ss+'. Fortsätta?')){const r=await api('/api/wifi',{ssid:ss,pass:$('#wpw').value});toast(r.ok?'Sparat. Gatewayen startar om.':r.err)}return}
if(a=='rptnew')return rptNew();
if(a=='rptcode')return rptCode();
if(a=='rptoff'){if(!confirm('Stänga av repeatern? Enheten startar om som vanlig gateway på 433-gateway.local.'))return;
const er=$('#rer');er.hidden=true;b.disabled=true;toast('Kontrollerar att namnet 433-gateway.local är ledigt.');
let r;try{r=await rptRole(0)}finally{b.disabled=false}
if(!r.ok){er.hidden=false;er.textContent=r.err;$('#toast').hidden=true}return}
if(a=='rptdel'){if(confirm('Ta bort repeatern? Den slutar att fungera tills den får en ny kod.')){const r=await api('/api/rpt/del',{x:1});toast(r.ok?'Repeatern är borttagen.':r.err);load(true)}return}
if(a=='mailset')return mailDlg();
if(a=='mailtest')return mailTest(e.target);
if(a=='mqset')return mqDlg();
if(a=='mqtest')return mqTest(e.target);
if(a=='radiotest')return radioDlg();
if(a=='newuser')return userDlg();
if(a=='useredit')return userDlg(S.users.find(u=>u.id==id));
if(a=='factory'){const pw=prompt('Allt raderas: enheter, scheman, regler, användare, WiFi och lösenord. Skriv ditt lösenord för att bekräfta.');if(pw){const r=await api('/api/factory',{pw});toast(r.ok?'Återställd. Anslut till WiFi-nätet 433-Gateway.':r.err)}return}
if(a=='ota')return ota();
});
$('#v').addEventListener('change',async e=>{
const b=e.target,row=b.closest('[data-id]'),id=row&&+row.dataset.id,a=b.dataset.a;
if(a=='dim')return setDev(dev(id),1,+b.value);
if(a=='fwfile')return fwCheck(b.files[0]);
if(a=='rptrelay'){S.rpt.relay=b.checked?1:0;return api('/api/rpt/set',{relay:S.rpt.relay})}
if(a=='theme'){const r=document.documentElement;b.value?r.dataset.theme=b.value:delete r.dataset.theme;try{b.value?localStorage.setItem('ngw-theme',b.value):localStorage.removeItem('ngw-theme')}catch(e){}return}
if(a=='schen'){const s=S.sch.find(s=>s.id==id);s.en=b.checked?1:0;return api('/api/sch/save',s)}
if(a=='sren'){const s=S.srule.find(s=>s.id==id);s.en=b.checked?1:0;return api('/api/srule/save',s)}
if(a=='ruleen'){const s=S.rule.find(s=>s.id==id);s.en=b.checked?1:0;return api('/api/rule/save',s)}
});
// Läser versionsmärket ur en vald .bin-fil. Märket skrivs ihop av två delar så att
// den här sidan, som själv ligger i firmwaren, inte innehåller det.
async function fwInfo(f){
const b=new Uint8Array(await f.arrayBuffer()),m=[...('433GW'+'-FW:')].map(c=>c.charCodeAt(0));
o:for(let i=0;i<=b.length-m.length;i++){
for(let k=0;k<m.length;k++)if(b[i+k]!=m[k])continue o;
let v='';for(let j=i+m.length;j<b.length&&j<i+m.length+16&&b[j]!=59;j++)v+=String.fromCharCode(b[j]);
return v;
}
return null;
}
function cmpVer(a,b){const x=a.split('.'),y=b.split('.');for(let i=0;i<Math.max(x.length,y.length);i++){const d=(+x[i]||0)-(+y[i]||0);if(d)return d<0?-1:1}return 0}
async function fwCheck(f){
const t=$('#fwi'),btn=$('[data-a=ota]');if(!f){t.hidden=true;return}
const v=await fwInfo(f);t.hidden=false;btn.disabled=v==null;
if(v==null){t.style.color='var(--tx)';t.textContent='Filen är inte en 433 Gateway-firmware och kan inte installeras.';return}
const c=cmpVer(v,S.fw);t.style.color='';
t.textContent='Filen innehåller v'+v+'. '+(c>0?'Den är nyare än den installerade.':c==0?'Det är samma version som redan är installerad.':'Den är äldre än den installerade.');
}
function ota(){
const f=$('#fw').files[0];if(!f)return toast('Välj en .bin-fil först.');
const p=$('#fwp'),x=new XMLHttpRequest(),fd=new FormData();fd.append('fw',f);
p.hidden=false;x.upload.onprogress=e=>p.value=e.loaded/e.total*100;
x.onload=()=>{let r={};try{r=JSON.parse(x.responseText)}catch(e){}
if(r.ok){toast('Uppdaterad till v'+r.ver+'. Gatewayen startar om.');setTimeout(()=>location.reload(),12000)}else{p.hidden=true;toast(r.err||'Uppdateringen misslyckades.')}};
x.onerror=()=>{p.hidden=true;toast('Anslutningen bröts under uppdateringen.')};
x.open('POST','/api/ota');x.send(fd);
}
load(true);
setInterval(()=>{if(!document.hidden&&$('#login').hidden)load()},3000);
</script>
</body>
</html>
)NGW";

static const char SETUP_HTML[] PROGMEM = R"NGW(<!doctype html>
<html lang="sv">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>433 Gateway, anslut till WiFi</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'%3E%3Crect width='64' height='64' rx='14' fill='%2314211E'/%3E%3Ctext x='32' y='41' text-anchor='middle' font-family='system-ui,sans-serif' font-weight='800' font-size='25' fill='%23E7ECEA'%3E433%3C/text%3E%3C/svg%3E">
<meta name="theme-color" content="#E7ECEA" media="(prefers-color-scheme:light)">
<meta name="theme-color" content="#0F1614" media="(prefers-color-scheme:dark)">
<style>
:root{--bg:#E7ECEA;--paper:#FBFCFB;--ink:#14211E;--mute:#5C6B66;--line:#CBD5D1;--tx:#D6453B;--press:#DCE3E0}
@media(prefers-color-scheme:dark){:root{--bg:#0F1614;--paper:#18221F;--ink:#E6EEEB;--mute:#93A39D;--line:#2B3934;--press:#24322D}}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
main{max-width:440px;margin:0 auto;padding:22px 16px 40px}
.mark{font-weight:800;font-size:19px;letter-spacing:-.02em;display:flex;align-items:center;gap:9px}
.mark i{height:26px;padding:0 7px;border-radius:8px;background:var(--ink);color:var(--bg);display:grid;place-items:center;font-style:normal;font-size:14px;letter-spacing:0;font-variant-numeric:tabular-nums}
h1{font-size:27px;line-height:1.15;letter-spacing:-.025em;margin:22px 0 8px}
p{margin:0 0 14px;color:var(--mute)}
button,input,select{font:inherit;color:inherit}
.nets{display:grid;gap:6px;margin:14px 0}
.net{display:flex;align-items:center;gap:12px;width:100%;text-align:left;border:1.5px solid transparent;background:var(--paper);border-radius:12px;padding:13px 14px;cursor:pointer}
.net.sel{border-color:var(--ink)}
.net b{flex:1;font-weight:600;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.net small{color:var(--mute);font-size:13px}
.sig{display:flex;align-items:flex-end;gap:2px;height:14px}
.sig i{width:3px;background:var(--line);border-radius:1px}
.sig i.o{background:var(--ink)}
label{display:block;font-size:14px;font-weight:600;margin:14px 0 6px}
input[type=text],input[type=password],select{width:100%;padding:11px 12px;border:1.5px solid var(--line);border-radius:10px;background:var(--paper)}
input:focus{border-color:var(--ink);outline:0}
.btn{border:1.5px solid var(--ink);background:var(--ink);color:var(--paper);font-weight:650;border-radius:999px;padding:11px 20px;cursor:pointer}
.btn.q{background:transparent;color:var(--ink)}
.bar{display:flex;gap:10px;margin-top:20px}
.err{color:var(--tx)}
:focus-visible{outline:2.5px solid var(--ink);outline-offset:2px}
</style>
</head>
<body>
<main>
<div class="mark"><i>433</i>Gateway</div>
<div id="s1">
<h1>Anslut gatewayen till ditt WiFi</h1>
<p>Välj ditt hemnätverk. Lysdioderna slutar blinka när gatewayen är ansluten.</p>
<div class="nets" id="nets"><p>Söker efter nätverk…</p></div>
<button class="btn q" id="rescan" type="button">Sök igen</button>
<form id="f">
<label for="ssid">Nätverkets namn</label><input id="ssid" type="text" required maxlength="32" autocapitalize="off">
<label for="pass">WiFi-lösenord</label><input id="pass" type="password" maxlength="64">
<div id="rol"><label for="role">Enheten ska vara</label><select id="role"><option value="0">Gateway, huvudenheten</option><option value="1">Repeater till en gateway som redan finns</option></select>
<div id="rcw" hidden><label for="rcode">Kod från huvudenheten</label><input id="rcode" type="text" maxlength="20" autocomplete="off" autocapitalize="characters" spellcheck="false" placeholder="Tolv tecken"><p style="margin-top:8px;font-size:14.5px">Skapa koden i huvudenheten, under Inställningar, Repeater.</p></div></div>
<label for="apw" id="apwl">Välj ett lösenord för 433 Gateway</label><input id="apw" type="password" required minlength="6" autocomplete="new-password">
<p id="apwh" style="margin-top:8px;font-size:14.5px">Minst sex tecken. Du loggar sedan in med användarnamnet admin och det här lösenordet.</p>
<p class="err" id="err" hidden></p>
<div class="bar"><button class="btn">Anslut</button></div>
</form>
</div>
<div id="s2" hidden>
<h1>Sparat. Gatewayen startar om.</h1>
<p>Den ansluter nu till <b id="okn"></b>. Anslut din telefon eller dator till samma nätverk och öppna <b id="oka">http://433-gateway.local</b></p>
<p>Om gatewayen inte kommer in på nätverket inom en minut börjar lysdioderna blinka igen, och WiFi-nätet <span id="okw">433-Gateway</span> kommer tillbaka så att du kan försöka på nytt.</p>
</div>
</main>
<script>
const $=s=>document.querySelector(s);
const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let conf=false,rep=0;
$('#role').onchange=()=>{rep=+$('#role').value;$('#rcw').hidden=!rep;$('#rcode').required=!!rep;$('#apwl').textContent=rep?'Välj ett lösenord för repeatern':'Välj ett lösenord för 433 Gateway'};
async function scan(){
$('#nets').innerHTML='<p>Söker efter nätverk…</p>';
try{
const r=await (await fetch('/api/scan')).json();conf=r.configured;$('#rol').hidden=conf;if(conf)rep=r.role;
if(conf){$('#role').value=0;$('#rcode').required=false;$('#apwl').textContent=rep?'Lösenordet till repeatern':'Lösenordet till 433 Gateway';$('#apwh').textContent='Gatewayen är redan inställd. Ange dess lösenord för att byta WiFi-nätverk.'}
$('#nets').innerHTML=r.nets.length?r.nets.map(n=>{const b=n.rssi>-60?4:n.rssi>-70?3:n.rssi>-80?2:1;
return `<button type="button" class="net" data-s="${esc(n.ssid)}"><b>${esc(n.ssid)}</b><small>${n.lock?'Lösenord krävs':'Öppet'}</small><span class="sig">${[1,2,3,4].map(i=>`<i class="${i<=b?'o':''}" style="height:${3+i*3}px"></i>`).join('')}</span></button>`}).join(''):'<p>Hittade inga nätverk. Flytta gatewayen närmare routern och sök igen.</p>';
}catch(e){$('#nets').innerHTML='<p class="err">Sökningen misslyckades. Försök igen.</p>'}
}
$('#nets').onclick=e=>{const b=e.target.closest('.net');if(!b)return;document.querySelectorAll('.net').forEach(x=>x.classList.toggle('sel',x==b));$('#ssid').value=b.dataset.s;$('#pass').focus()};
$('#rescan').onclick=scan;
$('#f').onsubmit=async e=>{
e.preventDefault();
const r=await (await fetch('/api/setup',{method:'POST',body:new URLSearchParams({ssid:$('#ssid').value,pass:$('#pass').value,adminpw:$('#apw').value,role:rep,code:$('#rcode').value})})).json();
if(r.ok){if(rep){$('#oka').textContent='http://433-repeater.local';$('#okw').textContent='433-Repeater'}$('#okn').textContent=$('#ssid').value;$('#s1').hidden=true;$('#s2').hidden=false}
else{$('#err').hidden=false;$('#err').textContent=r.err||'Det gick inte att spara.'}
};
scan();
</script>
</body>
</html>
)NGW";
