// Lightweight behaviour check with a mocked DOM, not a visual browser test.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(require('path').join(__dirname,'../dashboard/index.html'),'utf8');
const elements=new Map();
const context={clearRect(){},scale(){},beginPath(){},moveTo(){},lineTo(){},stroke(){}};
function element(id){if(!elements.has(id))elements.set(id,{textContent:'',value:id==='label'?'iron':'',clientWidth:340,disabled:false,classList:{values:new Set(),toggle(k,on){if(on)this.values.add(k);else this.values.delete(k)},remove(k){this.values.delete(k)}},getContext:()=>context});return elements.get(id)}
let alerts=[];
const sandbox={document:{getElementById:element,createElement:()=>({click(){}})},window:{devicePixelRatio:1,addEventListener(){}},
 setTimeout:()=>1,clearTimeout(){},AbortController,Blob,URL,Date,Math,Number,console,
 URLSearchParams,confirm:()=>true, alert:s=>alerts.push(s),fetch:async()=>{throw Error('mock offline')}};
vm.createContext(sandbox);vm.runInContext(html.match(/<script>([\s\S]*?)<\/script>/)[1],sandbox);
const call=s=>vm.runInContext(s,sandbox);
sandbox.data={demo:true,calibrated:false,valid:false,boot:1,seq:1,age_ms:0,gaps:0,label:'DEMO LOAD',alert:'DEMO',event:false,score:0,
power:1000,kwh:0,cost:0,tariff:3,voltage:230,current:4.4,pf:.98,hz:50,thd_odd9:.02,features:Array(9).fill(0),wave_v:[0,1,0,-1],wave_i:[0,1,0,-1]};
call('render(data)');element('record').onclick();assert(alerts.length===1);assert(call('run')===null);
sandbox.data={...sandbox.data,demo:false,calibrated:false,valid:false,raw_learning:true,learning_eligible:true,signal_valid:true,stable:true,label:'UNTRAINED',seq:2,voltage_gain:1,current_gain:.1,calibration:'current-v1/50/0.0000/12800/2048'};call('render(data)');element('record').onclick();assert(call('run.label')==='iron');
sandbox.data.seq=3;call('render(data)');assert(call('rows.length')===1);call('render(data)');assert(call('rows.length')===1);
sandbox.data.seq=4;sandbox.data.learning_eligible=false;call('render(data)');assert(call('rows.length')===1);
sandbox.data.seq=5;sandbox.data.learning_eligible=true;sandbox.data.age_ms=5000;call('render(data)');assert(call('rows.length')===1);
element('stop').onclick();assert(call('run')===null);assert(element('download').disabled===false);
sandbox.data.seq=6;sandbox.data.age_ms=0;sandbox.data.stable=false;call('render(data)');element('record').onclick();assert(call('run')===null);
sandbox.data.seq=7;sandbox.data.stable=true;call('render(data)');element('record').onclick();assert(call('run')!==null);
sandbox.data={...sandbox.data,seq:8,boot:2};call('render(data)');assert(call('run')===null);
sandbox.data.v_raw_rms=230;sandbox.data.i_raw_rms=44;call('render(data)');element('refV').value='230';element('refI').value='4.4';element('gains').onclick();assert(element('gainResult').textContent.includes('1.00000000'));
console.log('PASS: uncalibrated raw CSV capture before identification; noisy/stale/duplicate/unsettled recording gates and restart stop');
delete sandbox.data.learning_eligible;

sandbox.data={...sandbox.data,demo:true,valid:false,model_ready:true,identification_method:'demo_knn',label:'FAN',score:.9,learning:{enabled:true,ready:true,busy:false,remaining:0,selected:0,counts:[36,36,36,0],saved:true,storage_ready:true,input:{power:120,phase:45,harmonic:.225}}};call('render(data)');assert(element('phone-FAN').classList.values.has('active'));assert(element('score').textContent.includes('similarity'));sandbox.data.age_ms=5000;call('render(data)');assert(!element('phone-FAN').classList.values.has('active'));console.log('PASS: central learner UI, similarity wording and stale identification gate');

sandbox.data={...sandbox.data,demo:false,calibrated:false,valid:false,stable:true,age_ms:0,label:'UNCALIBRATED',learning:{enabled:true,scope:'physical_sensors',ready:false,counts:[0,0,0,0],busy:false,saving:false,selected:0,remaining:0,saved:false,storage_ready:true,status:'Ready'}};
call('render(data)');assert.equal(element('physicalLearning').hidden,false);assert.equal(element('learnIron').disabled,true);
sandbox.data.calibrated=true;sandbox.data.valid=true;call('render(data)');assert.equal(element('learnIron').disabled,false);
sandbox.data.learning.busy=true;sandbox.data.learning.remaining=12;call('render(data)');assert.equal(element('learnIron').disabled,true);assert.ok(element('realStatus').textContent.includes('12 windows'));
sandbox.data.learning.busy=false;sandbox.data.learning.ready=true;sandbox.data.model_ready=true;sandbox.data.label='IRON';call('render(data)');assert.ok(element('phone-IRON').classList.values.has('active'));
sandbox.data.age_ms=6000;call('render(data)');assert.equal(element('learnIron').disabled,true);assert.ok(!element('phone-IRON').classList.values.has('active'));
console.log('PASS: real learner calibration, busy and stale gates; iron graphics and shared prediction');

sandbox.data={...sandbox.data,age_ms:0,calibrated:false,raw_learning:true,valid:false,signal_valid:true,identification_valid:true,power:null,voltage:null,current:null,pf:null,kwh:null,cost:null,learning:{...sandbox.data.learning,raw_mode:true,baseline_ready:true,baseline_busy:false,load_threshold_counts:12}};
call('render(data)');assert.equal(element('power').textContent,'—');assert.equal(element('energy').textContent,'—');assert.equal(element('voltage').textContent,'—');assert.equal(element('learnIron').disabled,false);assert.equal(element('baselineReal').disabled,false);assert.ok(element('phone-IRON').classList.values.has('active'));
sandbox.data.identification_valid=false;sandbox.data.learning.baseline_ready=false;sandbox.data.label='NEED BASELINE';call('render(data)');assert.equal(element('learnIron').disabled,true);assert.ok(!element('phone-IRON').classList.values.has('active'));
sandbox.data.learning.baseline_busy=true;call('render(data)');assert.equal(element('baselineReal').disabled,true);assert.equal(element('learnIron').disabled,true);
console.log('PASS: raw UI hides physical quantities, allows eligible raw learning and blocks missing/in-progress baseline');

sandbox.data={...sandbox.data,identification_method:'physical_knn',learning_eligible:true,identification_valid:false,label:'UNTRAINED',model_ready:false,score:0,learning:{...sandbox.data.learning,baseline_busy:false,baseline_ready:true}};
call('render(data)');assert.equal(element('learnIron').disabled,false);assert.ok(!element('phone-IRON').classList.values.has('active'));
sandbox.data={...sandbox.data,identification_valid:true,label:'IRON',model_ready:true,score:0};call('render(data)');assert.ok(element('score').textContent.includes('0%'));assert.ok(element('phone-IRON').classList.values.has('active'));
sandbox.data.identification_valid=false;call('render(data)');assert.equal(element('load').textContent,'UNCONFIRMED');assert.ok(!element('phone-IRON').classList.values.has('active'));
console.log('PASS: learning before a model exists, confirmed zero similarity, and suppression of unconfirmed labels');
