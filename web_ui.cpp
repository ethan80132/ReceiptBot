#include <Arduino.h>

#include "app_state.h"
#include "ui_html_page.inc"

static const char WIFI_ONLY_ROOT_PAGE[] PROGMEM = R"APUI(
<!doctype html>
<html>
<head>
<meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>ReceiptBot S3 Wi-Fi Setup</title>
<style>
body{font-family:system-ui,-apple-system,"Segoe UI",sans-serif;margin:0;background:#f5f6f8;color:#111}
.wrap{max-width:920px;margin:0 auto;padding:12px}
.card{border:1px solid #ddd;border-radius:16px;padding:12px;margin:10px 0;background:#fff}
.row{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.scanrow{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:8px;align-items:end}
.small{color:#666;font-size:12px}
.hint{padding:10px 12px;border-radius:12px;background:#e8f0fe;border:1px solid #c6dafc;color:#174ea6}
.lock{padding:10px 12px;border-radius:12px;background:#fff3cd;border:1px solid #ffe69c;color:#664d03}
input,select{width:100%;padding:10px 12px;border-radius:10px;border:1px solid #ccc;box-sizing:border-box;font-size:16px}
button{padding:10px 14px;border-radius:12px;border:1px solid #999;background:#f7f7f7;font-size:16px;touch-action:manipulation}
.toolbar{display:flex;flex-wrap:wrap;gap:8px;margin-top:10px}
.ok{background:#d1e7dd;color:#0f5132;border-color:#badbcc;font-weight:700}
.danger{background:#f8d7da;color:#842029;border-color:#f5c2c7;font-weight:700}
@media (max-width:700px){
  .row{grid-template-columns:1fr}
  .scanrow{grid-template-columns:1fr}
}
</style>
</head>
<body>
<div class='wrap'>
  <div class='card'>
    <h2 style='margin:0 0 6px'>ReceiptBot S3</h2>
    <div class='small' id='ver'>-</div>
    <div class='lock' style='margin-top:10px'>&#x4F60;&#x76EE;&#x524D;&#x662F;&#x901A;&#x904E; ReceiptBotS3 AP &#x9032;&#x5165;&#x3002;&#x9019;&#x500B;&#x6A21;&#x5F0F;&#x53EA;&#x958B;&#x653E; Wi-Fi &#x8A2D;&#x5B9A;&#xFF0C;&#x5176;&#x4ED6;&#x76E3;&#x63A7;&#x3001;&#x5F71;&#x50CF;&#x3001;&#x63A7;&#x5236;&#x90FD;&#x5DF2;&#x95DC;&#x9589;&#x3002;</div>
  </div>

  <div class='card'>
    <b>Wi-Fi</b>
    <div class='row' style='margin-top:10px'>
      <div>
        <div class='small'>&#x5148;&#x5F9E;&#x6383;&#x63CF;&#x7D50;&#x679C;&#x9078;&#x64C7; SSID</div>
        <div class='scanrow'>
          <select id='sta_scan'>
            <option value=''>&#x8ACB;&#x5148;&#x6383;&#x63CF; Wi-Fi</option>
          </select>
          <button onclick='scanWiFi()'>&#x6383;&#x63CF; Wi-Fi</button>
        </div>
      </div>
      <div>
        <div class='small'>&#x624B;&#x52D5;&#x8F38;&#x5165; SSID&#xFF08;&#x627E;&#x4E0D;&#x5230;&#x6642;&#x518D;&#x586B;&#xFF09;</div>
        <input id='sta_ssid' type='text' placeholder='SSID'>
      </div>
    </div>
    <div class='row' style='margin-top:10px'>
      <div>
        <div class='small'>&#x5916;&#x90E8; Wi-Fi &#x5BC6;&#x78BC;</div>
        <input id='sta_pass' type='password' placeholder='Password'>
      </div>
      <div>
        <div class='small'>&#x7DAD;&#x4FEE;&#x63D0;&#x793A;</div>
        <div class='hint'>&#x677F;&#x5B50;&#x6703;&#x6301;&#x7E8C;&#x958B;&#x555F; ReceiptBotS3 AP&#xFF0C;&#x5916;&#x90E8; Wi-Fi &#x65B7;&#x7DDA;&#x4E5F;&#x4E0D;&#x6703;&#x5931;&#x806F;&#x3002;</div>
      </div>
    </div>
    <div class='toolbar'>
      <button class='ok' onclick='saveWiFi()'>&#x5132;&#x5B58;&#x5916;&#x90E8; Wi-Fi</button>
      <button class='danger' onclick='disableWiFi()'>&#x505C;&#x7528;&#x5916;&#x90E8; Wi-Fi</button>
    </div>
    <div class='small' id='wifiInfo' style='margin-top:10px'>AP:- | STA:-</div>
  </div>
</div>

<script>
function $(id){return document.getElementById(id);}
let scanPollTimer=null;

function setWifiInfo(j){
  $('ver').textContent=j.version||'-';
  const staState = !j.staEnabled ? 'DISABLED' : (j.staConnected ? 'CONNECTED' : ((j.staConfigured===false) ? 'NOT CONFIGURED' : 'DISCONNECTED'));
  const staText = `${staState} / ${j.staSsid||'-'} / ${j.staIp||'-'}`;
  $('wifiInfo').textContent=`AP ${j.apSsid||'ReceiptBotS3'} @ ${j.apIp||'192.168.4.1'} | STA ${staText}`;
  if(!$('sta_ssid').dataset.dirty && j.staSsid && j.staSsid!=='-') $('sta_ssid').value=j.staSsid;
}

async function refreshStatus(){
  try{
    const j=await fetch('/status',{cache:'no-store'}).then(r=>r.json());
    setWifiInfo(j);
  }catch(e){}
}

function renderScanOptions(j){
  const sel=$('sta_scan');
  const current=sel.value;
  sel.innerHTML='';
  const opt=document.createElement('option');
  opt.value='';
  opt.textContent=(j.status==='running')?'掃描中...':'請先掃描 Wi-Fi';
  sel.appendChild(opt);
  (j.ssids||[]).forEach(ssid=>{
    const o=document.createElement('option');
    o.value=ssid;
    o.textContent=ssid;
    if(ssid===current) o.selected=true;
    sel.appendChild(o);
  });
}

function stopScanPoll(){
  if(scanPollTimer){
    clearTimeout(scanPollTimer);
    scanPollTimer=null;
  }
}

async function pollScan(){
  try{
    const j=await fetch('/wifiScan',{cache:'no-store'}).then(r=>r.json());
    renderScanOptions(j);
    if(j.status==='running'){
      scanPollTimer=setTimeout(pollScan,700);
    }else{
      stopScanPoll();
    }
  }catch(e){
    stopScanPoll();
  }
}

async function scanWiFi(){
  stopScanPoll();
  try{
    const j=await fetch('/wifiScan?start=1',{cache:'no-store'}).then(r=>r.json());
    renderScanOptions(j);
    if(j.status==='running') scanPollTimer=setTimeout(pollScan,700);
  }catch(e){}
}

async function saveWiFi(){
  const picked=$('sta_scan').value.trim();
  const typed=$('sta_ssid').value.trim();
  const ssid=typed||picked;
  if(!ssid){
    alert('請先選擇或輸入 SSID');
    return;
  }
  const pass=$('sta_pass').value;
  await fetch(`/wifiCfg?stae=1&ssid=${encodeURIComponent(ssid)}&pass=${encodeURIComponent(pass)}`);
  $('sta_pass').value='';
  $('sta_ssid').dataset.dirty='';
  refreshStatus();
}

async function disableWiFi(){
  await fetch('/wifiCfg?clear=1');
  $('sta_pass').value='';
  refreshStatus();
}

$('sta_scan').addEventListener('change',()=>{ if($('sta_scan').value) $('sta_ssid').value=''; });
$('sta_ssid').addEventListener('input',()=>{ $('sta_ssid').dataset.dirty='1'; });
setInterval(refreshStatus, 2000);
refreshStatus();
</script>
</body>
</html>
)APUI";

static const char MOBILE_HOME_PAGE[] PROGMEM = R"MHOME(
<!doctype html><html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>ReceiptBot Mobile</title>
<style>
body{margin:0;background:#f4f5f2;color:#151515;font-family:system-ui,-apple-system,"Segoe UI",sans-serif}
.wrap{padding:12px 12px 28px;max-width:720px;margin:0 auto}
.nav{position:sticky;top:0;z-index:2;background:#f4f5f2;padding:10px 0 8px;display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:8px}
a.btn,button{display:block;text-align:center;text-decoration:none;border:1px solid #9ca3af;border-radius:14px;background:#fff;color:#111;padding:13px 10px;font-size:17px;font-weight:700;box-sizing:border-box;min-height:48px}
button{width:100%;touch-action:manipulation}
.primary{background:#0f766e!important;color:#fff!important;border-color:#0f766e!important}
.danger{background:#fee2e2!important;color:#991b1b!important;border-color:#fecaca!important}
.card{background:#fff;border:1px solid #ddd;border-radius:18px;padding:14px;margin:12px 0;box-shadow:0 1px 0 rgba(0,0,0,.03)}
.title{font-size:22px;font-weight:800;margin:0 0 4px}.small{font-size:13px;color:#666}.big{font-size:18px;font-weight:800;line-height:1.35}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px}.box{border:1px solid #ddd;background:#fafafa;border-radius:14px;padding:12px;min-height:52px}
.label{font-size:12px;color:#666;margin-bottom:4px}.value{font-size:19px;font-weight:800}.mono{font-variant-numeric:tabular-nums}
@media(max-width:520px){.wrap{padding:10px}.nav{grid-template-columns:1fr}.grid{grid-template-columns:1fr}}
</style></head><body><div class='wrap'>
<div class='nav'><a class='btn primary' href='/m/count'>計數 / 輸出</a><a class='btn' href='/m/params'>參數</a><a class='btn' href='/m/vision'>即時影像</a><a class='btn' href='/full'>完整版</a></div>
<div class='card'><div class='title'>ReceiptBot 手機 Lite</div><div id='ver' class='small'>-</div><div class='small'>不載影像、不載 ROI，只保留手機現場需要的控制。</div></div>
<div class='card'><div class='label'>動作狀態</div><div id='act' class='big'>讀取中...</div><div id='cd' class='small mono' style='margin-top:8px'>倒數：-</div></div>
<div class='grid'>
  <div class='box'><div class='label'>模式</div><div id='mode' class='value'>-</div></div>
  <div class='box'><div class='label'>畫面</div><div id='state' class='value'>-</div></div>
  <div class='box'><div class='label'>total</div><div id='total' class='value mono'>-</div></div>
  <div class='box'><div class='label'>A / B</div><div id='ab' class='value mono'>-</div></div>
</div>
<div class='card'><button id='runBtn' class='primary' onclick='toggleRun()'>開始偵測</button></div>
</div><script>
const $=id=>document.getElementById(id);let running=false,busy=false;
function cd(kind,ms){ms=Number(ms||0);return ms>0?`${kind||'倒數'}：${ms}ms / ${(ms/1000).toFixed(1)}秒`:'倒數：無'}
async function refresh(){try{const j=await fetch('/stateFast',{cache:'no-store'}).then(r=>r.json());running=!!j.enabled;$('ver').textContent=j.version||'-';$('act').textContent=j.actionStatus||'-';$('cd').textContent=cd(j.actionCountdownKind,j.actionCountdownMs);$('mode').textContent=`${j.mode||'-'} / ${j.enabled?'RUN':'STOP'}`;$('state').textContent=j.state||'-';$('total').textContent=j.totalCount??'-';$('ab').textContent=`${j.ticketCount??'-'} / ${j.cashCount??'-'}`;$('runBtn').textContent=running?'停止偵測':'開始偵測';$('runBtn').className=running?'danger':'primary'}catch(e){}}
async function toggleRun(){if(busy)return;busy=true;try{await fetch(running?'/stop':'/start',{cache:'no-store'});await refresh()}finally{busy=false}}
setInterval(refresh,1500);refresh();
</script></body></html>
)MHOME";

static const char MOBILE_COUNT_PAGE[] PROGMEM = R"MCOUNT(
<!doctype html><html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>ReceiptBot Count</title>
<style>
body{margin:0;background:#f4f5f2;color:#151515;font-family:system-ui,-apple-system,"Segoe UI",sans-serif}
.wrap{padding:12px 12px 30px;max-width:760px;margin:0 auto}.nav{position:sticky;top:0;z-index:2;background:#f4f5f2;padding:10px 0 8px;display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:8px}
a.btn,button{display:block;text-align:center;text-decoration:none;border:1px solid #9ca3af;border-radius:14px;background:#fff;color:#111;padding:13px 10px;font-size:17px;font-weight:700;box-sizing:border-box;min-height:48px}button{width:100%;touch-action:manipulation}.primary{background:#0f766e!important;color:#fff!important;border-color:#0f766e!important}.danger{background:#fee2e2!important;color:#991b1b!important;border-color:#fecaca!important}.warn{background:#fff7ed!important;color:#9a3412!important;border-color:#fed7aa!important}
.card{background:#fff;border:1px solid #ddd;border-radius:18px;padding:14px;margin:12px 0}.title{font-size:22px;font-weight:800;margin:0}.small{font-size:13px;color:#666}.row{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:10px}.full{grid-column:1/-1}
label{display:block;font-size:13px;color:#666;margin:0 0 4px}input{width:100%;font-size:18px;padding:12px;border:1px solid #ccc;border-radius:13px;box-sizing:border-box;background:#fff}input[disabled]{background:#f8fafc;color:#111}
.toolbar{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:10px}.mono{font-variant-numeric:tabular-nums}
@media(max-width:520px){.wrap{padding:10px}.nav,.row,.toolbar{grid-template-columns:1fr}}
</style></head><body><div class='wrap'>
<div class='nav'><a class='btn primary' href='/m/count'>計數 / 輸出</a><a class='btn' href='/m/params'>參數</a><a class='btn' href='/m/vision'>即時影像</a><a class='btn' href='/m'>首頁</a></div>
<div class='card'><div class='title'>計數 / 輸出</div><div id='ver' class='small'>-</div><div class='toolbar'><button id='runBtn' class='primary' onclick='toggleRun()'>開始偵測</button><button onclick='refresh()'>刷新</button></div></div>
<div class='card'><label>動作狀態（目前為什麼打 / 不打）</label><input id='act' disabled><label style='margin-top:10px'>倒數（冷卻 / 配對 timeout）</label><input id='cd' disabled></div>
<div class='card'><div class='row'>
  <div><label>COUNT_LIMIT（完成組數上限）</label><input id='limit' type='number' min='0' step='1'></div>
  <div><label>totalCount（已完成組數）</label><input id='tcount' type='number' min='0' step='1'></div>
  <div><label>PAIR_TIMEOUT_AB_MS（A 後等 B 逾時）</label><input id='ptoutab' type='number' min='0' step='500'></div>
  <div><label>PAIR_TIMEOUT_BA_MS（B 後等 A 逾時）</label><input id='ptoutba' type='number' min='0' step='500'></div>
  <div><label>PAIR_RETRY_LIMIT_A（A 重試上限，0=不限）</label><input id='prlimita' type='number' min='0' step='1'></div>
  <div><label>PAIR_RETRY_LIMIT_B（B 重試上限，0=不限）</label><input id='prlimitb' type='number' min='0' step='1'></div>
  <div><label>ticketCount（A / 門票次數）</label><input id='ticket' disabled></div>
  <div><label>cashCount（B / 現金次數）</label><input id='cash' disabled></div>
</div><div class='toolbar'><button class='primary' onclick='saveCount()'>儲存本頁設定</button><button class='warn' onclick='resetCounter()'>重置計數</button><button id='clearErr' class='danger' onclick='clearErr()'>清除配對錯誤</button></div></div>
<div class='card'><div class='small'>進階狀態：平常看「動作狀態」即可。</div><div class='row'><div><label>pairWait</label><input id='wflag' disabled></div><div><label>pairRetryCount</label><input id='pretry' disabled></div><div><label>pairRetryDir</label><input id='pretrydir' disabled></div><div><label>pairErrorDir</label><input id='perrdir' disabled></div></div></div>
</div><script>
const $=id=>document.getElementById(id);let running=false,busy=false,dirty=false;
['limit','tcount','ptoutab','ptoutba','prlimita','prlimitb'].forEach(id=>setTimeout(()=>$(id).addEventListener('input',()=>dirty=true),0));
function cd(kind,ms){ms=Number(ms||0);return ms>0?`${kind||'倒數'}：${ms}ms / ${(ms/1000).toFixed(1)}秒`:'無'}
function wait(v){return v==='AB'?'等待 A→B':(v==='BA'?'等待 B→A':'無')}function dir(v){return v==='A'?'A':(v==='B'?'B':'無')}
function setIfClean(id,v){if(!dirty)$(id).value=v??0}
async function refresh(){try{const j=await fetch('/stateFast',{cache:'no-store'}).then(r=>r.json());running=!!j.enabled;$('ver').textContent=j.version||'-';$('act').value=j.actionStatus||'-';$('cd').value=cd(j.actionCountdownKind,j.actionCountdownMs);setIfClean('limit',j.COUNT_LIMIT);setIfClean('tcount',j.totalCount);setIfClean('ptoutab',j.PAIR_TIMEOUT_AB_MS);setIfClean('ptoutba',j.PAIR_TIMEOUT_BA_MS);setIfClean('prlimita',j.PAIR_RETRY_LIMIT_A);setIfClean('prlimitb',j.PAIR_RETRY_LIMIT_B);$('ticket').value=j.ticketCount??0;$('cash').value=j.cashCount??0;$('wflag').value=wait(j.pairWaitDir);$('pretry').value=j.pairRetryCount??0;$('pretrydir').value=dir(j.pairRetryDir);$('perrdir').value=dir(j.pairErrorDir);$('clearErr').disabled=!(j.pairErrorActive||j.pairErrorDir!=='NO');$('runBtn').textContent=running?'停止偵測':'開始偵測';$('runBtn').className=running?'danger':'primary'}catch(e){}}
async function toggleRun(){if(busy)return;busy=true;try{await fetch(running?'/stop':'/start',{cache:'no-store'});dirty=false;await refresh()}finally{busy=false}}
async function saveCount(){const q=`limit=${$('limit').value}&tcount=${$('tcount').value}&ptout_ab=${$('ptoutab').value}&ptout_ba=${$('ptoutba').value}&prlimit_a=${$('prlimita').value}&prlimit_b=${$('prlimitb').value}`;await fetch('/set?'+q,{cache:'no-store'});dirty=false;refresh()}
async function resetCounter(){if(!confirm('確定重置計數？'))return;await fetch('/resetCounter',{cache:'no-store'});dirty=false;refresh()}
async function clearErr(){await fetch('/clearPairError',{cache:'no-store'});refresh()}
setInterval(()=>{if(!dirty)refresh()},1500);refresh();
</script></body></html>
)MCOUNT";

static const char MOBILE_PARAMS_PAGE[] PROGMEM = R"MPARAMS(
<!doctype html><html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>ReceiptBot Params</title>
<style>
body{margin:0;background:#f4f5f2;color:#151515;font-family:system-ui,-apple-system,"Segoe UI",sans-serif}
.wrap{padding:12px 12px 30px;max-width:760px;margin:0 auto}.nav{position:sticky;top:0;z-index:2;background:#f4f5f2;padding:10px 0 8px;display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:8px}
a.btn,button{display:block;text-align:center;text-decoration:none;border:1px solid #9ca3af;border-radius:14px;background:#fff;color:#111;padding:13px 10px;font-size:17px;font-weight:700;box-sizing:border-box;min-height:48px}button{width:100%;touch-action:manipulation}.primary{background:#0f766e!important;color:#fff!important;border-color:#0f766e!important}.warn{background:#fff7ed!important;color:#9a3412!important;border-color:#fed7aa!important}.danger{background:#fee2e2!important;color:#991b1b!important;border-color:#fecaca!important}
.card{background:#fff;border:1px solid #ddd;border-radius:18px;padding:14px;margin:12px 0}.title{font-size:22px;font-weight:800;margin:0}.small{font-size:13px;color:#666}.row{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:10px}.toolbar{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:10px}
label{display:block;font-size:13px;color:#666;margin:0 0 4px}input{width:100%;font-size:18px;padding:12px;border:1px solid #ccc;border-radius:13px;box-sizing:border-box;background:#fff}input[disabled]{background:#f8fafc;color:#111}
@media(max-width:520px){.wrap{padding:10px}.nav,.row,.toolbar{grid-template-columns:1fr}}
</style></head><body><div class='wrap'>
<div class='nav'><a class='btn' href='/m/count'>計數 / 輸出</a><a class='btn primary' href='/m/params'>參數</a><a class='btn' href='/m/vision'>即時影像</a><a class='btn' href='/m'>首頁</a></div>
<div class='card'><div class='title'>參數</div><div id='ver' class='small'>-</div><div class='small'>此頁只改輸出與判斷參數，不載影像。</div></div>
<div class='card'><div class='row'>
  <div><label>HIT_NEED</label><input id='hit' type='number' min='1' max='20'></div>
  <div><label>COOLDOWN_MS</label><input id='cool' type='number' min='0' max='20000'></div>
  <div><label>PRESS_MS（顯示值 / 自動總長）</label><input id='press' disabled></div>
  <div><label>LOOP_DELAY_MS</label><input id='loop' type='number' min='20' max='500'></div>
  <div><label>A 峰值力道%（GPIO39 / 右鍵）</label><input id='forcea' type='number' min='10' max='100'></div>
  <div><label>A 上升時間 ms</label><input id='risea' type='number' min='0'></div>
  <div><label>A 峰值停留 ms</label><input id='holda' type='number' min='0'></div>
  <div><label>A 下降時間 ms</label><input id='falla' type='number' min='0'></div>
  <div><label>B 峰值力道%（GPIO40 / 左鍵）</label><input id='forceb' type='number' min='10' max='100'></div>
  <div><label>B 上升時間 ms</label><input id='riseb' type='number' min='0'></div>
  <div><label>B 峰值停留 ms</label><input id='holdb' type='number' min='0'></div>
  <div><label>B 下降時間 ms</label><input id='fallb' type='number' min='0'></div>
  <div><label>A 實際按壓時間 ms</label><input id='effectivepressa' disabled></div>
  <div><label>B 實際按壓時間 ms</label><input id='effectivepressb' disabled></div>
</div><div class='toolbar'><button class='primary' onclick='saveParams()'>儲存本頁參數</button><button class='warn' onclick='applyRecommended()'>套用建議參數</button><button onclick='pulseA()'>Pulse A</button><button onclick='pulseB()'>Pulse B</button><button onclick='relayPol()'>繼電器極性</button><button class='danger' onclick='resetDefaults()'>回復預設</button></div></div>
</div><script>
const $=id=>document.getElementById(id);let dirty=false;const ids=['hit','cool','loop','forcea','forceb','risea','riseb','holda','holdb','falla','fallb'];ids.forEach(id=>setTimeout(()=>$(id).addEventListener('input',()=>dirty=true),0));
function setIfClean(id,v){if(!dirty)$(id).value=v??0}
async function refresh(){try{const j=await fetch('/stateFast',{cache:'no-store'}).then(r=>r.json());$('ver').textContent=j.version||'-';setIfClean('hit',j.HIT_NEED);setIfClean('cool',j.COOLDOWN_MS);setIfClean('loop',j.LOOP_DELAY_MS);setIfClean('forcea',j.RELAY_STRENGTH_PCT_A);setIfClean('forceb',j.RELAY_STRENGTH_PCT_B);setIfClean('risea',j.RELAY_RISE_MS_A);setIfClean('riseb',j.RELAY_RISE_MS_B);setIfClean('holda',j.RELAY_HOLD_MS_A);setIfClean('holdb',j.RELAY_HOLD_MS_B);setIfClean('falla',j.RELAY_FALL_MS_A);setIfClean('fallb',j.RELAY_FALL_MS_B);$('press').value=j.PRESS_MS??0;$('effectivepressa').value=j.EFFECTIVE_PRESS_MS_A??0;$('effectivepressb').value=j.EFFECTIVE_PRESS_MS_B??0}catch(e){}}
async function saveParams(){const q=`hit=${$('hit').value}&cool=${$('cool').value}&loop=${$('loop').value}&forcea=${$('forcea').value}&forceb=${$('forceb').value}&risea=${$('risea').value}&riseb=${$('riseb').value}&holda=${$('holda').value}&holdb=${$('holdb').value}&falla=${$('falla').value}&fallb=${$('fallb').value}`;await fetch('/set?'+q,{cache:'no-store'});dirty=false;refresh()}
async function applyRecommended(){$('hit').value=2;$('cool').value=3000;$('loop').value=60;$('forcea').value=60;$('forceb').value=60;$('risea').value=1000;$('riseb').value=1000;$('holda').value=200;$('holdb').value=200;$('falla').value=200;$('fallb').value=1000;dirty=true;await saveParams()}
async function pulseA(){await fetch('/pulseA',{cache:'no-store'});refresh()}async function pulseB(){await fetch('/pulseB',{cache:'no-store'});refresh()}async function relayPol(){await fetch('/relayPol',{cache:'no-store'});refresh()}async function resetDefaults(){if(!confirm('確定回復預設？'))return;await fetch('/resetNVS',{cache:'no-store'});setTimeout(()=>location.reload(),700)}
setInterval(()=>{if(!dirty)refresh()},2400);refresh();
</script></body></html>
)MPARAMS";

static const char MOBILE_VISION_PAGE_OLD_UNUSED[] PROGMEM = R"MVISION(
<!doctype html><html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>ReceiptBot Vision</title>
<style>
body{margin:0;background:#f4f5f2;color:#151515;font-family:system-ui,-apple-system,"Segoe UI",sans-serif}
.wrap{padding:12px 12px 30px;max-width:760px;margin:0 auto}.nav{position:sticky;top:0;z-index:3;background:#f4f5f2;padding:10px 0 8px;display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:8px}
a.btn,button{display:block;text-align:center;text-decoration:none;border:1px solid #9ca3af;border-radius:14px;background:#fff;color:#111;padding:13px 8px;font-size:16px;font-weight:800;box-sizing:border-box;min-height:48px}button{width:100%;touch-action:manipulation}.primary,.active{background:#0f766e!important;color:#fff!important;border-color:#0f766e!important}.blue{background:#e8f0fe!important;color:#174ea6!important;border-color:#4285f4!important}.red{background:#fee2e2!important;color:#991b1b!important;border-color:#fecaca!important}.yellow{background:#fff7cc!important;color:#7a4b00!important;border-color:#facc15!important}
.card{background:#fff;border:1px solid #ddd;border-radius:18px;padding:14px;margin:12px 0}.title{font-size:22px;font-weight:900;margin:0}.small{font-size:13px;color:#666;line-height:1.35}.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:10px}.box{border:1px solid #ddd;background:#fafafa;border-radius:14px;padding:10px;min-height:48px;overflow:hidden}.label{font-size:12px;color:#666}.value{font-size:15px;font-weight:800;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;font-variant-numeric:tabular-nums}.toolbar{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:10px}.four{grid-template-columns:1fr 1fr 1fr 1fr}.wide{grid-column:1/-1}
#view{position:relative;border:1px solid #cbd5e1;background:#f8fafc;border-radius:16px;min-height:260px;display:flex;align-items:center;justify-content:center;overflow:hidden}#shot{display:none;width:100%;height:auto;max-height:70vh;object-fit:contain}#ph{position:absolute;color:#64748b;font-size:18px;text-align:center;padding:16px}.status{position:sticky;top:58px;z-index:2;border-color:#b7d4c7;background:#edf7f1}.warnline{color:#9a3412;font-weight:800}
@media(max-width:560px){.wrap{padding:10px}.nav,.grid,.toolbar,.four{grid-template-columns:1fr}#view{min-height:230px}a.btn,button{font-size:17px}}
</style></head><body><div class='wrap'>
<div class='nav'><a class='btn' href='/m/count'>計數 / 輸出</a><a class='btn' href='/m/params'>參數</a><a class='btn primary' href='/m/vision'>影像 / 對位</a><a class='btn' href='/m'>首頁</a></div>
<div class='card status'><div class='title'>影像 / 對位</div><div id='ver' class='small'>-</div><div id='msg' class='small warnline'>尚未取圖，按「拍一張」或開啟預覽。</div></div>
<div class='card'><div class='grid'>
  <div class='box'><div class='label'>MODE</div><div id='mode' class='value'>-</div></div>
  <div class='box'><div class='label'>STATE / FPS / CD</div><div id='state' class='value'>-</div></div>
  <div class='box wide'><div class='label'>動作狀態</div><div id='act' class='value'>-</div></div>
  <div class='box'><div class='label'>配對錯誤</div><div id='err' class='value'>-</div></div>
  <div class='box'><div class='label'>SCENE</div><div id='scene' class='value'>-</div></div>
  <div class='box'><div class='label'>NET</div><div id='net' class='value'>-</div></div>
  <div class='box'><div class='label'>A</div><div id='a' class='value'>-</div></div>
  <div class='box'><div class='label'>B</div><div id='b' class='value'>-</div></div>
</div></div>
<div class='card'><div class='toolbar'>
  <button id='liveBtn' onclick='toggleLive()'>即時影像 OFF</button>
  <button id='alignBtn' onclick='toggleAlign()'>對位預覽 OFF</button>
  <button onclick='snapOnce()'>拍一張</button>
  <button id='runBtn' class='primary' onclick='toggleDetect()'>開始偵測</button>
  <button id='focusBtn' onclick='toggleFocus()'>對焦模式</button>
  <button id='aeBtn' onclick='toggleAE()'>曝光鎖定</button>
  <button id='autoBtn' class='yellow' onclick='toggleAutoLock()'>自動鎖定</button>
  <button class='yellow' onclick='relock()'>手動重置鎖定</button>
  <button class='red' onclick='learnTicket()'>學習門票模板</button>
  <button class='blue' onclick='learnCash()'>學習現金模板</button>
  <button onclick='clearTemplates()'>清除模板</button>
</div><div class='small' style='margin-top:10px'>手機建議先用「拍一張」確認畫面，再開「對位預覽」。即時影像會先停止偵測，避免邊偵測邊搶相機。</div></div>
<div class='card'><div id='view'><img id='shot' alt='preview'><div id='ph'>尚未取得影像</div></div></div>
<div class='card'><div class='title'>解析度 / 旋轉</div>
  <div class='toolbar four'><button id='res0' onclick='setRes(0)'>160</button><button id='res1' onclick='setRes(1)'>320</button><button id='res2' onclick='setRes(2)'>640</button><button id='res3' onclick='setRes(3)'>800</button></div>
  <div class='toolbar four'><button id='rot0' onclick='setRotate(0)'>正常</button><button id='rot1' onclick='setRotate(1)'>左旋 90</button><button id='rot2' onclick='setRotate(2)'>右旋 90</button><button id='rot3' onclick='setRotate(3)'>180</button></div>
</div>
</div><script>
const $=id=>document.getElementById(id);let live=false,align=false,running=false,busy=false,frameTimer=null,activeRes=-1,activeRot=-1;
function msg(t){$('msg').textContent=t||''}function n(v,d=3){return Number(v||0).toFixed(d)}function cd(k,ms){ms=Number(ms||0);return ms>0?`${k||'倒數'} ${ms}ms`:'CD 0ms'}function dir(v){return(v&&v!=='NO')?v:'無'}
function on(id,v){const e=$(id);if(e)e.classList.toggle('active',!!v)}function cls(id,v){const e=$(id);if(e)e.className=v||''}
function paintGroup(prefix,count,idx){for(let i=0;i<count;i++)on(prefix+i,i===Number(idx))}
function applyState(j){running=!!j.enabled;$('ver').textContent=j.version||'-';$('mode').textContent=`${j.mode||'-'} / ${running?'RUN':'STOP'}`;$('state').textContent=`${j.state||'-'} / FPS ${j.FPS??'-'} / ${cd(j.actionCountdownKind,j.actionCountdownMs)}`;$('act').textContent=j.actionStatus||'-';$('err').textContent=dir(j.pairErrorDir);$('scene').textContent=`G:${n(j.refGreen)} B:${n(j.boxGreen)} D:${n(j.sceneDelta)}`;$('net').textContent=`AP ${j.apIp||'-'} / STA ${j.staIp||'-'}`;$('a').textContent=`sh:${j.stableA?1:0} ink:${n(j.inkA)} sc:${n(j.scoreA)}`;$('b').textContent=`sh:${j.stableB?1:0} band:${n(j.bandB)} sc:${n(j.scoreB)}`;$('runBtn').textContent=running?'停止偵測':'開始偵測';cls('runBtn',running?'red':'primary');$('focusBtn').textContent=j.focusMode?'對焦模式 [ON]':'對焦模式 [OFF]';on('focusBtn',j.focusMode);$('aeBtn').textContent=j.lockAE?'曝光鎖定 [ON]':'曝光鎖定 [OFF]';cls('aeBtn',j.lockAE?'red':'');$('autoBtn').textContent=j.autoLock?'自動鎖定 [ON]':'自動鎖定 [OFF]';cls('autoBtn',j.autoLock?'yellow active':'yellow');paintGroup('res',4,j.resMode);paintGroup('rot',4,j.rotateMode);activeRes=Number(j.resMode);activeRot=Number(j.rotateMode)}
async function refresh(){try{applyState(await fetch('/stateFast',{cache:'no-store'}).then(r=>r.json()))}catch(e){msg('狀態讀取失敗：手機可能連不到板子')}}
function showImg(show,text){$('shot').style.display=show?'block':'none';$('ph').style.display=show?'none':'block';if(text)$('ph').textContent=text}
function clearFrame(){if(frameTimer){clearTimeout(frameTimer);frameTimer=null}}
function armFrame(){clearFrame();if(live||align)frameTimer=setTimeout(loadFrame,live?650:1200)}
function loadFrame(){if(!live&&!align)return;msg(live?'即時影像取圖中...':'對位預覽取圖中...');$('shot').src='/jpg?fresh=1&t='+Date.now()}
$('shot').onload=()=>{showImg(true);msg(live?'即時影像 ON':'對位預覽 ON');armFrame()}
$('shot').onerror=()=>{showImg(false,'取圖失敗，2 秒後重試');msg('取圖失敗：如果一直失敗，先關閉預覽再拍一張');clearFrame();if(live||align)frameTimer=setTimeout(loadFrame,2000)}
async function stopPreviewMode(){try{await fetch('/previewmode?on=0',{cache:'no-store'})}catch(e){}}
async function startLive(){if(busy)return;busy=true;try{if(align)await stopAlign(false);if(running){await fetch('/stop');running=false}await fetch('/previewmode?on=1',{cache:'no-store'});live=true;align=false;$('liveBtn').textContent='即時影像 ON';cls('liveBtn','active');$('alignBtn').textContent='對位預覽 OFF';cls('alignBtn','');loadFrame();refresh()}finally{busy=false}}
async function stopLive(restore=true){live=false;clearFrame();$('liveBtn').textContent='即時影像 OFF';cls('liveBtn','');if(restore)await stopPreviewMode();msg('即時影像已關閉')}
async function startAlign(){if(busy)return;busy=true;try{if(live)await stopLive(false);await stopPreviewMode();align=true;live=false;$('alignBtn').textContent='對位預覽 ON';cls('alignBtn','active');$('liveBtn').textContent='即時影像 OFF';cls('liveBtn','');loadFrame();refresh()}finally{busy=false}}
async function stopAlign(restore=true){align=false;clearFrame();$('alignBtn').textContent='對位預覽 OFF';cls('alignBtn','');if(restore)await stopPreviewMode();msg('對位預覽已關閉')}
async function toggleLive(){live?await stopLive():await startLive()}async function toggleAlign(){align?await stopAlign():await startAlign()}
async function snapOnce(){if(busy)return;busy=true;try{if(live)await stopLive(false);if(align)await stopAlign(false);await stopPreviewMode();showImg(false,'正在拍一張...');msg('正在拍一張...');$('shot').src='/jpg?fresh=1&t='+Date.now();refresh()}finally{busy=false}}
async function toggleDetect(){if(busy)return;busy=true;try{if(!running){if(live)await stopLive(false);if(align)await stopAlign(false);await stopPreviewMode()}await fetch(running?'/stop':'/start',{cache:'no-store'});await refresh()}finally{busy=false}}
async function call(url,afterShot=false){await fetch(url,{cache:'no-store'});await refresh();if(afterShot)await snapOnce()}
async function toggleFocus(){await call('/focusmode',true)}async function toggleAE(){await call('/lockae',true)}async function toggleAutoLock(){await call('/autolocktoggle',false)}async function relock(){await call('/relearnroi',true)}
async function learnTicket(){const t=(await fetch('/learnTicket',{cache:'no-store'}).then(r=>r.text())).trim();msg(t==='LEARN_TICKET_OK'?'門票模板學習完成':'門票模板學習失敗');await refresh();await snapOnce()}
async function learnCash(){const t=(await fetch('/learnCash',{cache:'no-store'}).then(r=>r.text())).trim();msg(t==='LEARN_CASH_OK'?'現金模板學習完成':'現金模板學習失敗');await refresh();await snapOnce()}
async function clearTemplates(){if(!confirm('確定清除已學習模板？'))return;await call('/clearTemplates',true)}
async function setRotate(m){if(live)await stopLive(false);if(align)await stopAlign(false);await stopPreviewMode();paintGroup('rot',4,m);await call('/rotate?mode='+m,true)}
async function setRes(m){if(live)await stopLive(false);if(align)await stopAlign(false);await stopPreviewMode();paintGroup('res',4,m);msg('解析度切換中...');await fetch('/setres?mode='+m,{cache:'no-store'});setTimeout(()=>{refresh();snapOnce()},800)}
window.addEventListener('pagehide',()=>{clearFrame();if(live||align)fetch('/previewmode?on=0',{cache:'no-store',keepalive:true}).catch(()=>{})})
setInterval(refresh,1500);refresh();
</script></body></html>
)MVISION";

static const char MOBILE_VISION_PAGE[] PROGMEM = R"MVISION(
<!doctype html><html><head><meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>ReceiptBot Live</title>
<style>
body{margin:0;background:#f4f5f2;color:#151515;font-family:system-ui,-apple-system,"Segoe UI",sans-serif}
.wrap{padding:12px 12px 30px;max-width:760px;margin:0 auto}.nav{position:sticky;top:0;z-index:3;background:#f4f5f2;padding:10px 0 8px;display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:8px}
a.btn,button{display:block;text-align:center;text-decoration:none;border:1px solid #9ca3af;border-radius:14px;background:#fff;color:#111;padding:13px 8px;font-size:16px;font-weight:800;box-sizing:border-box;min-height:48px}button{width:100%;touch-action:manipulation}.primary,.active{background:#0f766e!important;color:#fff!important;border-color:#0f766e!important}.danger{background:#fee2e2!important;color:#991b1b!important;border-color:#fecaca!important}
.card{background:#fff;border:1px solid #ddd;border-radius:18px;padding:14px;margin:12px 0}.title{font-size:22px;font-weight:900;margin:0}.small{font-size:13px;color:#666;line-height:1.45}.toolbar{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:10px}
#view{position:relative;border:1px solid #cbd5e1;background:#f8fafc;border-radius:16px;min-height:280px;display:flex;align-items:center;justify-content:center;overflow:hidden}#shot{display:none;width:100%;height:auto;max-height:72vh;object-fit:contain}#ph{position:absolute;color:#64748b;font-size:18px;text-align:center;padding:16px}.status{position:sticky;top:58px;z-index:2;border-color:#b7d4c7;background:#edf7f1}.warn{color:#9a3412;font-weight:800}
@media(max-width:560px){.wrap{padding:10px}.nav,.toolbar{grid-template-columns:1fr}#view{min-height:240px}a.btn,button{font-size:17px}}
</style></head><body><div class='wrap'>
<div class='nav'><a class='btn' href='/m/count'>計數 / 輸出</a><a class='btn' href='/m/params'>參數</a><a class='btn primary' href='/m/vision'>即時影像</a><a class='btn' href='/m'>首頁</a></div>
<div class='card status'><div class='title'>即時影像</div><div id='ver' class='small'>-</div><div id='msg' class='small warn'>尚未開啟影像。</div></div>
<div class='card'><div class='toolbar'><button id='liveBtn' class='primary' onclick='toggleLive()'>開啟即時影像</button><a class='btn' href='/full'>完整版調整 AB 框</a></div><div class='small' style='margin-top:10px'>此頁只看影像，不做 AB 框拖曳、解析度、旋轉、模板學習。需要對位時請進完整版。開啟即時影像會暫停偵測，避免相機資源互搶。</div></div>
<div class='card'><div id='view'><img id='shot' alt='live'><div id='ph'>尚未取得影像</div></div></div>
</div><script>
const $=id=>document.getElementById(id);let live=false,running=false,busy=false,timer=null,frameWatchdog=null,frameCount=0,lastFrameAt=0,avgFrameMs=0;const MIN_FRAME_GAP_MS=80;const FRAME_TIMEOUT_MS=5500;
function msg(t){$('msg').textContent=t||''}
function clearTimer(){if(timer){clearTimeout(timer);timer=null}if(frameWatchdog){clearTimeout(frameWatchdog);frameWatchdog=null}}
function showImg(show,text){$('shot').style.display=show?'block':'none';$('ph').style.display=show?'none':'block';if(text)$('ph').textContent=text}
async function refresh(){try{const j=await fetch('/stateFast',{cache:'no-store'}).then(r=>r.json());running=!!j.enabled;$('ver').textContent=`${j.version||'-'} / ${j.mode||'-'} / ${running?'RUN':'STOP'} / FPS ${j.FPS??'-'}`}catch(e){msg('狀態讀取失敗：手機可能連不到板子')}}
function loadFrame(){if(!live)return;msg('即時影像取圖中...');$('shot').src='/jpg?t='+Date.now();if(frameWatchdog)clearTimeout(frameWatchdog);frameWatchdog=setTimeout(()=>{if(!live)return;$('shot').removeAttribute('src');showImg(false,'影像逾時，重新連線中...');msg('影像逾時：已中斷本張請求並重連');arm()},FRAME_TIMEOUT_MS)}
function arm(){clearTimer();if(live)timer=setTimeout(loadFrame,MIN_FRAME_GAP_MS)}
$('shot').onload=()=>{if(frameWatchdog){clearTimeout(frameWatchdog);frameWatchdog=null}const now=performance.now();if(lastFrameAt>0){const dt=now-lastFrameAt;avgFrameMs=avgFrameMs?avgFrameMs*0.8+dt*0.2:dt}lastFrameAt=now;frameCount++;showImg(true);if(frameCount%4===0){const fps=avgFrameMs>0?(1000/avgFrameMs).toFixed(1):'-';msg(`極速即時影像 ON / ${fps} fps`)}else if(frameCount===1){msg('極速即時影像 ON')}arm()}
$('shot').onerror=()=>{if(frameWatchdog){clearTimeout(frameWatchdog);frameWatchdog=null}showImg(false,'取圖失敗，1 秒後重試');msg('取圖失敗：自動重連中');clearTimer();if(live)timer=setTimeout(loadFrame,1000)}
async function stopPreviewMode(){try{await fetch('/previewmode?on=0',{cache:'no-store'})}catch(e){}}
async function startLive(){if(busy)return;busy=true;try{if(running){await fetch('/stop',{cache:'no-store'});running=false}await stopPreviewMode();live=true;frameCount=0;lastFrameAt=0;avgFrameMs=0;$('liveBtn').textContent='關閉即時影像';$('liveBtn').className='danger';showImg(false,'影像連線中...');loadFrame();refresh()}finally{busy=false}}
async function stopLive(){if(busy)return;busy=true;try{live=false;clearTimer();$('shot').removeAttribute('src');showImg(false,'即時影像已關閉');$('liveBtn').textContent='開啟即時影像';$('liveBtn').className='primary';await stopPreviewMode();msg('即時影像已關閉');refresh()}finally{busy=false}}
async function toggleLive(){live?await stopLive():await startLive()}
window.addEventListener('pagehide',()=>{clearTimer();if(live)fetch('/previewmode?on=0',{cache:'no-store',keepalive:true}).catch(()=>{})})
setInterval(()=>{if(!live)refresh()},2500);setInterval(()=>{if(live)refresh()},7000);refresh();
</script></body></html>
)MVISION";

namespace WebUI {

bool isMobileUserAgent(WebServer& server) {
  String ua = server.header("User-Agent");
  ua.toLowerCase();
  return ua.indexOf("mobile") >= 0 || ua.indexOf("android") >= 0 || ua.indexOf("iphone") >= 0 ||
         ua.indexOf("ipad") >= 0;
}

void sendMobilePage(WebServer& server, const char* page) {
  server.sendHeader("Cache-Control", "private, max-age=20");
  server.send_P(200, PSTR("text/html; charset=utf-8"), page);
}

void sendFullPage(WebServer& server) {
  server.sendHeader("Cache-Control", "private, max-age=30");
  server.send_P(200, PSTR("text/html; charset=utf-8"), ROOT_PAGE);
}

void sendRootPage(WebServer& server) {
  if (WebAccess::isSoftApRequest(server)) {
    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "0");
    server.send_P(200, PSTR("text/html; charset=utf-8"), WIFI_ONLY_ROOT_PAGE);
    return;
  }
  if (isMobileUserAgent(server)) {
    sendMobileHomePage(server);
    return;
  }
  sendFullPage(server);
}

void sendMobileHomePage(WebServer& server) {
  sendMobilePage(server, MOBILE_HOME_PAGE);
}

void sendMobileCountPage(WebServer& server) {
  sendMobilePage(server, MOBILE_COUNT_PAGE);
}

void sendMobileParamsPage(WebServer& server) {
  sendMobilePage(server, MOBILE_PARAMS_PAGE);
}

void sendMobileVisionPage(WebServer& server) {
  sendMobilePage(server, MOBILE_VISION_PAGE);
}

}  // namespace WebUI
