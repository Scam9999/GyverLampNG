#pragma once

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang='ru'>
<head>
<meta charset='utf-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'>
<title>GyverLamp</title>
<style>
:root {
  --bg: #101418;
  --card: #18202a;
  --border: #24303d;
  --text: #e8eef5;
  --muted: #8fa3b8;
  --accent: #7dd3fc;
  --primary: #2563eb;
  --primary-active: #1d4ed8;
  --danger-bg: #3b1d22;
  --danger-border: #7f1d1d;
  --danger-text: #fecaca;
  --radius-card: 12px;
  --radius-control: 8px;
}
* { box-sizing: border-box; }
body {
  margin: 0;
  font-family: system-ui, -apple-system, 'Segoe UI', Roboto, sans-serif;
  background: var(--bg);
  color: var(--text);
}
main { max-width: 560px; margin: 0 auto; padding: 24px 16px 48px; }
h1 { font-size: 22px; margin: 0 0 4px; }
.sub { color: var(--muted); font-size: 13px; margin: 0 0 20px; }
.card {
  background: var(--card);
  border: 1px solid var(--border);
  border-radius: var(--radius-card);
  padding: 16px;
  margin: 0 0 14px;
}
.status {
  display: grid;
  grid-template-columns: auto minmax(0, 1fr);
  gap: 6px 12px;
  font-size: 13px;
  align-items: baseline;
}
.status b { color: var(--muted); font-weight: 500; white-space: nowrap; }
.status span {
  text-align: right;
  min-width: 0;
  overflow-wrap: anywhere;
  word-break: break-word;
}
fieldset { border: 0; padding: 0; margin: 0; }
legend {
  font-size: 13px;
  text-transform: uppercase;
  letter-spacing: .06em;
  color: var(--accent);
  margin: 0 0 8px;
}
label { display: block; font-size: 13px; color: #b7c6d6; margin: 10px 0 4px; }
input, select {
  width: 100%;
  min-width: 0;
  padding: 10px 12px;
  border-radius: var(--radius-control);
  border: 1px solid #2b3a4a;
  background: #0f151c;
  color: var(--text);
  font-size: 15px;
}
input:focus, select:focus {
  outline: 2px solid var(--primary);
  border-color: transparent;
}
input[type=checkbox] {
  width: auto;
  height: 18px;
  margin: 0 8px 0 0;
  vertical-align: -3px;
}
label.check {
  display: flex;
  align-items: center;
  gap: 8px;
  margin: 10px 0 6px;
  color: var(--text);
}
.hint { font-size: 12px; color: #7890a6; margin: 6px 0 0; line-height: 1.4; }
button {
  width: 100%;
  margin-top: 16px;
  padding: 12px;
  border: 0;
  border-radius: 9px;
  background: var(--primary);
  color: #fff;
  font-size: 15px;
  font-weight: 600;
  cursor: pointer;
}
button:active { background: var(--primary-active); }
button.secondary {
  background: var(--danger-bg);
  color: var(--danger-text);
  border: 1px solid var(--danger-border);
  font-weight: 500;
}
.err {
  background: var(--danger-bg);
  border: 1px solid var(--danger-border);
  color: var(--danger-text);
  padding: 10px 12px;
  border-radius: 8px;
  font-size: 13px;
  margin: 0 0 12px;
}
.ok {
  background: #0f2a1d;
  border: 1px solid #1d6b3a;
  color: #bbf7d0;
  padding: 10px 12px;
  border-radius: 8px;
  font-size: 13px;
  margin: 0 0 12px;
}
a { color: var(--accent); }
.foot {
  font-size: 12px;
  color: #7890a6;
  margin-top: 18px;
  display: flex;
  justify-content: space-between;
  gap: 12px;
  flex-wrap: wrap;
}
.row {
  display: grid;
  grid-template-columns: minmax(0, 1fr) minmax(0, 1fr);
  gap: 12px;
}
.row > div { min-width: 0; }
.val { color: var(--accent); font-variant-numeric: tabular-nums; }
input[type=range] {
  padding: 0;
  background: transparent;
  accent-color: var(--primary);
}
input[type=color] { padding: 2px; height: 42px; }
input[type=file] { padding: 8px; font-size: 13px; }
.progress {
  height: 10px;
  background: #0f151c;
  border: 1px solid var(--border);
  border-radius: 6px;
  overflow: hidden;
  margin-top: 12px;
}
.progress > div {
  height: 100%;
  width: 0;
  background: var(--primary);
  transition: width .15s;
}
.hidden { display: none !important; }
@media (max-width: 360px) { .row { grid-template-columns: 1fr; } }
</style>
</head>
<body>
<main>
<h1>GyverLamp</h1>
<p class='sub'>Wi-Fi лампа 11×10 · <span id='ver'>—</span></p>

<div id='err' class='err hidden'></div>
<div id='msg' class='ok hidden'></div>

<div class='card'><div class='status'>
  <b>Состояние</b><span id='stPower'>—</span>
  <b>Эффект</b><span id='stEffect'>—</span>
  <b>Матрица</b><span id='stMatrix'>—</span>
  <b>Яркость</b><span id='stBright'>—</span>
  <b>Wi-Fi</b><span id='stWifiMode'>—</span>
  <b>Сеть</b><span id='stSsid'>—</span>
  <b>IP-адрес</b><span id='stIp'>—</span>
  <b>Сигнал</b><span id='stRssi'>—</span>
  <b>MQTT</b><span id='stMqtt'>—</span>
  <b>Работает</b><span id='stUptime'>—</span>
  <b>Память</b><span id='stHeap'>—</span>
</div></div>
)HTML"
R"HTML(
<form id='powerForm' action='/api/set' method='post'>
<div class='card'><fieldset><legend>Питание</legend>
  <button id='powerBtn' name='toggle' value='1' type='submit'>Включить</button>
  <p class='hint'>Один клик по кнопке на корпусе — включить/выключить.</p>
</fieldset></div>
</form>

<form id='effectForm' action='/api/set' method='post'>
<div class='card'><fieldset><legend>Эффект</legend>
  <label for='effect'>Режим</label>
  <select id='effect' name='effect'></select>

  <label for='brightness'>Яркость <span class='val' id='brightnessVal'>—</span></label>
  <input id='brightness' name='brightness' type='range' min='1' max='255' step='1'>

  <label for='speed'>Скорость <span class='val' id='speedVal'>—</span></label>
  <input id='speed' name='speed' type='range' min='0' max='255' step='1'>
  <p class='hint'>Больше значение — быстрее.</p>

  <label for='scale'>Масштаб <span class='val' id='scaleVal'>—</span></label>
  <input id='scale' name='scale' type='range' min='0' max='100' step='1'>

  <label for='color'>Цвет</label>
  <div class='row'>
    <input id='color' name='color' type='color' value='#ffffff'>
    <input id='colorHex' type='text' readonly>
  </div>
  <p class='hint'>Выбор цвета переключает лампу на режим «Цвет».</p>
</fieldset></div>
</form>

<form id='netForm' action='/api/wifi' method='post' autocomplete='off'>
<div class='card'><fieldset><legend>Wi-Fi</legend>
  <label for='ssid'>Сеть</label>
  <input id='ssid' name='ssid' list='nets' maxlength='32' required>
  <datalist id='nets'></datalist>

  <label for='password'>Пароль</label>
  <input id='password' name='password' type='password' maxlength='63'
         placeholder='задан, оставьте пустым'>
  <p class='hint'>Пусто — оставить текущий. При смене сети пустой пароль = открытая сеть.</p>

  <button class='secondary' id='scanBtn' type='button'>Найти сети</button>
  <button type='submit'>Сохранить и перезагрузить</button>
</fieldset></div>
</form>

<form id='mqttForm' action='/api/mqtt' method='post' autocomplete='off'>
<div class='card'><fieldset><legend>MQTT</legend>
  <label class='check'><input id='mqttEnabled' name='enabled' type='checkbox' value='1'> Включить MQTT</label>

  <label for='mqttHost'>Сервер</label>
  <input id='mqttHost' name='host' maxlength='63' placeholder='192.168.1.10'>

  <div class='row'>
    <div>
      <label for='mqttPort'>Порт</label>
      <input id='mqttPort' name='port' type='number' min='1' max='65535' value='1883'>
    </div>
    <div>
      <label for='mqttDevice'>ID устройства</label>
      <input id='mqttDevice' name='device' maxlength='31'>
    </div>
  </div>

  <label for='mqttUser'>Пользователь</label>
  <input id='mqttUser' name='user' maxlength='31' autocomplete='username'>

  <label for='mqttPass'>Пароль</label>
  <input id='mqttPass' name='pass' type='password' maxlength='63'
         placeholder='задан, оставьте пустым' autocomplete='current-password'>

  <label class='check'><input id='mqttDisc' name='discovery' type='checkbox' value='1'>
    Home Assistant discovery</label>
  <p class='hint'>Топики: gyverlamp/&lt;ID&gt;/... . После сохранения подключение перезапустится.</p>

  <button type='submit'>Сохранить MQTT</button>
</fieldset></div>
</form>

<form id='matrixForm' action='/api/matrix' method='post' autocomplete='off'>
<div class='card'><fieldset><legend>Матрица</legend>
  <div class='row'>
    <div>
      <label for='matrixW'>Ширина</label>
      <input id='matrixW' name='width' type='number' min='1' max='16' required>
    </div>
    <div>
      <label for='matrixH'>Высота</label>
      <input id='matrixH' name='height' type='number' min='1' max='16' required>
    </div>
  </div>

  <label for='matrixType'>Тип</label>
  <select id='matrixType' name='type'>
    <option value='0'>Зигзаг</option>
    <option value='1'>Параллельная</option>
  </select>

  <div class='row'>
    <div>
      <label for='matrixAngle'>Угол подключения</label>
      <select id='matrixAngle' name='angle'>
        <option value='0'>Левый нижний</option>
        <option value='1'>Левый верхний</option>
        <option value='2'>Правый верхний</option>
        <option value='3'>Правый нижний</option>
      </select>
    </div>
    <div>
      <label for='matrixDir'>Направление ленты</label>
      <select id='matrixDir' name='direction'>
        <option value='0'>Вправо</option>
        <option value='1'>Вверх</option>
        <option value='2'>Влево</option>
        <option value='3'>Вниз</option>
      </select>
    </div>
  </div>
  <p class='hint'>Максимум 16×16 (256 LED). После изменения проверьте кнопкой «Тест матрицы».</p>
  <button type='submit'>Применить матрицу</button>
</fieldset></div>
</form>

<form id='deviceForm' action='/api/system' method='post' autocomplete='off'>
<div class='card'><fieldset><legend>Устройство</legend>
  <label for='hostname'>Имя в сети (mDNS)</label>
  <input id='hostname' name='hostname' maxlength='31' required>
  <p class='hint'>Адрес: http://&lt;имя&gt;.local</p>

  <label for='limit'>Лимит тока, мА <span class='val' id='limitVal'>—</span></label>
  <input id='limit' name='current_limit' type='range' min='0' max='6000' step='100'>
  <p class='hint'>0 — без лимита. Для блока питания 3 А ставьте 2500–3000 мА.</p>

  <label for='otaPass'>Пароль OTA</label>
  <input id='otaPass' name='ota_pass' type='password' maxlength='31'
         placeholder='задан, оставьте пустым'>
  <label class='check'><input id='otaClear' name='ota_clear' type='checkbox' value='1'>
    Сбросить пароль OTA</label>

  <button type='submit'>Сохранить</button>
  <button class='secondary' id='testBtn' type='button'>Тест матрицы 5 секунд</button>
</fieldset></div>
</form>

<div class='card' id='ota'><fieldset><legend>Обновление прошивки (OTA)</legend>
  <input id='fw' type='file' accept='.bin'>
  <button id='otaBtn' type='button'>Загрузить прошивку</button>
  <div class='progress hidden' id='otaWrap'><div id='otaBar'></div></div>
  <p class='hint'>Выберите firmware.bin. После загрузки лампа перезагрузится, не выключайте питание.</p>
</fieldset></div>

<form action='/api/reboot' method='post'>
  <button class='secondary' type='submit'>Перезагрузить</button>
</form>
<form action='/api/reset' method='post' id='resetForm'>
  <button class='secondary' type='submit'>Сбросить настройки</button>
</form>

<p class='foot'><a href='#ota'>Обновление прошивки (OTA)</a>
  <span>Версия <span id='ver2'>—</span></span></p>
</main>

<script>
(function () {
'use strict';
const $ = function (id) { return document.getElementById(id); };
let effectsLoaded = false;
let lastError = '';
let busy = false;

function showErr(text) {
  const el = $('err');
  if (!text) { el.classList.add('hidden'); el.textContent = ''; return; }
  el.textContent = text;
  el.classList.remove('hidden');
}

function showMsg(text) {
  const el = $('msg');
  if (!text) { el.classList.add('hidden'); el.textContent = ''; return; }
  el.textContent = text;
  el.classList.remove('hidden');
}

async function api(path) {
  const response = await fetch(path, { cache: 'no-store' });
  if (!response.ok) throw new Error('HTTP ' + response.status);
  return response.json();
}

async function post(path, data) {
  const response = await fetch(path, {
    method: 'POST',
    headers: {
      'Content-Type': 'application/x-www-form-urlencoded',
      'X-Requested-With': 'fetch'
    },
    body: new URLSearchParams(data || {})
  });
  if (!response.ok) throw new Error('HTTP ' + response.status);
  return response.json();
}

function hexColor(c) {
  const h = function (n) {
    return ('0' + Math.max(0, Math.min(255, n | 0)).toString(16)).slice(-2);
  };
  return '#' + h(c.r) + h(c.g) + h(c.b);
}

function rgbFromHex(value) {
  if (!/^#[0-9a-f]{6}$/i.test(value)) return null;
  return {
    r: parseInt(value.slice(1, 3), 16),
    g: parseInt(value.slice(3, 5), 16),
    b: parseInt(value.slice(5, 7), 16)
  };
}

function fmtUptime(seconds) {
  const s = Math.max(0, seconds | 0);
  if (s < 60) return s + ' сек';
  const m = Math.floor(s / 60);
  if (s < 3600) return m + ' мин';
  return Math.floor(s / 3600) + ' ч ' + (m % 60) + ' мин';
}

function matrixTypeName(type) {
  return type === 1 ? 'параллельная' : 'зигзаг';
}

function setIfIdle(id, value) {
  const el = $(id);
  if (!el || document.activeElement === el) return;
  el.value = value;
}

function render(s) {
  $('stPower').textContent = s.on ? 'Включена' : 'Выключена';
  $('stEffect').textContent = s.effectName || '—';
  $('stMatrix').textContent = s.matrix.width + '×' + s.matrix.height + ', ' +
    matrixTypeName(s.matrix.type);
  $('stBright').textContent = s.brightness + ' / 255';
  $('stWifiMode').textContent = s.wifi.mode || '—';
  $('stSsid').textContent = s.wifi.ssid || '—';
  $('stIp').textContent = s.wifi.ip || '—';
  $('stRssi').textContent = s.wifi.rssi ? (s.wifi.rssi + ' dBm') : '—';
  $('stMqtt').textContent = !s.mqtt.enabled ? 'выключен' : (s.mqtt.connected ? 'подключён' : 'нет связи');
  $('stUptime').textContent = fmtUptime(s.uptime);
  $('stHeap').textContent = Math.round(s.heap / 1024) + ' КБ';
  $('ver').textContent = s.version;
  $('ver2').textContent = s.version;
  $('powerBtn').textContent = s.on ? 'Выключить' : 'Включить';

  if (effectsLoaded && document.activeElement !== $('effect')) {
    $('effect').value = String(s.effect);
  }

  if (document.activeElement !== $('brightness')) {
    $('brightness').value = s.brightness;
    $('brightnessVal').textContent = s.brightness;
  }
  if (document.activeElement !== $('speed')) {
    $('speed').value = s.speed;
    $('speedVal').textContent = s.speed;
  }
  if (document.activeElement !== $('scale')) {
    $('scale').value = s.scale;
    $('scaleVal').textContent = s.scale;
  }

  const color = hexColor(s.color);
  if (document.activeElement !== $('color')) $('color').value = color;
  $('colorHex').value = color;

  if (document.activeElement !== $('limit')) $('limit').value = s.currentLimit;
  $('limitVal').textContent = s.currentLimit ? (s.currentLimit + ' мА') : 'без лимита';

  setIfIdle('hostname', s.hostname);
  setIfIdle('matrixW', s.matrix.width);
  setIfIdle('matrixH', s.matrix.height);
  setIfIdle('matrixType', String(s.matrix.type));
  setIfIdle('matrixAngle', String(s.matrix.angle));
  setIfIdle('matrixDir', String(s.matrix.direction));

  $('mqttEnabled').checked = !!s.mqtt.enabled;
  $('mqttDisc').checked = !!s.mqtt.discovery;
  setIfIdle('mqttHost', s.mqtt.host || '');
  setIfIdle('mqttPort', s.mqtt.port || 1883);
  setIfIdle('mqttUser', s.mqtt.user || '');
  setIfIdle('mqttDevice', s.mqtt.device || '');
  $('mqttPass').placeholder = s.mqtt.hasPass ? 'задан, оставьте пустым' : 'пароль';
  $('otaPass').placeholder = s.otaPass ? 'задан, оставьте пустым' : 'не задан';

  const ssid = $('ssid');
  if (document.activeElement !== ssid && !ssid.value && s.wifi.mode !== 'AP' && s.wifi.ssid) {
    ssid.value = s.wifi.ssid;
  }
}

async function loadEffects(state) {
  const list = await api('/api/effects');
  const select = $('effect');
  select.innerHTML = '';
  list.forEach(function (item) {
    const option = document.createElement('option');
    option.value = String(item.index);
    option.textContent = item.name;
    select.appendChild(option);
  });
  effectsLoaded = true;
  select.value = String(state.effect);
}

async function refresh() {
  if (busy) return;
  try {
    const state = await api('/api/state');
    if (!effectsLoaded) await loadEffects(state);
    render(state);
    showErr('');
    lastError = '';
  } catch (error) {
    if (lastError !== 'offline') {
      showErr('Нет связи с лампой');
      lastError = 'offline';
    }
  }
}


$('powerForm').addEventListener('submit', async function (event) {
  event.preventDefault();
  try {
    await post('/api/set', { toggle: 1 });
    await refresh();
  } catch (error) {
    showErr('Не удалось переключить питание');
  }
});

$('effect').addEventListener('change', async function () {
  try {
    await post('/api/set', { effect: $('effect').value });
    await refresh();
  } catch (error) {
    showErr('Не удалось переключить эффект');
  }
});

['brightness', 'speed', 'scale'].forEach(function (name) {
  const el = $(name);
  el.addEventListener('input', function () {
    $(name + 'Val').textContent = el.value;
  });
  el.addEventListener('change', async function () {
    const data = {};
    data[name] = el.value;
    try {
      await post('/api/set', data);
      await refresh();
    } catch (error) {
      showErr('Не удалось сохранить параметр');
    }
  });
});

$('color').addEventListener('change', async function () {
  const color = rgbFromHex($('color').value);
  if (!color) return;
  try {
    await post('/api/set', { r: color.r, g: color.g, b: color.b });
    await refresh();
  } catch (error) {
    showErr('Не удалось установить цвет');
  }
});

$('netForm').addEventListener('submit', async function (event) {
  event.preventDefault();
  const ssid = $('ssid').value.trim();
  if (!ssid) {
    showErr('Укажите имя сети');
    return;
  }
  try {
    busy = true;
    await post('/api/wifi', { ssid: ssid, password: $('password').value });
    showMsg('Сохранено. Лампа перезагружается...');
    waitReboot();
  } catch (error) {
    busy = false;
    showErr('Не удалось сохранить Wi-Fi');
  }
});

$('scanBtn').addEventListener('click', async function () {
  try {
    await api('/api/scan?start=1');
    showMsg('Сканирование сетей...');
    let attempts = 0;
    const timer = setInterval(async function () {
      try {
        const result = await api('/api/scan');
        if (!result.scanning) {
          clearInterval(timer);
          const datalist = $('nets');
          datalist.innerHTML = '';
          const nets = (result.nets || []).slice().sort(function (a, b) {
            return b.rssi - a.rssi;
          });
          nets.forEach(function (net) {
            if (!net.ssid) return;
            const option = document.createElement('option');
            option.value = net.ssid;
            option.label = net.ssid + ' (' + net.rssi + ' dBm)';
            datalist.appendChild(option);
          });
          showMsg('Найдено сетей: ' + nets.length);
        }
      } catch (error) {
        clearInterval(timer);
        showErr('Ошибка сканирования');
      }
      if (++attempts > 20) {
        clearInterval(timer);
        showMsg('Сканирование не завершилось');
      }
    }, 1000);
  } catch (error) {
    showErr('Не удалось начать сканирование');
  }
});


$('mqttForm').addEventListener('submit', async function (event) {
  event.preventDefault();
  const data = {
    enabled: $('mqttEnabled').checked ? 1 : 0,
    host: $('mqttHost').value.trim(),
    port: $('mqttPort').value,
    user: $('mqttUser').value,
    device: $('mqttDevice').value.trim(),
    discovery: $('mqttDisc').checked ? 1 : 0
  };
  if ($('mqttPass').value) data.pass = $('mqttPass').value;
  try {
    await post('/api/mqtt', data);
    $('mqttPass').value = '';
    showMsg('MQTT сохранён');
    await refresh();
  } catch (error) {
    showErr('Не удалось сохранить MQTT');
  }
});

$('matrixForm').addEventListener('submit', async function (event) {
  event.preventDefault();
  const data = {
    width: $('matrixW').value,
    height: $('matrixH').value,
    type: $('matrixType').value,
    angle: $('matrixAngle').value,
    direction: $('matrixDir').value
  };
  try {
    await post('/api/matrix', data);
    showMsg('Матрица применена');
    await refresh();
  } catch (error) {
    showErr('Не удалось применить матрицу');
  }
});

$('deviceForm').addEventListener('submit', async function (event) {
  event.preventDefault();
  const data = {
    hostname: $('hostname').value.trim(),
    current_limit: $('limit').value,
    ota_pass: $('otaPass').value
  };
  if ($('otaClear').checked) data.ota_clear = 1;
  try {
    const result = await post('/api/system', data);
    $('otaPass').value = '';
    $('otaClear').checked = false;
    if (result.reboot) {
      busy = true;
      showMsg('Сохранено. Лампа перезагружается...');
      waitReboot();
    } else {
      showMsg('Настройки устройства сохранены');
      await refresh();
    }
  } catch (error) {
    showErr('Не удалось сохранить настройки устройства');
  }
});

$('testBtn').addEventListener('click', async function () {
  try {
    await post('/api/test', {});
    showMsg('Тест матрицы включён на 5 секунд');
  } catch (error) {
    showErr('Не удалось запустить тест');
  }
});

$('otaBtn').addEventListener('click', function () {
  const file = $('fw').files[0];
  if (!file) {
    showErr('Выберите .bin файл прошивки');
    return;
  }
  const data = new FormData();
  data.append('firmware', file, file.name);
  busy = true;
  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/update');
  $('otaWrap').classList.remove('hidden');
  $('otaBar').style.width = '0%';
  showErr('');
  showMsg('');
  xhr.upload.onprogress = function (event) {
    if (!event.lengthComputable) return;
    const percent = Math.round(event.loaded * 100 / event.total);
    $('otaBar').style.width = percent + '%';
  };
  xhr.onload = function () {
    if (xhr.status === 200) {
      showMsg('Прошивка загружена. Лампа перезагружается...');
      waitReboot();
    } else {
      busy = false;
      showErr('Ошибка OTA: ' + xhr.responseText);
    }
  };
  xhr.onerror = function () {
    busy = false;
    showErr('Ошибка загрузки OTA');
  };
  xhr.send(data);
});

document.querySelector('form[action="/api/reboot"]').addEventListener('submit', function (event) {
  event.preventDefault();
  busy = true;
  post('/api/reboot', {}).catch(function () {});
  showMsg('Перезагрузка...');
  waitReboot();
});

$('resetForm').addEventListener('submit', function (event) {
  event.preventDefault();
  if (!confirm('Сбросить все настройки лампы?')) return;
  busy = true;
  post('/api/reset', {}).catch(function () {});
  showMsg('Сброс настроек...');
  waitReboot();
});

function waitReboot() {
  busy = true;
  let attempts = 0;
  const timer = setInterval(async function () {
    try {
      const response = await fetch('/api/state', { cache: 'no-store' });
      if (response.ok) {
        clearInterval(timer);
        location.reload();
      }
    } catch (error) {
      // ждём перезагрузку
    }
    if (++attempts > 30) {
      clearInterval(timer);
      busy = false;
      showMsg('Лампа перезагружается. Откройте её по новому адресу.');
    }
  }, 2000);
}

refresh();
setInterval(refresh, 1000);
})();
</script>
</body>
</html>)HTML";

