#include "web.hpp"

#include <ESPmDNS.h>
#include <LittleFS.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <WebServer.h>
#include <WiFi.h>

#include "app.hpp"
#include "config.h"
#include "auth.hpp"
#include "board.hpp"
#include "dlna.hpp"
#include "https.hpp"
#include "mic.hpp"
#include "sounds.hpp"
#include "tls.hpp"
#include "version.hpp"
#include "weather.hpp"
#include "webhook.hpp"

class ClockServer : public WebServer {
 public:
  using WebServer::WebServer;
  void pump() {
    if (_currentStatus == HC_WAIT_READ && !_currentClient.available() && millis() - _statusChange > 1000) {
      _currentClient.stop();
      _currentStatus = HC_NONE;
    }
    handleClient();
  }
};

static ClockServer server(80);
static bool running;

static const char PAGE[] PROGMEM = R"HTML(<!doctype html><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><meta name=theme-color content="#0d0221"><title>Clock</title>
<script>document.documentElement.className="th"+(localStorage.th||0)</script><style>
html,.th0{--bg:linear-gradient(#0d0221,#1a0b3d 40%,#0d0221);--hdr:linear-gradient(#0d0221,#2b0f55 75%,#4a145f);--fg:#e8e4ff;--mut:#a998d6;--a1:#05d9e8;--a2:#ff2a6d;--a3:#ff2fd6;--card:#ffffff08;--line:#6b4fa0;--in:#1a0b3d;--pri:linear-gradient(90deg,#ff2a6d,#d300c5);--prifg:#fff;--gl:1;--r:14px;--rp:24px;--font:"Avenir Next","Helvetica Neue",Arial,sans-serif;--mono:"DIN Alternate","Courier New",monospace;--sunA:#ffd23f;--sunB:#ff2a6d;--floor:#14062c;--clk:#fff;--ok:#39ff14}
.th1{--bg:linear-gradient(#2a0f45,#3b1458 55%,#541a5e);--hdr:linear-gradient(#1e0b3a,#7a1f6e 45%,#ff5d73 80%,#ffa24c);--fg:#fff3f8;--mut:#d9b9e6;--a1:#ffd23f;--a2:#ff6b3d;--a3:#ffb3e0;--card:#ffffff12;--line:#ff8fb3;--in:#3b1458;--pri:linear-gradient(#ffd23f,#ff6b3d 55%,#ff2a6d);--prifg:#2a0f45;--gl:.4;--sunA:#fff3a1;--sunB:#ff6b3d;--floor:linear-gradient(#5b1f6e,#2a0f45);--ok:#7dffb0}
.th2{--bg:#000;--hdr:#000;--fg:#ffb000;--mut:#c98a00;--a1:#ffb000;--a2:#ffb000;--a3:#ffb000;--card:#000;--line:#ffb00099;--in:#000;--pri:#ffb000;--prifg:#000;--gl:.5;--r:0px;--rp:0px;--font:"VT323","Courier New",monospace;--mono:"Courier New",monospace;--clk:#ffb000;--ok:#ffb000}
.th3{--bg:#f4f1ee;--hdr:#f4f1ee;--fg:#2a2a2e;--mut:#6f6a65;--a1:#c8102e;--a2:#c8102e;--a3:#c8102e;--card:#fff;--line:#ddd6cf;--in:#fff;--pri:#c8102e;--prifg:#fff;--gl:0;--r:18px;--rp:16px;--font:-apple-system,Roboto,sans-serif;--mono:-apple-system,Roboto,sans-serif;--clk:#2a2a2e;--ok:#2e8b57}
*{box-sizing:border-box}body{margin:0;min-height:100vh;background:var(--bg) fixed;color:var(--fg);font:16px var(--font)}
svg{width:24px;height:24px;fill:currentColor;flex:none}button,input,select{font:inherit;color:inherit}
header{position:relative;height:170px;overflow:hidden;display:flex;justify-content:space-between;align-items:flex-start;padding:16px 18px;background:var(--hdr)}
header:before{content:"";position:absolute;left:50%;top:58px;width:140px;height:140px;margin-left:-70px;border-radius:50%;background:linear-gradient(var(--sunA),var(--sunB));--m:linear-gradient(#000 0 52%,#0000 52% 56%,#000 56% 64%,#0000 64% 69%,#000 69% 75%,#0000 75% 81%,#000 81%);-webkit-mask:var(--m);mask:var(--m)}
header:after{content:"";position:absolute;left:-50%;right:-50%;bottom:0;height:56px;background:linear-gradient(var(--a3) 2px,#0000 2px) 0 0/100% 14px,linear-gradient(90deg,var(--a3) 2px,#0000 2px) 0 0/34px 100%,var(--floor);transform:perspective(120px) rotateX(55deg);transform-origin:bottom;border-top:2px solid var(--a3)}
.th2 header,.th3 header{height:auto;padding-bottom:20px}.th2 header:before,.th3 header:before{display:none}
.th2 header{margin:10px 10px 0;border:3px double var(--a1)}.th2 header:after{left:0;right:0;height:6px;transform:none;border:0;background:linear-gradient(#e8323e 0 1px,#f58220 1px 2px,#fdd103 2px 3px,#4ab748 3px 4px,#2a9bd8 4px 5px,#8f4c9f 5px 6px)}
.th3 header:after{display:none}
.th2 body:after{content:"";position:fixed;inset:0;pointer-events:none;background:repeating-linear-gradient(0deg,#0000 0 2px,#0006 2px 3px)}.th2{text-transform:uppercase}
header>*{position:relative;z-index:1}
#clk{font:700 44px/1 var(--mono);letter-spacing:2px;color:var(--clk);text-shadow:0 0 calc(12px*var(--gl)) var(--a1),0 0 calc(24px*var(--gl)) var(--a1)}
.th1 #clk{background:linear-gradient(#fff 0 45%,#7fd6ff 50%,#1d3a6b 52%,#e9f3ff 85%);-webkit-background-clip:text;color:transparent;text-shadow:none;filter:drop-shadow(0 2px 0 #2a0f45)}
#date{font:700 11px Arial;letter-spacing:4px;margin-top:6px;color:var(--a1);text-transform:uppercase}.th1 #date{color:#ffe1f0}
.hs{display:flex;flex-direction:column;gap:6px;align-items:flex-end;font:700 14px var(--font)}.hs span{display:flex;align-items:center;gap:4px}.hs svg{width:18px;height:18px;color:var(--a2)}
nav{display:flex;gap:8px;padding:12px 14px;position:sticky;top:0;z-index:5;background:var(--bg)}
nav a{flex:1;height:48px;display:grid;place-items:center;border-radius:var(--rp);border:2px solid var(--a1);color:var(--a1);box-shadow:0 0 calc(8px*var(--gl)) var(--a1)}
nav a.act{background:var(--pri);border-color:transparent;color:var(--prifg);box-shadow:0 0 calc(16px*var(--gl)) var(--a2)}
.th3 nav a{border-color:var(--line);color:var(--mut)}
main{padding:4px 14px 24px;max-width:520px;margin:0 auto}.tab{display:none}.tab.on{display:block}
.card{background:var(--card);border:1.5px solid var(--a1);border-radius:var(--r);padding:14px;margin-bottom:12px;box-shadow:0 0 calc(12px*var(--gl)) color-mix(in srgb,var(--a1) 30%,transparent)}
.th3 .card{border-color:transparent;box-shadow:0 2px 10px #0001}.th2 .card{border-style:dashed}
.card.off{border-color:var(--line);box-shadow:none}.card.off .t{color:var(--mut);text-shadow:none;-webkit-text-fill-color:var(--mut)}
.row{display:flex;align-items:center;gap:10px}.grow{flex:1;min-width:0}
.t{flex:1;min-width:0;background:none;border:0;font:700 38px var(--mono);color:var(--clk);text-shadow:0 0 calc(10px*var(--gl)) var(--a1);padding:0;color-scheme:dark}.th3 .t{color-scheme:light}
.days{display:flex;gap:5px;margin:12px 0}.days label{flex:1;height:44px;display:grid;place-items:center;border-radius:var(--rp);border:1.5px solid var(--line);color:var(--mut);font:700 13px var(--font)}
.gn{width:44px;height:44px;flex:none;display:grid;place-items:center;border-radius:var(--rp);border:1.5px solid var(--line);color:var(--mut)}.gn:has(input:checked){border-color:var(--a1);color:var(--a1);box-shadow:0 0 calc(10px*var(--gl)) var(--a1)}
.gn input,.days input,.sw input{position:absolute;opacity:0;pointer-events:none}.days label:has(input:checked){border-color:transparent;background:var(--pri);color:var(--prifg);box-shadow:0 0 calc(10px*var(--gl)) var(--a2)}
.sw{position:relative;width:56px;height:32px;border-radius:var(--rp);border:2px solid var(--line);flex:none}.sw:after{content:"";position:absolute;top:4px;left:4px;width:20px;height:20px;border-radius:var(--rp);background:var(--line);transition:.15s}
.sw:has(input:checked){border-color:var(--a1);box-shadow:0 0 calc(10px*var(--gl)) var(--a1)}.sw:has(input:checked):after{left:28px;background:var(--a1)}
select,.in{flex:1;min-width:0;height:44px;border-radius:var(--rp);border:1.5px solid var(--line);background:var(--in);padding:0 14px}
.ib{width:44px;height:44px;flex:none;display:grid;place-items:center;border-radius:50%;border:2px solid var(--a1);background:none;color:var(--a1);padding:0}.th2 .ib{border-radius:0}.ib.dim{border-color:var(--line);color:var(--mut)}
.pri{display:flex;align-items:center;justify-content:center;gap:8px;width:100%;min-height:52px;border:0;border-radius:calc(var(--rp) + 2px);background:var(--pri);color:var(--prifg);font:800 15px var(--font);letter-spacing:4px;text-transform:uppercase;box-shadow:0 0 calc(18px*var(--gl)) var(--a2)}
.ok{font-size:13px;color:var(--ok);min-height:16px;margin-top:6px}
#ring{display:none;border-color:var(--a2)}#ring .pri{flex:1}
.art{width:120px;height:120px;margin:6px auto 0;border-radius:50%;display:grid;place-items:center;border:3px solid var(--a3);color:var(--a1);box-shadow:0 0 calc(18px*var(--gl)) var(--a3)}.art svg{width:56px;height:56px}
.th1 .art,.th3 .art{background:var(--pri);color:var(--prifg);border:0}.th2 .art{border-radius:0;border-style:double}
#st{margin:14px 0 0;text-align:center;font:800 20px var(--font);text-shadow:0 0 calc(10px*var(--gl)) var(--a3)}
.tp{display:flex;justify-content:center;align-items:center;gap:28px;margin:18px 0}.tp .pri{width:84px;height:84px;border-radius:50%;padding:0}.th2 .tp .pri{border-radius:0}.tp .pri svg{width:36px;height:36px}
.li{display:flex;align-items:center;gap:12px;min-height:52px;padding:4px;border:1px solid var(--line);border-radius:12px;margin-bottom:6px}.th2 .li{border-radius:0}.li span:first-child{padding-left:10px}.li span{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.li small{color:var(--mut)}.li.cur{border-color:var(--a1);color:var(--a1)}
.th3 .li{background:#fff;border-color:transparent}
form.row{margin-top:10px}
.mic{display:none;width:190px;height:190px;margin:30px auto 0;border-radius:50%;border:3px solid var(--a2);background:radial-gradient(color-mix(in srgb,var(--a2) 35%,transparent),transparent 70%);color:var(--fg);box-shadow:0 0 calc(30px*var(--gl)) var(--a2);touch-action:none;-webkit-user-select:none;user-select:none}.th2 .mic{border-radius:0;border-style:double}.mic svg{width:76px;height:76px}.mic.rec,.th3 .mic{background:var(--pri);color:var(--prifg)}
#vs{text-align:center;margin:22px 0;font-weight:700;color:var(--a1);min-height:20px}
.fb{display:flex;justify-content:center;align-items:center;gap:8px;width:150px;height:48px;margin:0 auto;border-radius:var(--rp);border:2px solid var(--a1);color:var(--a1);cursor:pointer}.fb input{display:none}
.sl{display:flex;align-items:center;gap:12px;min-height:52px}.sl>svg{color:var(--a2)}.sl b{width:22px;text-align:right;color:var(--a1)}
input[type=range]{flex:1;-webkit-appearance:none;appearance:none;height:8px;border-radius:4px;background:linear-gradient(90deg,var(--a1),var(--a2)) 0/var(--p,50%) 100% no-repeat,var(--line);box-shadow:0 0 calc(10px*var(--gl)) var(--a1)}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:26px;height:26px;border-radius:50%;background:#fff;border:2px solid var(--a2)}
input[type=range]::-moz-range-thumb{width:26px;height:26px;border-radius:50%;background:#fff;border:2px solid var(--a2)}
.cap{font-size:14px;color:var(--mut)}.ver{text-align:center;font-size:12px;color:var(--mut);margin-top:16px}
.sws{display:flex;gap:14px;justify-content:center}.sws button{width:48px;height:48px;border-radius:50%;border:3px solid var(--line);padding:0}.sws button.act{border-color:var(--fg);box-shadow:0 0 10px var(--a1)}
#pair{display:none;padding:30px 20px;text-align:center}#pair .t{text-align:center;width:100%;border-bottom:2px solid var(--a1);margin:20px 0}
.chips{display:flex;gap:8px;margin-top:10px}.chips button{flex:1;height:44px;border-radius:var(--rp);border:1.5px solid var(--line);background:none;color:var(--fg);font:700 15px var(--font)}.tmt{font:700 34px var(--font);color:var(--a1)}.ab{color:var(--a2);display:grid}
@media (prefers-reduced-motion:no-preference){ .anim.th0 header:after{animation:gridScroll 1s linear infinite} @keyframes gridScroll{to{background-position:0 14px,0 0,0 0}} .anim.th0 header:before,.anim.th1 header:before{animation:sunDrift 6s ease-in-out infinite alternate} @keyframes sunDrift{to{-webkit-mask-position:0 6px;mask-position:0 6px}} .anim.th0 #clk{animation:glow 3s ease-in-out infinite} @keyframes glow{50%{text-shadow:0 0 calc(4px*var(--gl)) var(--a1),0 0 calc(8px*var(--gl)) var(--a1)}} .anim.th1 header:before{animation:bob 4s ease-in-out infinite} @keyframes bob{50%{transform:translateY(4px)}} .anim.th1 #clk{background:linear-gradient(100deg,#0000 36%,#ffd23f 47%,#fff 50%,#ffd23f 53%,#0000 64%) -150% 0/250% 100% no-repeat,linear-gradient(#fff 0 45%,#7fd6ff 50%,#1d3a6b 52%,#e9f3ff 85%);-webkit-background-clip:text;animation:shine 4s ease-in-out infinite} @keyframes shine{0%,55%{background-position:-150% 0,0 0;filter:drop-shadow(0 2px 0 #2a0f45)}70%{filter:drop-shadow(0 2px 0 #2a0f45) drop-shadow(0 0 6px #ffd23faa)}85%,100%{background-position:250% 0,0 0;filter:drop-shadow(0 2px 0 #2a0f45)}} .anim.th2 #clk:after{content:"\2588";margin-left:4px;animation:blink 1s steps(1) infinite} @keyframes blink{50%{opacity:0}} .anim.th2 header{background-image:linear-gradient(#0000 0,color-mix(in srgb,var(--a1) 25%,#0000) 0 3px,#0000 0);background-size:100% 3px;background-repeat:no-repeat;animation:scan 4s linear infinite} @keyframes scan{from{background-position:0 0}to{background-position:0 100%}} .anim.th2 #clk{animation:glitch 4s steps(1) infinite} @keyframes glitch{0%,62%,68%,100%{transform:none;opacity:1}63%{transform:translateX(5px);opacity:.75}65%{transform:translateX(-4px) skewX(8deg)}} } @media (prefers-reduced-motion:no-preference){.anim.th1 header{background-size:100% 200%;animation:shimmer 6s ease-in-out infinite alternate} @keyframes shimmer{to{background-position:0 100%}}}
#tip{position:fixed;z-index:9;pointer-events:none;padding:6px 10px;border-radius:var(--rp);background:var(--bg);color:var(--fg);border:1.5px solid var(--a1);box-shadow:0 0 calc(10px*var(--gl)) var(--a1);font:700 13px var(--font);white-space:nowrap;display:none}
[hidden]{display:none!important}
.sb{display:flex;align-items:center;gap:8px;margin:6px 0 12px}.sbw{position:relative;flex:1;min-width:0;display:flex}.sbw>i{position:absolute;left:14px;top:10px;color:var(--mut);pointer-events:none}.sbw .in{padding:0 44px}.sbw .ib{position:absolute;right:2px;top:2px;width:40px;height:40px;border:0}
.cnt{flex:none;min-width:58px;height:44px;padding:0 8px;display:grid;place-items:center;border-radius:var(--rp);border:1.5px solid var(--line);color:var(--a1);font:700 14px var(--mono)}.cnt.full{border-color:var(--a2);color:var(--a2)}
.fullm{color:var(--a2);font-size:13px;text-align:center;margin:-4px 0 10px}
.li .nm{display:flex;flex-direction:column;justify-content:center}.li .nm b,.li .nm small{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.li .nm b{font-weight:600}.li .nm small{font-size:12px}
.gr{width:32px;height:44px;flex:none;display:grid;place-items:center;color:var(--mut);touch-action:none;cursor:grab}.li.drag{opacity:.6;border-style:dashed}
.ib.ok2{border-color:var(--ok);color:var(--ok)}.ib:disabled{opacity:.35}
.pv{display:block;font:700 11px var(--font);letter-spacing:3px;text-transform:uppercase;color:var(--a1);text-shadow:none;margin-bottom:4px}
.uf .in{height:40px;font-size:14px}.uf .ib{width:40px;height:40px}
[data-tip]{-webkit-touch-callout:none;-webkit-user-select:none;user-select:none}
</style>
<header><div><div id=clk>--:--</div><div id=date></div></div><div class=hs><span id=wx></span><span id=tmh></span><span id=nxt></span><span id=rad></span></div></header>
<div id=pair><i data-i=lock style="color:#ff2a6d"></i><input id=pin class=t inputmode=numeric maxlength=4 placeholder="PIN" autocomplete=off><button class=pri id=pb>Pair</button></div>
<div id=main style=display:none><nav><a href=#alarms data-i=bell data-tip=Alarms></a><a href=#timer data-i=hourglass data-tip=Timer></a><a href=#radio data-i=radio data-tip=Radio></a><a href=#voice data-i=mic data-tip=Voice></a><a href=#settings data-i=gear data-tip=Settings></a></nav>
<main><div class=card id=ring><div class=row><button class=pri onclick="post('ring',{a:'snooze'})" data-tip=Snooze>Zz</button><button class=pri onclick="post('ring',{a:'stop'})" data-i=stop data-tip="Stop alarm"></button></div></div>
<div class=tab id=t-alarms><div id=alarms></div><button class=pri id=addA data-tip="Add alarm"><i data-i=plus></i>Alarm</button></div>
<div class=tab id=t-timer><div class=card id=tmr><div class=row><i data-i=hourglass style="color:#ff2a6d"></i><b class="grow tmt" id=tt></b><button class=ib id=tpz></button><button class="ib dim" id=tcx data-i=close data-tip="Cancel timer"></button><button class=pri id=tst data-i=stop data-tip="Stop timer"></button></div>
<div class=chips id=tpr><button onclick="post('timer',{a:'start',s:300})" data-tip="5 min timer">5</button><button onclick="post('timer',{a:'start',s:600})" data-tip="10 min timer">10</button><button onclick="post('timer',{a:'start',s:900})" data-tip="15 min timer">15</button><button onclick="post('timer',{a:'start',s:1200})" data-tip="20 min timer">20</button><button onclick="post('timer',{a:'start',s:1800})" data-tip="30 min timer">30</button><button onclick="post('timer',{a:'start',s:3600})" data-tip="60 min timer">1h</button></div><form class=row id=tcf style="margin-top:10px"><input class=in id=tcm type=number inputmode=numeric min=0 max=99 placeholder=MM aria-label=Minutes title=Minutes><b>:</b><input class=in id=tcs type=number inputmode=numeric min=0 max=59 placeholder=SS aria-label=Seconds title=Seconds><button class=ib data-i=play data-tip="Start timer"></button></form><div class=row id=tsr style="margin-top:10px"><select id=tsd aria-label="Timer sound"></select><button class=ib id=tsp data-i=play data-tip="Preview sound"></button></div></div></div>
<div class=tab id=t-radio><div class=art data-i=radio></div><p id=st></p>
<div class=tp><button class=ib id=rp onclick="post('radio',{a:'prev'})" data-i=prev data-tip="Previous station"></button><button class=pri id=pp></button><button class=ib id=rn onclick="post('radio',{a:'next'})" data-i=next data-tip="Next station"></button><button class=ib id=pva data-i=plus data-tip="Add station" hidden></button></div>
<div class=sb><span class=sbw><i data-i=search></i><input id=q class=in placeholder=Search autocomplete=off autocapitalize=off spellcheck=false enterkeyhint=search aria-label="Search stations"><button type=button class="ib dim" id=qx data-i=close data-tip="Clear search" hidden></button></span><span class=cnt id=cnt data-tip="Saved stations"></span></div>
<p class=fullm id=full hidden>Full &middot; remove a station to add</p><div id=list></div><div id=res hidden></div>
<form id=uf class="row uf"><input id=uu class=in placeholder="http://stream" inputmode=url aria-label="Stream URL"><button class=ib data-i=plus data-tip="Add stream"></button></form></div>
<div class=tab id=t-voice><button class=mic id=talk data-i=mic title="Hold to talk" aria-label="Hold to talk"></button><p id=vs></p><label class=fb data-tip="Send audio file"><i data-i=upload></i>File<input type=file id=vf accept="audio/*" capture></label></div>
<div class=tab id=t-settings><div class=card><div class=sl><i data-i=vol></i><input type=range id=vol title=Volume aria-label=Volume min=1 max=10><b id=volv></b></div><div class=sl><i data-i=sun></i><input type=range id=bri title=Brightness aria-label=Brightness min=1 max=5><b id=briv></b></div></div>
<div class=card><div class=row><i data-i=note style="color:#ff2a6d"></i><span class="grow cap" id=cs></span><label class=ib data-tip="Upload alarm sound"><i data-i=upload></i><input type=file id=f accept=".mp3,.wav,audio/mpeg,audio/wav" hidden></label><button class="ib dim" id=csd data-i=trash data-tip="Delete sound"></button></div></div>
<div class=card><form id=wf class=row><i data-i=place style="color:#ff2a6d"></i><input id=wq class=in placeholder="City"><button class=ib data-i=search data-tip="Find city"></button></form><div id=wr></div><div class=row><span class="grow cap" id=wp></span><span class=cap>&deg;C</span><label class=sw data-tip=Fahrenheit><input type=checkbox id=wu></label><span class=cap>&deg;F</span></div></div>
<div class=card><form id=nf class=row><i data-i=lock style="color:#ff2a6d"></i><input id=np class=in inputmode=numeric maxlength=4 placeholder="New PIN" autocomplete=off><label class=sw data-tip="PIN on"><input type=checkbox id=pon></label><button class=ib data-i=check data-tip="Save PIN"></button></form><div class=row><i data-i=cast style="color:#ff2a6d"></i><span class=grow></span><label class=sw data-tip="DLNA casting"><input type=checkbox id=dln></label></div><div class=row><i data-i=wave style="color:#ff2a6d"></i><span class="grow cap">Animations</span><label class=sw data-tip="Animated theme"><input type=checkbox id=anm></label></div><div class=row><i data-i=minimal style="color:#ff2a6d"></i><span class="grow cap">Minimal clock face</span><label class=sw data-tip="Minimal clock face"><input type=checkbox id=mnf></label></div></div>
<div class=card><div class=sws id=sws><button data-t=0 data-tip="Neon Night" style="background:linear-gradient(#0d0221 45%,#ff2a6d 46% 60%,#05d9e8 61%)"></button><button data-t=1 data-tip="Sunset Chrome" style="background:linear-gradient(#7a1f6e,#ff6b3d,#ffd23f)"></button><button data-t=2 data-tip=Terminal style="background:repeating-linear-gradient(0deg,#000 0 3px,#ffb000 3px 4px)"></button><button data-t=3 data-tip="Soft Cards" style="background:linear-gradient(135deg,#f4f1ee 50%,#c8102e 50%)"></button></div></div>
<div class=card><div class=row><span class="grow cap">Agent access</span><code id=agf title="Certificate SHA-256"></code><a class=ib id=agk data-i=key data-tip="Pair over HTTPS" target=_blank rel=noopener></a><button class="ib dim" id=agn data-i=retry data-tip="Revoke token"></button></div></div>
<div class=card><form class=row id=nmf><i data-i=tag style="color:#ff2a6d"></i><input class=in id=nmv maxlength=24 autocapitalize=off autocomplete=off spellcheck=false pattern="[a-z0-9]([a-z0-9-]*[a-z0-9])?" aria-label="Clock name" title="Clock name"><span class=cap>.local</span><button class=ib data-i=check data-tip="Save name"></button></form></div>
<div class=card><form class=row id=hkf><i data-i=send style="color:#ff2a6d"></i><input class=in id=hku type=url inputmode=url placeholder="Webhook URL" aria-label="Webhook URL" title="Webhook URL"><label class=sw data-tip="Webhook on"><input type=checkbox id=hko></label><button class=ib type=button id=hkt data-i=play data-tip="Send test"></button></form></div>
<div class=card><div class=row><i data-i=upload style="color:#ff2a6d"></i><span class="grow cap" id=fws>Firmware</span><label class=ib data-tip="Upload firmware"><i data-i=upload></i><input type=file id=fw accept=".bin" hidden></label></div></div>
<div class=card><div class=row><i data-i=retry style="color:#ff2a6d"></i><span class="grow cap" id=rbs>Restart clock</span><button class=ib id=rbb data-i=retry data-tip="Restart clock"></button></div></div>
<p class=ver>v30</p></div></main></div><div id=tip role=tooltip></div>
<script>
const IC={bell:'M12 22a2 2 0 0 0 2-2h-4a2 2 0 0 0 2 2zm6-6V11a6 6 0 0 0-5-5.9V4a1 1 0 0 0-2 0v1.1A6 6 0 0 0 6 11v5l-2 2v1h16v-1z',
radio:'M3 8l14-5 .7 1.9L8.6 8H21v13H3zm5 10a3 3 0 1 0 0-6 3 3 0 0 0 0 6zm6-5h5v-2h-5zm0 4h5v-2h-5z',
mic:'M12 15a3 3 0 0 0 3-3V5a3 3 0 0 0-6 0v7a3 3 0 0 0 3 3zm5-3a5 5 0 0 1-10 0H5a7 7 0 0 0 6 6.9V22h2v-3.1A7 7 0 0 0 19 12z',
gear:'M19.4 13a7.5 7.5 0 0 0 0-2l2.1-1.6-2-3.5-2.5 1a7 7 0 0 0-1.7-1L15 3h-4l-.3 2.9a7 7 0 0 0-1.7 1l-2.5-1-2 3.5L6.6 11a7.5 7.5 0 0 0 0 2l-2.1 1.6 2 3.5 2.5-1a7 7 0 0 0 1.7 1L11 21h4l.3-2.9a7 7 0 0 0 1.7-1l2.5 1 2-3.5zM13 15.5a3.5 3.5 0 1 1 0-7 3.5 3.5 0 0 1 0 7z',
play:'M7 4v16l13-8z',stop:'M6 6h12v12H6z',prev:'M6 5h2v14H6zm3 7 10 7V5z',next:'M16 5h2v14h-2zM5 19l10-7L5 5z',plus:'M11 5h2v6h6v2h-6v6h-2v-6H5v-2h6z',
trash:'M9 3h6l1 2h4v2H4V5h4zm-3 6h12l-1 12H7z',vol:'M4 9h4l5-4v14l-5-4H4zm12.5 3a4.5 4.5 0 0 0-2.5-4v8a4.5 4.5 0 0 0 2.5-4z',
rise:'M2 18h20v2H2zm10-8a6 6 0 0 1 6 6H6a6 6 0 0 1 6-6zM11 3h2v4h-2zM4.2 6.6l1.4-1.4 2.8 2.8-1.4 1.4zm15.6 0-2.8 2.8-1.4-1.4 2.8-2.8z',sun:'M12 8a4 4 0 1 1 0 8 4 4 0 0 1 0-8zM11 1h2v4h-2zm0 18h2v4h-2zM1 11h4v2H1zm18 0h4v2h-4z',place:'M12 2a7 7 0 0 0-7 7c0 5 7 13 7 13s7-8 7-13a7 7 0 0 0-7-7zm0 9.5a2.5 2.5 0 1 1 0-5 2.5 2.5 0 0 1 0 5z',hourglass:'M6 2h12v2h-1v3l-4 5 4 5v3h1v2H6v-2h1v-3l4-5-4-5V4H6zm3 2v2.3l3 3.7 3-3.7V4zm3 10-3 3.7V20h6v-2.3z',pause:'M6 5h4v14H6zm8 0h4v14h-4z',close:'M6.4 5 12 10.6 17.6 5 19 6.4 13.4 12l5.6 5.6-1.4 1.4-5.6-5.6L6.4 19 5 17.6l5.6-5.6L5 6.4z',key:'M7 14a2 2 0 1 1 0-4 2 2 0 0 1 0 4zm5.6-4A6 6 0 1 0 12.6 14H16v3h3v-3h2v-4z',copy:'M16 1H4a2 2 0 0 0-2 2v14h2V3h12zm3 4H8a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h11a2 2 0 0 0 2-2V7a2 2 0 0 0-2-2zm0 16H8V7h11z',retry:'M17.6 6.4A8 8 0 1 0 19.7 14h-2.1a6 6 0 1 1-1.4-6.2L13 11h7V4z',send:'M2 21 23 12 2 3v7l15 2-15 2z',tag:'M21.4 11.6 12.4 2.6A2 2 0 0 0 11 2H4a2 2 0 0 0-2 2v7c0 .6.2 1 .6 1.4l9 9a2 2 0 0 0 2.8 0l7-7a2 2 0 0 0 0-2.8zM6.5 8a1.5 1.5 0 1 1 0-3 1.5 1.5 0 0 1 0 3z',wave:'M2 8c2.5-3 4.5-3 7 0s4.5 3 7 0 4.5-3 6 0v2c-1.5-3-3.5-3-6 0s-4.5 3-7 0-4.5-3-7 0zm0 6c2.5-3 4.5-3 7 0s4.5 3 7 0 4.5-3 6 0v2c-1.5-3-3.5-3-6 0s-4.5 3-7 0-4.5-3-7 0z',minimal:'M4 5h16a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V7a2 2 0 0 1 2-2zm0 2v10h16V7zm4 4h8v2H8z',lock:'M6 10V8a6 6 0 0 1 12 0v2h1v12H5V10zm2 0h8V8a4 4 0 0 0-8 0z',
note:'M9 3v12.3A4 4 0 1 0 11 19V8h8V3z',upload:'M11 16V7.8L7.4 11.4 6 10l6-6 6 6-1.4 1.4L13 7.8V16zM5 18h14v2H5z',
grip:'M9 5h2v2H9zm4 0h2v2h-2zM9 11h2v2H9zm4 0h2v2h-2zM9 17h2v2H9zm4 0h2v2h-2z',search:'M10 3a7 7 0 0 1 5.6 11.2l5.6 5.6-1.4 1.4-5.6-5.6A7 7 0 1 1 10 3zm0 2a5 5 0 1 0 0 10 5 5 0 0 0 0-10z',cast:'M21 3H3a2 2 0 0 0-2 2v3h2V5h18v14h-7v2h7a2 2 0 0 0 2-2V5a2 2 0 0 0-2-2zM1 18v3h3a3 3 0 0 0-3-3zm0-4v2a5 5 0 0 1 5 5h2a7 7 0 0 0-7-7zm0-4v2a9 9 0 0 1 9 9h2A11 11 0 0 0 1 10z',check:'M9 16.2 4.8 12l-1.4 1.4L9 19 21 7l-1.4-1.4z'};
function tip(e,t){e.dataset.tip=t;e.title=t;(e.matches('label')?e.querySelector('input'):e).setAttribute('aria-label',t)}
function tips(r){r.querySelectorAll('[data-tip]').forEach(e=>tip(e,e.dataset.tip))}
let tipT,tipH,tipped;function tipShow(e){const t=$('tip'),r=e.getBoundingClientRect();t.textContent=e.dataset.tip;t.style.display='block';
t.style.left=Math.max(4,Math.min(innerWidth-t.offsetWidth-4,r.left+r.width/2-t.offsetWidth/2))+'px';t.style.top=(r.top>t.offsetHeight+10?r.top-t.offsetHeight-6:r.bottom+6)+'px';clearTimeout(tipH);tipH=setTimeout(tipHide,1800)}
function tipHide(){$('tip').style.display='none'}
addEventListener('pointerdown',e=>{const el=e.target.closest('[data-tip]');tipped=0;clearTimeout(tipT);if(el)tipT=setTimeout(()=>{tipped=1;tipShow(el)},500)});
for(const k of['pointerup','pointercancel','scroll'])addEventListener(k,()=>clearTimeout(tipT),true);
addEventListener('click',e=>{if(tipped){tipped=0;e.preventDefault();e.stopPropagation()}},true);
addEventListener('contextmenu',e=>{if(e.target.closest('[data-tip]'))e.preventDefault()});
addEventListener('focusin',e=>{const el=e.target.closest('[data-tip]');if(el&&e.target.matches(':focus-visible'))tipShow(el)});addEventListener('focusout',tipHide);
const svg=k=>'<svg viewBox="0 0 24 24"><path d="'+IC[k]+'"/></svg>';const icons=r=>r.querySelectorAll('[data-i]').forEach(e=>e.insertAdjacentHTML('afterbegin',svg(e.dataset.i)));icons(document);tips(document);
const $=id=>document.getElementById(id);let S,editing=0,editingPin=0;
function tab(){const t=(location.hash||localStorage.tab||'#alarms').slice(1);localStorage.tab='#'+t;
document.querySelectorAll('.tab').forEach(e=>e.classList.toggle('on',e.id=='t-'+t));document.querySelectorAll('nav a').forEach(a=>a.classList.toggle('act',a.hash=='#'+t))}
onhashchange=tab;tab();
function li(t,sub,ico,fn,cls){const l=document.createElement('div'),s=document.createElement('span'),b=document.createElement('button');l.className='li'+(cls?' '+cls:'');
s.textContent=t;if(sub){const m=document.createElement('small');m.textContent=' '+sub;s.append(m)}b.className='ib'+(ico=='trash'?' dim':'');b.innerHTML=svg(ico);tip(b,{trash:'Remove station',plus:'Add station',check:'Use place'}[ico]);b.onclick=fn;l.append(s,b);return l}
async function post(p,data){const r=await fetch('/api/'+p,{method:'POST',body:data instanceof FormData?data:new URLSearchParams(data)});
if(r.status==401)return show(0);if(!r.ok)alert(await r.text());refresh()}
function show(paired){$('pair').style.display=paired?'none':'block';$('main').style.display=paired?'block':'none'}
const p2=n=>String(n).padStart(2,'0');
function fill(e){e.style.setProperty('--p',(e.value-e.min)/(e.max-e.min)*100+'%')}
function nextAlarm(){const n=new Date();let best=null;for(const a of S.alarms){if(!a.on)continue;for(let d=0;d<8;d++){const t=new Date(n);t.setDate(n.getDate()+d);t.setHours(a.h,a.m,0,0);
if(t<=n||(a.days&&!(a.days>>((t.getDay()+6)%7)&1)))continue;if(!best||t<best)best=t;break}}return best}
let timerAt=0;function renderTimer(){if(!S)return;const T=S.timer,run=T.state==1,left=Math.max(0,T.left-(run?Math.floor((Date.now()-timerAt)/1000):0));
const mmss=T.state==3?'00:00':p2(Math.floor(left/60))+':'+p2(left%60);$('tt').textContent=T.state==0?'':mmss;$('tmh').innerHTML=T.state?svg('hourglass')+mmss:'';$('tt').style.opacity=T.state==2?.5:1;$('tpr').style.display=T.state?'none':'flex';
for(const k of['tpz','tcx'])$(k).style.display=run||T.state==2?'grid':'none';$('tst').style.display=T.state==3?'grid':'none';$('tsr').style.display=$('tcf').style.display=T.state?'none':'flex';
if($('tsd').options.length!=T.sounds.length)$('tsd').replaceChildren(...T.sounds.map((n,i)=>new Option(n,i)));if(document.activeElement!=$('tsd'))$('tsd').value=T.sound;
$('tpz').innerHTML=svg(run?'pause':'play');tip($('tpz'),run?'Pause timer':'Resume timer');$('tpz').onclick=()=>post('timer',{a:run?'pause':'resume'})}
setInterval(renderTimer,1000);$('tcx').onclick=()=>post('timer',{a:'cancel'});$('tst').onclick=()=>post('timer',{a:'stop'});
$('tcf').onsubmit=e=>{e.preventDefault();const s=(+$('tcm').value||0)*60+(+$('tcs').value||0);if(s<10||s>5999)return alert('0:10 to 99:59');post('timer',{a:'start',s})};
$('nmf').onsubmit=async e=>{e.preventDefault();const n=$('nmv').value.trim().toLowerCase();if(n==S.name)return;if(!confirm('Rename to '+n+'.local? For HTTPS, regenerate the certificate on the clock and pair again.'))return;
const r=await fetch('/api/name',{method:'POST',body:new URLSearchParams({n})});if(!r.ok)return alert(await r.text());if(location.hostname.endsWith('.local'))location.host=n+'.local';else refresh()};
async function hook(d){const r=await fetch('/api/hook',{method:'POST',body:new URLSearchParams(d||{})});if(!r.ok)return alert(await r.text());const j=await r.json();
if(document.activeElement!=$('hku'))$('hku').value=j.url;$('hko').checked=j.on}
$('hko').onchange=e=>hook({url:$('hku').value.trim(),on:e.target.checked?1:0});$('hku').onchange=e=>hook({url:e.target.value.trim(),on:$('hko').checked?1:0});
$('hkf').onsubmit=e=>{e.preventDefault();$('hku').blur()};$('hkt').onclick=async()=>{await hook({a:'test'});$('hkt').dataset.tip='Sent';tipShow($('hkt'))};
async function agent(a){const r=await fetch('/api/agent',{method:'POST',body:new URLSearchParams(a?{a}:{})});if(!r.ok)return alert(await r.text());const j=await r.json();
$('agk').href='https://'+location.hostname+'/agent';$('agf').textContent=j.fp.slice(0,8);$('agn').disabled=!j.on}
$('agn').onclick=()=>confirm('Revoke agent access?')&&agent('off');
addEventListener('focus',()=>{if(location.hash=='#settings')agent()});
addEventListener('hashchange',()=>{if(location.hash=='#settings'){agent();hook()}});if(location.hash=='#settings')setTimeout(()=>{agent();hook()},500);
$('rbb').onclick=async()=>{if(!confirm('Restart the clock now?'))return;const r=await fetch('/api/reboot',{method:'POST'});if(!r.ok)return alert(await r.text());
$('rbs').textContent='Restarting\u2026';await new Promise(z=>setTimeout(z,4000));for(let i=0;i<60;i++){try{const s=await fetch('/api/state',{cache:'no-store'});if(s.ok||s.status==401)return location.reload()}catch(e){}await new Promise(z=>setTimeout(z,2000))}$('rbs').textContent='Not back yet, reload later'};
let fwUp=0;$('fw').onchange=e=>{const f=e.target.files[0];if(!f||!confirm('Install '+f.name+'? The clock restarts.'))return;fwUp=1;const x=new XMLHttpRequest(),d=new FormData();d.append('fw',f);
x.upload.onprogress=p=>$('fws').textContent=Math.round(p.loaded*100/p.total)+' %';x.onload=()=>{$('fws').textContent=x.status==200?'Restarting...':x.responseText;if(x.status==200)setTimeout(()=>location.reload(),20000)};
x.onerror=()=>$('fws').textContent='Upload failed';x.open('POST','/api/ota');x.send(d);e.target.value=''};
$('tsd').onchange=e=>post('timer',{a:'sound',i:e.target.value});$('tsp').onclick=()=>post('timer',{a:'preview',i:$('tsd').value});
function tick(){const n=new Date();$('clk').textContent=p2(n.getHours())+':'+p2(n.getMinutes());$('date').textContent=n.toLocaleDateString(undefined,{weekday:'short',day:'numeric',month:'short'})}
tick();setInterval(tick,5000);
async function refresh(){const r=await fetch('/api/state');if(r.status==401)return show(0);show(1);S=await r.json();
$('ring').style.display=S.ringing?'block':'none';timerAt=Date.now();renderTimer();setTheme(S.theme);
if(!editing){$('alarms').replaceChildren(...S.alarms.map(alarmRow));$('addA').style.display=S.alarms.length<6?'flex':'none'}
const nx=nextAlarm();$('nxt').innerHTML=nx?svg('bell')+(nx.toDateString()==new Date().toDateString()?'':nx.toLocaleDateString(undefined,{weekday:'short'})+' ')+p2(nx.getHours())+':'+p2(nx.getMinutes()):'';
const W=S.wx,U=c=>Math.round(W.f?c*9/5+32:c)+'\u00b0';$('wx').textContent=W.t==null?'':(W.code<=1?(W.day?'\u2600\ufe0f':'\ud83c\udf19'):W.code==2?'\u26c5':W.code==3?'\u2601\ufe0f':W.code<50?'\ud83c\udf2b\ufe0f':W.code<70||(W.code>=80&&W.code<83)?'\ud83c\udf27\ufe0f':W.code<87?'\u2744\ufe0f':'\u26c8\ufe0f')+' '+U(W.t)+' '+U(W.hi)+'/'+U(W.lo)+(W.age>3600?' \u00b7 '+Math.round(W.age/3600)+'h old':'');$('wp').textContent=W.place||'\u2014';$('wu').checked=W.f;
$('rad').innerHTML=S.radio.on||S.cast.state>0?svg('radio'):'';
const cast=S.cast.state>0,P=previewing();$('st').replaceChildren(...P?[Object.assign(document.createElement('span'),{className:'pv',textContent:'Previewing'}),pv.name]:[cast?'\u25b6 '+S.cast.source+' \u00b7 '+(S.cast.title||'cast')+(S.cast.state==3?' (paused)':''):(S.stations[S.radio.index]||{name:'-'}).name]);
const busy=S.radio.on||cast;$('pp').innerHTML=svg(busy?'stop':'play');tip($('pp'),busy?'Stop':'Play');$('pp').onclick=()=>post('radio',{a:busy?'stop':'play'});
$('rp').hidden=$('rn').hidden=P;$('pva').hidden=!P||saved(pv.url)||full();
for(const[k,v]of[['vol',S.volume],['bri',S.brightness]])if(document.activeElement!=$(k)){$(k).value=v;$(k+'v').textContent=v;fill($(k))}
renderRadio();
if(!editingPin)$('pon').checked=S.pinOn;$('dln').checked=S.dlna;$('anm').checked=S.animations;$('mnf').checked=S.minimalFace;if(document.activeElement!=$('nmv'))$('nmv').value=S.name;if(!fwUp)$('fws').textContent='Firmware '+S.version+' \u00b7 '+S.fw;$('cs').textContent=S.custom.size?S.custom.path+' \u00b7 '+Math.round(S.custom.size/1024)+' KB':'\u2014';$('csd').style.visibility=S.custom.size?'visible':'hidden'}
for(const k of['vol','bri']){$(k).oninput=e=>{$(k+'v').textContent=e.target.value;fill(e.target)};$(k).onchange=e=>post(k=='vol'?'volume':'brightness',{v:e.target.value})}
function setTheme(t){localStorage.th=t;document.documentElement.className='th'+t+(S&&S.animations?' anim':'');document.querySelectorAll('#sws button').forEach(b=>b.classList.toggle('act',b.dataset.t==t))}
document.querySelectorAll('#sws button').forEach(b=>b.onclick=()=>{setTheme(b.dataset.t);post('theme',{v:b.dataset.t})});
const DAYS='MTWTFSS';
let saveChain=Promise.resolve(),saving=0;
function alarmRow(a,i){const d=document.createElement('div');d.className='card'+(a.on?'':' off');
d.innerHTML='<div class=row><i class=ab>'+svg('bell')+'</i><input type=time class=t><label class=sw data-tip="Alarm on"><input type=checkbox class=o></label></div>'+
'<div class=days>'+[...DAYS].map((c,k)=>'<label><input type=checkbox class=d'+k+'>'+c+'</label>').join('')+'</div>'+
'<div class=row><select class=s aria-label="Alarm sound"></select><label class=gn data-tip="Gentle wake"><input type=checkbox class=g>'+svg('rise')+'</label><button type=button class="ib p" data-tip=Preview>'+svg('play')+'</button><button type=button class="ib dim dl" data-tip="Delete alarm">'+svg('trash')+'</button></div><div class=ok></div>';
const q=c=>d.querySelector('.'+c);q('t').value=p2(a.h)+':'+p2(a.m);q('o').checked=a.on;q('g').checked=a.gentle;for(let k=0;k<7;k++)q('d'+k).checked=a.days>>k&1;
q('s').replaceChildren(...S.sounds.map(o=>{const e=new Option(o.name,o.id);e.selected=o.id==a.sound;return e}));
const mark=t=>q('ok').textContent=t;
async function doSave(){const[h,m]=q('t').value.split(':');if(h===undefined||m===undefined){mark('');return}
let days=0;for(let k=0;k<7;k++)if(q('d'+k).checked)days|=1<<k;const body={i,h:+h,m:+m,on:q('o').checked?1:0,g:q('g').checked?1:0,days,s:q('s').value};mark('saving...');d.classList.toggle('off',!body.on);
for(let attempt=0;attempt<2;attempt++){let r;try{r=await fetch('/api/alarm',{method:'POST',body:new URLSearchParams({...body,rev:S.alarmRev})})}catch(e){mark('not saved');return}
if(r.status==401)return show(0);if(r.status==409&&attempt==0){const st=await getState();if(st)S=st;continue}
mark(r.ok?'saved \u2713':'not saved: '+await r.text());return}}
function save(){saving++;editing=1;saveChain=saveChain.then(doSave).finally(()=>{if(--saving==0){editing=0;setTimeout(refresh,800)}})}
let timer;d.addEventListener('focusin',()=>editing=1);d.addEventListener('focusout',()=>setTimeout(()=>{if(!saving&&!d.contains(document.activeElement))editing=0},700));
q('t').onchange=()=>{clearTimeout(timer);timer=setTimeout(save,500)};q('o').onchange=save;q('s').onchange=save;q('g').onchange=save;for(let k=0;k<7;k++)q('d'+k).onchange=save;
q('p').onclick=()=>post('preview',{s:q('s').value});
q('dl').onclick=()=>{if(confirm('Delete this alarm?')){editing=0;post('alarm/del',{i,rev:S.alarmRev})}};return d}
$('addA').onclick=()=>{editing=0;post('alarm',{i:-1,rev:S.alarmRev,h:7,m:0,on:0,days:31,s:-1})};
$('pon').oninput=()=>editingPin=1;$('mnf').onchange=e=>post('minimal',{v:e.target.checked?1:0});$('anm').onchange=e=>{document.documentElement.classList.toggle('anim',e.target.checked);post('animations',{v:e.target.checked?1:0})};$('dln').onchange=e=>post('dlna',{v:e.target.checked?1:0});
$('nf').onsubmit=e=>{e.preventDefault();editingPin=0;const p=$('np').value||(S.pinOn?'':'0000');if(!/^\d{4}$/.test(p))return alert('PIN must be 4 digits');
post('pin',{pin:p,on:$('pon').checked?1:0});$('np').value=''};
$('pb').onclick=async()=>{const r=await fetch('/api/pair',{method:'POST',body:new URLSearchParams({pin:$('pin').value})});
if(!r.ok)return alert(await r.text());refresh()};
$('wf').onsubmit=async e=>{e.preventDefault();const q=$('wq').value.trim();if(!q)return;$('wr').textContent='...';
try{const j=await(await fetch('https://geocoding-api.open-meteo.com/v1/search?count=5&name='+encodeURIComponent(q))).json();
$('wr').replaceChildren(...(j.results||[]).map(r=>{const n=[r.name,r.admin1,r.country_code].filter(Boolean).join(', ').slice(0,31);return li(n,'','check',()=>{$('wr').replaceChildren();$('wq').value='';post('place',{lat:r.latitude,lon:r.longitude,name:n})})}));if(!(j.results||[]).length)$('wr').textContent='No match'}catch(x){$('wr').textContent='Search needs internet'}};
$('wu').onchange=e=>post('units',{v:e.target.checked?1:0});
const RB='https://all.api.radio-browser.info/json/';let pv=null,qT,qA,qR=null,drag=null;
const full=()=>S.stations.length>=S.stationMax,saved=u=>S.stations.some(s=>s.url==u);
function previewing(){const t=S.cast.title;return!!(pv&&S.cast.state>0&&S.cast.source=='URL'&&t&&pv.name.startsWith(t))}
function btn(ico,t,fn,cls){const b=document.createElement('button');b.type='button';b.className='ib'+(cls?' '+cls:'');b.innerHTML=svg(ico);tip(b,t);if(fn)b.onclick=fn;return b}
function nm(t,sub){const s=document.createElement('span'),b=document.createElement('b');s.className='nm';b.textContent=t;s.append(b);if(sub){const m=document.createElement('small');m.textContent=sub;s.append(m)}return s}
function row(cls,...k){const l=document.createElement('div');l.className='li'+(cls?' '+cls:'');l.append(...k);return l}
function flag(c){return/^[a-z]{2}$/i.test(c||'')?String.fromCodePoint(...[...c.toUpperCase()].map(x=>127397+x.charCodeAt())):''}
function addSt(name,url){post('station/add',{name,url})}
function preview(name,url,id){pv={name,url};post('play',{url,title:name});if(id)fetch(RB+'url/'+encodeURIComponent(id)).catch(()=>{})}
function renderRadio(){const q=$('q').value.trim(),F=full(),P=previewing();$('cnt').textContent=S.stations.length+'/'+S.stationMax;$('cnt').classList.toggle('full',F);$('full').hidden=!F;
$('qx').hidden=!q;$('list').hidden=$('uf').hidden=!!q;$('res').hidden=!q;
if(!drag)$('list').replaceChildren(...S.stations.map((s,i)=>{const on=i==S.radio.index&&S.radio.on,g=document.createElement('i');g.className='gr';g.innerHTML=svg('grip');g.setAttribute('aria-label','Drag to reorder');
return row(i==S.radio.index?'cur':'',btn(on?'stop':'play',on?'Stop':'Play station',()=>post('radio',on?{a:'stop'}:{a:'select',i})),nm(s.name),g,btn('trash','Remove station',()=>confirm('Remove '+s.name+'?')&&post('station/del',{i}),'dim'))}));
if(!q||!qR)return;if(!qR.length)return $('res').textContent='No match';
$('res').replaceChildren(...qR.map(s=>{const u=s.url_resolved||s.url,n=s.name.trim(),on=P&&pv.url==u,tags=(s.tags||'').split(',').filter(t=>t&&t.length<=12).slice(0,2).join(', '),
sub=[flag(s.countrycode),s.codec,s.bitrate?s.bitrate+'k':''].filter(Boolean).join(' ')+(tags?' \u00b7 '+tags:''),have=saved(u),add=have?btn('check','Saved',null,'ok2'):btn('plus','Add station',()=>addSt(n,u));add.disabled=F&&!have;
return row(on?'cur':'',btn(on?'stop':'play',on?'Stop':'Preview',()=>on?post('radio',{a:'stop'}):preview(n,u,s.stationuuid)),nm(n,sub),add)}))}
async function find(q){if(qA)qA.abort();const a=qA=new AbortController();if(!qR)$('res').textContent='...';
try{const r=await fetch(RB+'stations/byname/'+encodeURIComponent(q)+'?limit=40&hidebroken=true&order=clickcount&reverse=true',{signal:a.signal}),seen=new Set();
qR=(await r.json()).filter(s=>{const u=s.url_resolved||s.url,k=s.name.trim().toLowerCase()+'|'+s.bitrate;if(!/^(MP3|AAC|AAC\+)$/i.test(s.codec)||seen.has(u)||seen.has(k))return false;seen.add(u);seen.add(k);return true});renderRadio()}catch(e){if(e.name!='AbortError'){qR=null;$('res').textContent='Search needs internet'}}}
$('q').oninput=()=>{clearTimeout(qT);const q=$('q').value.trim();if(q.length<2){if(qA)qA.abort();qR=null;$('res').replaceChildren()}else qT=setTimeout(()=>find(q),400);if(S)renderRadio()};
$('q').onkeydown=e=>{if(e.key=='Enter')e.target.blur()};
$('qx').onclick=()=>{$('q').value='';$('q').oninput();$('q').focus()};
$('pva').onclick=()=>pv&&addSt(pv.name,pv.url);
const L=$('list'),idx=r=>[...L.children].indexOf(r);
L.addEventListener('pointerdown',e=>{const g=e.target.closest('.gr');if(!g)return;e.preventDefault();drag={r:g.parentNode,from:idx(g.parentNode)};drag.r.classList.add('drag');L.setPointerCapture(e.pointerId)});
L.addEventListener('pointermove',e=>{if(!drag)return;if(e.clientY<70)scrollBy(0,-12);else if(e.clientY>innerHeight-50)scrollBy(0,12);
for(const c of L.children){if(c==drag.r)continue;const b=c.getBoundingClientRect();if(e.clientY>=b.top&&e.clientY<b.bottom){L.insertBefore(drag.r,e.clientY<b.top+b.height/2?c:c.nextSibling);break}}});
const drop=()=>{if(!drag)return;const to=idx(drag.r),from=drag.from;drag.r.classList.remove('drag');drag=null;to!=from?post('station/move',{i:from,to}):refresh()};
for(const k of['pointerup','pointercancel','lostpointercapture'])L.addEventListener(k,drop);
$('uf').onsubmit=e=>{e.preventDefault();post('station/add',{name:$('uu').value,url:$('uu').value});$('uu').value=''};
$('csd').onclick=()=>confirm('Delete custom sound?')&&post('sound/del',{});
function mono(a){const m=new Float32Array(a.length);for(let ch=0;ch<a.numberOfChannels;ch++){const d=a.getChannelData(ch);for(let k=0;k<a.length;k++)m[k]+=d[k]/a.numberOfChannels}return m}
function viaElement(ctx,f){return new Promise((ok,fail)=>{const el=new Audio(URL.createObjectURL(f)),src=ctx.createMediaElementSource(el),p=ctx.createScriptProcessor(4096,1,1),parts=[];let len=0;
p.onaudioprocess=e=>{const c=new Float32Array(e.inputBuffer.getChannelData(0));parts.push(c);len+=c.length};src.connect(p);p.connect(ctx.destination);
const done=()=>{p.disconnect();const m=new Float32Array(len);let o=0;for(const c of parts){m.set(c,o);o+=c.length}ok(m)};
el.onended=()=>setTimeout(done,400);el.onerror=()=>fail(new Error('player: '+(el.error&&el.error.message||el.error&&el.error.code)));setTimeout(()=>{el.pause();done()},31000);el.play().catch(fail)})}
$('vf').onchange=async()=>{const f=$('vf').files[0];if(!f)return;$('vf').value='';$('vs').textContent='Converting...';
const ctx=new AudioContext();ctx.resume();let pcm,errs=[];
try{pcm=mono(await ctx.decodeAudioData(await f.arrayBuffer()))}catch(e){errs.push('decode: '+(e.message||e))}
if(!pcm){$('vs').textContent='Converting (playing silently)...';try{pcm=await viaElement(ctx,f)}catch(e){errs.push(e.message||e)}}
const rate=ctx.sampleRate;ctx.close();
if(pcm&&pcm.length>rate/4)return sendVoice(await toWav(pcm,rate),'clip.wav');
if(/\.(wav|mp3)$/i.test(f.name)&&f.size<=1048576)return sendVoice(f,f.name);
$('vs').textContent='Could not convert '+(f.type||f.name||'file')+': '+errs.join('; ')};
async function toWav(raw,rate){const RATE=16000,len=Math.min(raw.length,rate*30),n=Math.floor(len*RATE/rate)+Math.floor(RATE*0.3),off=new OfflineAudioContext(1,n,RATE),ab=off.createBuffer(1,len,rate);
ab.copyToChannel(raw.subarray(0,len),0);const bs=off.createBufferSource();bs.buffer=ab;bs.connect(off.destination);bs.start();const pcm=(await off.startRendering()).getChannelData(0);
let peak=0;for(const v of pcm)peak=Math.max(peak,Math.abs(v));const gain=peak>0?0.5/peak:1;
const buf=new DataView(new ArrayBuffer(44+n*2)),w=(o,str)=>[...str].forEach((c,i)=>buf.setUint8(o+i,c.charCodeAt(0)));
w(0,'RIFF');buf.setUint32(4,36+n*2,1);w(8,'WAVE');w(12,'fmt ');buf.setUint32(16,16,1);buf.setUint16(20,1,1);buf.setUint16(22,1,1);
buf.setUint32(24,RATE,1);buf.setUint32(28,RATE*2,1);buf.setUint16(32,2,1);buf.setUint16(34,16,1);w(36,'data');buf.setUint32(40,n*2,1);
for(let k=0;k<n;k++)buf.setInt16(44+k*2,Math.max(-1,Math.min(1,pcm[k]*gain))*32767,1);return new Blob([buf],{type:'audio/wav'})}
async function getState(){const c=new AbortController(),t=setTimeout(()=>c.abort(),5000);
try{return await (await fetch('/api/state',{signal:c.signal})).json()}catch(e){return null}finally{clearTimeout(t)}}
async function sendVoice(blob,name){const d=new FormData();d.append('f',blob,name);$('vs').textContent='Sending...';
const before=await getState(),seq=before?before.voiceSeq:-1,c=new AbortController(),t=setTimeout(()=>c.abort(),20000);
try{const r=await fetch('/api/voice',{method:'POST',body:d,signal:c.signal});if(r.status==401)return show(0);
if(!r.ok){$('vs').textContent=await r.text();return}}catch(e){}finally{clearTimeout(t)}
$('vs').textContent='Waiting for the clock...';
for(let i=0;i<20;i++){const st=await getState();if(st&&st.voiceSeq!=seq&&st.voice!='Playing'){$('vs').textContent=st.voice;return}
await new Promise(z=>setTimeout(z,1500))}$('vs').textContent='No answer from the clock'}
if(navigator.mediaDevices&&navigator.mediaDevices.getUserMedia){const t=$('talk');t.style.display='grid';let rec=null;
const RATE=16000,MAX=30;
async function start(e){e.preventDefault();if(rec)return;rec={chunks:[],len:0};const r=rec;
try{r.stream=await navigator.mediaDevices.getUserMedia({audio:{echoCancellation:false,noiseSuppression:true,autoGainControl:false,channelCount:1}})}catch(err){rec=null;$('vs').textContent='Microphone blocked';return}
if(rec!==r){r.stream.getTracks().forEach(x=>x.stop());return}
r.ctx=new AudioContext();r.rate=r.ctx.sampleRate;const src=r.ctx.createMediaStreamSource(r.stream),proc=r.ctx.createScriptProcessor(4096,1,1);
proc.onaudioprocess=ev=>{const c=new Float32Array(ev.inputBuffer.getChannelData(0));r.chunks.push(c);r.len+=c.length;if(r.len>=r.rate*MAX)stop()};
src.connect(proc);proc.connect(r.ctx.destination);r.t0=Date.now();
t.classList.add('rec');r.timer=setInterval(()=>$('vs').textContent='\u25cf '+Math.floor((Date.now()-r.t0)/1000)+' s',200)}
async function stop(){const r=rec;if(!r)return;rec=null;t.classList.remove('rec');clearInterval(r.timer);
if(r.stream)r.stream.getTracks().forEach(x=>x.stop());if(r.ctx)r.ctx.close();if(r.len<r.rate/2){$('vs').textContent='Too short';return}
const len=Math.min(r.len,r.rate*MAX),raw=new Float32Array(len);let o=0;for(const c of r.chunks){raw.set(c.subarray(0,len-o),o);o+=c.length;if(o>=len)break}
sendVoice(await toWav(raw,r.rate),'talk.wav')}
t.onpointerdown=start;t.onpointerup=stop;t.onpointerleave=stop;t.onpointercancel=stop;t.oncontextmenu=e=>e.preventDefault()}
$('f').onchange=()=>{const f=$('f').files[0];if(!f)return;$('f').value='';if(f.size>4194304)return alert('Max 4 MB');
const d=new FormData();d.append('f',f,f.name);$('cs').textContent='Uploading...';post('sound',d)};
refresh();setInterval(refresh,3000);
</script>)HTML";

static bool authorized() { return !authEnabled() || authCheckCookie(server.header("Cookie")); }

static bool guard() {
  if (authorized()) return true;
  server.send(401, "text/plain", "Not paired");
  return false;
}

static void ok() { server.send(200, "text/plain", "ok"); }

static String jsonEscape(const char* s) {
  String out;
  for (; *s; s++) {
    unsigned char c = *s;
    if (c == '"' || c == '\\') {
      out += '\\';
      out += (char)c;
    } else if (c < 0x20) {
      char buf[8];
      snprintf(buf, sizeof buf, "\\u%04x", c);
      out += buf;
    } else {
      out += (char)c;
    }
  }
  return out;
}

static const char* TMP_PATH = "/upload.tmp";
static const size_t VOICE_MAX = 1024 * 1024;

struct UploadKind {
  size_t max;
  bool voice;
};

static const UploadKind CUSTOM_KIND{CUSTOM_SOUND_MAX, false};
static const UploadKind VOICE_KIND{VOICE_MAX, true};
static const UploadKind* kind;
static File upload;
static String uploadExt;
static String uploadError = "No file";
static size_t uploadSize;

static String detectType(const uint8_t* b, size_t n, String& error) {
  if (n >= 12 && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WAVE", 4)) return ".wav";
  if (n >= 3 && !memcmp(b, "ID3", 3)) return ".mp3";
  if (n >= 2 && b[0] == 0xFF && (b[1] & 0xF6) == 0xF0) return kind->voice ? ".aac" : "";
  if (n >= 2 && b[0] == 0xFF && (b[1] & 0xE0) == 0xE0) return ".mp3";
  if (kind->voice && n >= 4 && !memcmp(b, "OggS", 4)) return ".ogg";
  if (kind->voice && n >= 12 && !memcmp(b + 4, "ftyp", 4)) {
    if (!memcmp(b + 8, "3g", 2)) error = "3GP/AMR not supported: record as M4A, MP3 or WAV";
    return error.isEmpty() ? ".m4a" : "";
  }
  if (n >= 4 && b[0] == 0x1A && b[1] == 0x45 && b[2] == 0xDF && b[3] == 0xA3) error = "WebM not supported: record as M4A, MP3 or WAV";
  if (error.isEmpty()) error = kind->voice ? "Unsupported audio: use M4A, MP3, AAC, OGG or WAV" : "Only MP3 or WAV";
  return "";
}

static void handleUploadChunk(const UploadKind& k) {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    kind = &k;
    uploadSize = 0;
    uploadExt = "";
    uploadError = authorized() ? "" : "Not paired";
    if (uploadError.isEmpty()) upload = LittleFS.open(TMP_PATH, "w");
  } else if (u.status == UPLOAD_FILE_WRITE && uploadError.isEmpty()) {
    if (uploadSize == 0) uploadExt = detectType(u.buf, u.currentSize, uploadError);
    if (uploadError.isEmpty() && uploadSize + u.currentSize > kind->max)
      uploadError = String("Max ") + (kind->max >> 20) + " MB";
    else if (uploadError.isEmpty() && upload.write(u.buf, u.currentSize) != u.currentSize)
      uploadError = "Storage full";
    uploadSize += u.currentSize;
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    uploadError = "Upload aborted";
  }
  if (u.status == UPLOAD_FILE_END || u.status == UPLOAD_FILE_ABORTED || !uploadError.isEmpty()) {
    if (upload) upload.close();
  }
}

static bool finishUpload(const UploadKind& k) {
  String error = kind != &k ? String("No file") : uploadError.isEmpty() && uploadSize == 0 ? String("No file") : uploadError;
  kind = nullptr;
  uploadError = "No file";
  uploadSize = 0;
  if (!guard()) {
    LittleFS.remove(TMP_PATH);
    return false;
  }
  if (!error.isEmpty()) {
    LittleFS.remove(TMP_PATH);
    server.send(400, "text/plain", error);
    return false;
  }
  return true;
}

static void handleUploadDone() {
  if (!finishUpload(CUSTOM_KIND)) return;
  deleteCustomSound();
  LittleFS.rename(TMP_PATH, String("/alarm") + uploadExt);
  appSoundChanged();
  server.send(200, "text/plain", "ok");
}

static String voicePath() {
  File root = LittleFS.open("/");
  for (File f = root.openNextFile(); f; f = root.openNextFile()) {
    String name = f.name();
    if (name.startsWith("voice.")) return "/" + name;
  }
  return String();
}

static bool fileContains(const char* path, const char* needle) {
  File f = LittleFS.open(path, "r");
  size_t n = strlen(needle), matched = 0;
  while (f.available()) {
    char c = f.read();
    matched = c == needle[matched] ? matched + 1 : (c == needle[0] ? 1 : 0);
    if (matched == n) return true;
  }
  return false;
}

static void handleVoiceLast() {
  if (!guard()) return;
  String path = voicePath();
  if (path.isEmpty()) return server.send(404, "text/plain", "none");
  File f = LittleFS.open(path, "r");
  server.streamFile(f, "application/octet-stream");
}

static uint32_t voiceSeq;

static void handleVoiceDone() {
  voiceSeq++;
  String err = uploadError;
  if (!finishUpload(VOICE_KIND)) {
    if (err != "Not paired") appVoiceStatus(err.isEmpty() ? "No file" : err.c_str());
    return;
  }
  if (appRinging()) {
    LittleFS.remove(TMP_PATH);
    return server.send(409, "text/plain", "Alarm is ringing");
  }
  String old = voicePath();
  if (!old.isEmpty()) LittleFS.remove(old);
  String path = String("/voice") + uploadExt;
  if (uploadExt == ".m4a" && fileContains(TMP_PATH, "alac")) {
    LittleFS.remove(TMP_PATH);
    appVoiceStatus("Apple Lossless not supported");
    return server.send(400, "text/plain", "Apple Lossless (ALAC) not supported: set Voice Memos to Compressed, or use MP3/WAV");
  }
  LittleFS.rename(TMP_PATH, path);
  appPlayVoice(path.c_str());
  server.send(200, "text/plain", "ok");
}

static void setCookie() {
  server.sendHeader("Set-Cookie", "t=" + authToken() + "; Path=/; Max-Age=31536000; SameSite=Strict; HttpOnly");
}

static void handlePair() {
  if (!authCheckPin(server.arg("pin"))) return server.send(403, "text/plain", "Wrong PIN (5 tries, then 1 min lock)");
  setCookie();
  ok();
}

static void handlePin() {
  if (!guard()) return;
  if (!authSetPin(server.arg("pin"), server.arg("on") == "1")) return server.send(400, "text/plain", "PIN must be 4 digits");
  appPinChanged();
  setCookie();
  ok();
}

static String soundJson(int8_t id) { return "{\"id\":" + String(id) + ",\"name\":\"" + jsonEscape(appSoundName(id)) + "\"}"; }

static void handleState() {
  if (!guard()) return;
  const Config& c = appConfig();
  const StationList& st = appStations();
  String custom = customSoundPath();
  const AlarmList& al = appAlarms();
  String json = "{\"alarms\":[";
  for (int i = 0; i < al.count; i++) {
    const AlarmEntry& a = al.items[i];
    if (i) json += ',';
    json += "{\"h\":" + String(a.hour) + ",\"m\":" + String(a.minute) + ",\"on\":" + (a.on ? "true" : "false") +
            ",\"days\":" + String(a.days) + ",\"sound\":" + String(a.sound) + ",\"gentle\":" + (a.gentle ? "true" : "false") + "}";
  }
  json += "],\"alarmRev\":" + String(alarmsRevision());
  json += ",\"theme\":" + String(c.theme) + ",\"volume\":" + String(c.volume) + ",\"brightness\":" + String(c.brightness);
  json += ",\"voice\":\"" + jsonEscape(appVoiceStatus()) + "\",\"voiceSeq\":" + String(voiceSeq);
  json += ",\"name\":\"" + String(c.name) + "\"";
  json += ",\"minimalFace\":" + String(c.minimalFace ? "true" : "false");
  json += ",\"animations\":" + String(c.animations ? "true" : "false") + ",\"perf\":{\"frameUs\":" + String(appFrameUs()) +
          ",\"loopMs\":" + String(appLoopMs()) + "}";
  json += ",\"pinOn\":" + String(authEnabled() ? "true" : "false") + ",\"dlna\":" + String(c.dlna ? "true" : "false");
  const Weather& w = weatherNow();
  json += ",\"wx\":{\"place\":\"" + jsonEscape(c.place) + "\",\"f\":" + String(c.fahrenheit ? "true" : "false");
  if (w.valid)
    json += ",\"t\":" + String(w.temp, 1) + ",\"hi\":" + String(w.hi, 1) + ",\"lo\":" + String(w.lo, 1) + ",\"code\":" + String(w.code) +
            ",\"day\":" + String(w.day ? 1 : 0) + ",\"age\":" + String((millis() - w.at) / 1000);
  json += "},\"version\":\"" + fwVersion() + "\",\"fw\":\"" + fwHash() + "\",\"slot\":\"" + String(esp_ota_get_running_partition()->label) + "\"";
  json += ",\"heap\":" + String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)) + ",\"heapMin\":" +
          String(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL)) + ",\"heapBlock\":" +
          String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
  if (board::HAS_MIC) json += ",\"mic\":" + String(micLevel(), 1);
  json += ",\"ringing\":" + String(appRinging() ? "true" : "false");
  json += ",\"timer\":{\"state\":" + String(appTimerState()) + ",\"left\":" + String(appTimerLeft()) + ",\"sound\":" + String(c.timerSound) + ",\"sounds\":[";
  for (int i = 0; i < TIMER_SOUND_COUNT; i++) json += String(i ? ",\"" : "\"") + appTimerSoundName(i) + "\"";
  json += "]}";
  json += ",\"radio\":{\"on\":" + String(appRadioOn() ? "true" : "false") + ",\"index\":" + String(c.radioIndex) + "}";
  json += ",\"cast\":{\"state\":" + String((int)appCastState()) + ",\"title\":\"" + jsonEscape(appCastTitle()) + "\",\"source\":\"" + appCastSource() + "\"}";
  json += ",\"stationMax\":" + String(MAX_STATIONS) + ",\"stations\":[";
  for (int i = 0; i < st.count; i++) {
    if (i) json += ',';
    json += "{\"name\":\"" + jsonEscape(st.items[i].name) + "\",\"url\":\"" + jsonEscape(st.items[i].url) + "\"}";
  }
  json += "],\"sounds\":[" + soundJson(-1) + "," + soundJson(-2) + "," + soundJson(-3);
  if (!custom.isEmpty()) json += "," + soundJson(-4);
  for (int i = 0; i < st.count; i++) json += "," + soundJson(i);
  json += "],\"custom\":{";
  if (!custom.isEmpty()) {
    File f = LittleFS.open(custom, "r");
    json += "\"path\":\"" + custom.substring(1) + "\",\"size\":" + String(f.size());
  }
  server.send(200, "application/json", json + "}}");
}

static bool validSound(long s) { return s >= -4 && s < appStations().count; }

static bool intArg(const char* name, long lo, long hi, long& v) {
  if (!server.hasArg(name)) return false;
  String a = server.arg(name);
  char* end;
  v = strtol(a.c_str(), &end, 10);
  return !a.isEmpty() && *end == 0 && v >= lo && v <= hi;
}

static bool staleAlarms() {
  long rev;
  if (intArg("rev", 0, LONG_MAX, rev) && (uint32_t)rev == alarmsRevision()) return false;
  server.send(409, "text/plain", "Alarms changed elsewhere, reloading");
  return true;
}

static void handleAlarm() {
  if (!guard() || staleAlarms()) return;
  long i, h, m, d, s, on, g = 1;
  if (!intArg("i", -1, appAlarms().count - 1, i) || !intArg("h", 0, 23, h) || !intArg("m", 0, 59, m) ||
      !intArg("days", 0, ALL_DAYS, d) || !intArg("on", 0, 1, on) || !intArg("s", -4, 127, s) || !validSound(s) ||
      (server.hasArg("g") && !intArg("g", 0, 1, g)))
    return server.send(400, "text/plain", "Bad alarm");
  AlarmEntry a;
  a.hour = h;
  a.minute = m;
  a.on = on;
  a.days = d;
  a.sound = s;
  a.gentle = g;
  if (!appSaveAlarm(i, a)) return server.send(409, "text/plain", "Max 6 alarms");
  ok();
}

static void handleAlarmDel() {
  if (!guard() || staleAlarms()) return;
  long i;
  if (!intArg("i", 0, appAlarms().count - 1, i) || !appDeleteAlarm(i)) return server.send(400, "text/plain", "Bad alarm");
  ok();
}

static void handlePreview() {
  if (!guard()) return;
  long s = server.arg("s").toInt();
  if (!validSound(s)) return server.send(400, "text/plain", "Bad sound");
  appPreview(s);
  ok();
}

static void handleLevel(void (*set)(uint8_t), int lo, int hi) {
  if (!guard()) return;
  long v = server.arg("v").toInt();
  if (v < lo || v > hi) return server.send(400, "text/plain", "Out of range");
  set(v);
  ok();
}

static bool floatArg(const char* name, float lo, float hi, float& v) {
  String a = server.arg(name);
  char* end;
  v = strtof(a.c_str(), &end);
  return !a.isEmpty() && *end == 0 && v >= lo && v <= hi;
}

static void handlePlace() {
  if (!guard()) return;
  float lat, lon;
  String name = server.arg("name");
  bool printable = name.length() > 0 && name.length() < sizeof(Config::place);
  for (size_t i = 0; printable && i < name.length(); i++) printable = (uint8_t)name[i] >= 0x20;
  if (!floatArg("lat", -90, 90, lat) || !floatArg("lon", -180, 180, lon) || !printable)
    return server.send(400, "text/plain", "Bad place");
  appSetPlace(lat, lon, name.c_str());
  ok();
}

static void handleTimer() {
  if (!guard()) return;
  long v = 0;
  if ((server.hasArg("s") && !intArg("s", 10, 5999, v)) || (server.hasArg("i") && !intArg("i", 0, TIMER_SOUND_COUNT - 1, v)))
    return server.send(400, "text/plain", "Bad timer value");
  if (!appTimer(server.arg("a"), v)) return server.send(400, "text/plain", "Bad timer action");
  ok();
}

static String otaError;
static size_t otaTotal, otaDone;
static int otaShown;

static void otaChunk() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    otaDone = 0;
    otaShown = -1;
    otaTotal = server.header("Content-Length").toInt();
    otaError = !authorized() ? "Not paired" : appRinging() ? "Alarm is ringing" : "";
    if (otaError.isEmpty() && !Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) otaError = Update.errorString();
    if (otaError.isEmpty()) appOta(0);
  } else if (u.status == UPLOAD_FILE_WRITE && otaError.isEmpty()) {
    if (Update.write(u.buf, u.currentSize) != u.currentSize) otaError = Update.errorString();
    otaDone += u.currentSize;
    int pct = otaTotal ? std::min<int>(99, otaDone * 100 / otaTotal) : 50;
    if (pct / 5 != otaShown) {
      otaShown = pct / 5;
      appOta(pct);
    }
  } else if (u.status == UPLOAD_FILE_END && otaError.isEmpty()) {
    if (!Update.end(true)) otaError = Update.errorString();
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    otaError = "Upload aborted";
  }
  if (!otaError.isEmpty() && Update.isRunning()) Update.abort();
}

static void otaDoneHandler() {
  if (!guard()) return;
  if (otaError.isEmpty() && !Update.isFinished()) otaError = "No firmware";
  if (!otaError.isEmpty()) {
    String e = otaError;
    otaError = "No firmware";
    appOta(-1);
    return server.send(400, "text/plain", "Update failed: " + e);
  }
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", "ok, rebooting");
  appOta(100);
}

static void handleAgent() {
  if (!guard()) return;
  String a = server.arg("a");
  if (a == "off") {
    if (!authAgentSet(false)) return server.send(503, "text/plain", "Could not revoke access");
    appPinChanged();
  } else if (!a.isEmpty()) return server.send(403, "text/plain", "Pair over HTTPS");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json",
              String("{\"on\":") + (authAgentEnabled() ? "true" : "false") + ",\"fp\":\"" + tlsFingerprint() + "\"}");
}

bool webValidStreamUrl(const String& u) {
  if (!(u.startsWith("http://") || u.startsWith("https://")) || u.length() < 12 || u.length() > 400) return false;
  for (size_t i = 0; i < u.length(); i++)
    if ((uint8_t)u[i] <= 0x20 || (uint8_t)u[i] >= 0x7F) return false;
  return true;
}

static void handlePlay() {
  if (!guard()) return;
  String url = server.arg("url"), title = server.arg("title");
  if (!webValidStreamUrl(url)) return server.send(400, "text/plain", "url must be http(s), printable, 12-400 chars");
  if (title.length() > 64) {
    unsigned n = 64;
    while (n > 0 && ((uint8_t)title[n] & 0xC0) == 0x80) n--;
    title = title.substring(0, n);
  }
  if (title.isEmpty()) title = url.substring(url.lastIndexOf('/') + 1).substring(0, 64);
  if (!appCastPlay(url.c_str(), title.c_str(), false)) return server.send(409, "text/plain", "Alarm or timer is ringing");
  ok();
}

static void handleHook() {
  if (!guard()) return;
  if (server.arg("a") == "test") {
    if (!hookOn()) return server.send(409, "text/plain", "Webhook is off");
    hookEvent("test", "webhook test");
  } else if (server.hasArg("url") || server.hasArg("on")) {
    String u = server.hasArg("url") ? server.arg("url") : hookUrl();
    bool en = server.hasArg("on") ? server.arg("on") == "1" : hookOn();
    if (!hookSet(u, en)) return server.send(400, "text/plain", "URL must be http(s), printable, max 200 chars");
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", String("{\"on\":") + (hookOn() ? "true" : "false") + ",\"url\":\"" + jsonEscape(hookUrl().c_str()) + "\"}");
}

static void handleReboot() {
  if (!guard()) return;
  if (Update.isRunning() || !appReboot(500)) return server.send(409, "text/plain", "Update in progress");
  server.sendHeader("Connection", "close");
  ok();
}

static void handleScreen() {
  if (!guard()) return;
  if (!appShowScreen(server.arg("s"))) return server.send(400, "text/plain", "s must be clock, alarms, settings or radio");
  ok();
}

static void handleScreenshot() {
  if (!guard()) return;
  if (!board::PANEL_READBACK) return server.send(501, "text/plain", "Panel readback not supported");
  if (authPairingPin()[0]) return server.send(403, "text/plain", "Pairing in progress");
  const int W = board::WIDTH, H = board::HEIGHT, ROWS = 8, ROW_BYTES = W * 3;
  const uint32_t size = 54 + ROW_BYTES * H;
  uint8_t head[54] = {'B', 'M'};
  auto put = [&](int at, uint32_t v) { memcpy(head + at, &v, 4); };
  put(2, size);
  put(10, 54);
  put(14, 40);
  put(18, W);
  put(22, (uint32_t)-H);
  head[26] = 1;
  head[28] = 24;
  put(34, ROW_BYTES * H);
  uint16_t* px = (uint16_t*)ps_malloc(W * ROWS * 2);
  uint8_t* out = (uint8_t*)ps_malloc(ROW_BYTES * ROWS);
  if (!px || !out) {
    free(px);
    free(out);
    return server.send(503, "text/plain", "No memory");
  }
  server.setContentLength(size);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "image/bmp", "");
  server.sendContent((const char*)head, sizeof head);
  for (int y = 0; y < H; y += ROWS) {
    appReadRows(y, ROWS, px);
    for (int i = 0; i < W * ROWS; i++) {
      uint16_t c = px[i];
      out[i * 3] = (c & 0x1F) * 255 / 31;
      out[i * 3 + 1] = ((c >> 5) & 0x3F) * 255 / 63;
      out[i * 3 + 2] = (c >> 11) * 255 / 31;
    }
    server.sendContent((const char*)out, ROW_BYTES * ROWS);
  }
  free(px);
  free(out);
}

static void handleDlna() {
  if (!guard()) return;
  String v = server.arg("v");
  if (v != "0" && v != "1") return server.send(400, "text/plain", "v must be 0 or 1");
  appSetDlna(v == "1");
  ok();
}

static void handleRadio() {
  if (!guard()) return;
  String a = server.arg("a");
  if (a == "play") appRadioPlay(true);
  else if (a == "stop") appRadioPlay(false);
  else if (a == "next") appRadioStep(1);
  else if (a == "prev") appRadioStep(-1);
  else if (a == "select") {
    long i;
    if (!intArg("i", 0, appStations().count - 1, i)) return server.send(400, "text/plain", "Bad station");
    appRadioSelect(i);
  } else return server.send(400, "text/plain", "Bad action");
  ok();
}

static void handleRing() {
  if (!guard()) return;
  appRing(server.arg("a") == "snooze");
  ok();
}

static void handleAdd() {
  if (!guard()) return;
  String name = server.arg("name"), url = server.arg("url");
  name.trim();
  url.trim();
  bool validUrl = (url.startsWith("http://") || url.startsWith("https://")) && url.length() < STATION_URL_LEN;
  if (!validUrl) return server.send(400, "text/plain", "URL must start with http:// or https:// and be under 192 chars");
  if (name.isEmpty()) name = url;
  if (!appAddStation(name.c_str(), url.c_str())) return server.send(409, "text/plain", "List is full (" + String(MAX_STATIONS) + ")");
  ok();
}

static void handleMove() {
  if (!guard()) return;
  long from, to, last = appStations().count - 1;
  if (!intArg("i", 0, last, from) || !intArg("to", 0, last, to)) return server.send(400, "text/plain", "Bad station");
  if (!appMoveStation(from, to)) return server.send(500, "text/plain", "Could not save stations");
  ok();
}

static void handleDel() {
  if (!guard()) return;
  long i = server.hasArg("i") ? server.arg("i").toInt() : -1;
  if (i < 0 || i >= appStations().count) return server.send(400, "text/plain", "bad i");
  appRemoveStation(i);
  ok();
}

static void handleSoundDel() {
  if (!guard()) return;
  deleteCustomSound();
  appSoundChanged();
  ok();
}

static void announce() {
  MDNS.end();
  if (MDNS.begin(appConfig().name)) {
    MDNS.setInstanceName(displayName(appConfig().name).c_str());
    MDNS.addService("http", "tcp", 80);
  }
}

static void handleName() {
  if (!guard()) return;
  String n = server.arg("n");
  n.trim();
  n.toLowerCase();
  if (!validName(n.c_str())) return server.send(400, "text/plain", "Name: 1-24 of a-z, 0-9, - (not at the ends)");
  if (n != appConfig().name) {
    appSetName(n.c_str());
    if (appConfig().dlna) {
      dlnaStop();
      dlnaBegin();
    }
    announce();
    WiFi.setHostname(appConfig().name);
  }
  ok();
}

void webBegin() {
  if (running) return;
  static bool routed = false;
  if (!routed) {
    const char* headers[] = {"Cookie", "SOAPACTION", "Content-Length"};
    server.collectHeaders(headers, 3);
    dlnaRoutes(server);
    server.on("/mcp", [] {
      String host = String(appConfig().name) + ".local";
      if (host != tlsHostname()) return server.send(403, "text/plain", "HTTPS only: check Settings > TLS");
      server.send(403, "text/plain", "HTTPS only: https://" + host + "/mcp");
    });
    server.on("/", HTTP_GET, [] {
      server.sendHeader("Cache-Control", "no-store");
      server.send_P(200, "text/html", PAGE);
    });
    server.on("/api/pair", HTTP_POST, handlePair);
    server.on("/api/state", HTTP_GET, handleState);
    server.on("/api/pin", HTTP_POST, handlePin);
    server.on("/api/alarm", HTTP_POST, handleAlarm);
    server.on("/api/alarm/del", HTTP_POST, handleAlarmDel);
    server.on("/api/preview", HTTP_POST, handlePreview);
    server.on("/api/volume", HTTP_POST, [] { handleLevel(appSetVolume, 1, VOLUME_MAX); });
    server.on("/api/dlna", HTTP_POST, handleDlna);
    server.on("/api/place", HTTP_POST, handlePlace);
    server.on("/api/screen", HTTP_POST, handleScreen);
    server.on("/api/play", HTTP_POST, handlePlay);
    server.on("/api/hook", HTTP_POST, handleHook);
    server.on("/api/name", HTTP_POST, handleName);
    server.on("/api/reboot", HTTP_POST, handleReboot);
    server.on("/api/agent", HTTP_POST, handleAgent);
    server.on("/api/ota", HTTP_POST, otaDoneHandler, otaChunk);
    server.on("/api/timer", HTTP_POST, handleTimer);
    server.on("/api/screenshot", HTTP_GET, handleScreenshot);
    server.on("/api/units", HTTP_POST, [] { handleLevel(appSetUnits, 0, 1); });
    server.on("/api/animations", HTTP_POST, [] { handleLevel(appSetAnimations, 0, 1); });
    server.on("/api/minimal", HTTP_POST, [] { handleLevel(appSetMinimalFace, 0, 1); });
    server.on("/api/theme", HTTP_POST, [] { handleLevel(appSetTheme, 0, THEME_COUNT - 1); });
    server.on("/api/brightness", HTTP_POST, [] { handleLevel(appSetBrightness, 1, BRIGHTNESS_MAX); });
    server.on("/api/radio", HTTP_POST, handleRadio);
    server.on("/api/ring", HTTP_POST, handleRing);
    server.on("/api/station/add", HTTP_POST, handleAdd);
    server.on("/api/station/del", HTTP_POST, handleDel);
    server.on("/api/station/move", HTTP_POST, handleMove);
    server.on("/api/sound", HTTP_POST, handleUploadDone, [] { handleUploadChunk(CUSTOM_KIND); });
    server.on("/api/voice/last", HTTP_GET, handleVoiceLast);
    server.on("/api/voice", HTTP_POST, handleVoiceDone, [] { handleUploadChunk(VOICE_KIND); });
    server.on("/api/sound/del", HTTP_POST, handleSoundDel);
    routed = true;
  }
  server.begin();
  running = true;
  httpsBegin();
  announce();
  if (appConfig().dlna) dlnaBegin();
}

void webStop() {
  if (!running) return;
  dlnaStop();
  httpsStop();
  MDNS.end();
  server.stop();
  running = false;
}

void webLoop() {
  if (!running) return;
  server.pump();
  httpsLoop();
  dlnaLoop();
}
