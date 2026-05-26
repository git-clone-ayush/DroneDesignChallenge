#include "WebTask.h"

#if FEATURE_WEB_UI
  #include <WiFi.h>
  #include <WebServer.h>
#endif

#include "ArmTask.h"
#include "ArmManagerTask.h"

#if FEATURE_WEB_UI
static WebServer server(80);
#endif

// Minimal UI page (served from flash)
#if FEATURE_WEB_UI
static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
  <meta name="viewport" content="width=device-width,initial-scale=1" />
  <title>SeedBox Ground Station</title>
  <style>
    body { font-family: Arial, sans-serif; margin: 12px; }
    .row { display:flex; gap:10px; flex-wrap:wrap; align-items:center; margin: 8px 0; }
    .card { border:1px solid #ccc; border-radius:10px; padding:10px; margin:8px 0; }
    button { padding:8px 12px; }
    input { padding:7px; width:110px; }
    table { border-collapse: collapse; width:100%; }
    th, td { border:1px solid #ddd; padding:6px; font-size:14px; }
    th { background:#f4f4f4; }
    .bad { background:#ffe3e3; }
    .ok { background:#e7ffe7; }
    .mono { font-family: ui-monospace, SFMono-Regular, Menlo, monospace; }
  </style>
</head>
<body>
  <h2>SeedBox Ground Station (AP mode)</h2>
  <div class="card">
    <div class="row">
      <div><b>Interval (ms)</b> <input id="interval" type="number" min="1000" max="5000"></div>
      <button onclick="setIntervalMs()">Set Interval</button>

      <div class="row">
        <a href="/servo">Servo Test</a>
      </div>


      <div><b>Delays</b>
        iso->drop <input id="d1" type="number" min="0" max="5000" value="250">
        drop->reset <input id="d2" type="number" min="0" max="5000" value="250">
      </div>
      <button onclick="setDelays()">Set Delays</button>

      <div>
        <b>Debug</b>
        <button onclick="setDebug(1)">ON</button>
        <button onclick="setDebug(0)">OFF</button>
      </div>
    </div>

    <div class="row">
      <div><b>Threshold all</b> <input id="thrAll" type="number" min="0" max="4095"></div>
      <button onclick="setThrAll()">Set All Thr</button>
    </div>
    <div class="mono" id="mgr"></div>
  </div>

  <div class="card">
    <h3>Arms</h3>
    <table>
      <thead>
        <tr>
          <th>Arm</th><th>Raw</th><th>Filt</th><th>Thr</th><th>Jam</th><th>Relay</th><th>Busy</th><th>State</th><th>Actions</th>
        </tr>
      </thead>
      <tbody id="arms"></tbody>
    </table>
  </div>

<script>
async function apiGet(url){
  const r = await fetch(url);
  if(!r.ok) throw new Error(await r.text());
  return r.json();
}
async function apiPost(url){
  const r = await fetch(url, {method:'POST'});
  if(!r.ok) throw new Error(await r.text());
  return r.text();
}

async function setIntervalMs(){
  const v = document.getElementById('interval').value;
  const r = await fetch('/api/interval', {
    method: 'POST',
    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
    body: `ms=${encodeURIComponent(v)}`
  });
  if(!r.ok) throw new Error(await r.text());
}
async function setDelays(){
  const d1 = document.getElementById('d1').value;
  const d2 = document.getElementById('d2').value;
  const body = `d1=${encodeURIComponent(d1)}&d2=${encodeURIComponent(d2)}`;
  const r = await fetch('/api/delays', {
    method: 'POST',
    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
    body
  });
  if(!r.ok) throw new Error(await r.text());
}
async function setDebug(en){
  const body = `en=${encodeURIComponent(en)}`;
  const r = await fetch('/api/debug', {
    method: 'POST',
    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
    body
  });
  if(!r.ok) throw new Error(await r.text());
}
async function setThrAll(){
  const v = document.getElementById('thrAll').value;
  const body = `arm=all&v=${encodeURIComponent(v)}`;
  const r = await fetch('/api/thr', {
    method: 'POST',
    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
    body
  });
  if(!r.ok) throw new Error(await r.text());
}
async function setThrArm(arm){
  const v = document.getElementById(`thr_${arm}`).value;
  const body = `arm=${encodeURIComponent(arm)}&v=${encodeURIComponent(v)}`;
  const r = await fetch('/api/thr', {
    method: 'POST',
    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
    body
  });
  if(!r.ok) throw new Error(await r.text());
}
async function dropArm(arm){
  const body = `arm=${encodeURIComponent(arm)}`;
  const r = await fetch('/api/drop', {
    method: 'POST',
    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
    body
  });
  if(!r.ok) throw new Error(await r.text());
}
async function setAnglesArm(arm){
  const ic = document.getElementById(`ic_${arm}`).value;
  const io = document.getElementById(`io_${arm}`).value;
  const dc = document.getElementById(`dc_${arm}`).value;
  const dO = document.getElementById(`do_${arm}`).value;
  const body = `arm=${encodeURIComponent(arm)}&ic=${encodeURIComponent(ic)}&io=${encodeURIComponent(io)}&dc=${encodeURIComponent(dc)}&do=${encodeURIComponent(dO)}`;
  const r = await fetch('/api/angles', {
    method: 'POST',
    headers: {'Content-Type': 'application/x-www-form-urlencoded'},
    body
  });
  if(!r.ok) throw new Error(await r.text());
}

function armRow(a){
  const cls = a.jam ? "bad" : "ok";
  return `
  <tr class="${cls}">
    <td>${a.i}</td>
    <td>${a.raw}</td>
    <td>${a.filt}</td>
    <td>
      <input id="thr_${a.i}" type="number" min="0" max="4095" value="${a.thr}" style="width:90px;">
      <button onclick="setThrArm(${a.i})">Set</button>
    </td>
    <td>${a.jam ? "YES" : "NO"}</td>
    <td>${a.relay ? "ON" : "OFF"}</td>
    <td>${a.busy ? "YES" : "NO"}</td>
    <td>${a.state}</td>
    <td>
      <div class="row">
        <label>IC <input id="ic_${a.i}" type="number" min="0" max="180" value="${a.ic}" style="width:70px;"></label>
        <label>IO <input id="io_${a.i}" type="number" min="0" max="180" value="${a.io}" style="width:70px;"></label>
        <label>DC <input id="dc_${a.i}" type="number" min="0" max="180" value="${a.dc}" style="width:70px;"></label>
        <label>DO <input id="do_${a.i}" type="number" min="0" max="180" value="${a.dO}" style="width:70px;"></label>
        <button onclick="setAnglesArm(${a.i})">Set Angles</button>
        <button onclick="dropArm(${a.i})">Drop</button>
      </div>
    </td>
  </tr>`;
}

async function refresh(){
  try{
    const s = await apiGet('/api/status');
    document.getElementById('interval').value = s.mgr.interval;
    document.getElementById('mgr').textContent =
      `interval=${s.mgr.interval} inProg=${s.mgr.inProg} active=${s.mgr.active} last=${s.mgr.last} nextAt=${s.mgr.nextAt}`;

    const tbody = document.getElementById('arms');
    tbody.innerHTML = s.arms.map(armRow).join('');
  } catch(e){
    console.log(e);
  }
}

setInterval(refresh, 500);
refresh();
</script>
</body>
</html>
)HTML";
#endif

#if FEATURE_WEB_UI
static const char SERVO_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
  <meta name="viewport" content="width=device-width,initial-scale=1" />
  <title>Servo Test</title>
  <style>
    body { font-family: Arial, sans-serif; margin: 12px; }
    .card { border:1px solid #ccc; border-radius:10px; padding:10px; margin:10px 0; }
    .row { display:flex; gap:10px; flex-wrap:wrap; align-items:center; margin: 8px 0; }
    input, select { padding:8px; }
    button { padding:8px 12px; }
    .mono { font-family: ui-monospace, SFMono-Regular, Menlo, monospace; }
  </style>
</head>
<body>
  <h2>Servo Test (PCA9685)</h2>

  <div class="card">
    <div class="row">
      <a href="/">&lt;- Back</a>
    </div>

    <div class="row">
      <label><b>Channel</b>
        <select id="ch">
          <option>0</option><option>1</option><option>2</option><option>3</option>
          <option>4</option><option>5</option><option>6</option><option>7</option>
          <option>8</option><option>9</option><option>10</option><option>11</option>
          <option>12</option><option>13</option><option>14</option><option>15</option>
        </select>
      </label>

      <label><b>Angle</b>
        <input id="angle" type="range" min="0" max="180" value="90" oninput="angLab.textContent=this.value">
        <span class="mono" id="angLab">90</span>
      </label>

      <button onclick="send()">Send</button>
      <button onclick="setAngle(90)">Center</button>
      <button onclick="setAngle(0)">0 deg</button>
      <button onclick="setAngle(180)">180 deg</button>
    </div>

    <hr>

    <div class="row">
      <label><b>Arm</b>
        <select id="arm">
          <option value="0">Arm 0</option><option value="1">Arm 1</option><option value="2">Arm 2</option>
          <option value="3">Arm 3</option><option value="4">Arm 4</option><option value="5">Arm 5</option>
        </select>
      </label>

      <button onclick="armCmd('iso_open')">ISO Open</button>
      <button onclick="armCmd('iso_close')">ISO Close</button>
      <button onclick="armCmd('drop_open')">DROP Open</button>
      <button onclick="armCmd('drop_close')">DROP Close</button>
    </div>

    <div class="mono" id="msg"></div>
  </div>

<script>
async function apiPost(url){
  const r = await fetch(url, {method:'POST'});
  const t = await r.text();
  if(!r.ok) throw new Error(t);
  return t;
}
function show(s){ document.getElementById('msg').textContent = s; }

async function send(){
  const ch = document.getElementById('ch').value;
  const a  = document.getElementById('angle').value;
  try{
    const body = `ch=${encodeURIComponent(ch)}&angle=${encodeURIComponent(a)}`;
    const r = await fetch('/api/servo', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body
    });
    const t = await r.text();
    if(!r.ok) throw new Error(t);
    show(`OK ch=${ch} angle=${a}`);
  }catch(e){ show(`ERR: ${e}`); }
}

async function setAngle(v){
  document.getElementById('angle').value = v;
  document.getElementById('angLab').textContent = v;
  await send();
}

async function armCmd(kind){
  const arm = document.getElementById('arm').value;
  try{
    const body = `arm=${encodeURIComponent(arm)}&kind=${encodeURIComponent(kind)}`;
    const r = await fetch('/api/arm_servo', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body
    });
    const t = await r.text();
    if(!r.ok) throw new Error(t);
    show(`OK arm=${arm} kind=${kind}`);
  }catch(e){ show(`ERR: ${e}`); }
}
</script>
</body>
</html>
)HTML";
#endif


WebTask::WebTask(EventBus& bus, ArmTask& armTask, ArmManagerTask& mgr)
  : bus_(bus), armTask_(armTask), mgr_(mgr) {}

void WebTask::begin() {
#if FEATURE_WEB_UI
  setupRoutes_();
  server.begin();
#if LOG_SERIAL
  Serial.println("Web UI started: http://192.168.4.1/");
#endif
#endif
}

void WebTask::update(uint32_t nowMs) {
  (void)nowMs;
#if FEATURE_WEB_UI
  server.handleClient();
#endif
}

#if FEATURE_WEB_UI
void WebTask::setupRoutes_() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);

  });


  server.on("/api/status", HTTP_GET, [this]() {
    server.send(200, "application/json", buildStatusJson_());
  });

  server.on("/api/interval", HTTP_POST, [this]() {
    if (!server.hasArg("ms")) { server.send(400, "text/plain", "missing ms"); return; }
    int ms = server.arg("ms").toInt();
    bus_.publish(Event{EventType::SetDropIntervalMs, ms, 0});
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/delays", HTTP_POST, [this]() {
    if (!server.hasArg("d1") || !server.hasArg("d2")) { server.send(400, "text/plain", "missing d1/d2"); return; }
    int d1 = server.arg("d1").toInt();
    int d2 = server.arg("d2").toInt();
    bus_.publish(Event{EventType::SetServoDelays, d1, d2});
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/thr", HTTP_POST, [this]() {
    if (!server.hasArg("arm") || !server.hasArg("v")) { server.send(400, "text/plain", "missing arm/v"); return; }
    String armS = server.arg("arm");
    int v = server.arg("v").toInt();
    if (armS == "all") {
      bus_.publish(Event{EventType::SetIrThreshold, -1, v});
    } else {
      int arm = armS.toInt();
      bus_.publish(Event{EventType::SetIrThreshold, arm, v});
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/drop", HTTP_POST, [this]() {
    if (!server.hasArg("arm")) { server.send(400, "text/plain", "missing arm"); return; }
    int arm = server.arg("arm").toInt();
    bus_.publish(Event{EventType::DropRequest, arm, 0});
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/angles", HTTP_POST, [this]() {
    if (!server.hasArg("arm") || !server.hasArg("ic") || !server.hasArg("io") ||
        !server.hasArg("dc") || !server.hasArg("do")) {
      server.send(400, "text/plain", "missing arm/ic/io/dc/do");
      return;
    }
    int arm = server.arg("arm").toInt();
    int ic = server.arg("ic").toInt();
    int io = server.arg("io").toInt();
    int dc = server.arg("dc").toInt();
    int dO = server.arg("do").toInt();
    if (!armTask_.setArmAngles(arm, ic, io, dc, dO)) {
      server.send(400, "text/plain", "bad arm");
      return;
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/debug", HTTP_POST, [this]() {
    if (!server.hasArg("en")) { server.send(400, "text/plain", "missing en"); return; }
    int en = server.arg("en").toInt();
    bus_.publish(Event{EventType::SetDebugEnabled, en ? 1 : 0, 0});
    server.send(200, "text/plain", "OK");
  });

  server.on("/servo", HTTP_GET, []() {
  server.send_P(200, "text/html", SERVO_HTML);
});

server.on("/api/servo", HTTP_POST, [this]() {
  if (!server.hasArg("ch") || !server.hasArg("angle")) {
    server.send(400, "text/plain", "missing ch/angle");
    return;
  }
  int ch = server.arg("ch").toInt();
  int angle = server.arg("angle").toInt();

  if (ch < 0 || ch > 15) { server.send(400, "text/plain", "bad ch"); return; }
  if (angle < 0) angle = 0;
  if (angle > 180) angle = 180;

  armTask_.testServoChannel((uint8_t)ch, angle);
  server.send(200, "text/plain", "OK");
});

server.on("/api/arm_servo", HTTP_POST, [this]() {
  if (!server.hasArg("arm") || !server.hasArg("kind")) {
    server.send(400, "text/plain", "missing arm/kind");
    return;
  }
  int arm = server.arg("arm").toInt();
  String kind = server.arg("kind");
  if (arm < 0 || arm >= ARM_COUNT) { server.send(400, "text/plain", "bad arm"); return; }

  if (kind == "iso_open") armTask_.testArmIso(arm, true);
  else if (kind == "iso_close") armTask_.testArmIso(arm, false);
  else if (kind == "drop_open") armTask_.testArmDrop(arm, true);
  else if (kind == "drop_close") armTask_.testArmDrop(arm, false);
  else { server.send(400, "text/plain", "bad kind"); return; }

  server.send(200, "text/plain", "OK");
});

}
#endif

String WebTask::buildStatusJson_() const {
#if !FEATURE_WEB_UI
  return "{}";
#else
  // Build JSON manually (small + no extra libs)
  String out;
  out.reserve(1200);
  out += "{";

  out += "\"mgr\":{";
  out += "\"interval\":" + String(mgr_.getDropIntervalMs()) + ",";
  out += "\"inProg\":" + String(mgr_.isDropInProgress() ? 1 : 0) + ",";
  out += "\"active\":" + String(mgr_.getActiveArm()) + ",";
  out += "\"last\":" + String(mgr_.getLastUsedArm()) + ",";
  out += "\"nextAt\":" + String(mgr_.getNextDropAtMs());
  out += "},";

  out += "\"arms\":[";
  for (int i = 0; i < ARM_COUNT; ++i) {
    auto st = armTask_.getArmStatus(i);
    out += "{";
    out += "\"i\":" + String(i) + ",";
    out += "\"raw\":" + String((long)st.irRaw) + ",";
    out += "\"filt\":" + String((long)st.irFiltered) + ",";
    out += "\"thr\":" + String((long)st.threshold) + ",";
    out += "\"jam\":" + String(st.jammed ? 1 : 0) + ",";
    out += "\"relay\":" + String(st.relayOn ? 1 : 0) + ",";
    out += "\"busy\":" + String(st.busy ? 1 : 0) + ",";
    out += "\"state\":" + String((int)st.state) + ",";
    out += "\"ic\":" + String((int)st.isoClosed) + ",";
    out += "\"io\":" + String((int)st.isoOpen) + ",";
    out += "\"dc\":" + String((int)st.dropClosed) + ",";
    out += "\"dO\":" + String((int)st.dropOpen);
    out += "}";
    if (i != ARM_COUNT - 1) out += ",";
  }
  out += "]";
  out += "}";

  return out;
#endif
}
