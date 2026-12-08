#pragma once
// Generado por tools/generar_web_app.py a partir de app/index.html. No lo edites a mano.
const char WEB_APP[] PROGMEM = R"APP(<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#EEF0EC">
<title>Residencial 25</title>
<style>
/* Sin fuentes ni librerías externas: el celular está en la red del ESP32 y no tiene Internet */
:root{
  --bg:#EEF0EC; --card:#FAFBF8; --sunk:#E3E7E1; --ink:#161B18; --muted:#5D6760; --line:#D3D9D1;
  --accent:#24624A; --accent-ink:#fff; --warm:#F2B544; --warm-soft:#FCE9C0; --bad:#B83A26; --bad-soft:#F7DED8; --ok:#2C7A3F;
  --facade:#B8AE9F; --facade-line:#6E6457; --window:#3B4A52; --street:#4A4D4B;
  --sans:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,"Helvetica Neue",Arial,sans-serif;
  --mono:ui-monospace,"SF Mono",Menlo,Consolas,"Roboto Mono",monospace;
}
@media (prefers-color-scheme: dark){:root{
  --bg:#111513; --card:#1A201D; --sunk:#151A17; --ink:#E6EBE6; --muted:#9BA69E; --line:#2C3530;
  --accent:#7CC49E; --accent-ink:#0D1B14; --warm:#F5BF55; --warm-soft:#3B3020; --bad:#F27D66; --bad-soft:#3A1F1A; --ok:#6CC28A;
  --facade:#5E574D; --facade-line:#A39684; --window:#1F272B; --street:#2E312F; color-scheme:dark;}}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0}
body{background:var(--bg);color:var(--ink);font:15px/1.45 var(--sans);padding:0 16px calc(32px + env(safe-area-inset-bottom))}
button{font:inherit;color:inherit;cursor:pointer}
button:focus-visible,input:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
h1,h2{margin:0;letter-spacing:-.01em}
h1{font-size:1.35rem;font-weight:750}
h2{font-size:.78rem;font-weight:650;text-transform:uppercase;letter-spacing:.07em;color:var(--muted)}
p{margin:0}
[hidden]{display:none!important}
.wrap{max-width:1080px;margin:0 auto}

.top{position:sticky;top:0;z-index:5;background:var(--bg);display:flex;align-items:center;justify-content:space-between;gap:12px;padding:calc(12px + env(safe-area-inset-top)) 0 10px;border-bottom:1px solid var(--line)}
.top small{display:block;font:500 .72rem var(--mono);color:var(--muted);letter-spacing:.06em;text-transform:uppercase}
.conn{display:inline-flex;align-items:center;gap:7px;font-size:.8rem;font-weight:600;padding:6px 11px;border-radius:999px;background:var(--card);border:1px solid var(--line);white-space:nowrap}
.conn i{width:8px;height:8px;border-radius:50%;background:var(--muted)}
.conn.is-ok i{background:var(--ok)} .conn.is-off i{background:var(--bad)} .conn.is-demo i{background:var(--warm)}

.alarm{margin-top:12px;display:flex;align-items:center;justify-content:space-between;gap:12px;background:var(--bad);color:#fff;border-radius:14px;padding:12px 14px;animation:pulse 1s steps(2) infinite}
.alarm strong{display:block;font-size:1.02rem}
.alarm span{font-size:.85rem;opacity:.9}
.alarm button{background:#fff;color:var(--bad);border:0;border-radius:10px;padding:10px 14px;font-weight:700}
@keyframes pulse{50%{filter:brightness(.82)}}
.demo{margin-top:12px;background:var(--warm-soft);border:1px solid var(--warm);border-radius:12px;padding:10px 12px;font-size:.84rem;display:grid;gap:8px}
.demo div{display:flex;flex-wrap:wrap;gap:6px}
.demo button{background:var(--card);border:1px solid var(--line);border-radius:8px;padding:6px 10px;font-size:.8rem;font-weight:600}

.layout{display:grid;gap:14px;margin-top:14px}
@media (min-width:860px){.layout{grid-template-columns:minmax(0,5fr) minmax(0,6fr);align-items:start}.left{position:sticky;top:76px}}
.left,.right{display:grid;gap:14px;min-width:0}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:14px;display:grid;gap:12px;min-width:0}
.card-h{display:flex;justify-content:space-between;align-items:center;gap:10px}
.card-h span{font-size:.8rem;color:var(--muted)}

/* Fachada interactiva */
.facade-card{padding:10px 10px 12px}
#facade{width:100%;height:auto;display:block;max-height:420px}
#facade .floor{cursor:pointer}
#facade .floor:focus{outline:none}
#facade .floor:focus-visible .hit{stroke:var(--accent);stroke-width:3}
#facade .win{fill:var(--window);transition:fill .25s}
#facade .floor.on .win{fill:var(--warm)}
#facade .glow{opacity:0;transition:opacity .25s}
#facade .floor.on .glow{opacity:.55}
#facade .lbl{font:600 11px var(--mono);fill:var(--ink);opacity:.75}
#facade .gdoor{transition:transform .9s ease}
#facade.alarmed .shell{stroke:var(--bad);stroke-width:4;animation:pulse 1s steps(2) infinite}
#facade .door{transition:transform .4s;transform-origin:182px 300px}
.hint{font-size:.78rem;color:var(--muted);text-align:center}
.lcd{background:#9CBF3A;border-radius:6px;padding:8px 10px;font:600 1.02rem/1.25 var(--mono);color:#1B2908;letter-spacing:.06em;box-shadow:inset 0 0 0 3px #1c1f1d;white-space:pre;overflow:hidden}
.lcd span{display:block}
.lcd-row{display:flex;align-items:center;gap:10px}
.lcd-row .lcd{flex:1;min-width:0}
.leds{display:grid;gap:6px}
.led{width:14px;height:14px;border-radius:50%;background:var(--sunk);border:1px solid var(--line)}
.led.g.on{background:#3BDB6E;box-shadow:0 0 10px #3BDB6E}
.led.r.on{background:#FF3B26;box-shadow:0 0 10px #FF3B26}

/* Controles */
.chips{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.chip{background:var(--sunk);border:1px solid var(--line);border-radius:12px;padding:9px 10px;display:grid;gap:1px;min-width:0}
.chip span{font-size:.7rem;color:var(--muted);text-transform:uppercase;letter-spacing:.05em}
.chip b{font-size:.95rem;font-weight:650;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.chip.ok b{color:var(--ok)} .chip.bad{border-color:var(--bad);background:var(--bad-soft)} .chip.bad b{color:var(--bad)} .chip.warn b{color:var(--warm)}
.lights{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.light{border:1px solid var(--line);background:var(--sunk);border-radius:14px;padding:12px 10px;display:grid;gap:8px;justify-items:start;text-align:left}
.light b{font-size:.95rem}
.light small{font-size:.75rem;color:var(--muted)}
.sw{width:42px;height:24px;border-radius:999px;background:var(--line);position:relative;transition:background .2s;flex:none}
.sw::after{content:"";position:absolute;top:3px;left:3px;width:18px;height:18px;border-radius:50%;background:#fff;box-shadow:0 1px 2px rgba(0,0,0,.25);transition:transform .2s}
[aria-pressed="true"] .sw{background:var(--warm)}
[aria-pressed="true"] .sw::after{transform:translateX(18px)}
.light[aria-pressed="true"]{background:var(--warm-soft);border-color:var(--warm)}
.row{display:flex;gap:8px;flex-wrap:wrap}
.btn{border:1px solid var(--line);background:var(--sunk);border-radius:12px;padding:12px 14px;font-weight:650;display:inline-flex;align-items:center;justify-content:center;gap:8px;flex:1;min-width:140px}
.btn.primary{background:var(--accent);border-color:var(--accent);color:var(--accent-ink)}
.btn.ghost{background:transparent}
.btn.danger{color:var(--bad);border-color:var(--bad);background:transparent}
.btn:disabled{opacity:.5;cursor:not-allowed}
.toggle-row{display:flex;justify-content:space-between;align-items:center;gap:12px;border:1px solid var(--line);background:var(--sunk);border-radius:12px;padding:11px 12px;width:100%;text-align:left}
.toggle-row b{display:block;font-size:.93rem}
.toggle-row small{color:var(--muted);font-size:.78rem}
.toggle-row[aria-pressed="true"] .sw{background:var(--accent)}
.garage{display:flex;align-items:center;gap:12px}
.gbar{flex:1;height:10px;border-radius:999px;background:var(--sunk);border:1px solid var(--line);overflow:hidden}
.gbar i{display:block;height:100%;background:var(--accent);transition:width .3s}
.gdeg{font:600 .9rem var(--mono);min-width:44px;text-align:right}

.cam{position:relative;aspect-ratio:4/3;background:#0d0f0e;border-radius:12px;overflow:hidden}
.cam img{width:100%;height:100%;object-fit:cover;display:block}
.cam .tag{position:absolute;left:10px;top:9px;font:600 .7rem var(--mono);color:#e9ffe9;text-shadow:0 1px 2px #000;display:flex;align-items:center;gap:6px}
.cam .tag::before{content:"";width:7px;height:7px;border-radius:50%;background:#ff3b30;animation:pulse 1.2s steps(2) infinite}
.cam .clock{position:absolute;right:10px;bottom:8px;font:500 .7rem var(--mono);color:#e9ffe9;text-shadow:0 1px 2px #000}
.cam .off{position:absolute;inset:0;display:grid;place-items:center;text-align:center;color:#c9d2cc;font-size:.85rem;padding:20px;background:repeating-linear-gradient(135deg,#141816 0 12px,#181d1a 12px 24px)}
.cam .off b{display:block;color:#fff;font-size:.95rem;margin-bottom:4px}

.cards{display:grid;gap:6px;margin:0;padding:0;list-style:none}
.cards li{display:flex;align-items:center;gap:10px;background:var(--sunk);border:1px solid var(--line);border-radius:12px;padding:9px 10px}
.cards .ic{width:34px;height:24px;border-radius:5px;background:var(--accent);flex:none;position:relative}
.cards .ic::after{content:"";position:absolute;left:6px;top:7px;width:8px;height:10px;border-radius:2px;background:var(--warm)}
.cards .t{flex:1;min-width:0}
.cards .t b{display:block;font-size:.93rem}
.cards .t small{font:500 .74rem var(--mono);color:var(--muted)}
.cards .del{border:0;background:transparent;color:var(--bad);font-size:.8rem;font-weight:650;padding:8px}
.empty{font-size:.86rem;color:var(--muted);text-align:center;padding:10px}
.reg{display:grid;gap:8px;border:1px dashed var(--accent);border-radius:12px;padding:12px}
.reg input{width:100%;font:inherit;padding:11px 12px;border-radius:10px;border:1px solid var(--line);background:var(--card);color:var(--ink)}
.sugg{display:flex;gap:6px;flex-wrap:wrap}
.sugg button{border:1px solid var(--line);background:var(--card);border-radius:999px;padding:5px 10px;font-size:.8rem}
.waiting{display:flex;align-items:center;gap:12px;background:var(--warm-soft);border:1px solid var(--warm);border-radius:12px;padding:12px}
.waiting .ring{width:38px;height:38px;flex:none;border-radius:50%;border:3px solid var(--warm);border-top-color:transparent;animation:spin 1s linear infinite}
@keyframes spin{to{transform:rotate(360deg)}}
.waiting div{flex:1}
.waiting b{display:block}
.waiting small{color:var(--muted)}

.log{list-style:none;margin:0;padding:0;display:grid;max-height:360px;overflow:auto}
.log li{display:grid;grid-template-columns:10px 1fr auto;gap:10px;align-items:baseline;padding:8px 2px;border-bottom:1px solid var(--line);font-size:.88rem}
.log li:last-child{border-bottom:0}
.log i{width:8px;height:8px;border-radius:50%;background:var(--muted);transform:translateY(-1px)}
.log .a i{background:var(--ok)} .log .d i,.log .x i{background:var(--bad)} .log .x{color:var(--bad);font-weight:600}
.log .l i{background:var(--warm)} .log .c i,.log .t i{background:var(--accent)}
.log time{font:500 .74rem var(--mono);color:var(--muted);white-space:nowrap}
.foot{font:500 .74rem var(--mono);color:var(--muted);display:flex;flex-wrap:wrap;gap:6px 16px;justify-content:center;padding-top:6px}
.toast{position:fixed;left:50%;bottom:calc(18px + env(safe-area-inset-bottom));transform:translateX(-50%);background:var(--ink);color:var(--bg);padding:10px 16px;border-radius:12px;font-size:.88rem;font-weight:600;max-width:calc(100% - 32px);z-index:20}
@media (prefers-reduced-motion: reduce){*{animation:none!important;transition:none!important}}
</style>
</head>
<body>
<div class="wrap">
  <header class="top">
    <div><small>Edificio IoT</small><h1>Residencial N.º 25</h1></div>
    <span class="conn" id="conn"><i></i><b>Conectando…</b></span>
  </header>

  <div class="alarm" id="alarm" role="alert" hidden>
    <div><strong>¡Alarma activada!</strong><span>Se abrió la puerta principal sin una tarjeta válida.</span></div>
    <button type="button" id="silence">Silenciar</button>
  </div>

  <div class="demo" id="demobar" hidden>
    <p><b>Modo demostración.</b> No estás conectado al Wi‑Fi del edificio, así que la app simula la maqueta.</p>
    <div><button type="button" data-sim="ok">Pasar tarjeta registrada</button><button type="button" data-sim="bad">Pasar tarjeta desconocida</button><button type="button" data-sim="force">Abrir puerta sin tarjeta</button><button type="button" data-sim="close">Cerrar puerta</button></div>
  </div>

  <div class="layout">
    <div class="left">
      <section class="card facade-card" aria-label="Fachada del edificio">
        <svg id="facade" viewBox="0 0 320 372" role="group" aria-label="Fachada: toca un piso para prender o apagar su luz">
          <defs>
            <radialGradient id="g" cx="50%" cy="50%" r="60%"><stop offset="0" stop-color="#FFD27A"/><stop offset="1" stop-color="#FFD27A" stop-opacity="0"/></radialGradient>
          </defs>
          <rect x="0" y="336" width="320" height="36" fill="var(--street)"/>
          <g fill="#fff" opacity=".55"><rect x="14" y="353" width="22" height="3"/><rect x="62" y="353" width="22" height="3"/><rect x="110" y="353" width="22" height="3"/><rect x="158" y="353" width="22" height="3"/><rect x="206" y="353" width="22" height="3"/><rect x="254" y="353" width="22" height="3"/><rect x="302" y="353" width="22" height="3"/></g>
          <rect x="0" y="326" width="320" height="10" fill="var(--line)"/>
          <rect class="shell" x="40" y="22" width="240" height="304" fill="var(--facade)" stroke="var(--facade-line)" stroke-width="2"/>
          <rect x="36" y="14" width="248" height="10" fill="var(--facade-line)"/>
          <rect x="72" y="2" width="28" height="13" rx="3" fill="var(--card)" stroke="var(--facade-line)"/>
          <!-- pisos: 301 arriba, 101 abajo -->
          <g class="floor" data-floor="2" tabindex="0" role="button" aria-label="Luz del departamento 301">
            <rect class="hit" x="40" y="24" width="240" height="72" fill="transparent"/>
            <ellipse class="glow" cx="160" cy="62" rx="140" ry="44" fill="url(#g)"/>
            <rect class="win" x="58" y="40" width="50" height="38" rx="2"/><rect class="win" x="135" y="40" width="50" height="38" rx="2"/><rect class="win" x="212" y="40" width="50" height="38" rx="2"/>
            <text class="lbl" x="160" y="91" text-anchor="middle">301</text>
          </g>
          <line x1="40" y1="97" x2="280" y2="97" stroke="var(--facade-line)"/>
          <g class="floor" data-floor="1" tabindex="0" role="button" aria-label="Luz del departamento 201">
            <rect class="hit" x="40" y="98" width="240" height="72" fill="transparent"/>
            <ellipse class="glow" cx="160" cy="136" rx="140" ry="44" fill="url(#g)"/>
            <rect class="win" x="58" y="114" width="50" height="38" rx="2"/><rect class="win" x="135" y="114" width="50" height="38" rx="2"/><rect class="win" x="212" y="114" width="50" height="38" rx="2"/>
            <text class="lbl" x="160" y="165" text-anchor="middle">201</text>
          </g>
          <line x1="40" y1="171" x2="280" y2="171" stroke="var(--facade-line)"/>
          <g class="floor" data-floor="0" tabindex="0" role="button" aria-label="Luz del departamento 101">
            <rect class="hit" x="40" y="172" width="240" height="72" fill="transparent"/>
            <ellipse class="glow" cx="160" cy="210" rx="140" ry="44" fill="url(#g)"/>
            <rect class="win" x="58" y="188" width="50" height="38" rx="2"/><rect class="win" x="135" y="188" width="50" height="38" rx="2"/><rect class="win" x="212" y="188" width="50" height="38" rx="2"/>
            <text class="lbl" x="160" y="239" text-anchor="middle">101</text>
          </g>
          <line x1="40" y1="245" x2="280" y2="245" stroke="var(--facade-line)" stroke-width="2"/>
          <!-- planta baja -->
          <g id="garage" tabindex="0" role="button" aria-label="Abrir o cerrar la cochera" style="cursor:pointer">
            <rect x="52" y="262" width="76" height="64" fill="#1d201e"/>
            <g class="gdoor" id="gdoor"><rect x="52" y="262" width="76" height="64" fill="#C79A63" stroke="#8a6a42"/>
              <g stroke="#8a6a42"><line x1="52" y1="273" x2="128" y2="273"/><line x1="52" y1="284" x2="128" y2="284"/><line x1="52" y1="295" x2="128" y2="295"/><line x1="52" y1="306" x2="128" y2="306"/><line x1="52" y1="317" x2="128" y2="317"/></g></g>
            <rect x="52" y="252" width="76" height="8" fill="var(--card)" opacity=".85"/>
            <text x="90" y="258.5" text-anchor="middle" style="font:700 6.5px var(--mono)" fill="var(--ink)">COCHERA</text>
          </g>
          <rect x="182" y="268" width="38" height="58" fill="#1d201e"/>
          <rect class="door" id="door" x="182" y="268" width="38" height="58" fill="#E4DBCD" stroke="var(--facade-line)"/>
          <rect x="176" y="260" width="50" height="5" fill="var(--facade-line)"/>
          <rect x="183" y="249" width="20" height="10" rx="1" fill="#161616"/><circle cx="193" cy="254" r="2.6" fill="#2f5aa8"/>
          <rect x="232" y="266" width="40" height="13" rx="1" fill="#9CBF3A" stroke="#1c1f1d" stroke-width="1.5"/>
          <rect x="240" y="288" width="24" height="24" fill="#fbfaf6" stroke="#1c1f1d"/>
          <path d="M248 300a4 4 0 0 1 0-8m4 12a9 9 0 0 0 0-16" fill="none" stroke="#1c1f1d" stroke-width="1.6" transform="translate(-2 0)"/>
          <circle id="ledG" cx="240" cy="259" r="2.6" fill="#2e4a36"/><circle id="ledR" cx="264" cy="259" r="2.6" fill="#4a2b2b"/>
        </svg>
        <p class="hint">Toca un piso para prender su luz, o la cochera para abrirla.</p>
        <div class="lcd-row">
          <div class="lcd" id="lcd" aria-label="Pantalla LCD de la entrada"><span> RESIDENCIAL 25 </span><span>Acerque tarjeta </span></div>
          <div class="leds" aria-hidden="true"><i class="led g" id="led-g"></i><i class="led r" id="led-r"></i></div>
        </div>
      </section>
    </div>

    <div class="right">
      <section class="card">
        <div class="card-h"><h2>Entrada</h2><span id="last-card"></span></div>
        <div class="chips">
          <div class="chip" id="c-door"><span>Puerta</span><b>—</b></div>
          <div class="chip" id="c-lock"><span>Acceso</span><b>—</b></div>
          <div class="chip" id="c-alarm"><span>Alarma</span><b>—</b></div>
        </div>
        <div class="row">
          <button class="btn primary" type="button" id="open-door">Dejar pasar (7 s)</button>
        </div>
        <button class="toggle-row" type="button" id="armed" aria-pressed="true">
          <span><b>Alarma de la puerta</b><small id="armed-sub">Suena si alguien abre sin tarjeta</small></span><span class="sw"></span>
        </button>
      </section>

      <section class="card">
        <div class="card-h"><h2>Luces</h2><span id="lights-sum"></span></div>
        <div class="lights" id="lights">
          <button class="light" type="button" data-i="0" aria-pressed="false"><span class="sw"></span><b>Dpto 101</b><small>Apagada</small></button>
          <button class="light" type="button" data-i="1" aria-pressed="false"><span class="sw"></span><b>Dpto 201</b><small>Apagada</small></button>
          <button class="light" type="button" data-i="2" aria-pressed="false"><span class="sw"></span><b>Dpto 301</b><small>Apagada</small></button>
        </div>
        <div class="row">
          <button class="btn ghost" type="button" id="all-on">Prender todas</button>
          <button class="btn ghost" type="button" id="all-off">Apagar todas</button>
        </div>
      </section>

      <section class="card">
        <div class="card-h"><h2>Cochera</h2><span id="g-state">—</span></div>
        <div class="garage"><div class="gbar"><i id="g-bar" style="width:0%"></i></div><span class="gdeg" id="g-deg">0°</span></div>
        <button class="btn primary" type="button" id="g-btn">Abrir cochera</button>
      </section>

      <section class="card">
        <div class="card-h"><h2>Cámara de la entrada</h2><span id="cam-state">ESP32-CAM</span></div>
        <div class="cam">
          <img id="cam" alt="Video en vivo de la entrada" hidden>
          <div class="off" id="cam-off"><p><b>Cámara sin señal</b>Revisa que la ESP32-CAM esté encendida y conectada a la red del edificio.</p></div>
          <span class="tag">CAM-01 · ENTRADA</span><span class="clock" id="cam-clock"></span>
        </div>
        <div class="row">
          <button class="btn ghost" type="button" id="cam-retry">Reconectar</button>
          <button class="btn ghost" type="button" id="cam-flash" aria-pressed="false">Prender flash</button>
          <button class="btn ghost" type="button" id="cam-photo">Tomar foto</button>
        </div>
      </section>

      <section class="card">
        <div class="card-h"><h2>Tarjetas registradas</h2><span id="cards-count"></span></div>
        <ul class="cards" id="cards"></ul>
        <div id="reg-start"><button class="btn primary" type="button" id="reg-open" style="width:100%">Registrar tarjeta nueva</button></div>
        <form class="reg" id="reg-form" hidden>
          <label for="reg-name"><b>¿De quién es la tarjeta?</b></label>
          <input id="reg-name" maxlength="20" autocomplete="off" placeholder="Ej.: Dpto 201">
          <div class="sugg"><button type="button">Dpto 101</button><button type="button">Dpto 201</button><button type="button">Dpto 301</button><button type="button">Conserje</button></div>
          <div class="row"><button class="btn ghost" type="button" id="reg-cancel">Cancelar</button><button class="btn primary" type="submit">Continuar</button></div>
        </form>
        <div class="waiting" id="reg-wait" hidden>
          <span class="ring"></span>
          <div><b>Acerca la tarjeta al lector</b><small id="reg-wait-sub">Quedan 15 s</small></div>
          <button class="btn ghost" type="button" id="reg-stop" style="flex:none;min-width:0">Cancelar</button>
        </div>
      </section>

      <section class="card">
        <div class="card-h"><h2>Registro</h2><span>últimos 40 eventos</span></div>
        <ul class="log" id="log"><li class="empty" style="display:block">Todavía no hay eventos.</li></ul>
      </section>

      <p class="foot" id="foot"></p>
    </div>
  </div>
</div>
<div class="toast" id="toast" role="status" hidden></div>

<script>
(function(){
'use strict';
const $=s=>document.querySelector(s);
const ON_ESP=location.hostname==='192.168.4.1';
let demo=false,st=null,lastEv=0,events=[],cards=[],fails=0,camLoaded=false,camUrl='',lastReg=0,flashOn=false,pending={};

/* ---------- red ---------- */
async function api(path,method){
  method=method||'GET';
  if(demo) return Demo.api(path,method);
  const ctl=new AbortController();const to=setTimeout(()=>ctl.abort(),3500);
  try{
    const r=await fetch(path,{method,signal:ctl.signal,cache:'no-store'});
    const j=await r.json().catch(()=>({}));
    if(!r.ok) throw new Error(j.error||('Error '+r.status));
    return j;
  }finally{clearTimeout(to);}
}
async function act(path,okMsg){
  try{await api(path,'POST');if(okMsg)toast(okMsg);}catch(e){toast(e.message==='The user aborted a request.'?'El edificio no respondió':e.message);}
  poll(true);
}
let toastT=0;
function toast(m){const t=$('#toast');t.textContent=m;t.hidden=false;clearTimeout(toastT);toastT=setTimeout(()=>t.hidden=true,2600);}

/* ---------- ciclo ---------- */
let pollT=0,polling=false;
async function poll(now){
  clearTimeout(pollT);
  if(polling&&!now){pollT=setTimeout(poll,1000);return;}
  polling=true;
  try{
    const s=await api('/api/estado');
    fails=0;render(s);
    if(s.ev!==lastEv) await loadEvents(s.ev<lastEv);
    if(!demo&&!s.hora) syncTime();
  }catch(e){
    fails++;
    if(!ON_ESP&&!st&&!demo){startDemo();polling=false;return poll(true);}
    if(fails>1) setConn('off','Sin conexión');
  }
  polling=false;
  pollT=setTimeout(poll,1000);
}
let evBusy=false;
async function loadEvents(reset){
  if(evBusy)return;evBusy=true;
  try{
    if(reset){events=[];lastEv=0;}
    const list=await api('/api/eventos?desde='+lastEv);
    for(const e of list){if(e.id>lastEv){events.push(e);lastEv=e.id;}}
  }finally{evBusy=false;}
  if(events.length>40) events=events.slice(-40);
  renderLog();
}
async function loadCards(){try{cards=await api('/api/tarjetas');renderCards();}catch(e){}}
function syncTime(){api('/api/hora?epoch='+Math.floor(Date.now()/1000),'POST').catch(()=>{});}

/* ---------- pintar ---------- */
function setConn(cls,txt){const c=$('#conn');c.className='conn is-'+cls;c.querySelector('b').textContent=txt;}
function chip(sel,txt,cls){const c=$(sel);c.className='chip'+(cls?' '+cls:'');c.querySelector('b').textContent=txt;}
function render(s){
  // las acciones recién tocadas mandan sobre el estado viejo por un instante
  if(pending.luces&&Date.now()<pending.luces.t) s.luces=pending.luces.v;
  st=s;
  if(demo) setConn('demo','Demostración');
  else setConn('ok',s.equipos>1?`Conectado · ${s.equipos} equipos`:'Conectado');
  $('#alarm').hidden=!s.alarma;
  $('#facade').classList.toggle('alarmed',s.alarma);
  // fachada
  document.querySelectorAll('#facade .floor').forEach(g=>g.classList.toggle('on',!!s.luces[+g.dataset.floor]));
  const gp=Math.max(0,Math.min(1,s.angulo/90));
  $('#gdoor').style.transform=`scaleY(${1-gp*.88})`;
  $('#gdoor').style.transformOrigin='90px 262px';
  $('#door').style.transform=s.puerta==='abierta'?'scaleX(.18)':'none';
  const green=s.acceso>0, red=s.alarma||(s.ultima&&s.ultima.uid&&!s.ultima.ok&&s.ultima.hace<3);
  $('#ledG').setAttribute('fill',green?'#3BDB6E':'#2e4a36');$('#ledR').setAttribute('fill',red?'#FF3B26':'#4a2b2b');
  $('#led-g').classList.toggle('on',green);$('#led-r').classList.toggle('on',!!red);
  const l=$('#lcd').children;l[0].textContent=s.lcd[0];l[1].textContent=s.lcd[1];
  // entrada
  chip('#c-door',s.puerta==='abierta'?'Abierta':'Cerrada',s.puerta==='abierta'?'warn':'');
  chip('#c-lock',s.acceso>0?`Libre · ${s.acceso} s`:'Bloqueado',s.acceso>0?'ok':'');
  chip('#c-alarm',s.alarma?'¡Sonando!':(s.armada?'Activada':'Desactivada'),s.alarma?'bad':(s.armada?'ok':''));
  $('#armed').setAttribute('aria-pressed',String(s.armada));
  $('#armed-sub').textContent=s.armada?'Suena si alguien abre sin tarjeta':'Desactivada: la puerta no hace sonar nada';
  const u=s.ultima;
  $('#last-card').textContent=u&&u.uid?`Última tarjeta: ${u.ok?u.nombre:'desconocida'} · ${ago(u.hace)}`:'';
  // luces
  document.querySelectorAll('.light').forEach(b=>{const on=!!s.luces[+b.dataset.i];b.setAttribute('aria-pressed',String(on));b.querySelector('small').textContent=on?'Encendida':'Apagada';});
  const n=s.luces.filter(Boolean).length;$('#lights-sum').textContent=n?`${n} de 3 encendidas`:'Todas apagadas';
  // cochera
  const gs={abierta:'Abierta',cerrada:'Cerrada',moviendo:'Moviéndose…'}[s.cochera]||s.cochera;
  $('#g-state').textContent=gs;$('#g-deg').textContent=s.angulo+'°';$('#g-bar').style.width=(gp*100)+'%';
  const opening=s.cochera==='abierta'||(s.cochera==='moviendo'&&pending.garage==='abrir');
  $('#g-btn').textContent=opening?'Cerrar cochera':'Abrir cochera';
  // cámara
  if(!demo&&!camUrl&&s.camara){camUrl=`http://${s.camara}:81/stream`;connectCam();}
  // registro de tarjeta
  if(s.registro>0){$('#reg-wait').hidden=false;$('#reg-form').hidden=true;$('#reg-start').hidden=true;$('#reg-wait-sub').textContent=`${s.registroNombre} · quedan ${s.registro} s`;}
  else if(lastReg>0){$('#reg-wait').hidden=true;$('#reg-start').hidden=false;loadCards();}
  lastReg=s.registro;
  if(st&&cards.length!==s.tarjetas&&!loadCards.busy){loadCards.busy=true;loadCards().finally(()=>loadCards.busy=false);}
  // pie
  const bits=[`Encendido hace ${dur(s.uptime)}`,`RFID ${s.rfid?'ok':'sin respuesta'}`,`LCD ${s.lcdOk?'ok':'no encontrado'}`,`v${s.version}`];
  $('#foot').textContent=bits.join('  ·  ');
}
function ago(sec){if(sec<5)return'ahora';if(sec<60)return`hace ${sec} s`;if(sec<3600)return`hace ${Math.floor(sec/60)} min`;return`hace ${Math.floor(sec/3600)} h`;}
function dur(sec){if(sec<60)return sec+' s';if(sec<3600)return Math.floor(sec/60)+' min';return Math.floor(sec/3600)+' h '+Math.floor(sec%3600/60)+' min';}
function when(e){
  if(e.h){const d=new Date(e.t*1000);return d.toLocaleTimeString('es-PE',{hour:'2-digit',minute:'2-digit',second:'2-digit'});}
  return st?ago(Math.max(0,st.uptime-e.t)):'';
}
function renderLog(){
  const ul=$('#log');
  if(!events.length){ul.innerHTML='<li class="empty" style="display:block">Todavía no hay eventos.</li>';return;}
  ul.innerHTML='';
  for(const e of events.slice().reverse()){
    const li=document.createElement('li');li.className=e.tipo;
    li.innerHTML='<i></i><span></span><time></time>';
    li.children[1].textContent=e.texto;li.children[2].textContent=when(e);
    ul.appendChild(li);
  }
}
function renderCards(){
  const ul=$('#cards');ul.innerHTML='';
  $('#cards-count').textContent=cards.length===1?'1 tarjeta':cards.length+' tarjetas';
  if(!cards.length){ul.innerHTML='<li class="empty" style="display:block;background:none;border:0">Aún no hay tarjetas. Registra una para cada departamento.</li>';return;}
  for(const c of cards){
    const li=document.createElement('li');
    li.innerHTML='<span class="ic"></span><span class="t"><b></b><small></small></span><button class="del" type="button">Quitar</button>';
    li.querySelector('b').textContent=c.nombre;li.querySelector('small').textContent=c.uid;
    li.querySelector('.del').addEventListener('click',()=>confirmDel(li,c));
    ul.appendChild(li);
  }
}
function confirmDel(li,c){
  const b=li.querySelector('.del');
  if(b.dataset.sure){act('/api/tarjetas/borrar?uid='+encodeURIComponent(c.uid),`Tarjeta de ${c.nombre} quitada`).then(loadCards);return;}
  b.dataset.sure='1';b.textContent='¿Seguro?';setTimeout(()=>{b.dataset.sure='';b.textContent='Quitar';},3000);
}

/* ---------- cámara ---------- */
function connectCam(){
  const img=$('#cam');if(!camUrl)return;
  img.onload=()=>{camLoaded=true;img.hidden=false;$('#cam-off').hidden=true;$('#cam-state').textContent='En vivo';};
  img.onerror=()=>{camLoaded=false;img.hidden=true;$('#cam-off').hidden=false;$('#cam-state').textContent='Sin señal';};
  img.src=camUrl+'?t='+Date.now();
}
$('#cam-retry').addEventListener('click',()=>{if(demo){toast('En la demostración no hay cámara');return;}connectCam();});
$('#cam-flash').addEventListener('click',()=>{
  if(demo||!st){toast('En la demostración no hay cámara');return;}
  flashOn=!flashOn;$('#cam-flash').setAttribute('aria-pressed',String(flashOn));$('#cam-flash').textContent=flashOn?'Apagar flash':'Prender flash';
  fetch(`http://${st.camara}/flash?on=${flashOn?1:0}`,{mode:'no-cors'}).catch(()=>toast('La cámara no respondió'));
});
$('#cam-photo').addEventListener('click',()=>{if(demo||!st){toast('En la demostración no hay cámara');return;}window.open(`http://${st.camara}/capture?t=${Date.now()}`,'_blank');});
setInterval(()=>{const d=new Date();$('#cam-clock').textContent=d.toLocaleDateString('es-PE')+' '+d.toLocaleTimeString('es-PE');},1000);

/* ---------- controles ---------- */
function setLight(i,on){
  if(!st)return;
  const v=st.luces.slice();if(i==='todas'){v[0]=v[1]=v[2]=on?1:0;}else v[i]=on?1:0;
  pending.luces={v,t:Date.now()+1500};render(Object.assign({},st,{luces:v}));
  act(`/api/luz?n=${i}&on=${on?1:0}`);
}
document.querySelectorAll('.light').forEach(b=>b.addEventListener('click',()=>{const i=+b.dataset.i;setLight(i,!(st&&st.luces[i]));}));
document.querySelectorAll('#facade .floor').forEach(g=>{
  const go=()=>{const i=+g.dataset.floor;setLight(i,!(st&&st.luces[i]));};
  g.addEventListener('click',go);g.addEventListener('keydown',e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();go();}});
});
$('#all-on').addEventListener('click',()=>setLight('todas',true));
$('#all-off').addEventListener('click',()=>setLight('todas',false));
function toggleGarage(){
  if(!st)return;
  const open=!(st.cochera==='abierta'||(st.cochera==='moviendo'&&pending.garage==='abrir'));
  pending.garage=open?'abrir':'cerrar';
  act('/api/cochera?accion='+pending.garage,open?'Abriendo la cochera':'Cerrando la cochera');
}
$('#g-btn').addEventListener('click',toggleGarage);
$('#garage').addEventListener('click',toggleGarage);
$('#garage').addEventListener('keydown',e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();toggleGarage();}});
$('#open-door').addEventListener('click',()=>act('/api/puerta/abrir','Puerta libre por 7 segundos'));
$('#silence').addEventListener('click',()=>act('/api/alarma?accion=silenciar','Alarma silenciada'));
$('#armed').addEventListener('click',()=>{if(!st)return;act('/api/alarma?accion='+(st.armada?'desarmar':'armar'),st.armada?'Alarma desactivada':'Alarma activada');});

/* registrar tarjeta */
$('#reg-open').addEventListener('click',()=>{$('#reg-start').hidden=true;$('#reg-form').hidden=false;$('#reg-name').focus();});
$('#reg-cancel').addEventListener('click',()=>{$('#reg-form').hidden=true;$('#reg-start').hidden=false;});
document.querySelectorAll('.sugg button').forEach(b=>b.addEventListener('click',()=>{$('#reg-name').value=b.textContent;$('#reg-name').focus();}));
$('#reg-form').addEventListener('submit',async e=>{
  e.preventDefault();
  const name=$('#reg-name').value.trim();
  if(!name){toast('Escribe un nombre para la tarjeta');return;}
  try{await api('/api/tarjetas/registrar?nombre='+encodeURIComponent(name),'POST');$('#reg-name').value='';$('#reg-form').hidden=true;poll(true);}
  catch(err){toast(err.message);}
});
$('#reg-stop').addEventListener('click',()=>act('/api/tarjetas/cancelar','Registro cancelado'));

/* ---------- modo demostración (sin la maqueta) ---------- */
const Demo=(function(){
  const now=()=>Math.floor(Date.now()/1000);
  const t0=Date.now();
  const s={puerta:'cerrada',accesoHasta:0,alarma:false,armada:true,ang:0,obj:0,luces:[0,1,0],lcd:[' RESIDENCIAL 25 ','Acerque tarjeta '],lcdHasta:0,
    regHasta:0,regNombre:'',ultima:{uid:'',nombre:'',ok:false,ms:0},ev:[],evId:0,
    cards:[{uid:'3A F2 19 7C',nombre:'Dpto 101'},{uid:'91 0B 4E D2',nombre:'Dpto 201'},{uid:'C4 77 A0 15',nombre:'Dpto 301'}],cardIdx:0};
  const pad=x=>(x+'                ').slice(0,16);
  function ev(tipo,texto){s.ev.push({id:++s.evId,t:now(),h:true,tipo,texto});if(s.ev.length>40)s.ev.shift();}
  function lcd(a,b,ms){s.lcd=[pad(a),pad(b)];s.lcdHasta=ms?Date.now()+ms:0;}
  function idle(){if(s.alarma)lcd('!! ALARMA !!','Puerta forzada');else if(s.regHasta>Date.now())lcd('MODO REGISTRO','Acerque tarjeta');else lcd(' RESIDENCIAL 25','Acerque tarjeta');}
  function grant(a,b){s.accesoHasta=Date.now()+7000;if(s.alarma){s.alarma=false;ev('s','Alarma apagada por un acceso válido');}lcd(a,b,7000);}
  function setDoor(open){if((s.puerta==='abierta')===open)return;s.puerta=open?'abierta':'cerrada';
    if(!open){ev('p','Puerta cerrada');return;}
    if(Date.now()<s.accesoHasta)ev('p','Puerta abierta con acceso válido');
    else{ev('p','Puerta abierta');if(s.armada&&!s.alarma){s.alarma=true;ev('x','Puerta abierta sin tarjeta válida: alarma activada');idle();}}}
  function swipe(uid){
    if(s.regHasta>Date.now()){s.regHasta=0;const i=s.cards.findIndex(c=>c.uid===uid);
      if(i>=0){ev('t','La tarjeta '+uid+' ya era de '+s.cards[i].nombre);lcd('YA REGISTRADA',s.cards[i].nombre,3000);}
      else{s.cards.push({uid,nombre:s.regNombre});ev('t','Tarjeta '+uid+' registrada para '+s.regNombre);lcd('TARJETA GUARDADA',s.regNombre,3000);}return;}
    const c=s.cards.find(c=>c.uid===uid);s.ultima={uid,nombre:c?c.nombre:'',ok:!!c,ms:Date.now()};
    if(c){ev('a','Acceso permitido: '+c.nombre);grant('ACCESO PERMITIDO','Hola, '+c.nombre);setTimeout(()=>setDoor(true),900);setTimeout(()=>setDoor(false),4200);}
    else{ev('d','Acceso denegado: tarjeta '+uid);lcd('ACCESO DENEGADO','Tarjeta invalida',2500);}
  }
  function randUid(){return Array.from({length:4},()=>Math.floor(Math.random()*256).toString(16).toUpperCase().padStart(2,'0')).join(' ');}
  setInterval(()=>{
    if(s.ang!==s.obj)s.ang+=Math.sign(s.obj-s.ang)*Math.min(6,Math.abs(s.obj-s.ang));
    if(s.lcdHasta&&Date.now()>s.lcdHasta){s.lcdHasta=0;idle();}
    if(s.regHasta&&Date.now()>s.regHasta){s.regHasta=0;ev('s','Se acabó el tiempo para registrar la tarjeta');idle();}
  },70);
  ev('s','Sistema iniciado · 3 tarjetas registradas');ev('l','Luz Dpto 201 encendida');
  const sec=ms=>Math.max(0,Math.ceil((ms-Date.now())/1000));
  return{
    sim(k){
      if(k==='ok'){const c=s.cards[s.cardIdx++%s.cards.length];if(c)swipe(c.uid);}
      if(k==='bad')swipe(s.regHasta>Date.now()?randUid():'5E 13 88 B0');
      if(k==='force')setDoor(true);
      if(k==='close')setDoor(false);
    },
    async api(path,method){
      await new Promise(r=>setTimeout(r,60));
      const u=new URL(path,'http://demo');const q=k=>u.searchParams.get(k);const p=u.pathname;
      if(p==='/api/estado')return{puerta:s.puerta,acceso:sec(s.accesoHasta),alarma:s.alarma,armada:s.armada,
        cochera:s.ang!==s.obj?'moviendo':(s.ang===90?'abierta':'cerrada'),angulo:s.ang,luces:s.luces.slice(),lcd:s.lcd.slice(),
        registro:sec(s.regHasta),registroNombre:s.regHasta>Date.now()?s.regNombre:'',
        ultima:{uid:s.ultima.uid,nombre:s.ultima.nombre,ok:s.ultima.ok,hace:s.ultima.ms?Math.floor((Date.now()-s.ultima.ms)/1000):0},
        tarjetas:s.cards.length,equipos:1,uptime:Math.floor((Date.now()-t0)/1000)+3600,hora:now(),ev:s.evId,rfid:true,lcdOk:true,camara:'',version:'demo'};
      if(p==='/api/eventos'){const d=+q('desde')||0;return s.ev.filter(e=>e.id>d);}
      if(p==='/api/tarjetas')return s.cards.slice();
      if(p==='/api/luz'){const on=q('on')==='1'?1:0;const idx=q('n')==='todas'?[0,1,2]:[+q('n')];
        idx.forEach(i=>{if(s.luces[i]!==on){s.luces[i]=on;ev('l',`Luz Dpto ${i+1}01 ${on?'encendida':'apagada'}`);}});return{ok:true};}
      if(p==='/api/cochera'){const ab=q('accion')==='abrir';const o=ab?90:0;if(o!==s.obj){s.obj=o;ev('c',ab?'Cochera abriéndose':'Cochera cerrándose');}return{ok:true};}
      if(p==='/api/puerta/abrir'){ev('a','Acceso abierto desde la app');grant('ACCESO REMOTO','Pase, por favor');return{ok:true};}
      if(p==='/api/alarma'){const a=q('accion');
        if(a==='silenciar'&&s.alarma){s.alarma=false;ev('s','Alarma silenciada desde la app');idle();}
        if(a==='armar'){s.armada=true;ev('s','Alarma activada');}
        if(a==='desarmar'){s.armada=false;if(s.alarma){s.alarma=false;ev('s','Alarma silenciada desde la app');idle();}ev('s','Alarma desactivada');}
        return{ok:true};}
      if(p==='/api/tarjetas/registrar'){s.regNombre=q('nombre');s.regHasta=Date.now()+15000;ev('s','Esperando la tarjeta de '+s.regNombre);lcd('MODO REGISTRO','Acerque tarjeta');
        setTimeout(()=>{if(s.regHasta>Date.now())swipe(randUid());},3500);return{ok:true};}
      if(p==='/api/tarjetas/cancelar'){if(s.regHasta){s.regHasta=0;ev('s','Registro cancelado');idle();}return{ok:true};}
      if(p==='/api/tarjetas/borrar'){const i=s.cards.findIndex(c=>c.uid===q('uid'));if(i<0)throw new Error('Esa tarjeta no está registrada');
        ev('t','Tarjeta de '+s.cards[i].nombre+' eliminada');s.cards.splice(i,1);return{ok:true};}
      if(p==='/api/hora')return{ok:true};
      throw new Error('No existe');
    }
  };
})();
function startDemo(){
  demo=true;$('#demobar').hidden=false;setConn('demo','Demostración');
  $('#cam-off').innerHTML='<p><b>Sin cámara en la demostración</b>Conectado al Wi‑Fi del edificio, aquí verás la ESP32-CAM en vivo.</p>';
  $('#cam-state').textContent='Demostración';
  document.querySelectorAll('[data-sim]').forEach(b=>b.addEventListener('click',()=>{Demo.sim(b.dataset.sim);poll(true);}));
}

loadCards();
poll(true);
})();
</script>
</body>
</html>
)APP";
