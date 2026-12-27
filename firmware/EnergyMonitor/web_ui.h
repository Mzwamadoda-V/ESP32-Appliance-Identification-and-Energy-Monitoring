#pragma once
#include <Arduino.h>
static const char WEB_UI[] PROGMEM = R"ENERGY_UI(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Vezile Energy Monitor</title><style>[hidden]{display:none!important}
:root{color-scheme:dark;--bg:#0b1420;--panel:#142333;--edge:#2a3c4c;--ink:#f1f6f8;--muted:#a9bcc9;--mint:#66e3bc;--gold:#ffcd77}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px system-ui,sans-serif}main{max-width:860px;margin:auto;padding:24px 18px 60px}
header{display:flex;align-items:center;justify-content:space-between;gap:12px}h1{font-size:20px;margin:4px 0}h2{font-size:18px;margin:0 0 16px}p{line-height:1.5}.muted,small{color:var(--muted)}.eyebrow{color:var(--mint);font-size:11px;letter-spacing:.14em;text-transform:uppercase}.badge{font-size:12px;white-space:nowrap;padding:8px 10px;border:1px solid var(--edge);border-radius:24px}.notice{margin:20px 0 14px;padding:12px 14px;border-left:3px solid var(--gold);background:#352c20;color:#ffe2b0;border-radius:4px;font-size:14px}
.hero{padding:25px;background:linear-gradient(125deg,#183a3e,#142735);border:1px solid #31534f;border-radius:20px}.hero .reading{font-size:60px;font-weight:650;letter-spacing:-.05em;line-height:1.2}.hero .reading span{font-size:22px;letter-spacing:0;color:var(--muted)}.state{display:flex;flex-wrap:wrap;gap:10px;align-items:center;margin-top:16px}.state strong{color:var(--mint)}.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:12px;margin:14px 0}.card,section{background:var(--panel);border:1px solid var(--edge);border-radius:16px;padding:18px}.value{font-size:28px;margin:5px 0}.unit{font-size:14px;color:var(--muted)}section{margin-top:16px}.metrics{display:grid;grid-template-columns:repeat(3,1fr);gap:18px}.metrics b{display:block;margin-top:5px}.legend{display:flex;gap:20px;color:var(--muted);font-size:12px;margin-top:8px}canvas{width:100%;height:150px;display:block;margin-top:14px}label{display:block;font-size:13px;color:var(--muted);margin:12px 0 6px}input{width:100%;padding:12px;background:#0b1928;color:var(--ink);border:1px solid #42586a;border-radius:8px;font:inherit}button{padding:12px 16px;border-radius:9px;border:1px solid #4b6b6d;background:var(--mint);color:#102a28;font:600 14px system-ui;cursor:pointer}button.secondary{background:transparent;color:var(--ink);border-color:#526778}button:disabled{opacity:.5;cursor:not-allowed}.actions{display:flex;flex-wrap:wrap;gap:10px;margin:12px 0}a{color:var(--mint)}footer{font-size:12px;color:var(--muted);margin-top:22px;line-height:1.6}details{margin-top:12px}summary{cursor:pointer;color:var(--mint)}.record{font-size:13px;color:var(--gold)}@media(max-width:440px){.hero .reading{font-size:52px}.metrics{gap:10px;font-size:13px}.card{padding:15px}.value{font-size:24px}header .badge{font-size:10px}}
.appliances{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin:14px 0}.appliance{border:1px solid var(--edge);border-radius:10px;padding:12px 4px;text-align:center}.appliance svg{width:45px;height:45px;display:block;margin:auto;fill:none;stroke:#8294a3;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}.appliance strong{display:block;font-size:12px}.appliance small{display:none}.appliance.active{border-color:var(--mint);background:#17443c}.appliance.active svg{stroke:var(--mint)}select{width:100%;padding:10px;border-radius:8px;background:#0b1928;color:var(--ink);border:1px solid #42586a;font:inherit}.disabled{pointer-events:none;opacity:.5}input[type=range]{padding:0;accent-color:var(--mint)}
</style></head><body><main>
<header><div><div class="eyebrow">Vezile · Embedded energy lab</div><h1>Home energy monitor</h1></div><span id="connection" class="badge" role="status">Connecting</span></header>
<div id="notice" class="notice" role="status">Waiting for the ESP32. Live values will appear after connection.</div>
<div class="hero"><div class="muted">Appliance recognition</div><div class="reading" hidden><b id="power">—</b> <span>W</span></div><div class="state"><strong id="load" style="font-size:28px">Waiting for data</strong><small id="score">Identification pending</small></div><small id="event">Single supply point · local processing</small></div>
<div class="appliances">
<div class="appliance" id="phone-IRON"><svg viewBox="0 0 64 64" aria-label="Iron"><path d="M7 47h49l-8-20H27C17 27 10 36 7 47zM9 51h47M28 27v-9h17l3 9M33 18v-5h9M48 19h7v-7M17 40h24"/></svg><strong>Iron</strong><small>Not identified</small></div>
<div class="appliance" id="phone-HEATER"><svg viewBox="0 0 64 64" aria-label="Heater"><rect x="12" y="16" width="40" height="36" rx="4"/><path d="M19 23v21m9-21v21m9-21v21m9-21v21M19 52v5m26-5v5M23 10c-4-4 4-5 1-8m10 8c-4-4 4-5 1-8m10 8c-4-4 4-5 1-8"/></svg><strong>Heater</strong><small>Not identified</small></div>
<div class="appliance" id="phone-FAN"><svg viewBox="0 0 64 64" aria-label="Fan"><circle cx="32" cy="27" r="22"/><g class="fan" style="transform-origin:32px 27px"><path d="M32 27C13 25 19 8 29 13c5 3 3 9 3 14M32 27c8-17 21-4 13 3-4 4-10-1-13-3M32 27c11 15-8 20-11 10-2-6 6-9 11-10"/></g><circle cx="32" cy="27" r="3"/><path d="M32 49v8m-12 3h24M25 57h14"/></svg><strong>Fan</strong><small>Not identified</small></div>
<div class="appliance" id="phone-OTHER"><svg viewBox="0 0 64 64" aria-label="Other appliance"><path d="M23 10v14m18-14v14M18 24h28v8c0 8-6 14-14 14s-14-6-14-14zM32 46v11"/></svg><strong>Other</strong><small>Not identified</small></div></div>

<div class="grid" hidden><div class="card"><small>Measured energy</small><div class="value"><b id="energy">—</b> <span class="unit">kWh</span></div><small>Captured total · saved periodically</small></div><div class="card"><small>Estimated energy cost</small><div class="value">R <b id="cost">—</b></div><small id="rate">Tariff not loaded</small></div></div>
<section id="demoLearning" hidden><h2>Teach the ESP32 — simulation</h2>
<p class="muted">These sliders generate synthetic waveforms on the ESP32. The same learned prediction appears here, on the OLED and on the desktop. Real appliance accuracy is not tested.</p>
<label for="mlPower">Synthetic power: <output id="mlPowerValue">1500 W</output></label><input id="mlPower" type="range" min="0" max="3000" step="10" value="1500">
<label for="mlPhase">Phase angle: <output id="mlPhaseValue">2°</output></label><input id="mlPhase" type="range" min="0" max="70" step="1" value="2">
<label for="mlHarmonic">Third harmonic ratio: <output id="mlHarmonicValue">0.020</output></label><input id="mlHarmonic" type="range" min="0" max="0.8" step="0.005" value="0.02">
<div class="actions"><button class="secondary" id="mlIron">Iron input</button><button class="secondary" id="mlHeater">Heater input</button><button class="secondary" id="mlFan">Fan input</button><button class="secondary" id="mlUnknown">Unknown input</button></div>
<small>Input buttons change the signal only; they do not assign the predicted label.</small>
<label for="mlLabel">Known label for teaching</label><select id="mlLabel"><option value="0">IRON</option><option value="1">HEATER</option><option value="2">FAN</option><option value="3">OTHER</option></select>
<div class="actions"><button id="mlTeach">Teach 20 windows</button><button id="mlExamples" class="secondary">Train example signals</button><button id="mlSave" class="secondary">Save training</button><button id="mlClear" class="secondary">Clear training</button></div>
<p id="mlCounts" class="record">No training yet.</p><p id="mlStatus" class="muted">Waiting for the learner.</p><p id="mlMessage" class="record" role="status"></p>
<a id="mlCsv" href="/demo/training.csv">Download synthetic training CSV</a>
<p class="muted">Train example signals builds 108 labelled synthetic windows. For manual teaching, use several power/phase/harmonic settings per label. At least 12 windows for each of two labels are needed. Similar signals may remain ambiguous.</p>
</section>

<section id="physicalLearning" hidden><h2>Learn your real appliances</h2><p class="muted">IRON: Defy SI 4122 CXP while heating. HEATER: Ottimo FH-04 / 10330622 in heating mode. FAN: the same Ottimo in fan-only mode. These are two appliances and three operating states. Ratings are reference information only, never calibration inputs.</p>
<p class="muted">Recognition uses the current clamp only. Keep the voltage sensor’s mains connection unplugged. Capture the no-load baseline after each restart, then teach one appliance state at a time. One taught label is enough for the first recognition test. Use a checked, insulated clamp test arrangement. Heating and fan-only are separate labels; thermostat-off periods may show LOW LOAD or resemble fan-only.</p>
<div class="actions"><button id="baselineReal" class="secondary">Capture no-load baseline</button></div><p id="baselineStatus" class="record"></p>
<p class="muted">Turn on one known appliance, let it settle, then press its Learn button. The ESP32 captures 24 stable windows and saves automatically. Repeat separate runs and settings. Similar iron/heater signatures can remain ambiguous.</p>
<div class="actions"><button id="learnIron">Learn Iron</button><button id="learnHeater">Learn Heater mode</button><button id="learnFan">Learn Fan-only</button></div>
<div class="actions"><button id="identifyReal" class="secondary">Identify / stop learning</button><button id="saveReal" class="secondary">Save training</button><button id="clearReal" class="secondary">Clear real training</button></div>
<p id="realCounts" class="record"></p><p id="realStatus" class="record" role="status"></p><p id="realMessage" class="record" role="status"></p></section>

<section><h2>Electrical readings</h2><div class="metrics"><div><small>Voltage</small><b id="voltage">—</b></div><div><small>Current</small><b id="current">—</b></div><div><small>Power factor</small><b id="pf">—</b></div><div><small>Frequency</small><b id="hz">—</b></div><div><small>Odd THD to 9th</small><b id="thd">—</b></div><div><small>Data gaps</small><b id="gaps">—</b></div></div></section>
<section><h2>Current signature strength</h2><small>Latest 120 received readings · gaps are not interpolated</small><canvas id="trend" aria-label="Current signature strength in watts" role="img"></canvas><div class="legend"><span id="range">Waiting for measurements</span></div></section>
<section><h2>Current waveform</h2><small>First 20 ms of the latest window; each trace scaled separately</small><canvas id="wave" aria-label="Normalised current waveform" role="img"></canvas><div class="legend"><span style="color:#ffcd77">● Current</span></div></section>
<section><details><summary>Input checks</summary>
<p class="muted">Recognition uses raw current patterns; wattage calibration is not required. Voltage diagnostics do not control learning in this edition.</p>
<div hidden><label for="refV">Reference RMS voltage (V)</label><input id="refV" type="number" min="1" step="0.1" placeholder="Measured reference voltage only">
<label for="refI">Reference RMS current (A)</label><input id="refI" type="number" min="0.001" step="0.001" placeholder="Enter the measured reference current">
<div class="actions"><button id="gains" class="secondary">Calculate suggested gains</button></div><p id="gainResult" class="record">Calibration is outside this recognition prototype.</p></div>
<p id="signalDiagnostics" class="record">Waiting for detailed diagnostics</p><p id="rawStats" class="muted">Waiting for ADC diagnostics</p><p id="deviceHealth" class="muted">Waiting for device information</p>
</details></section>
<section><h2>Optional CSV recording</h2><p class="muted">Record each appliance state in separate runs. For overlap, record the real combination, for example <b>iron+fan</b>. The downloaded file contains features, labels and run identifiers.</p>
<label for="label">Known appliance state</label><input id="label" value="iron" maxlength="40" autocomplete="off" pattern="[A-Za-z0-9_+ -]{1,40}">
<div class="actions"><button id="record">Start new run</button><button id="stop" class="secondary" disabled>Stop run</button><button id="download" class="secondary" disabled>Download CSV</button></div><div id="recordStatus" class="record" role="status">No samples recorded. Keep this page open while recording.</div>
<details><summary>How to collect useful data</summary><p class="muted">No wattage calibration is required. Begin recording after the load settles, then repeat on different runs and days. Use at least three independent runs per state, including the operating settings you plan to identify. A run receives a new identifier each time Start is pressed. Keep recordings from one run together during evaluation. Demo, noisy, below-baseline, unsettled, stale and duplicate readings are excluded automatically. A disconnect, restart or calibration change stops the active recording.</p></details></section>
<footer>Prototype measurements, not a billing meter. Cost uses a configurable flat energy rate and excludes fixed charges and tariff blocks. Energy counts only valid captured windows; power outages and acquisition gaps are missing. Labels describe trained aggregate states, not independently measured appliance energy. No automatic electrical disconnection.</footer>
</main><script>
const $=id=>document.getElementById(id);
let latest=null,lastKey='',points=[],rows=[],run=null,failures=0,connected=false,receivedAt=0;
const featureNames=['log_current_scaled','unused1','unused2','crest','h3','h5','h7','h9','unused8'];
function value(id,n,d=1,s=''){ $(id).textContent=Number.isFinite(n)?n.toFixed(d)+s:'—'; }
function plot(id,series,colors,normalise=false){
 const c=$(id),ctx=c.getContext('2d'),w=c.clientWidth,h=150,d=window.devicePixelRatio||1;c.width=w*d;c.height=h*d;ctx.scale(d,d);ctx.clearRect(0,0,w,h);
 ctx.strokeStyle='#2a3c4c';ctx.lineWidth=1;for(let y=15;y<h;y+=40){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke()}
 const all=series.flat().filter(Number.isFinite);if(!all.length)return;
 const lo=normalise?-1:Math.min(0,...all),hi=normalise?1:Math.max(10,...all)*1.08;
 series.forEach((a,s)=>{let peak=normalise?Math.max(1e-9,...a.map(Math.abs)):1;ctx.strokeStyle=colors[s];ctx.lineWidth=2;ctx.beginPath();let active=false;a.forEach((n,j)=>{if(!Number.isFinite(n)){active=false;return}let x=j*w/Math.max(1,a.length-1),y=h-10-(n/peak-lo)*(h-20)/(hi-lo);if(active)ctx.lineTo(x,y);else ctx.moveTo(x,y);active=true});ctx.stroke()});
}
function stopRecording(message){run=null;$('label').disabled=false;$('record').disabled=false;$('stop').disabled=true;$('recordStatus').textContent=message;}
const demoClassNames=['IRON','HEATER','FAN','OTHER'];
let demoPendingUntil=0,demoInputTimer;
function demoOutputs(){
 $('mlPowerValue').textContent=$('mlPower').value+' W';$('mlPhaseValue').textContent=$('mlPhase').value+'°';$('mlHarmonicValue').textContent=Number($('mlHarmonic').value).toFixed(3);
}
async function sendDemo(action,a='',b='',c=''){
 demoPendingUntil=Date.now()+800;
 const response=await fetch('/demo/control',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({action,a:String(a),b:String(b),c:String(c)}),signal:AbortSignal.timeout(5000)});
 const result=await response.json();if(!response.ok||!result.ok)throw Error(result.message||'Command failed');
 $('mlMessage').textContent=result.message;return result;
}
async function demoAct(fn){try{await fn();}catch(e){$('mlMessage').textContent=e.message;}}
function sendDemoInput(){return sendDemo('input',$('mlPower').value,$('mlPhase').value,$('mlHarmonic').value);}
function renderDemoLearning(d){
 const l=d.learning,stale=d.age_ms>2500;
 $('demoLearning').hidden=!(d.demo&&l?.enabled);
 const accepted=!stale&&(d.demo?l?.ready&&!l?.busy:(d.identification_valid===true||(d.identification_valid===undefined&&d.valid))&&d.stable&&d.model_ready&&!l?.busy);
 const parts=String(d.label||'').toUpperCase().replace(/\s+/g,'').split('+');
 for(const name of demoClassNames)$('phone-'+name).classList.toggle('active',Boolean(accepted&&parts.every(x=>demoClassNames.includes(x))&&parts.includes(name)));
 if(!(d.demo&&l?.enabled))return;
 if(Date.now()>demoPendingUntil){$('mlPower').value=l.input.power;$('mlPhase').value=l.input.phase;$('mlHarmonic').value=l.input.harmonic;$('mlLabel').value=String(l.selected);}
 demoOutputs();
 $('mlCounts').textContent=demoClassNames.map((name,k)=>name+': '+l.counts[k]).join(' · ');
 $('mlStatus').textContent=l.busy?'Teaching synthetic windows · '+l.remaining+' remaining':(l.ready?'Learner ready. Test different input values. ':'Teach at least two labels. ')+(l.saved?'Training saved on ESP32.':'Training changes are not saved yet.');
 for(const id of ['mlPower','mlPhase','mlHarmonic','mlLabel','mlTeach','mlExamples','mlIron','mlHeater','mlFan','mlUnknown'])$(id).disabled=stale||l.busy;
 $('mlSave').disabled=stale||l.busy||!l.storage_ready||!l.counts.some(x=>x>0);$('mlClear').disabled=stale;
 $('mlCsv').classList.toggle('disabled',stale||l.busy);
}
for(const id of ['mlPower','mlPhase','mlHarmonic'])$(id).oninput=()=>{demoOutputs();demoPendingUntil=Date.now()+800;clearTimeout(demoInputTimer);demoInputTimer=setTimeout(()=>demoAct(sendDemoInput),150);};
for(const [id,values] of [['mlIron',[1500,2,.02]],['mlHeater',[800,2,.02]],['mlFan',[120,45,.225]],['mlUnknown',[2200,65,.7]]])$(id).onclick=()=>demoAct(async()=>{
 clearTimeout(demoInputTimer);['mlPower','mlPhase','mlHarmonic'].forEach((name,k)=>$(name).value=values[k]);demoOutputs();await sendDemoInput();
});
$('mlLabel').onchange=()=>demoAct(()=>sendDemo('label',$('mlLabel').value));
$('mlTeach').onclick=()=>demoAct(async()=>{clearTimeout(demoInputTimer);await sendDemoInput();await sendDemo('teach',$('mlLabel').value);});
$('mlExamples').onclick=()=>{if(confirm('Replace current demo training with labelled example signals? Save afterwards to keep the new model.'))demoAct(()=>sendDemo('examples'));};
$('mlSave').onclick=()=>demoAct(()=>sendDemo('save'));
$('mlClear').onclick=()=>{if(confirm('Clear the ESP32 demo training, including its saved copy?'))demoAct(()=>sendDemo('clear'));};


async function realCommand(action,label=''){
 const response=await fetch('/learn/control',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({action,label:String(label)}),signal:AbortSignal.timeout(6000)});
 const reply=await response.json();$('realMessage').textContent=reply.message;if(!response.ok)throw Error(reply.message);
}
function realAct(action,label){realCommand(action,label).catch(e=>{$('realMessage').textContent=e.message;});}
for(const [id,label]of [['learnIron',0],['learnHeater',1],['learnFan',2]])$(id).onclick=()=>realAct('learn',label);
$('baselineReal').onclick=()=>{if(confirm('All monitored appliances must be OFF. The voltage sensor is not needed for this recognition test. Capture the no-load baseline?'))realAct('baseline');};
$('identifyReal').onclick=()=>realAct('identify');$('saveReal').onclick=()=>realAct('save');
$('clearReal').onclick=()=>{if(confirm('Delete all saved real appliance training?'))realAct('clear');};
function renderPhysical(d){
 const l=d.learning,physical=!d.demo&&l?.scope==='physical_sensors';$('physicalLearning').hidden=!physical;if(!physical)return;
 const fresh=d.age_ms<=2500,canLearn=fresh&&d.signal_valid!==false&&(d.learning_eligible===true||(d.learning_eligible===undefined&&(d.identification_valid===true||(d.calibrated&&d.valid&&d.stable))))&&l.storage_ready&&!l.busy&&!l.saving&&!l.baseline_busy;
 for(const id of ['learnIron','learnHeater','learnFan'])$(id).disabled=!canLearn;
 $('baselineReal').disabled=!fresh||!l.raw_mode||!d.signal_valid||l.busy||l.saving||l.baseline_busy||!l.storage_ready;
 $('baselineStatus').textContent=l.raw_mode?(l.baseline_busy?'Capturing baseline: '+l.baseline_remaining+' windows remaining.':l.baseline_ready?'Baseline ready. Current threshold: '+Number(l.load_threshold_counts).toFixed(2)+' ADC RMS counts.':'Capture baseline with monitored appliances OFF. Repeat each restart.'):'Calibrated mode.';
 $('saveReal').disabled=!fresh||l.busy||l.saving||!l.storage_ready||!l.counts.some(x=>x>0);$('identifyReal').disabled=!fresh;$('clearReal').disabled=!fresh;
 $('realCounts').textContent=['IRON','HEATER','FAN'].map((name,k)=>name+': '+l.counts[k]).join(' · ');
 $('realStatus').textContent=(!d.calibrated?'CURRENT SIGNATURE PROTOTYPE. ':'')+(l.busy?'Learning '+['IRON','HEATER','FAN'][l.selected]+' · '+l.remaining+' windows remaining. ':'')+l.status+' · '+(l.saved?'Saved on ESP32.':'Not saved.');
}

function render(d){const previous=latest;latest=d;connected=true;receivedAt=Date.now();const stale=d.age_ms>2500;
 if(run&&previous&&(previous.boot!==d.boot||previous.calibration!==d.calibration))stopRecording('Device restarted or calibration changed. Recording stopped; download the existing samples.');
 $('connection').textContent=stale?'Stale readings':d.demo?'Demo connected':'ESP32 connected';
 $('notice').textContent=stale?'Sampling has stopped: '+d.alert+'. Values below are stale.':d.alert;
 const confirmed=d.demo||d.identification_valid===true||(d.identification_valid===undefined&&d.valid&&d.stable&&d.model_ready);
 $('load').textContent=stale?'STALE':(!d.demo&&demoClassNames.includes(d.label)&&!confirmed?'UNCONFIRMED':d.label); $('score').textContent=stale?'No fresh identification':d.identification_method==='demo_knn'?(d.score>0?'Demo similarity '+Math.round(d.score*100)+'% · not accuracy':d.learning?.busy?'Teaching synthetic examples':'No accepted demo match'):(confirmed&&demoClassNames.includes(d.label)&&Number.isFinite(d.score)?'Sensor similarity '+Math.round(d.score*100)+'% · not measured accuracy':'No accepted sensor match');
 renderDemoLearning(d);renderPhysical(d);
 $('event').textContent=d.event?'Signal change detected':d.stable?'Load settled · local processing':'Waiting for a stable measurement';
 value('power',d.power,0);value('energy',d.kwh,4);value('cost',d.cost,2);
 $('rate').textContent=d.raw_learning?'Uncalibrated: V/A/W/kWh/cost unavailable. Recognition uses current signatures; voltage and frequency checks are diagnostic only.':'R '+d.tariff.toFixed(2)+' / kWh · flat rate';
 value('voltage',d.voltage,1,' V');value('current',d.current,3,' A');value('pf',d.raw_learning?null:d.pf,3);value('hz',d.hz,2,' Hz');value('thd',d.thd_odd9*100,1,' %');value('gaps',d.gaps,0);
 if(!d.demo&&d.frequency_ok===false)$('hz').textContent='Not used for recognition';
 $('signalDiagnostics').textContent=d.adc_low_guard===undefined?'Detailed diagnostics need firmware 2.3.1.':
 'Guard: '+d.adc_low_guard+'–'+d.adc_high_guard+' ADC counts (software margin, not mV). Per '+d.window_samples+' samples: V low '+d.v_low_count+', high '+d.v_high_count+', exact zero '+d.v_zero_count+'; I low '+d.i_low_count+', high '+d.i_high_count+', exact zero '+d.i_zero_count+'. Frequency '+(d.frequency_ok?'accepted':'unreliable/outside 45–65 Hz')+'; periods '+d.frequency_periods+', interval spread '+(100*d.frequency_jitter).toFixed(1)+'%. Expected '+d.expected_pairs_hz+' pairs/s; delivered '+Number(d.delivered_pairs_hz||0).toFixed(0)+' pairs/s (wall-clock diagnostic).';
 $('rawStats').textContent=d.demo?'Demo mode does not read ADC inputs.':'Current-only recognition. ADC count ranges: voltage '+d.vmin+'–'+d.vmax+', current '+d.imin+'–'+d.imax+'. Zero-centred RMS counts: V '+Number(d.v_raw_rms||0).toFixed(3)+', I '+Number(d.i_raw_rms||0).toFixed(3)+'.';
 $('deviceHealth').textContent='Firmware '+(d.firmware||'unknown')+' · captured '+Number((d.measured_seconds||0)/3600).toFixed(3)+' h · OLED '+(d.oled_interface==='SPI'?(d.oled_initialized?'SPI output ready; check screen':'SPI not initialized'):(d.oled_present?'detected':'not detected'))+' · '+Number((d.heap_bytes||0)/1024).toFixed(0)+' KiB free · current pattern '+Number(100*(d.current_tone_fraction||0)).toFixed(0)+'%' +(!d.demo&&!d.raw_learning&&!d.storage_ok?' · CHECKPOINT STORAGE ERROR':'');
 const key=d.boot+':'+d.seq;
 if(key!==lastKey){
   if(lastKey && (lastKey.split(':')[0]!==String(d.boot)||d.gaps>(window.previousGaps||0))) points.push(null);
   points.push(stale?null:d.i_raw_rms);points=points.slice(-120);lastKey=key;window.previousGaps=d.gaps;
   if(run&&!d.demo&&d.learning_eligible===true&&d.stable&&!stale&&d.features.length===9&&d.features.every(Number.isFinite)){
    if(rows.length>=10000){run=null;$('label').disabled=false;$('record').disabled=false;$('stop').disabled=true;$('recordStatus').textContent='10,000 sample limit reached. Download CSV before continuing.'}
    else {rows.push([new Date().toISOString(),run.id,run.label,...d.features,d.calibration||'']);$('recordStatus').textContent='Recording '+run.label+' · '+rows.length+' samples total';$('download').disabled=false;}
   }
 }
 plot('trend',[points],['#66e3bc']);const p=points.filter(Number.isFinite);$('range').textContent=p.length?Math.min(...p).toFixed(0)+'–'+Math.max(...p).toFixed(0)+' ADC RMS counts':'Waiting for current signatures';
 plot('wave',[d.wave_i],['#ffcd77'],true);
}
$('record').onclick=()=>{
 const label=$('label').value.trim();if(!/^[A-Za-z0-9_+ -]{1,40}$/.test(label)){alert('Use 1–40 letters, numbers, spaces, +, - or _.');return}
 if(!connected||!latest||latest.demo||latest.learning_eligible!==true||!latest.stable||latest.age_ms>2500||Date.now()-receivedAt>2500){alert('Capture the baseline first, then wait for a fresh stable current pattern above noise.');return}
 if(rows.length>=10000){alert('Download CSV and reload the page to begin a new collection.');return}
 if(rows.length&&rows[0][3+featureNames.length]!==latest.calibration){alert('Download existing recordings and reload the page before using different calibration settings.');return}
 run={id:Date.now().toString(36)+'-'+Math.random().toString(36).slice(2,8),label};$('label').disabled=true;$('record').disabled=true;$('stop').disabled=false;$('recordStatus').textContent='Recording '+label+' · waiting for next valid reading';
};
$('stop').onclick=()=>stopRecording('Stopped · '+rows.length+' samples ready to download');
$('gains').onclick=()=>{
 const rv=Number($('refV').value),ri=Number($('refI').value);
 if(!connected||!latest||latest.demo||latest.age_ms>2500||Date.now()-receivedAt>2500||latest.signal_valid===false||!(latest.v_raw_rms>0)||!(latest.i_raw_rms>0)||!(rv>0)||!(ri>0)){$('gainResult').textContent='Use fresh signals that pass device checks and enter both actual positive reference readings.';return}
 const vg=rv/latest.v_raw_rms,ig=ri/latest.i_raw_rms;
 $('gainResult').textContent='Suggested VOLTS_PER_COUNT = '+vg.toFixed(8)+'; AMPS_PER_COUNT = '+ig.toFixed(8)+'. Check several loads and phase before enabling CALIBRATED.';
};
$('download').onclick=()=>{
 const csv=[['time','session','label',...featureNames,'calibration'],...rows].map(r=>r.map(x=>'"'+String(x).replaceAll('"','""')+'"').join(',')).join('\r\n');
 const u=URL.createObjectURL(new Blob([csv],{type:'text/csv;charset=utf-8'}));const a=document.createElement('a');a.href=u;a.download='appliance-signatures-'+Date.now()+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(u),1000);
};
window.addEventListener('beforeunload',e=>{if(rows.length){e.preventDefault();e.returnValue='Download your recordings before leaving.'}});
async function poll(){
 try{const c=new AbortController(),timer=setTimeout(()=>c.abort(),2000);let d;try{const r=await fetch('/api',{cache:'no-store',signal:c.signal});if(!r.ok)throw Error('HTTP '+r.status);d=await r.json()}finally{clearTimeout(timer)}render(d);failures=0;}
 catch(e){failures++;connected=false;for(const name of demoClassNames)$('phone-'+name).classList.remove('active');for(const id of ['baselineReal','learnIron','learnHeater','learnFan','identifyReal','saveReal','clearReal'])$(id).disabled=true;$('load').textContent='CONNECTION LOST';$('score').textContent='No fresh identification';if(run)stopRecording('Connection lost; recording stopped. Existing samples can still be downloaded.');$('connection').textContent='Disconnected';$('notice').textContent='Connection lost. Rejoin the ESP32 Wi-Fi and open http://192.168.4.1. Last values may be stale.';if(points.length&&points[points.length-1]!==null)points.push(null);}
 setTimeout(poll,500);
}
poll();
</script></body></html>
)ENERGY_UI";
