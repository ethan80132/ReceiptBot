static const char ROOT_PAGE[] PROGMEM = R"RBUI(﻿<!doctype html>
<html>
<head>
<meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>ReceiptBot S3 Control Panel</title>
<style>
body{font-family:system-ui,-apple-system,"Segoe UI",sans-serif;margin:6px;background:#f5f6f8;color:#111}
.card{border:1px solid #ddd;border-radius:12px;padding:8px;margin:6px 0;background:#fff}
.toolbar{display:flex;flex-wrap:wrap;gap:3px;align-items:flex-start}
button{padding:6px 10px;border-radius:10px;border:1px solid #999;background:#f7f7f7;touch-action:manipulation;-webkit-user-select:none;user-select:none;font-size:13px;line-height:1.05;min-height:34px;white-space:nowrap;flex:0 0 auto}
.btn-active{font-weight:700;color:#fff}
input,select{width:100%;padding:7px 9px;border-radius:8px;border:1px solid #ccc;box-sizing:border-box}
.row{display:grid;grid-template-columns:1fr 1fr;gap:6px}
.scanrow{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:6px;align-items:end}
.small{color:#666;font-size:11px}
.topgrid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:5px;margin-top:6px}
.topcell{padding:5px 7px;border:1px solid #ddd;border-radius:10px;background:#fbfbfb;font-size:11px;line-height:1.22;white-space:pre-wrap;word-break:break-word}
#topError,#topAction{height:30px;max-height:30px;box-sizing:border-box;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;line-height:18px}
.error-active{background:#f8d7da !important;border-color:#f5c2c7 !important;color:#842029 !important;font-weight:700}
.error-idle{background:#fbfbfb;border-color:#ddd;color:#111;font-weight:400}
#topEdgeB{min-height:40px;box-sizing:border-box}
.hintbox{padding:10px 12px;border-radius:10px;background:#eef6ff;border:1px solid #cfe2ff;color:#084298}
.camwrap{position:relative;display:block;width:100%;touch-action:none;border:1px solid #cbd5e1;border-radius:10px;overflow:hidden;background:#eef2f7;min-height:240px}
#shot{width:100%;display:none;background:#eef2f7}
.shotph{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;text-align:center;padding:16px;color:#475569;font-size:14px;background:linear-gradient(180deg,#f8fafc 0%,#eef2f7 100%)}
.roi{position:absolute;border:2px solid red;box-sizing:border-box;touch-action:none;pointer-events:auto;cursor:move;background:rgba(255,255,255,0.01);display:none}
#roiBbox{border-color:#00a8ff}
.handle{position:absolute;width:32px;height:32px;border-radius:50%;background:#fff;border:2px solid currentColor;right:-16px;bottom:-16px;pointer-events:auto}
#roiAbox .handle{color:red}
#roiBbox .handle{color:#00a8ff}
#roiAbox::before{content:'A Ticket';position:absolute;top:-22px;left:-2px;background:red;color:#fff;padding:2px 6px;font-size:12px;font-weight:bold;border-radius:4px 4px 0 0;white-space:nowrap}
#roiBbox::before{content:'B Cash';position:absolute;top:-22px;left:-2px;background:#00a8ff;color:#fff;padding:2px 6px;font-size:12px;font-weight:bold;border-radius:4px 4px 0 0;white-space:nowrap}
.nudge{display:grid;grid-template-columns:repeat(6,1fr);gap:4px}
@media (max-width:980px){
  .topgrid{grid-template-columns:repeat(2,minmax(0,1fr))}
}
@media (max-width:700px){
  .row{grid-template-columns:1fr}
  .scanrow{grid-template-columns:1fr}
  .topgrid{grid-template-columns:1fr 1fr}
  .nudge{grid-template-columns:repeat(3,1fr)}
  button{padding:6px 9px;font-size:12px;min-height:34px}
}
</style>
</head>
<body>
<h2 style='margin:4px 0 2px'>ReceiptBot S3</h2>
<div class='small' id='ver'>-</div>

<div class='card'>
  <b>&#21363;&#26178;&#24433;&#20687; / &#21363;&#26178;&#29376;&#24907;</b>
  <div class='topgrid'>
    <div class='topcell' id='topMode'>MODE: -</div>
    <div class='topcell' id='topState'>STATE: -</div>
    <div class='topcell' id='topError'>配對錯誤：無</div>
    <div class='topcell' id='topAction'>動作：-</div>
    <div class='topcell' id='topRef' style='background:#d1e7dd;border-color:#badbcc;color:#0f5132'>REF: -</div>
    <div class='topcell' id='topNet'>NET: -</div>
    <div class='topcell' id='topFlags'>FLAGS: -</div>
    <div class='topcell' id='topEdgeA'>A: -</div>
    <div class='topcell' id='topEdgeB'>B: -</div>
  </div>
</div>

<div class='card'>
  <div class='toolbar'>
    <button onclick='toggleStream()' id='streamBtn'>&#21363;&#26178;&#24433;&#20687; OFF</button>
    <button onclick='toggleAlignStream()' id='alignBtn'>&#23565;&#20301;&#38928;&#35261; OFF</button>
    <button onclick='snapOnce()'>&#25293;&#19968;&#24373;</button>
    <button id='btnFocus' onclick='toggleFocusMode()'>&#23565;&#28966;&#27169;&#24335; [OFF]</button>
    <button id='btnAELock' onclick='toggleLockAE()'>&#26333;&#20809;&#37782;&#23450; [OFF]</button>
    <button id='btnDetectToggle' onclick='toggleDetect()' style='background:#d1e7dd;color:#0f5132;font-weight:bold;border:2px solid #badbcc'>&#38283;&#22987;&#20597;&#28204; (START)</button>
    <button id='btnAutoLock' onclick='toggleAutoLock()' style='background:#ffc107;color:#000;font-weight:bold;border:2px solid #e0a800'>&#33258;&#21205;&#37782;&#23450; [OFF]</button>
    <button onclick='relearnROI()' style='background:#fff3cd;color:#0f5132;font-weight:bold;border:2px solid #badbcc'>&#8635; &#25163;&#21205;&#37325;&#32622;&#37782;&#23450;</button>
    <button onclick='learnTicket()' style='background:#fce8e6;color:#a50e0e;font-weight:bold;border:2px solid #ea4335'>&#23416;&#32722;&#38272;&#31080;&#27169;&#26495;</button>
    <button onclick='learnCash()' style='background:#e8f0fe;color:#174ea6;font-weight:bold;border:2px solid #4285f4'>&#23416;&#32722;&#29694;&#37329;&#27169;&#26495;</button>
    <button onclick='clearTemplates()' style='background:#f1f3f4;color:#202124;font-weight:bold;border:2px solid #9aa0a6'>&#28165;&#38500;&#27169;&#26495;</button>
  </div>
</div>

<div class='card'>
  <b>&#24433;&#20687;&#21312;</b>
  <div class='camwrap' id='camwrap' style='margin-top:10px'>
    <div id='shotPlaceholder' class='shotph'>&#23578;&#26410;&#21462;&#24471;&#24433;&#20687;</div>
    <img id='shot' alt='' onload='onImgLoad()' onerror='scheduleReconnect()'>
    <div class='roi' id='roiAbox'><div class='handle'></div></div>
    <div class='roi' id='roiBbox'><div class='handle'></div></div>
  </div>
</div>

<input id='roia' type='hidden'>
<input id='roib' type='hidden'>

<div class='card'>
  <b>&#35336;&#25976; / &#36664;&#20986;</b>
  <div class='toolbar' style='margin-top:10px;padding-bottom:10px;border-bottom:1px solid #eee'>
    <button onclick='resetCounter()'>&#37325;&#32622;&#35336;&#25976;</button>
    <button id='clearErrBtn' onclick='clearPairError()'>&#28165;&#38500;&#37197;&#23565;&#37679;&#35492;</button>
  </div>
  <div class='small' style='margin-top:10px;color:#555'>A(39)=&#21491;&#26041;&#21521;&#37749; / &#38272;&#31080;&#35320;&#30332;&#65292;B(40)=&#24038;&#26041;&#21521;&#37749; / &#29694;&#37329;&#35320;&#30332;&#12290;COUNT_LIMIT &#26159;&#20197;&#23436;&#25972;&#19968;&#32068;&#12200;&#38272;&#31080; -&gt; &#29694;&#37329;&#12201;&#23436;&#25104;&#24460;&#30340; totalCount &#28858;&#28310;&#12290;</div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>動作狀態（目前為什麼打 / 不打）</div><input id='actstatus' type='text' disabled></div>
    <div><div class='small'>倒數（冷卻 / 配對 timeout）</div><input id='actcountdown' type='text' disabled></div>
  </div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>COUNT_LIMIT（完成組數上限）</div><input id='limit' type='number' min='0' step='1'></div>
    <div><div class='small'>totalCount（已完成組數）</div><input id='tcount' type='number' min='0' step='1'></div>
  </div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>PAIR_TIMEOUT_AB_MS（A 後等 B 逾時）</div><input id='ptoutab' type='number' min='1000' step='500'></div>
    <div><div class='small'>PAIR_TIMEOUT_BA_MS（B 後等 A 逾時）</div><input id='ptoutba' type='number' min='0' step='500'></div>
  </div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>PAIR_RETRY_LIMIT_A（A 重試上限，0=不限）</div><input id='prlimita' type='number' min='0' step='1'></div>
    <div><div class='small'>PAIR_RETRY_LIMIT_B（B 重試上限，0=不限）</div><input id='prlimitb' type='number' min='0' step='1'></div>
  </div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>ticketCount（A / 門票次數）</div><input id='ticket' type='number' disabled></div>
    <div><div class='small'>cashCount（B / 現金次數）</div><input id='cash' type='number' disabled></div>
  </div>
  <div class='small' style='margin-top:10px;color:#555'>進階狀態：平常看「動作狀態」即可；下面欄位只用來追 timeout / retry 細節。</div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>pairWait（目前正在等哪一邊）</div><input id='wflag' type='text' disabled></div>
    <div><div class='small'>pairRetryCount（本輪已重試次數）</div><input id='pretry' type='text' disabled></div>
    <div><div class='small'>pairRetryDir（目前正在重試哪一邊）</div><input id='pretrydir' type='text' disabled></div>
    <div><div class='small'>pairErrorDir（哪一邊重試超限）</div><input id='perrdir' type='text' disabled></div>
  </div>
  <div class='small' style='margin-top:8px;color:#555'>欄位值說明：&#12300;無&#12301;=目前沒有等待 / 重試 / 錯誤，&#12300;等待 A→B / 等待 B→A&#12301;=正在等另一邊完成配對，&#12300;重試 A / 重試 B&#12301;=timeout 後正在補打上一個動作。</div>
</div>

<div class='card'>
  <b>&#35299;&#26512;&#24230; / &#26059;&#36681;</b>
  <div class='toolbar' style='margin-top:10px'>
    <button id='btnRes0' onclick='setRes(0)'>160</button>
    <button id='btnRes1' onclick='setRes(1)'>320</button>
    <button id='btnRes2' onclick='setRes(2)'>640</button>
    <button id='btnRes3' onclick='setRes(3)'>800</button>
  </div>
  <div class='toolbar' style='margin-top:10px'>
    <button id='btnRot0' onclick='setRotate(0)'>&#27491;&#24120;</button>
    <button id='btnRot1' onclick='setRotate(1)'>&#24038;&#26059; 90</button>
    <button id='btnRot2' onclick='setRotate(2)'>&#21491;&#26059; 90</button>
    <button id='btnRot3' onclick='setRotate(3)'>180</button>
  </div>
</div>

<div class='card'>
  <b>&#21443;&#25976;</b>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>HIT_NEED</div><input id='hit' type='number' min='1' max='20'></div>
    <div><div class='small'>COOLDOWN_MS</div><input id='cool' type='number' min='0' max='20000'></div>
    <div><div class='small'>PRESS_MS (&#39023;&#31034;&#20540; / &#33258;&#21205;&#32317;&#38263;)</div><input id='press' type='number' disabled></div>
    <div><div class='small'>LOOP_DELAY_MS</div><input id='loop' type='number' min='20' max='500'></div>
  </div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>A &#23792;&#20540;&#21147;&#36947;% (GPIO39 / &#21491;&#37749;)</div><input id='forcea' type='number' min='10' max='100'></div>
    <div><div class='small'>A &#19978;&#21319;&#26178;&#38291; ms</div><input id='risea' type='number' min='0'></div>
    <div><div class='small'>A &#23792;&#20540;&#20572;&#30041; ms</div><input id='holda' type='number' min='0'></div>
    <div><div class='small'>A &#19979;&#38477;&#26178;&#38291; ms</div><input id='falla' type='number' min='0'></div>
  </div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>B &#23792;&#20540;&#21147;&#36947;% (GPIO40 / &#24038;&#37749;)</div><input id='forceb' type='number' min='10' max='100'></div>
    <div><div class='small'>B &#19978;&#21319;&#26178;&#38291; ms</div><input id='riseb' type='number' min='0'></div>
    <div><div class='small'>B &#23792;&#20540;&#20572;&#30041; ms</div><input id='holdb' type='number' min='0'></div>
    <div><div class='small'>B &#19979;&#38477;&#26178;&#38291; ms</div><input id='fallb' type='number' min='0'></div>
  </div>
  <div class='row' style='margin-top:10px'>
    <div><div class='small'>A &#23526;&#38555;&#25353;&#22739;&#26178;&#38291; ms</div><input id='effectivepressa' type='number' disabled></div>
    <div><div class='small'>B &#23526;&#38555;&#25353;&#22739;&#26178;&#38291; ms</div><input id='effectivepressb' type='number' disabled></div>
  </div>
  <div class='small' style='margin-top:10px;color:#555'>&#38651;&#30913;&#32218;&#22280;&#36664;&#20986;&#29694;&#22312;&#26159;&#22235;&#27573;&#27874;&#24418;&#65306;0% -&gt; &#19978;&#21319; -&gt; &#23792;&#20540;&#20572;&#30041; -&gt; &#19979;&#38477; -&gt; 0%&#12290;PRESS_MS &#28858;&#33258;&#21205;&#35336;&#31639;&#30340;&#26368;&#22823;&#32317;&#26178;&#38291;&#12290;</div>
  <div class='small' style='margin-top:6px;color:#555'>&#24314;&#35696;&#21443;&#25976;&#65306;LOOP_DELAY_MS=60&#12289;HIT_NEED=2&#12289;COOLDOWN_MS=3000&#12289;A &#23792;&#20540;&#21147;&#36947;=60%&#12289;A &#19978;&#21319;&#26178;&#38291;=1000ms&#12289;A &#23792;&#20540;&#20572;&#30041;=0ms&#12289;A &#19979;&#38477;&#26178;&#38291;=1000ms&#12289;B &#23792;&#20540;&#21147;&#36947;=65%&#12289;B &#19978;&#21319;&#26178;&#38291;=500ms&#12289;B &#23792;&#20540;&#20572;&#30041;=200ms&#12289;B &#19979;&#38477;&#26178;&#38291;=1000ms&#12289;PAIR_RETRY_LIMIT_A/B=0 &#34920;&#31034;&#19981;&#38480;&#27425;&#25976;&#12290;</div>
  <div class='toolbar' style='margin-top:10px'>
    <button onclick='pulseA()'>Pulse A</button>
    <button onclick='pulseB()'>Pulse B</button>
    <button onclick='applyRecommendedParams()'>&#22871;&#29992;&#24314;&#35696;&#21443;&#25976;</button>
    <button onclick='toggleRelay()'>&#32380;&#38651;&#22120;&#26997;&#24615;</button>
    <button onclick='resetDefaults()'>&#22238;&#24489;&#38928;&#35373;</button>
  </div>
</div>

<div class='card'>
  <b>Wi-Fi</b>
  <div class='row' style='margin-top:10px'>
    <div>
      <div class='small'>&#20808;&#24478;&#25475;&#25551;&#32080;&#26524;&#36984;&#25799; SSID</div>
      <div class='scanrow'>
        <select id='sta_scan'>
          <option value=''>&#35531;&#20808;&#25475;&#25551; Wi-Fi</option>
        </select>
        <button onclick='scanWiFi()'>&#25475;&#25551; Wi-Fi</button>
      </div>
    </div>
    <div>
      <div class='small'>&#25163;&#21205;&#36664;&#20837; SSID&#65288;&#25214;&#19981;&#21040;&#26178;&#20877;&#22635;&#65289;</div>
      <input id='sta_ssid' type='text' placeholder='SSID'>
    </div>
  </div>
  <div class='row' style='margin-top:10px'>
    <div>
      <div class='small'>&#22806;&#37096; Wi-Fi &#23494;&#30908;</div>
      <input id='sta_pass' type='password' placeholder='Password'>
    </div>
    <div>
      <div class='small'>&#32173;&#20462;&#25552;&#31034;</div>
      <div class='hintbox'>&#26495;&#23376;&#26371;&#25345;&#32396;&#38283;&#21855; ReceiptBotS3 AP&#65292;&#22806;&#37096; Wi-Fi &#26039;&#32218;&#20063;&#19981;&#26371;&#22833;&#32879;&#12290;</div>
    </div>
  </div>
  <div class='toolbar' style='margin-top:10px'>
    <button onclick='saveWiFi()' style='background:#d1e7dd;color:#0f5132;font-weight:bold;border:2px solid #badbcc'>&#20786;&#23384;&#22806;&#37096; Wi-Fi</button>
    <button onclick='disableWiFi()' style='background:#f8d7da;color:#842029;font-weight:bold;border:2px solid #f5c2c7'>&#20572;&#29992;&#22806;&#37096; Wi-Fi</button>
    <button onclick="window.open('/ota','_blank')" style='background:#6f42c1;color:#fff;font-weight:bold;border:2px solid #5a32a3'>OTA &#38642;&#31471;&#26356;&#26032;</button>
  </div>
  <div class='small' id='wifiInfo' style='margin-top:8px'>AP:- | STA:-</div>
</div>

<script>
const shot=document.getElementById('shot');
const camwrap=document.getElementById('camwrap');
const shotPlaceholder=document.getElementById('shotPlaceholder');
let frameW=640, frameH=480;
let streaming=false;
let alignStreaming=false;
let streamRenewTimer=null;
let lastFrameLoadedAt=0;
let drawMode=null;
let isDrawing=false;
let startX=0, startY=0;
let selectedROI='A';
let isDetectRunning=false;
let currentMode='monitor';
let didInitialLoad=false;
let refreshBusy=false;
let stateBusy=false;
let lastLiveRefreshAt=0;
let lastTopFps='-';
let lastTopCd='0';
let activeResMode=-1;
let activeRotateMode=-1;
let lastFastStateAt=0;
let previewMode=false;
let backgroundSuspendTimer=null;
const TAB_OWNER_KEY='receiptbot-active-tab';
const TAB_OWNER_TS_KEY='receiptbot-active-tab-ts';
const TAB_ID=`tab-${Date.now()}-${Math.random().toString(16).slice(2)}`;
const dragState={active:false,resize:false,target:null,startX:0,startY:0,startL:0,startT:0,startW:0,startH:0};
const IS_MOBILE=window.matchMedia('(max-width:700px), (pointer:coarse)').matches;
const STREAM_RENEW_MS=IS_MOBILE?180:40;
const ALIGN_RENEW_MS=IS_MOBILE?700:380;
const STATUS_FAST_MS=IS_MOBILE?850:350;
const LIVE_STATUS_MS=IS_MOBILE?2600:1200;
const OWNER_HEARTBEAT_MS=IS_MOBILE?1800:1000;
const BACKGROUND_SUSPEND_MS=15000;

function $(id){return document.getElementById(id);}
function claimControllerTab(force){
  try{
    if(document.hidden && !force) return false;
    const now=Date.now();
    const owner=localStorage.getItem(TAB_OWNER_KEY)||'';
    const ts=parseInt(localStorage.getItem(TAB_OWNER_TS_KEY)||'0',10)||0;
    const stale=(now-ts)>2500;
    if(force || !owner || owner===TAB_ID || stale){
      localStorage.setItem(TAB_OWNER_KEY, TAB_ID);
      localStorage.setItem(TAB_OWNER_TS_KEY, String(now));
      return true;
    }
    return owner===TAB_ID;
  }catch(e){
    return true;
  }
}
function isControllerTab(){
  return claimControllerTab(false);
}
function releaseControllerTab(){
  try{
    if(localStorage.getItem(TAB_OWNER_KEY)===TAB_ID){
      localStorage.removeItem(TAB_OWNER_KEY);
      localStorage.removeItem(TAB_OWNER_TS_KEY);
    }
  }catch(e){}
}
function suspendPreviewRequests(msg){
  clearStreamRenew();
  clearBackgroundSuspend();
  streaming=false;
  alignStreaming=false;
  shot.removeAttribute('src');
  if($('streamBtn')){
    $('streamBtn').textContent='\u5373\u6642\u5f71\u50cf OFF';
    $('streamBtn').style.background='';
    $('streamBtn').style.color='';
  }
  if($('alignBtn')){
    $('alignBtn').textContent='\u5c0d\u4f4d\u9810\u89bd OFF';
    $('alignBtn').style.background='';
    $('alignBtn').style.color='';
  }
  setShotState(false,msg||'\u5df2\u5207\u63db\u5230\u5176\u4ed6\u63a7\u5236\u5206\u9801');
}
function applyTopState(state, cooldown){
  const fps = (lastTopFps===undefined || lastTopFps===null || lastTopFps==='') ? '-' : lastTopFps;
  const cd = (cooldown===undefined || cooldown===null) ? lastTopCd : cooldown;
  lastTopCd = cd;
  $('topState').textContent=`STATE: ${state} / FPS ${fps} / CD ${cd}ms`;
}
function formatCountdown(kind, ms){
  const v=Number(ms||0);
  if(v<=0) return '無';
  return `${kind||'倒數'}：${v}ms（${(v/1000).toFixed(1)}秒）`;
}
function applyActionUi(j){
  const status=j.actionStatus||'-';
  const countdown=formatCountdown(j.actionCountdownKind, j.actionCountdownMs);
  if($('topAction')) $('topAction').textContent=`動作：${status}`;
  if($('actstatus')) $('actstatus').value=status;
  if($('actcountdown')) $('actcountdown').value=countdown;
}
function formatPairWaitDir(v){
  if(v==='AB') return '等待 A→B';
  if(v==='BA') return '等待 B→A';
  return '無';
}
function formatPairRetryDir(v){
  if(v==='A') return '重試 A';
  if(v==='B') return '重試 B';
  return '無';
}
function formatPairErrorDir(v){
  if(v==='A') return 'A 超限';
  if(v==='B') return 'B 超限';
  return '無';
}
function applyPairErrorUi(j){
  const errDir=(typeof j.pairErrorDir!=='undefined')?j.pairErrorDir:'NO';
  const errActive=!!(j.pairErrorActive || (errDir && errDir!=='NO'));
  const topError=$('topError');
  const topState=$('topState');
  const topFlags=$('topFlags');
  const clearErrBtn=$('clearErrBtn');
  if(topError){
    topError.textContent=errActive?`配對錯誤：${formatPairErrorDir(errDir)} / 已達重試上限`:'配對錯誤：無';
    topError.classList.toggle('error-active', errActive);
    topError.classList.toggle('error-idle', !errActive);
  }
  if(topState){
    topState.classList.toggle('error-active', errActive);
    topState.classList.toggle('error-idle', !errActive);
  }
  if(topFlags){
    topFlags.classList.toggle('error-active', errActive);
    topFlags.classList.toggle('error-idle', !errActive);
  }
  if($('perrdir')){
    $('perrdir').classList.toggle('error-active', errActive);
    $('perrdir').classList.toggle('error-idle', !errActive);
  }
  if(clearErrBtn){
    clearErrBtn.disabled=!errActive;
    clearErrBtn.style.background=errActive?'#f8d7da':'';
    clearErrBtn.style.color=errActive?'#842029':'';
    clearErrBtn.style.fontWeight=errActive?'700':'';
    clearErrBtn.style.border=errActive?'2px solid #f5c2c7':'';
    clearErrBtn.style.opacity=errActive?'1':'0.65';
  }
}
function clearStreamRenew(){
  if(streamRenewTimer){
    clearTimeout(streamRenewTimer);
    streamRenewTimer=null;
  }
}
function clearBackgroundSuspend(){
  if(backgroundSuspendTimer){
    clearTimeout(backgroundSuspendTimer);
    backgroundSuspendTimer=null;
  }
}
function schedulePreviewRenew(){
  clearStreamRenew();
  if(streaming){
    streamRenewTimer=setTimeout(()=>{
      if(streaming) shot.src=buildStreamUrl();
    }, STREAM_RENEW_MS);
  }else if(alignStreaming){
    streamRenewTimer=setTimeout(()=>{
      if(alignStreaming) shot.src=buildJpgUrl(false);
    }, ALIGN_RENEW_MS);
  }
}
function armBackgroundSuspend(){
  clearBackgroundSuspend();
  if(!streaming && !alignStreaming) return;
  backgroundSuspendTimer=setTimeout(()=>{
    backgroundSuspendTimer=null;
    if(document.hidden && (streaming || alignStreaming)){
      suspendPreviewRequests('\u6b64\u5206\u9801\u5df2\u8f49\u70ba\u80cc\u666f');
      releaseControllerTab();
    }
  }, BACKGROUND_SUSPEND_MS);
}
function setShotState(hasImage,msg){
  shot.style.display=hasImage?'block':'none';
  shotPlaceholder.style.display=hasImage?'none':'flex';
  shotPlaceholder.textContent=msg||'';
  const showBox=hasImage?'block':'none';
  $('roiAbox').style.display=showBox;
  $('roiBbox').style.display=showBox;
}
function buildJpgUrl(fresh){
  const useFresh = !!fresh;
  return useFresh?('/jpg?fresh=1&t='+Date.now()):('/jpg?t='+Date.now());
}
function buildStreamUrl(){
  return buildJpgUrl(false);
}
function requestFrame(msg, fresh){
  if(msg) setShotState(false,msg);
  shot.src=buildJpgUrl(!!fresh);
}
function parseROI(txt){
  const parts=(txt||'').split(',').map(v=>parseInt(v.trim(),10));
  if(parts.length!==4||parts.some(v=>Number.isNaN(v))) return null;
  return parts;
}
function roiText(x,y,w,h){
  return `${Math.round(x)},${Math.round(y)},${Math.round(w)},${Math.round(h)}`;
}
function currentInput(){
  return selectedROI==='A' ? $('roia') : $('roib');
}
function selectROI(key){
  selectedROI=key;
  if($('selA')) $('selA').style.fontWeight=(key==='A')?'700':'400';
  if($('selB')) $('selB').style.fontWeight=(key==='B')?'700':'400';
}
function updateRoiBoxes(){
  const w=shot.clientWidth||camwrap.clientWidth||320;
  const h=shot.clientHeight||Math.round((w*3)/4)||240;
  const ra=parseROI($('roia').value||'0,0,0,0');
  const rb=parseROI($('roib').value||'0,0,0,0');
  if(ra){
    const e=$('roiAbox');
    e.style.left=(ra[0]*w/frameW)+'px';
    e.style.top=(ra[1]*h/frameH)+'px';
    e.style.width=(ra[2]*w/frameW)+'px';
    e.style.height=(ra[3]*h/frameH)+'px';
  }
  if(rb){
    const e=$('roiBbox');
    e.style.left=(rb[0]*w/frameW)+'px';
    e.style.top=(rb[1]*h/frameH)+'px';
    e.style.width=(rb[2]*w/frameW)+'px';
    e.style.height=(rb[3]*h/frameH)+'px';
  }
}
function onImgLoad(){
  lastFrameLoadedAt=Date.now();
  setShotState(true,'');
  updateRoiBoxes();
  if(streaming || alignStreaming) schedulePreviewRenew();
}
function scheduleReconnect(){
  if(streaming || alignStreaming){
    clearStreamRenew();
    setShotState(false,'\u5f71\u50cf\u91cd\u9023\u4e2d...');
    const delay = streaming ? 30 : 450;
    setTimeout(()=>{
      if(streaming) shot.src=buildStreamUrl();
      else if(alignStreaming) shot.src=buildJpgUrl(false);
    }, delay);
  }else{
    setShotState(false,'\u5c1a\u672a\u53d6\u5f97\u5f71\u50cf');
  }
}
async function ensurePreviewMode(enable){
  const want=!!enable;
  if(previewMode===want) return true;
  try{
    const r=await fetch(`/previewmode?on=${want?1:0}`);
    const txt=(await r.text()).trim();
    if(!r.ok) return false;
    previewMode=(txt==='PREVIEW_ON');
    if(!want) previewMode=false;
    return want ? previewMode : (txt==='PREVIEW_OFF');
  }catch(e){
    return false;
  }
}
async function startStream(){
  claimControllerTab(true);
  if(streaming) return;
  if(alignStreaming) await stopAlignStream();
  if(isDetectRunning){
    await fetch('/stop');
    applyDetectUi(false,'MONITOR');
  }
  await ensurePreviewMode(false);
  previewMode=false;
  streaming=true;
  $('streamBtn').textContent='\u5373\u6642\u5f71\u50cf ON';
  $('streamBtn').style.background='#198754';
  $('streamBtn').style.color='#fff';
  setShotState(false,'\u5f71\u50cf\u9023\u7dda\u4e2d...');
  shot.src=buildStreamUrl();
  schedulePreviewRenew();
}
async function stopStream(){
  streaming=false;
  clearStreamRenew();
  clearBackgroundSuspend();
  await ensurePreviewMode(false);
  $('streamBtn').textContent='\u5373\u6642\u5f71\u50cf OFF';
  $('streamBtn').style.background='';
  $('streamBtn').style.color='';
  shot.removeAttribute('src');
  setShotState(false,'\u5373\u6642\u5f71\u50cf\u5df2\u95dc\u9589');
}
async function startAlignStream(){
  claimControllerTab(true);
  if(alignStreaming) return;
  if(streaming) await stopStream();
  await ensurePreviewMode(false);
  previewMode=false;
  alignStreaming=true;
  $('alignBtn').textContent='\u5c0d\u4f4d\u9810\u89bd ON';
  $('alignBtn').style.background='#0d6efd';
  $('alignBtn').style.color='#fff';
  setShotState(false,'\u5c0d\u4f4d\u9810\u89bd\u9023\u7dda\u4e2d...');
  shot.src=buildJpgUrl(false);
  schedulePreviewRenew();
}
async function stopAlignStream(){
  alignStreaming=false;
  clearStreamRenew();
  clearBackgroundSuspend();
  $('alignBtn').textContent='\u5c0d\u4f4d\u9810\u89bd OFF';
  $('alignBtn').style.background='';
  $('alignBtn').style.color='';
  shot.removeAttribute('src');
  setShotState(false,'\u5c0d\u4f4d\u9810\u89bd\u5df2\u95dc\u9589');
}
function restartStream(){
  clearStreamRenew();
  if(!streaming && !alignStreaming) return;
  const delay = streaming ? 30 : 450;
  setTimeout(()=>{
    if(streaming){
      shot.src=buildStreamUrl();
      schedulePreviewRenew();
    }else if(alignStreaming){
      shot.src=buildJpgUrl(false);
      schedulePreviewRenew();
    }
  }, delay);
}
async function toggleStream(){
  if(streaming) await stopStream(); else await startStream();
}
async function toggleAlignStream(){
  if(alignStreaming) await stopAlignStream(); else await startAlignStream();
}
async function snapOnce(){
  claimControllerTab(true);
  if(streaming) await stopStream();
  if(alignStreaming) await stopAlignStream();
  previewMode=false;
  requestFrame('\u6b63\u5728\u64f7\u53d6\u55ae\u5f35\u5f71\u50cf...', true);
}
function setDrawMode(mode){
  drawMode=mode;
  alert('\u8acb\u5728\u5f71\u50cf\u4e0a\u7e6a\u88fd ROI '+mode);
}
function getCanvasPos(evt){
  const rect=camwrap.getBoundingClientRect();
  let x=0, y=0;
  if(evt.touches&&evt.touches.length){
    x=evt.touches[0].clientX-rect.left;
    y=evt.touches[0].clientY-rect.top;
  }else if(evt.changedTouches&&evt.changedTouches.length){
    x=evt.changedTouches[0].clientX-rect.left;
    y=evt.changedTouches[0].clientY-rect.top;
  }else{
    x=evt.clientX-rect.left;
    y=evt.clientY-rect.top;
  }
  return {x,y};
}
function startDraw(evt){
  if(!drawMode) return;
  isDrawing=true;
  const p=getCanvasPos(evt);
  startX=p.x;
  startY=p.y;
  evt.preventDefault();
}
function drawMove(evt){
  if(!isDrawing) return;
  evt.preventDefault();
}
function endDraw(evt){
  if(!isDrawing) return;
  isDrawing=false;
  const p=getCanvasPos(evt);
  const iw=shot.clientWidth||320;
  const ih=shot.clientHeight||240;
  let x=Math.min(startX,p.x)*frameW/iw;
  let y=Math.min(startY,p.y)*frameH/ih;
  let w=Math.abs(p.x-startX)*frameW/iw;
  let h=Math.abs(p.y-startY)*frameH/ih;
  x=Math.round(x); y=Math.round(y); w=Math.round(w); h=Math.round(h);
  const txt=`${x},${y},${w},${h}`;
  if(drawMode==='A') $('roia').value=txt; else $('roib').value=txt;
  drawMode=null;
  updateRoiBoxes();
  saveParams();
  evt.preventDefault();
}
function boxToInput(box,key){
  const w=shot.clientWidth||320;
  const h=shot.clientHeight||240;
  const x=parseFloat(box.style.left||0)*frameW/w;
  const y=parseFloat(box.style.top||0)*frameH/h;
  const bw=parseFloat(box.style.width||0)*frameW/w;
  const bh=parseFloat(box.style.height||0)*frameH/h;
  const txt=roiText(Math.max(0,x),Math.max(0,y),Math.max(10,bw),Math.max(10,bh));
  if(key==='A') $('roia').value=txt; else $('roib').value=txt;
}
function clampBox(box){
  const w=shot.clientWidth||320;
  const h=shot.clientHeight||240;
  let l=parseFloat(box.style.left||0);
  let t=parseFloat(box.style.top||0);
  let bw=parseFloat(box.style.width||40);
  let bh=parseFloat(box.style.height||40);
  if(bw<20) bw=20;
  if(bh<20) bh=20;
  if(l<0) l=0;
  if(t<0) t=0;
  if(l+bw>w) l=Math.max(0,w-bw);
  if(t+bh>h) t=Math.max(0,h-bh);
  box.style.left=l+'px';
  box.style.top=t+'px';
  box.style.width=bw+'px';
  box.style.height=bh+'px';
}
function bindBox(box,key){
  box.addEventListener('mousedown',startBox);
  box.addEventListener('touchstart',startBox,{passive:false});
  function startBox(evt){
    evt.preventDefault();
    evt.stopPropagation();
    selectROI(key);
    const p=(evt.touches&&evt.touches.length)?{x:evt.touches[0].clientX,y:evt.touches[0].clientY}:{x:evt.clientX,y:evt.clientY};
    const handle=box.querySelector('.handle').getBoundingClientRect();
    dragState.active=true;
    dragState.target=box;
    dragState.resize=(p.x>=handle.left-14&&p.y>=handle.top-14);
    dragState.startX=p.x;
    dragState.startY=p.y;
    dragState.startL=parseFloat(box.style.left||0);
    dragState.startT=parseFloat(box.style.top||0);
    dragState.startW=parseFloat(box.style.width||40);
    dragState.startH=parseFloat(box.style.height||40);
  }
}
function moveBox(evt){
  if(!dragState.active||!dragState.target) return;
  evt.preventDefault();
  const p=(evt.touches&&evt.touches.length)?{x:evt.touches[0].clientX,y:evt.touches[0].clientY}:{x:evt.clientX,y:evt.clientY};
  const dx=p.x-dragState.startX;
  const dy=p.y-dragState.startY;
  const box=dragState.target;
  if(dragState.resize){
    box.style.width=(dragState.startW+dx)+'px';
    box.style.height=(dragState.startH+dy)+'px';
  }else{
    box.style.left=(dragState.startL+dx)+'px';
    box.style.top=(dragState.startT+dy)+'px';
  }
  clampBox(box);
  boxToInput(box, box.id==='roiAbox'?'A':'B');
}
function endBox(evt){
  if(!dragState.active) return;
  if(evt) evt.preventDefault();
  dragState.active=false;
  dragState.target=null;
  saveParams();
}
function nudgeROI(dx,dy,dw,dh){
  const inp=currentInput();
  const p=parseROI(inp.value);
  if(!p) return;
  p[0]+=dx; p[1]+=dy; p[2]+=dw; p[3]+=dh;
  if(p[2]<10) p[2]=10;
  if(p[3]<10) p[3]=10;
  if(p[0]<0) p[0]=0;
  if(p[1]<0) p[1]=0;
  inp.value=roiText(p[0],p[1],p[2],p[3]);
  updateRoiBoxes();
  saveParams();
}
function fillInputs(j){
  frameW=j.FRAME_W;
  frameH=j.FRAME_H;
  $('ver').textContent=j.version;
  $('roia').value=roiText(j.ax,j.ay,j.aw,j.ah);
  $('roib').value=roiText(j.bx,j.by,j.bw,j.bh);
  $('hit').value=j.HIT_NEED;
  $('cool').value=j.COOLDOWN_MS;
  $('press').value=j.PRESS_MS;
  $('loop').value=j.LOOP_DELAY_MS;
  $('forcea').value=(typeof j.RELAY_STRENGTH_PCT_A!=='undefined')?j.RELAY_STRENGTH_PCT_A:j.RELAY_STRENGTH_PCT;
  $('forceb').value=(typeof j.RELAY_STRENGTH_PCT_B!=='undefined')?j.RELAY_STRENGTH_PCT_B:j.RELAY_STRENGTH_PCT;
  $('risea').value=(typeof j.RELAY_RISE_MS_A!=='undefined')?j.RELAY_RISE_MS_A:j.RELAY_RISE_MS;
  $('riseb').value=(typeof j.RELAY_RISE_MS_B!=='undefined')?j.RELAY_RISE_MS_B:j.RELAY_RISE_MS;
  $('holda').value=(typeof j.RELAY_HOLD_MS_A!=='undefined')?j.RELAY_HOLD_MS_A:0;
  $('holdb').value=(typeof j.RELAY_HOLD_MS_B!=='undefined')?j.RELAY_HOLD_MS_B:0;
  $('falla').value=(typeof j.RELAY_FALL_MS_A!=='undefined')?j.RELAY_FALL_MS_A:j.RELAY_RISE_MS;
  $('fallb').value=(typeof j.RELAY_FALL_MS_B!=='undefined')?j.RELAY_FALL_MS_B:j.RELAY_RISE_MS;
  $('effectivepressa').value=(typeof j.EFFECTIVE_PRESS_MS_A!=='undefined')?j.EFFECTIVE_PRESS_MS_A:j.EFFECTIVE_PRESS_MS;
  $('effectivepressb').value=(typeof j.EFFECTIVE_PRESS_MS_B!=='undefined')?j.EFFECTIVE_PRESS_MS_B:j.EFFECTIVE_PRESS_MS;
  $('limit').value=j.COUNT_LIMIT;
  $('ptoutab').value=(typeof j.PAIR_TIMEOUT_AB_MS!=='undefined')?j.PAIR_TIMEOUT_AB_MS:j.PAIR_TIMEOUT_MS;
  $('ptoutba').value=(typeof j.PAIR_TIMEOUT_BA_MS!=='undefined')?j.PAIR_TIMEOUT_BA_MS:0;
  if($('prlimita')) $('prlimita').value=(typeof j.PAIR_RETRY_LIMIT_A!=='undefined')?j.PAIR_RETRY_LIMIT_A:((typeof j.PAIR_RETRY_LIMIT!=='undefined')?j.PAIR_RETRY_LIMIT:0);
  if($('prlimitb')) $('prlimitb').value=(typeof j.PAIR_RETRY_LIMIT_B!=='undefined')?j.PAIR_RETRY_LIMIT_B:((typeof j.PAIR_RETRY_LIMIT!=='undefined')?j.PAIR_RETRY_LIMIT:0);
  $('wflag').value=formatPairWaitDir((typeof j.pairWaitDir!=='undefined')?j.pairWaitDir:(j.waitingCash?'AB':'NO'));
  if($('pretry')) $('pretry').value=(typeof j.pairRetryCount!=='undefined')?j.pairRetryCount:0;
  if($('pretrydir')) $('pretrydir').value=formatPairRetryDir((typeof j.pairRetryDir!=='undefined')?j.pairRetryDir:'NO');
  if($('perrdir')) $('perrdir').value=formatPairErrorDir((typeof j.pairErrorDir!=='undefined')?j.pairErrorDir:'NO');
  $('sta_ssid').value=j.staSsid||'';
  $('sta_pass').value='';
  updateRoiBoxes();
  renderResRotate(j);
}
function setInputIfIdle(id, value){
  if(typeof value==='undefined' || value===null) return;
  const el=$(id);
  if(!el) return;
  if(document.activeElement===el) return;
  if((inputDirtyUntil[id]||0) > Date.now()) return;
  el.value=value;
}
const inputDirtyUntil={};
function markInputDirty(id, ms=1800){
  inputDirtyUntil[id]=Date.now()+ms;
}
function fillFastInputs(j){
  setInputIfIdle('hit', j.HIT_NEED);
  setInputIfIdle('cool', j.COOLDOWN_MS);
  setInputIfIdle('press', j.PRESS_MS);
  setInputIfIdle('loop', j.LOOP_DELAY_MS);
  setInputIfIdle('forcea', (typeof j.RELAY_STRENGTH_PCT_A!=='undefined')?j.RELAY_STRENGTH_PCT_A:j.RELAY_STRENGTH_PCT);
  setInputIfIdle('forceb', (typeof j.RELAY_STRENGTH_PCT_B!=='undefined')?j.RELAY_STRENGTH_PCT_B:j.RELAY_STRENGTH_PCT);
  setInputIfIdle('risea', (typeof j.RELAY_RISE_MS_A!=='undefined')?j.RELAY_RISE_MS_A:j.RELAY_RISE_MS);
  setInputIfIdle('riseb', (typeof j.RELAY_RISE_MS_B!=='undefined')?j.RELAY_RISE_MS_B:j.RELAY_RISE_MS);
  setInputIfIdle('holda', (typeof j.RELAY_HOLD_MS_A!=='undefined')?j.RELAY_HOLD_MS_A:0);
  setInputIfIdle('holdb', (typeof j.RELAY_HOLD_MS_B!=='undefined')?j.RELAY_HOLD_MS_B:0);
  setInputIfIdle('falla', (typeof j.RELAY_FALL_MS_A!=='undefined')?j.RELAY_FALL_MS_A:j.RELAY_RISE_MS);
  setInputIfIdle('fallb', (typeof j.RELAY_FALL_MS_B!=='undefined')?j.RELAY_FALL_MS_B:j.RELAY_RISE_MS);
  setInputIfIdle('press', j.PRESS_MS);
  setInputIfIdle('effectivepressa', (typeof j.EFFECTIVE_PRESS_MS_A!=='undefined')?j.EFFECTIVE_PRESS_MS_A:j.EFFECTIVE_PRESS_MS);
  setInputIfIdle('effectivepressb', (typeof j.EFFECTIVE_PRESS_MS_B!=='undefined')?j.EFFECTIVE_PRESS_MS_B:j.EFFECTIVE_PRESS_MS);
  setInputIfIdle('limit', j.COUNT_LIMIT);
  setInputIfIdle('ptoutab', (typeof j.PAIR_TIMEOUT_AB_MS!=='undefined')?j.PAIR_TIMEOUT_AB_MS:j.PAIR_TIMEOUT_MS);
  setInputIfIdle('ptoutba', (typeof j.PAIR_TIMEOUT_BA_MS!=='undefined')?j.PAIR_TIMEOUT_BA_MS:0);
  setInputIfIdle('prlimita', (typeof j.PAIR_RETRY_LIMIT_A!=='undefined')?j.PAIR_RETRY_LIMIT_A:((typeof j.PAIR_RETRY_LIMIT!=='undefined')?j.PAIR_RETRY_LIMIT:0));
  setInputIfIdle('prlimitb', (typeof j.PAIR_RETRY_LIMIT_B!=='undefined')?j.PAIR_RETRY_LIMIT_B:((typeof j.PAIR_RETRY_LIMIT!=='undefined')?j.PAIR_RETRY_LIMIT:0));
  setInputIfIdle('tcount', j.totalCount);
  setInputIfIdle('wflag', formatPairWaitDir((typeof j.pairWaitDir!=='undefined')?j.pairWaitDir:(j.waitingCash?'AB':'NO')));
  setInputIfIdle('pretry', (typeof j.pairRetryCount!=='undefined')?j.pairRetryCount:0);
  setInputIfIdle('pretrydir', formatPairRetryDir((typeof j.pairRetryDir!=='undefined')?j.pairRetryDir:'NO'));
  setInputIfIdle('perrdir', formatPairErrorDir((typeof j.pairErrorDir!=='undefined')?j.pairErrorDir:'NO'));
}
function resetButtonGroup(ids){
  ids.forEach(id=>{
    const btn=$(id);
    if(!btn) return;
    btn.style.background='';
    btn.style.color='';
    btn.style.fontWeight='';
  });
}
function paintActiveButton(btn, bg, fg){
  if(!btn) return;
  btn.style.background=bg;
  btn.style.color=fg||'#fff';
  btn.style.fontWeight='700';
}
function renderResRotate(j){
  const rawResMode=(typeof j.resMode!=='undefined')?j.resMode:j.RES_MODE;
  const rawRotateMode=(typeof j.rotateMode!=='undefined')?j.rotateMode:j.ROTATE_MODE;
  const resMode=(typeof rawResMode!=='undefined' && rawResMode!==null)?Number(rawResMode):undefined;
  const rotateMode=(typeof rawRotateMode!=='undefined' && rawRotateMode!==null)?Number(rawRotateMode):undefined;
  if(typeof resMode!=='undefined' && resMode!==activeResMode){
    activeResMode=resMode;
    resetButtonGroup(['btnRes0','btnRes1','btnRes2','btnRes3']);
    if(resMode===0) paintActiveButton($('btnRes0'), '#6c757d', '#fff');
    else if(resMode===1) paintActiveButton($('btnRes1'), '#198754', '#fff');
    else if(resMode===2) paintActiveButton($('btnRes2'), '#198754', '#fff');
    else if(resMode===3) paintActiveButton($('btnRes3'), '#198754', '#fff');
  }
  if(typeof rotateMode!=='undefined' && rotateMode!==activeRotateMode){
    activeRotateMode=rotateMode;
    resetButtonGroup(['btnRot0','btnRot1','btnRot2','btnRot3']);
    if(rotateMode===0) paintActiveButton($('btnRot0'), '#0d6efd', '#fff');
    else if(rotateMode===1) paintActiveButton($('btnRot1'), '#0d6efd', '#fff');
    else if(rotateMode===2) paintActiveButton($('btnRot2'), '#0d6efd', '#fff');
    else if(rotateMode===3) paintActiveButton($('btnRot3'), '#0d6efd', '#fff');
  }
}
function applyDetectUi(enabled, mode){
  isDetectRunning=!!enabled;
  currentMode=(mode||'MONITOR').toLowerCase();
  const dt=$('btnDetectToggle');
  if(!dt) return;
  if(enabled){
    dt.textContent='\u505c\u6b62\u5075\u6e2c (STOP)';
    dt.style.background='#f8d7da';
    dt.style.color='#842029';
    dt.style.borderColor='#f5c6cb';
  }else{
    dt.textContent='\u958b\u59cb\u5075\u6e2c (START)';
    dt.style.background='#d1e7dd';
    dt.style.color='#0f5132';
    dt.style.borderColor='#badbcc';
  }
}
function renderStatus(j){
  if(j.version && $('ver')) $('ver').textContent=j.version;
  currentMode=(j.mode||'MONITOR').toLowerCase();
  $('topMode').textContent=`MODE: ${j.mode} / ${j.enabled?'RUN':'STOP'}`;
  lastTopFps=j.FPS;
  applyTopState(j.state, j.cooldownLeft);
  applyActionUi(j);
  if(typeof j.refGreen!=='undefined' && typeof j.boxGreen!=='undefined' && typeof j.sceneDelta!=='undefined'){
    $('topRef').textContent=`SCENE: G:${j.refGreen} B:${j.boxGreen} D:${j.sceneDelta}`;
  }
  if(typeof j.apIp!=='undefined' || typeof j.staConnected!=='undefined'){
    const apIp=(typeof j.apIp!=='undefined')?j.apIp:'-';
    const apSsid=(typeof j.apSsid!=='undefined')?j.apSsid:'-';
    const staEnabled=(typeof j.staEnabled!=='undefined')?j.staEnabled:false;
    const staConnected=(typeof j.staConnected!=='undefined')?j.staConnected:false;
    const staSsid=(typeof j.staSsid!=='undefined' && j.staSsid)?j.staSsid:'-';
    const staIp=(typeof j.staIp!=='undefined' && j.staIp)?j.staIp:'-';
    $('topNet').textContent=`NET: AP ${apIp} / STA ${staConnected?staIp:'-'} (${staEnabled?staSsid:'OFF'})`;
    $('wifiInfo').textContent=`AP ${apSsid} @ ${apIp} | STA ${staEnabled?'EN':'OFF'} / ${staConnected?'CONNECTED':'DISCONNECTED'} / ${staSsid} / ${staIp}`;
  }
  if(typeof j.cameraReady!=='undefined'){
    $('topFlags').textContent=`[CAM:${j.cameraReady?'OK':'FAIL'}] [L:${j.latched?'ON':'OFF'}] [LOCK:${j.isLocked?'ON':'WAIT'}] [SCENE:${j.sceneValid?'OK':'OUT'}] [PAGE:${j.pageKnown?'MATCH':'OTHER'}] [LT:${j.learnedTicket?'Y':'N'}] [LC:${j.learnedCash?'Y':'N'}] stA:${j.stableA} | stB:${j.stableB}`;
  }
  if(typeof j.shapeA!=='undefined') $('topEdgeA').textContent=`A: sh:${j.shapeA} ink:${j.inkA} sc:${j.scoreA}`;
  if(typeof j.shapeB!=='undefined') $('topEdgeB').textContent=`B: sh:${j.shapeB} 2L:${j.bandB} sc:${j.scoreB}`;
  if(document.activeElement.id!=='tcount') $('tcount').value=j.totalCount;
  $('ticket').value=j.ticketCount;
  $('cash').value=j.cashCount;
  if($('forcea') && document.activeElement!==$('forcea')) $('forcea').value=(typeof j.RELAY_STRENGTH_PCT_A!=='undefined')?j.RELAY_STRENGTH_PCT_A:j.RELAY_STRENGTH_PCT;
  if($('forceb') && document.activeElement!==$('forceb')) $('forceb').value=(typeof j.RELAY_STRENGTH_PCT_B!=='undefined')?j.RELAY_STRENGTH_PCT_B:j.RELAY_STRENGTH_PCT;
  if($('risea') && document.activeElement!==$('risea')) $('risea').value=(typeof j.RELAY_RISE_MS_A!=='undefined')?j.RELAY_RISE_MS_A:j.RELAY_RISE_MS;
  if($('riseb') && document.activeElement!==$('riseb')) $('riseb').value=(typeof j.RELAY_RISE_MS_B!=='undefined')?j.RELAY_RISE_MS_B:j.RELAY_RISE_MS;
  if($('holda') && document.activeElement!==$('holda')) $('holda').value=(typeof j.RELAY_HOLD_MS_A!=='undefined')?j.RELAY_HOLD_MS_A:0;
  if($('holdb') && document.activeElement!==$('holdb')) $('holdb').value=(typeof j.RELAY_HOLD_MS_B!=='undefined')?j.RELAY_HOLD_MS_B:0;
  if($('falla') && document.activeElement!==$('falla')) $('falla').value=(typeof j.RELAY_FALL_MS_A!=='undefined')?j.RELAY_FALL_MS_A:j.RELAY_RISE_MS;
  if($('fallb') && document.activeElement!==$('fallb')) $('fallb').value=(typeof j.RELAY_FALL_MS_B!=='undefined')?j.RELAY_FALL_MS_B:j.RELAY_RISE_MS;
  if($('press') && typeof j.PRESS_MS!=='undefined') $('press').value=j.PRESS_MS;
  if($('effectivepressa') && typeof j.EFFECTIVE_PRESS_MS_A!=='undefined') $('effectivepressa').value=j.EFFECTIVE_PRESS_MS_A;
  if($('effectivepressb') && typeof j.EFFECTIVE_PRESS_MS_B!=='undefined') $('effectivepressb').value=j.EFFECTIVE_PRESS_MS_B;
  $('wflag').value=formatPairWaitDir((typeof j.pairWaitDir!=='undefined')?j.pairWaitDir:(j.waitingCash?'AB':'NO'));
  if($('pretry')) $('pretry').value=(typeof j.pairRetryCount!=='undefined')?j.pairRetryCount:0;
  if($('pretrydir')) $('pretrydir').value=formatPairRetryDir((typeof j.pairRetryDir!=='undefined')?j.pairRetryDir:'NO');
  if($('perrdir')) $('perrdir').value=formatPairErrorDir((typeof j.pairErrorDir!=='undefined')?j.pairErrorDir:'NO');
  applyPairErrorUi(j);
  const bf=$('btnFocus');
  bf.textContent=j.FOCUS_MODE?'\u5c0d\u7126\u6a21\u5f0f [ON]':'\u5c0d\u7126\u6a21\u5f0f [OFF]';
  bf.style.background=j.FOCUS_MODE?'#ffc107':'';
  const ba=$('btnAELock');
  ba.textContent=j.LOCK_AE?'\u66dd\u5149\u9396\u5b9a [ON]':'\u66dd\u5149\u9396\u5b9a [OFF]';
  ba.style.background=j.LOCK_AE?'#dc3545':'';
  ba.style.color=j.LOCK_AE?'#fff':'';
  renderResRotate(j);
  const al=$('btnAutoLock');
  if(j.autoLock){
    al.textContent='\u81ea\u52d5\u9396\u5b9a [ON]';
    al.style.background='#ffc107';
    al.style.color='#000';
  }else{
    al.textContent='\u81ea\u52d5\u9396\u5b9a [OFF]';
    al.style.background='#f8d7da';
    al.style.color='#842029';
  }
  isDetectRunning=j.enabled;
  applyDetectUi(j.enabled, j.mode);
}
async function refreshStateFast(){
  const now=Date.now();
  if(!isControllerTab()) return;
  if(stateBusy) return;
  if(streaming) return;
  stateBusy=true;
  try{
    const r=await fetch('/stateFast');
    const j=await r.json();
    lastFastStateAt=Date.now();
    if(!didInitialLoad || !$('hit').value) fillFastInputs(j);
    if(typeof j.FPS!=='undefined') lastTopFps=j.FPS;
    applyTopState(j.state, j.cooldownLeft);
    applyActionUi(j);
    if(typeof j.mode!=='undefined'){
      const topMode=$('topMode');
      if(topMode){
        topMode.textContent=`MODE: ${j.mode} / ${j.enabled?'RUN':'STOP'}`;
      }
    }
    if(j.version && $('ver')) $('ver').textContent=j.version;
    if(typeof j.refGreen!=='undefined' && typeof j.boxGreen!=='undefined' && typeof j.sceneDelta!=='undefined'){
      $('topRef').textContent=`SCENE: G:${j.refGreen} B:${j.boxGreen} D:${j.sceneDelta}`;
    }
    if(typeof j.apIp!=='undefined' || typeof j.staConnected!=='undefined'){
      const apIp=(typeof j.apIp!=='undefined')?j.apIp:'-';
      const apSsid=(typeof j.apSsid!=='undefined')?j.apSsid:'-';
      const staEnabled=(typeof j.staEnabled!=='undefined')?j.staEnabled:false;
      const staConnected=(typeof j.staConnected!=='undefined')?j.staConnected:false;
      const staSsid=(typeof j.staSsid!=='undefined' && j.staSsid)?j.staSsid:'-';
      const staIp=(typeof j.staIp!=='undefined' && j.staIp)?j.staIp:'-';
      $('topNet').textContent=`NET: AP ${apIp} / STA ${staConnected?staIp:'-'} (${staEnabled?staSsid:'OFF'})`;
      $('wifiInfo').textContent=`AP ${apSsid} @ ${apIp} | STA ${staEnabled?'EN':'OFF'} / ${staConnected?'CONNECTED':'DISCONNECTED'} / ${staSsid} / ${staIp}`;
    }
    if(typeof j.cameraReady!=='undefined'){
      $('topFlags').textContent=`[CAM:${j.cameraReady?'OK':'FAIL'}] [L:${j.latched?'ON':'OFF'}] [LOCK:${j.isLocked?'ON':'WAIT'}] [SCENE:${j.sceneValid?'OK':'OUT'}] [PAGE:${j.pageKnown?'MATCH':'OTHER'}] [LT:${j.learnedTicket?'Y':'N'}] [LC:${j.learnedCash?'Y':'N'}] stA:${j.stableA} | stB:${j.stableB}`;
    }
    if(typeof j.shapeA!=='undefined') $('topEdgeA').textContent=`A: sh:${j.shapeA} ink:${j.inkA} sc:${j.scoreA}`;
    if(typeof j.shapeB!=='undefined') $('topEdgeB').textContent=`B: sh:${j.shapeB} 2L:${j.bandB} sc:${j.scoreB}`;
    if($('ticket')) $('ticket').value=j.ticketCount;
    if($('cash')) $('cash').value=j.cashCount;
    if($('tcount') && document.activeElement.id!=='tcount') $('tcount').value=j.totalCount;
    if($('wflag')) $('wflag').value=formatPairWaitDir((typeof j.pairWaitDir!=='undefined')?j.pairWaitDir:(j.waitingCash?'AB':'NO'));
    if($('pretry')) $('pretry').value=(typeof j.pairRetryCount!=='undefined')?j.pairRetryCount:0;
    if($('pretrydir')) $('pretrydir').value=formatPairRetryDir((typeof j.pairRetryDir!=='undefined')?j.pairRetryDir:'NO');
    if($('perrdir')) $('perrdir').value=formatPairErrorDir((typeof j.pairErrorDir!=='undefined')?j.pairErrorDir:'NO');
    if($('limit') && document.activeElement.id!=='limit' && typeof j.countLimit!=='undefined') $('limit').value=j.countLimit;
    if($('prlimita') && document.activeElement.id!=='prlimita'){
      const v=(typeof j.PAIR_RETRY_LIMIT_A!=='undefined')?j.PAIR_RETRY_LIMIT_A:((typeof j.PAIR_RETRY_LIMIT!=='undefined')?j.PAIR_RETRY_LIMIT:0);
      $('prlimita').value=v;
    }
    if($('prlimitb') && document.activeElement.id!=='prlimitb'){
      const v=(typeof j.PAIR_RETRY_LIMIT_B!=='undefined')?j.PAIR_RETRY_LIMIT_B:((typeof j.PAIR_RETRY_LIMIT!=='undefined')?j.PAIR_RETRY_LIMIT:0);
      $('prlimitb').value=v;
    }
    applyPairErrorUi(j);
    if(typeof j.enabled!=='undefined'){
      applyDetectUi(j.enabled, j.mode);
    }
    if(typeof j.limitReached!=='undefined'){
      const limitEl=$('limit');
      if(limitEl){
        limitEl.style.background=j.limitReached?'#fff3cd':'';
        limitEl.style.borderColor=j.limitReached?'#e0a800':'';
      }
    }
    if(typeof j.previewMode!=='undefined'){
      previewMode=!!j.previewMode;
    }
    if(typeof j.autoLock!=='undefined'){
      const al=$('btnAutoLock');
      if(al){
        if(j.autoLock){
          al.textContent='\u81ea\u52d5\u9396\u5b9a [ON]';
          al.style.background='#ffc107';
          al.style.color='#000';
        }else{
          al.textContent='\u81ea\u52d5\u9396\u5b9a [OFF]';
          al.style.background='#f8d7da';
          al.style.color='#842029';
        }
      }
    }
    if(typeof j.focusMode!=='undefined'){
      const bf=$('btnFocus');
      if(bf){
        bf.textContent=j.focusMode?'\u5c0d\u7126\u6a21\u5f0f [ON]':'\u5c0d\u7126\u6a21\u5f0f [OFF]';
        bf.style.background=j.focusMode?'#ffc107':'';
      }
    }
    if(typeof j.lockAE!=='undefined'){
      const ba=$('btnAELock');
      if(ba){
        ba.textContent=j.lockAE?'\u66dd\u5149\u9396\u5b9a [ON]':'\u66dd\u5149\u9396\u5b9a [OFF]';
        ba.style.background=j.lockAE?'#dc3545':'';
        ba.style.color=j.lockAE?'#fff':'';
      }
    }
  }catch(e){} finally {
    stateBusy=false;
  }
}
function setScanOptions(items, preferred){
  const sel=$('sta_scan');
  sel.innerHTML='';
  const first=document.createElement('option');
  first.value='';
  first.textContent=items.length?'\u8acb\u9078\u64c7\u6383\u63cf\u5230\u7684 SSID':'\u627e\u4e0d\u5230\u53ef\u7528 Wi-Fi\uff0c\u8acb\u6539\u7528\u624b\u52d5\u8f38\u5165';
  sel.appendChild(first);
  items.forEach(name=>{
    const opt=document.createElement('option');
    opt.value=name;
    opt.textContent=name;
    sel.appendChild(opt);
  });
  if(preferred && items.includes(preferred)) sel.value=preferred;
}
async function scanWiFi(preferred){
  const sel=$('sta_scan');
  sel.innerHTML='';
  const loading=document.createElement('option');
  loading.value='';
  loading.textContent='\u6383\u63cf\u4e2d...';
  sel.appendChild(loading);
  try{
    let started=false;
    for(let i=0;i<24;i++){
      const url=started?'/wifiScan':'/wifiScan?start=1';
      started=true;
      const r=await fetch(url);
      const j=await r.json();
      const status=(j.status||'').toLowerCase();
      if(status==='done' || status==='idle'){
        const list=[...new Set((j.ssids||[]).filter(v=>v&&String(v).trim()))].sort((a,b)=>String(a).localeCompare(String(b)));
        setScanOptions(list, preferred||$('sta_ssid').value.trim());
        return;
      }
      if(status==='failed'){
        throw new Error('scan failed');
      }
      await new Promise(res=>setTimeout(res, 350));
    }
    throw new Error('scan timeout');
  }catch(e){
    setScanOptions([], '');
    sel.options[0].textContent='\u6383\u63cf\u5931\u6557\uff0c\u8acb\u6539\u7528\u624b\u52d5\u8f38\u5165';
  }
}
async function refresh(){
  if(refreshBusy) return;
  refreshBusy=true;
  try{
    const r=await fetch('/status');
    const j=await r.json();
    renderStatus(j);
    if(!didInitialLoad){
      fillInputs(j);
      didInitialLoad=true;
    }
  }catch(e){} finally {
    refreshBusy=false;
  }
}
async function refreshLive(){
  if(!isControllerTab()) return;
  if(refreshBusy) return;
  if(streaming) return;
  if(isDetectRunning) return;
  const now=Date.now();
  const liveGap=450;
  if((now-lastLiveRefreshAt)<liveGap) return;
  if(streaming && (Date.now() - lastFrameLoadedAt) < 260) return;
  refreshBusy=true;
  try{
    const r=await fetch('/liveStatus');
    const j=await r.json();
    lastLiveRefreshAt=Date.now();
    renderStatus(j);
  }catch(e){} finally {
    refreshBusy=false;
  }
}
async function saveParams(){
  const a=parseROI($('roia').value);
  const b=parseROI($('roib').value);
  if(!a||!b){
    alert('\u8acb\u8f38\u5165 ROI x,y,w,h');
    return;
  }
  ['roia','roib','hit','cool','loop','forcea','forceb','risea','riseb','holda','holdb','falla','fallb','limit','ptoutab','ptoutba','prlimita','prlimitb'].forEach(id=>markInputDirty(id));
  const url=`/set?ax=${a[0]}&ay=${a[1]}&aw=${a[2]}&ah=${a[3]}&bx=${b[0]}&by=${b[1]}&bw=${b[2]}&bh=${b[3]}&hit=${$('hit').value}&cool=${$('cool').value}&loop=${$('loop').value}&forcea=${$('forcea').value}&forceb=${$('forceb').value}&risea=${$('risea').value}&riseb=${$('riseb').value}&holda=${$('holda').value}&holdb=${$('holdb').value}&falla=${$('falla').value}&fallb=${$('fallb').value}&limit=${$('limit').value}&ptout_ab=${$('ptoutab').value}&ptout_ba=${$('ptoutba').value}&prlimit_a=${$('prlimita').value}&prlimit_b=${$('prlimitb').value}`;
  await fetch(url);
  updateRoiBoxes();
}
async function applyRecommendedParams(){
  $('loop').value='60';
  $('hit').value='2';
  $('cool').value='3000';
  $('forcea').value='60';
  $('forceb').value='65';
  $('risea').value='1000';
  $('riseb').value='500';
  $('holda').value='0';
  $('holdb').value='200';
  $('falla').value='1000';
  $('fallb').value='1000';
  if($('prlimita')) $('prlimita').value='0';
  if($('prlimitb')) $('prlimitb').value='0';
  await saveParams();
  refresh();
}
async function saveTcount(){
  await fetch(`/set?tcount=${$('tcount').value}`);
}
async function toggleDetect(){
  if(!isDetectRunning && streaming) await stopStream();
  await fetch(isDetectRunning?'/stop':'/start');
  refresh();
}
async function toggleMode(){
  const nextMode=currentMode==='detect'?'monitor':'detect';
  await fetch(`/mode?m=${nextMode}`);
  refresh();
}
async function setMode(mode){
  await fetch(`/mode?m=${mode}`);
  refresh();
}
async function toggleAutoLock(){
  await fetch('/autolocktoggle');
  refresh();
}
async function relearnROI(){
  await fetch('/relearnroi');
  refresh();
  if(!streaming) requestFrame('\u6b63\u5728\u64f7\u53d6\u55ae\u5f35\u5f71\u50cf...', true);
}
async function saveWiFi(){
  const ssid=($('sta_scan').value||'').trim() || ($('sta_ssid').value||'').trim();
  const pass=$('sta_pass').value||'';
  if(!ssid){
    alert('\u8acb\u5148\u9078\u64c7\u6383\u63cf\u7d50\u679c\uff0c\u82e5\u627e\u4e0d\u5230\u518d\u624b\u52d5\u8f38\u5165 SSID');
    return;
  }
  const r=await fetch(`/wifiCfg?stae=1&ssid=${encodeURIComponent(ssid)}&pass=${encodeURIComponent(pass)}`);
  const txt=await r.text();
  alert(txt==='WIFI_CFG_OK' ? '\u5916\u90e8 Wi-Fi \u8a2d\u5b9a\u5df2\u5132\u5b58' : txt);
  refresh();
}
async function disableWiFi(){
  const r=await fetch('/wifiCfg?clear=1');
  const txt=await r.text();
  alert(txt==='WIFI_CFG_OK' ? '\u5df2\u505c\u7528\u5916\u90e8 Wi-Fi' : txt);
  refresh();
}
async function learnTicket(){
  const r=await fetch('/learnTicket');
  const txt=await r.text();
  alert(txt==='LEARN_TICKET_OK' ? '\u9580\u7968\u6a21\u677f\u5b78\u7fd2\u5b8c\u6210' : '\u9580\u7968\u6a21\u677f\u5b78\u7fd2\u5931\u6557');
  refresh();
  if(!streaming) requestFrame('\u6b63\u5728\u64f7\u53d6\u55ae\u5f35\u5f71\u50cf...', true);
}
async function learnCash(){
  const r=await fetch('/learnCash');
  const txt=await r.text();
  alert(txt==='LEARN_CASH_OK' ? '\u73fe\u91d1\u6a21\u677f\u5b78\u7fd2\u5b8c\u6210' : '\u73fe\u91d1\u6a21\u677f\u5b78\u7fd2\u5931\u6557');
  refresh();
  if(!streaming) requestFrame('\u6b63\u5728\u64f7\u53d6\u55ae\u5f35\u5f71\u50cf...', true);
}
async function clearTemplates(){
  if(!confirm('\u78ba\u5b9a\u6e05\u9664\u5df2\u5b78\u7fd2\u6a21\u677f\uff1f')) return;
  const r=await fetch('/clearTemplates');
  const txt=await r.text();
  alert(txt==='CLEAR_TEMPLATES_OK' ? '\u5df2\u6e05\u9664\u5df2\u5b78\u7fd2\u6a21\u677f' : txt);
  refresh();
}
async function pulseA(){ await fetch('/pulseA'); refresh(); }
async function pulseB(){ await fetch('/pulseB'); refresh(); }
async function toggleRelay(){ await fetch('/relayPol'); refresh(); }
async function toggleFocusMode(){
  await fetch('/focusmode');
  if(!streaming) requestFrame('\u6b63\u5728\u64f7\u53d6\u55ae\u5f35\u5f71\u50cf...', true);
  refresh();
}
async function toggleLockAE(){
  await fetch('/lockae');
  if(!streaming) requestFrame('\u6b63\u5728\u64f7\u53d6\u55ae\u5f35\u5f71\u50cf...', true);
  refresh();
}
async function setRotate(mode){
  await fetch(`/rotate?mode=${mode}`);
  renderResRotate({rotateMode:mode});
  if(streaming) restartStream(); else requestFrame('\u6b63\u5728\u64f7\u53d6\u55ae\u5f35\u5f71\u50cf...', true);
  setTimeout(updateRoiBoxes, 150);
  refresh();
}
async function setRes(mode){
  await fetch(`/setres?mode=${mode}`);
  renderResRotate({resMode:mode});
  setTimeout(()=>{ if(streaming) restartStream(); else requestFrame('\u6b63\u5728\u64f7\u53d6\u55ae\u5f35\u5f71\u50cf...', true); refresh(); }, 700);
}
async function resetDefaults(){
  if(!confirm('\u78ba\u5b9a\u56de\u5fa9\u9810\u8a2d\u53c3\u6578\uff1f')) return;
  stopStream();
  await fetch('/resetNVS');
  setTimeout(()=>location.reload(), 700);
}
async function resetCounter(){
  if(!confirm('\u78ba\u5b9a\u91cd\u7f6e\u8a08\u6578\uff1f')) return;
  await fetch('/resetCounter');
  refresh();
}
async function clearPairError(){
  await fetch('/clearPairError');
  refresh();
}

camwrap.addEventListener('mousedown',startDraw);
camwrap.addEventListener('touchstart',startDraw,{passive:false});
camwrap.addEventListener('mousemove',drawMove);
camwrap.addEventListener('touchmove',drawMove,{passive:false});
camwrap.addEventListener('mouseup',endDraw);
camwrap.addEventListener('touchend',endDraw,{passive:false});
document.addEventListener('mousemove',moveBox);
document.addEventListener('touchmove',moveBox,{passive:false});
document.addEventListener('mouseup',endBox);
document.addEventListener('touchend',endBox,{passive:false});
bindBox($('roiAbox'),'A');
bindBox($('roiBbox'),'B');
selectROI('A');
setShotState(false,'\u5c1a\u672a\u53d6\u5f97\u5f71\u50cf');
$('sta_scan').addEventListener('change',()=>{ if($('sta_scan').value) $('sta_ssid').value=''; });
['roia','roib','hit','cool','loop','forcea','forceb','risea','riseb','holda','holdb','falla','fallb','limit','ptoutab','ptoutba','prlimita','prlimitb'].forEach(id=>$(id).addEventListener('change',saveParams));
['roia','roib','hit','cool','loop','forcea','forceb','risea','riseb','holda','holdb','falla','fallb','limit','ptoutab','ptoutba','prlimita','prlimitb'].forEach(id=>$(id).addEventListener('input',()=>markInputDirty(id)));
$('tcount').addEventListener('change',saveTcount);
window.addEventListener('resize',updateRoiBoxes);
window.addEventListener('focus',()=>{
  clearBackgroundSuspend();
  claimControllerTab(true);
  if(streaming || alignStreaming) restartStream();
});
window.addEventListener('beforeunload',()=>{
  clearBackgroundSuspend();
  releaseControllerTab();
});
window.addEventListener('storage',(e)=>{
  if(e.key===TAB_OWNER_KEY){
    try{
      const owner=localStorage.getItem(TAB_OWNER_KEY)||'';
      if(owner && owner!==TAB_ID && (streaming || alignStreaming)){
        suspendPreviewRequests('\u6b64\u5206\u9801\u5df2\u8b93\u51fa\u63a7\u5236\u6b0a');
      }
    }catch(err){}
  }
});
document.addEventListener('visibilitychange',()=>{
  if(document.hidden){
    armBackgroundSuspend();
  }else{
    clearBackgroundSuspend();
    claimControllerTab(true);
    if(streaming || alignStreaming) restartStream();
  }
});
setInterval(()=>{
  if(!document.hidden) claimControllerTab(false);
}, OWNER_HEARTBEAT_MS);
setInterval(refreshLive, LIVE_STATUS_MS);
setInterval(refreshStateFast, STATUS_FAST_MS);
claimControllerTab(true);
refresh();
</script>
</body>
</html>
)RBUI";
