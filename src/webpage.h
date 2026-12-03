#pragma once

const char index_html[] = R"rawliteral(
<!DOCTYPE html><html><body>
  <h1>ESP32 Two-Way</h1>

  <p>LED: <span id="led">?</span></p>
  <p>Calibration: <span id="cal">?</span></p>
  <p>Measurement: <span id="meas">?</span></p>

  <p>Measurement AX: <span id="valMAX">?</span></p>
  <p>Measurement AY: <span id="valMAY">?</span></p>
  <p>Measurement AZ: <span id="valMAZ">?</span></p>
  <p>Measurement GX: <span id="valMGX">?</span></p>
  <p>Measurement GY: <span id="valMGY">?</span></p>
  <p>Measurement GZ: <span id="valMGZ">?</span></p>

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
    if (key === 'mdata') fill(['valMAX','valMAY','valMAZ','valMGX','valMGY','valMGZ'], value);
  };

  function fill(ids, csv) {
    const vals = csv.split(',');
    ids.forEach((id, n) => document.getElementById(id).innerText = vals[n]);
  }

</script>
</body></html>
)rawliteral";

