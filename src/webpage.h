#pragma once

const char index_html[] = R"rawliteral(
<!DOCTYPE html><html><body>
  <h1>ESP32 Two-Way</h1>

  <p>LED: <span id="led">?</span></p>

  <p>Measurement AX: <span id="valMAX">?</span></p>
  <p>Measurement AY: <span id="valMAY">?</span></p>
  <p>Measurement AZ: <span id="valMAZ">?</span></p>
  <p>Measurement GX: <span id="valMGX">?</span></p>
  <p>Measurement GY: <span id="valMGY">?</span></p>
  <p>Measurement GZ: <span id="valMGZ">?</span></p>
  <p>Measured Magnitude of Acceleration: <span id="valMAM">?</span></p>
  <p>Measured Magnitude of Angular Velocity: <span id="valMGM">?</span></p>

  <p>
    Average window: samples
    <input id="winStart" type="number" min="1" max="10" value="1" style="width:4em"> to
    <input id="winEnd"   type="number" min="1" max="10" value="10" style="width:4em">
    <button onclick="setWindow(0, Infinity)">Use all</button>
    <span id="winInfo" style="color:#555"></span>
  </p>
  <p style="color:#555;font-size:0.9em">Tip: click and drag across either chart to select the window.</p>

  <h3>Measurement buffer: acceleration (g)</h3>
  <canvas id="chartAcc" width="600" height="250" style="border:1px solid #ccc;touch-action:none;cursor:crosshair"></canvas>
  <h3>Measurement buffer: angular velocity (deg/s)</h3>
  <canvas id="chartGyro" width="600" height="250" style="border:1px solid #ccc;touch-action:none;cursor:crosshair"></canvas>

  <p>Current Acceleration X: <span id="valAX">?</span></p>
  <p>Current Acceleration Y: <span id="valAY">?</span></p>
  <p>Current Acceleration Z: <span id="valAZ">?</span></p>
  <p>Current Gyroscope X: <span id="valGX">?</span></p>
  <p>Current Gyroscope Y: <span id="valGY">?</span></p>
  <p>Current Gyroscope Z: <span id="valGZ">?</span></p>

  <p>Current Magnitude of Acceleration: <span id="valAM">?</span></p>
  <p>Current Magnitude of Angular Velocity: <span id="valGM">?</span></p>

  <p>Click the buttons below to send commands to the ESP32:</p>
  <button onclick="ws.send('toggle')">Toggle LED</button>
  <button onclick="ws.send('calibrate')">Calibrate</button>
  <button onclick="ws.send('measure')">Measure</button>
  <button onclick="ws.send('reset')">Reset</button>
  <p id="status">connecting...</p>

<script>
  const ws = new WebSocket(`ws://${location.host}/ws`);

  ws.onopen  = () => document.getElementById('status').innerText = 'connected';
  ws.onclose = () => document.getElementById('status').innerText = 'disconnected';

  // RECEIVING: runs whenever the ESP32 sends something
  ws.onmessage = (e) => {
    // messages look like "led:1" or "imu:ax,ay,az,gx,gy,gz"
    const i = e.data.indexOf(':');
    const key = e.data.slice(0, i);
    const value = e.data.slice(i + 1);

    if (key === 'led') document.getElementById('led').innerText = value === '1' ? 'ON' : 'OFF';
    if (key === 'cal') document.getElementById('cal').innerText = value === '1' ? 'IN PROGRESS' : 'NOT IN PROGRESS';
    if (key === 'meas') document.getElementById('meas').innerText = value === '1' ? 'IN PROGRESS' : 'NOT IN PROGRESS';

    if (key === 'imu')   fill(['valAX','valAY','valAZ','valGX','valGY','valGZ','valAM','valGM'], value);
    if (key === 'mbuf')  showMeasurement(value);
  };

  // ---- measurement state ----
  let meas = null;              // { ax:[], ay:[], ..., gm:[] } from the last "mbuf" frame
  let win  = { start: 0, end: 9 };  // selected window, 0-based, inclusive

  // "ax,ay,az,gx,gy,gz;ax,...;" -> columns
  function showMeasurement(payload) {
    const rows = payload.split(';').filter(r => r.length).map(r => r.split(',').map(Number));
    const col = c => rows.map(r => r[c]);
    const mag = (a, b, c) => rows.map(r => Math.hypot(r[a], r[b], r[c]));
    meas = {
      ax: col(0), ay: col(1), az: col(2), gx: col(3), gy: col(4), gz: col(5),
      am: mag(0, 1, 2), gm: mag(3, 4, 5),
    };
    setWindow(win.start, win.end);   // keep the previous window (clamped) and redraw
  }

  // set the window (0-based, any order), sync the inputs, recompute + redraw
  function setWindow(a, b) {
    const n = meas ? meas.ax.length : 10;
    const clamp = v => Math.max(0, Math.min(n - 1, Math.round(v)));
    a = clamp(a); b = clamp(b);
    win = { start: Math.min(a, b), end: Math.max(a, b) };
    document.getElementById('winStart').value = win.start + 1;
    document.getElementById('winEnd').value   = win.end + 1;
    render();
  }

  function render() {
    if (!meas) return;
    const { start, end } = win;
    const count = end - start + 1;

    // averages over the selected window only go into the "Measurement" fields
    const avg = a => (a.slice(start, end + 1).reduce((s, v) => s + v, 0) / count).toFixed(3);
    const m = meas;
    fill(['valMAX','valMAY','valMAZ','valMGX','valMGY','valMGZ','valMAM','valMGM'],
         [m.ax, m.ay, m.az, m.gx, m.gy, m.gz, m.am, m.gm].map(avg).join(','));
    document.getElementById('winInfo').innerText =
      `(averaging ${count} of ${m.ax.length} samples)`;

    drawChart('chartAcc', [
      { label: 'X',   color: '#d62728', data: m.ax },
      { label: 'Y',   color: '#2ca02c', data: m.ay },
      { label: 'Z',   color: '#1f77b4', data: m.az },
      { label: '|a|', color: '#333333', data: m.am },
    ]);
    drawChart('chartGyro', [
      { label: 'X',   color: '#d62728', data: m.gx },
      { label: 'Y',   color: '#2ca02c', data: m.gy },
      { label: 'Z',   color: '#1f77b4', data: m.gz },
      { label: '|w|', color: '#333333', data: m.gm },
    ]);
  }

  // typing in the From/To boxes
  ['winStart', 'winEnd'].forEach(id => document.getElementById(id).addEventListener('change', () =>
    setWindow(+document.getElementById('winStart').value - 1, +document.getElementById('winEnd').value - 1)));

  // ---- chart layout (shared by drawing and drag-to-select) ----
  const PAD = { L: 50, R: 60, T: 10, B: 30 };

  // canvas pixel x -> nearest sample index
  function indexAt(cv, clientX) {
    const r = cv.getBoundingClientRect();
    const px = (clientX - r.left) * cv.width / r.width;   // handles CSS scaling
    const n = meas.ax.length, pw = cv.width - PAD.L - PAD.R;
    return n > 1 ? (px - PAD.L) * (n - 1) / pw : 0;
  }

  // drag across a chart to select the window (pointer events = mouse + touch)
  ['chartAcc', 'chartGyro'].forEach(id => {
    const cv = document.getElementById(id);
    let anchor = null;
    cv.addEventListener('pointerdown', e => {
      if (!meas) return;
      anchor = indexAt(cv, e.clientX);
      cv.setPointerCapture(e.pointerId);
      setWindow(anchor, anchor);
    });
    cv.addEventListener('pointermove', e => {
      if (anchor !== null) setWindow(anchor, indexAt(cv, e.clientX));
    });
    const stop = () => { anchor = null; };
    cv.addEventListener('pointerup', stop);
    cv.addEventListener('pointercancel', stop);
  });

  // Minimal line chart on a <canvas> (no internet on the ESP32 AP, so no Chart.js CDN)
  function drawChart(id, series) {
    const cv = document.getElementById(id), ctx = cv.getContext('2d');
    const W = cv.width, H = cv.height, padL = PAD.L, padR = PAD.R, padT = PAD.T, padB = PAD.B;
    const pw = W - padL - padR, ph = H - padT - padB;
    ctx.clearRect(0, 0, W, H);

    const all = series.flatMap(s => s.data);
    let min = Math.min(...all, 0), max = Math.max(...all, 0);
    if (max - min < 1e-6) { max += 1; min -= 1; }
    const span = max - min; min -= span * 0.05; max += span * 0.05;

    const n = series[0].data.length;
    const x = i => padL + (n > 1 ? i * pw / (n - 1) : pw / 2);
    const y = v => padT + (max - v) * ph / (max - min);

    // shaded selected window (half a sample step either side of the chosen points)
    const step = n > 1 ? pw / (n - 1) : pw;
    const x0 = Math.max(padL, x(win.start) - step / 2), x1 = Math.min(padL + pw, x(win.end) + step / 2);
    ctx.fillStyle = 'rgba(255, 200, 0, 0.2)';
    ctx.fillRect(x0, padT, x1 - x0, ph);
    ctx.strokeStyle = 'rgba(200, 150, 0, 0.8)';
    ctx.strokeRect(x0, padT, x1 - x0, ph);

    // grid + y labels
    ctx.font = '11px sans-serif'; ctx.fillStyle = '#555'; ctx.strokeStyle = '#eee';
    ctx.textAlign = 'right'; ctx.textBaseline = 'middle';
    for (let k = 0; k <= 4; k++) {
      const v = min + (max - min) * k / 4, yy = y(v);
      ctx.beginPath(); ctx.moveTo(padL, yy); ctx.lineTo(padL + pw, yy); ctx.stroke();
      ctx.fillText(v.toFixed(2), padL - 5, yy);
    }
    // zero line
    ctx.strokeStyle = '#999'; ctx.beginPath(); ctx.moveTo(padL, y(0)); ctx.lineTo(padL + pw, y(0)); ctx.stroke();
    // x labels (sample number)
    ctx.textAlign = 'center'; ctx.textBaseline = 'top';
    for (let i = 0; i < n; i++) ctx.fillText(i + 1, x(i), padT + ph + 5);

    // lines + direct labels at the end of each line
    ctx.lineWidth = 2; ctx.textAlign = 'left'; ctx.textBaseline = 'middle';
    series.forEach(s => {
      ctx.strokeStyle = s.color; ctx.fillStyle = s.color;
      ctx.beginPath();
      s.data.forEach((v, i) => i ? ctx.lineTo(x(i), y(v)) : ctx.moveTo(x(i), y(v)));
      ctx.stroke();
      s.data.forEach((v, i) => { ctx.beginPath(); ctx.arc(x(i), y(v), 3, 0, 2 * Math.PI); ctx.fill(); });
      ctx.fillText(s.label, x(n - 1) + 8, y(s.data[n - 1]));
    });
    ctx.lineWidth = 1;
  }

  function fill(ids, csv) {
    const vals = csv.split(',');
    ids.forEach((id, n) => document.getElementById(id).innerText = vals[n]);
  }

</script>
</body></html>
)rawliteral";

