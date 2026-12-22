import { Uno } from './uno.cjs';

const $ = id => document.getElementById(id);
const art = {
  Arcade: 'M4 5h16v14H4z M7 9h1 M11 9h6 M7 12h1 M11 12h6 M7 15h1 M11 15h6',
  Pairs: 'M3 3h7v7H3z M14 3h7v7h-7z M3 14h7v7H3z M14 14h7v7h-7z',
  Dinosaur: 'M3 10v6h3v3h2v3h2v-5h4v5h2v-8h-2v-3h7V4h-9v5H9v4H6v-3z M16 7h1',
  Solitaire: 'M8 3h12v17H8z M5 6H2l3 15 M14 7l3 4-3 4-3-4z',
  Buttons: 'M4 5h16v14H4z M7 12h4 M9 10v4 M15 13h.1 M17 10h.1',
  other: 'M6 3h8l5 5v13H6z M14 3v6h5 M10 13h5 M10 17h5',
  left:'M20 12H4 M11 5l-7 7 7 7',
  right:'M4 12h16 M13 5l7 7-7 7',
  down:'M12 4v16 M5 13l7 7 7-7',
  pause:'M8 5v14 M16 5v14',
};
const cartridges = {
  Arcade: {
    title:'Сборник',
    actions:['Предыдущий пункт','Следующий пункт','Следующий пункт','Выбрать'],
  },
  Pairs: {
    title:'Найди пары', heading:'Как играть',
    description:'Нажмите «Старт», ↑ или пробел. Карточки видны 2 секунды, затем мигают 1 секунду. Когда они закроются, найдите все восемь пар как можно быстрее.',
    actions:['Влево','Вправо','На строку вниз','Старт / открыть'],
  },
  Dinosaur: {
    title:'Динозавр', heading:'Как играть',
    description:'Перепрыгивайте камни и ёлки, пропускайте птиц над головой. Каждые 5 пикселей пути дают очко. Рядом с короной виден лучший результат до сброса. После столкновения нажмите ОК для новой попытки.',
    actions:['Не используется','Не используется','Пауза в игре','Прыжок / старт'],
  },
  Solitaire: {
    title:'Косынка', heading:'Косынка',
    description:'ОК на колоде открывает карту. Выберите карту, затем место для неё. Длинная черта отмечает выбор, короткие — возможные ходы. Внизу чередуйте контурные и сплошные масти по убыванию. Вверху собирайте каждую масть от туза до короля. Меню ≡ позволяет отменить ход или начать заново.',
    actions:['Влево','Вправо','Сменить ряд','Выбрать / положить'],
  },
  Buttons: {
    title:'Кнопки', heading:'Проверка кнопок',
    description:'Нажмите каждую кнопку. Её номер на экране подсветится, а счётчик вырастет на единицу. Удержание не должно повторять нажатие.',
    actions:['Влево','Вправо','Вниз','ОК'],
  },
};
const pairsGame = {
  ...cartridges.Pairs, heading:'Найди пары',
  description:'Запомните раскладку. Через 3 секунды карточки закроются. Открывайте по две и найдите все восемь пар. Для выхода удерживайте ← и → вместе 1 секунду.',
  actions:['Влево','Вправо','На строку вниз','Открыть карточку'],
};
const dinosaur = {
  ...cartridges.Dinosaur, heading:'Динозавр',
  description:'Перепрыгивайте камни и ёлки, пропускайте птиц над головой. Очки растут с расстоянием. Слева от счёта виден рекорд с момента включения. Для выхода удерживайте ← и → вместе 1 секунду.',
  actions:['—','—','Пауза в игре','Прыжок'],
};
const settings = {
  heading:'Настройки',
  description:'Здесь можно проверить и переназначить кнопки. На строке «Тёмная тема» нажмите ОК, чтобы поменять местами светлые и тёмные пиксели. Выбор сохраняется автоматически.',
  actions:['Выше','Ниже','Ниже','Выбрать'],
};
const buttonTest = {
  ...cartridges.Buttons, heading:'Тест кнопок',
  description:'Нажмите и отпустите каждую кнопку. Под проверенными кнопками появятся черты. Для выхода в настройки удерживайте ← и → вместе 1 секунду.',
};
const calibration = {
  heading:'Настройка кнопок',
  description:'По очереди нажмите и отпустите кнопки для действий ←, →, ОК и ↓. Номера D4–D7 указаны над кнопками. Для отмены удерживайте любые две кнопки 1 секунду.',
  actions:cartridges.Buttons.actions,
};
const review = {
  heading:'Проверьте кнопки',
  description:'На кнопках показана новая раскладка. Нажмите ОК, чтобы сохранить её, ↓, чтобы начать заново, или ←, чтобы отменить изменения.',
  actions:['Отменить','—','Начать заново','Сохранить'],
};
const savedLayout = {
  heading:'Кнопки настроены',
  description:'Новая раскладка сохранена. Проверьте её в тесте кнопок.',
  actions:cartridges.Buttons.actions,
};
const timedResult = {
  heading:'Результат',
  description:'Через 6 секунд откроется меню. Нажмите ↑ или пробел, чтобы вернуться к выбору игры сразу.',
  actions:['—','—','—','В меню'],
};
const pairsResult = {
  ...timedResult,
  description:'Нажмите ОК, ↑ или пробел, чтобы вернуться к выбору игры.',
};
const testResult = {
  heading:'Все кнопки работают',
  description:'Через 6 секунд откроются настройки. Для возврата сразу нажмите ↑ или пробел.',
  actions:['—','—','—','В настройки'],
};
const quizModes = {
  heading:'Режим квиза',
  description:'В турнире задания одинаковы для всех команд. В тренировке задания случайные. Выберите режим и нажмите ↑ или пробел. Таймер начнётся только после приветствия.',
  actions:['Выше','Ниже','Ниже','Выбрать'],
};
const quizGames = [
  { heading:'Новогодняя память',
    description:'Нажмите любую игровую кнопку и запомните значки слева направо. Когда ряд исчезнет, восстановите его. При ошибке вы потеряете 5 секунд и увидите новый ряд.',
    actions:['Предыдущий значок','Следующий значок','Стереть последний значок','Добавить значок'] },
  { heading:'Новогодний дешифратор',
    description:'Нажмите любую кнопку для старта. Опишите шифр команде и введите комбинацию кнопками ←, →, ОК и ↓. Каждое нажатие входит в ответ. Ошибка отнимает 10 секунд.',
    actions:['Ввести ←','Ввести →','Ввести ↓','Ввести ОК'] },
];
const labels = ['←','→','↓','↑ / Пробел'];
const faces = ['left','right','down','ОК'];
const quizResult = {
  heading:'Результат квиза',
  description:'Запишите этапы, время, ошибки и баллы. Для выхода в меню удерживайте ← и ↓ вместе 3 секунды.',
  actions:['Удерживать с ↓','—','Удерживать с ←','—'],
};
// Тот же порядок, что у MenuItem в Arcade.ino.
const menu = [...quizGames, pairsGame, dinosaur, settings];
let selection = 0, currentHelp;
const files = window.firmware ?? {};
const canvas = document.querySelector('canvas');
const ctx = canvas.getContext('2d');
const dialog = document.querySelector('dialog');
const codes = ['ArrowLeft','ArrowRight','ArrowDown','ArrowUp'];
let pins, roles;
const layoutKey = 'uno.arcade.buttons.v1';
const themeKey = 'uno.arcade.theme.v1';
const darkMarker = 0xd4; // Байт EEPROM перед четырьмя байтами раскладки, как в Arcade.ino.
let savedBytes, savedDark = false;
try {
  savedDark = localStorage.getItem(themeKey) === 'dark';
  const record = JSON.parse(localStorage.getItem(layoutKey));
  if (Array.isArray(record) && record.length === 4) savedBytes = Uint8Array.from(record);
} catch {} // В некоторых браузерах локальные файлы не имеют доступа к хранилищу.

// В EEPROM хранятся ←, →, ОК, ↓. На панели порядок действий — ←, →, ↓, ОК.
// Номера выводов на корпусе остаются на месте, меняются значки и действия.
function syncLayout() {
  roles = [0,1,2,3];
  const record = uno.eeprom.memory.subarray(-4);
  const [version, defaults, packed, check] = record;
  const unpack = value => [0,2,6,4].map(shift => 4 + ((value >> shift) & 3));
  if (version !== 0xa1 || (packed ^ check) !== 255 ||
      unpack(defaults).some((pin,i) => pin !== pins[i])) return;
  const assigned = unpack(packed);
  if (new Set(assigned).size !== 4) return;
  roles = pins.map(pin => assigned.indexOf(pin));
  if (savedBytes?.every((byte,i) => byte === record[i])) return;
  savedBytes = record.slice();
  try { localStorage.setItem(layoutKey, JSON.stringify([...savedBytes])); } catch {}
}

// Первые две строки цифр 4–7 шрифта 6×10 на экране проверки различаются.
// Читаем предложенную раскладку до её записи в EEPROM.
function previewLayout(inverted) {
  const digits = ['0001000110','1111110000','0011001000','1111100001'];
  const proposed = [23,55,87,119].map(x => {
    let bits = '';
    for (let y=16;y<18;y++) for (let i=x;i<x+5;i++) bits += (uno.display.pixel(i,y,uno.display.frame) ^ inverted);
    return 4 + digits.indexOf(bits);
  });
  const preview = pins.map(pin => proposed.indexOf(pin));
  if (!preview.includes(-1) && new Set(preview).size === 4) roles = preview;
}
const keys = [], bindings = [];
let uno, paused = false, prevTime = 0, lastDisplay = -1, active, lastConflict = 0;
const icon = d => '<svg aria-hidden="true" viewBox="0 0 24 24"><path d="'+d+'"/></svg>';
const num = n => n.toLocaleString('ru-RU');

function updateButtons() {
  $('games').replaceChildren();
  const names = [...new Set([...Object.keys(cartridges), ...Object.keys(files)])];
  for (const name of names.filter(n => Object.hasOwn(files, n))) {
    const button = document.createElement('button');
    button.innerHTML = icon(art[name] || art.other);
    button.append(document.createTextNode(cartridges[name]?.title || files[name].title || name));
    button.setAttribute('aria-pressed',String(name === active));
    button.onclick = () => { if (active !== name) start(name); };
    $('games').append(button);
  }
}

function updateInfo(image, game) {
  const inMenu = game === cartridges.Arcade;
  for (const id of ['heading','description','bindings']) $(id).hidden = inMenu;
  $('heading').textContent = inMenu ? '' : game?.heading || 'Своя прошивка';
  $('description').textContent = inMenu ? '' : game?.description ||
    'Виртуальные кнопки замыкают D4–D7 на землю. Экран принимает графику ST7920 по аппаратному SPI.';
  keys.forEach(({button},i) => {
    const role = roles[i];
    const action = game?.actions[role] || 'Кнопка ' + (i + 1);
    bindings[i].querySelector('.action').textContent = action;
    const keycap = bindings[i].querySelector('kbd');
    const label = labels[role];
    keycap.textContent = label;
    keycap.classList.toggle('arrow', role < 3);
    const pin = 'D' + pins[i];
    button.previousElementSibling.textContent = pin;
    bindings[i].querySelector('.pin').textContent = pin;
    const name = cartridges.Buttons.actions[role];
    button.setAttribute('aria-label', pin + ' · ' + name + (action === name ? '' : ' · ' + action));
    button.title = inMenu ? '' : action + ' (' + label + ')';
    const face = faces[role];
    button.innerHTML = art[face] ? icon(art[face]) : face;
  });
  $('sketch').textContent = image.title || active+'.ino';
  $('flash').textContent = num(image.flash ?? uno.bytes)+' / '+num(32256)+' байт';
  $('flashBar').value = image.flash ?? uno.bytes;
  $('ram').textContent = image.ram == null ? 'Нет данных в HEX' : num(image.ram)+' / '+num(2048)+' байт';
  $('ramBar').hidden = image.ram == null;
  $('ramBar').value = image.ram ?? 0;
}
function draw() {
  const panel = uno.display;
  // Пока SPI передаёт следующий кадр, показываем последний целиком принятый.
  const complete = active !== '@file';
  const pixels = complete ? panel.frame : panel.ram;
  const version = complete ? panel.frameEnd : panel.changes;
  if (version === lastDisplay) return;
  lastDisplay = version;
  // Кадр инвертирует сама прошивка. Для распознавания подсказок учитываем полярность.
  const inverted = active === 'Arcade' && uno.eeprom.memory.at(-5) === darkMarker;
  const ink = inverted ? 0x00 : 0xff;
  const edge = 43 * 16 + 3;
  const actionBar = pixels.subarray(edge, edge + 10).every(byte => byte === ink);
  if (active === 'Arcade') {
    if (inverted !== savedDark) {
      savedDark = inverted;
      try { localStorage.setItem(themeKey, inverted ? 'dark' : 'light'); } catch {}
    }
    const filled = y => pixels.subarray(y*16+1,y*16+15).every(byte => byte === ink);
    const row = !filled(0) && filled(11) ? [13,23,33,43,53].findIndex(filled) : -1;
    if (row >= 0) selection = row;
    let help = cartridges.Arcade;
    if (row < 0) {
      const item = menu[selection];
      // Проверяем обе границы строки. Кнопка «Сохранить» в мастере занимает строки 27–39.
      const submenu = filled(12) && (item === settings
        ? [14,26,38,50].some(y => filled(y) && filled(y+11))
        : [16,32,48].some(filled));
      if (item === settings) {
        if (submenu) help = settings;
        else if (filled(12)) help = filled(27) ? review : calibration;
        else if (currentHelp === review) help = savedLayout;
        else help = actionBar ? testResult : buttonTest;
      } else if (item === pairsGame || item === dinosaur) {
        help = !actionBar ? item : item === pairsGame ? pairsResult : timedResult;
      } else {
        help = filled(0) ? quizResult : submenu ? quizModes : item;
      }
    }
    if (currentHelp !== help) {
      if (help === review) previewLayout(inverted);
      else if (currentHelp === review || help === settings) syncLayout();
      updateInfo(files.Arcade, help);
      currentHelp = help;
    }
  }
  $('pairAction').hidden = !(actionBar && (active === 'Pairs' || active === 'Dinosaur' ||
    currentHelp === pairsResult || currentHelp === timedResult || currentHelp === testResult));
  $('pairAction').setAttribute('aria-label',active === 'Arcade' ? currentHelp.actions[3] : active === 'Dinosaur' ? 'Ещё раз' : 'Начать раунд');
  ctx.clearRect(0,0,canvas.width,canvas.height);
  ctx.fillStyle = '#1f351f';
  for (let y=0;y<64;y++) for (let x=0;x<128;x++) {
    ctx.globalAlpha = panel.pixel(x,y,pixels) ? 1 : .045;
    ctx.fillRect(x*6,y*6,5.75,5.75);
  }
}
function releaseAll() {
  keys.forEach((key,i) => {
    key.sources.clear();
    key.queue.length = 0;
    key.down = false;
    key.until = 0;
    uno?.press(pins[i],false);
    key.button.classList.remove('pressed');
    bindings[i].querySelector('kbd').classList.remove('active');
  });
}
function setPaused(value) {
  paused = value;
  prevTime = 0;
  if (paused) releaseAll();
  $('state').textContent = paused ? 'Пауза' : 'Работает';
  $('state').classList.toggle('paused',paused);
  $('pauseLabel').textContent = paused ? 'Продолжить' : 'Пауза';
  $('pauseIcon').setAttribute('d',paused ? 'M6 4l13 8-13 8z' : art.pause);
  $('pause').title = paused ? 'Продолжить симуляцию' : 'Приостановить симулятор';
  $('pause').setAttribute('aria-label',$('pause').title);
  for (const key of keys) key.button.disabled = paused;
  $('pairAction').disabled = paused;
}
function checkPins() {
  if (uno.outputs === lastConflict) return;
  lastConflict = uno.outputs;
  const outputs = pins.filter(pin => uno.outputs & (1<<pin)).map(n=>'D'+n).join(', ');
  $('warning').textContent = 'Конфликт кнопок. Прошивка включила режим OUTPUT на ' + outputs +
    '. Перед загрузкой на плату с кнопками на GND исправьте эти выводы на INPUT_PULLUP.';
  $('warning').hidden = !outputs;
}
function report(error) {
  $('error').textContent = error.message;
  $('error').hidden = false;
}
function start(name) {
  const image = files[name];
  const next = new Uno(image.hex);
  releaseAll();
  pins = image.pins ?? files.Arcade?.pins ?? [6,5,4,7];
  roles = [0,1,2,3];
  uno = next;
  if (name === 'Arcade') {
    const memory = uno.eeprom.memory;
    if (savedDark) memory[memory.length - 5] = darkMarker;
    if (savedBytes) memory.set(savedBytes, memory.length - savedBytes.length);
    syncLayout();
  }
  active = name;
  selection = 0;
  currentHelp = cartridges[name];
  updateButtons();
  updateInfo(image, cartridges[name]);
  setPaused(false);
  $('error').hidden = true;
  lastDisplay = -1;
  lastConflict = -1;
  // Пропускаем ожидание сброса ST7920 только у знакомых скетчей.
  if (cartridges[name]) uno.run(1580);
  checkPins();
  draw();
}
function requestKey(index, source, value) {
  if (!uno || paused || dialog.open) return;
  const key = keys[index];
  const prev = key.sources.size;
  if (value) key.sources.add(source);
  else key.sources.delete(source);
  if (!!key.sources.size !== !!prev) key.queue.push(value);
}
function tick(time) {
  if (uno && !paused && !document.hidden && !dialog.open) {
    const dt = prevTime ? Math.min(42, time-prevTime) : 0;
    prevTime = time;
    keys.forEach((key,i) => {
      if (!key.queue.length || uno.cpu.cycles < key.until) return;
      key.down = key.queue.shift();
      uno.press(pins[i],key.down);
      // Даже короткий щелчок должен пережить подавление дребезга и рисование кадра.
      key.until = uno.cpu.cycles + (key.down ? 78 : 65)*16000;
      key.button.classList.toggle('pressed',key.down);
      bindings[i].querySelector('kbd').classList.toggle('active',key.down);
    });
    try { uno.run(dt); draw(); checkPins(); }
    catch (e) { setPaused(true); report(e); }
  } else prevTime = 0;
  requestAnimationFrame(tick);
}
for (let i=0;i<4;i++) {
  const holder = document.createElement('div');
  holder.className = 'switch';
  holder.innerHTML = '<small></small><button class="key"></button>';
  const button = holder.querySelector('button');
  keys.push({button, sources:new Set(), queue:[], until:0});
  $('keys').append(holder);
  const binding = document.createElement('div');
  binding.className = 'binding';
  binding.innerHTML = '<span><kbd class="'+(i<3?'arrow':'')+'">'+labels[i]+'</kbd></span>'+
    '<span class="pin"></span><span class="action"></span>';
  bindings.push(binding);
  $('bindings').append(binding);
  button.onpointerdown = e => {
    if (e.button !== 0) return;
    e.preventDefault();
    button.setPointerCapture(e.pointerId);
    requestKey(i,e.pointerId,true);
  };
  button.onpointerup = button.onpointercancel = button.onlostpointercapture = e => requestKey(i,e.pointerId,false);
  button.onclick = e => {
    if (e.detail === 0) { requestKey(i,'click',true); requestKey(i,'click',false); }
  };
}
// Сохраняем прежние клавиатурные сокращения для сборника.
const shortcuts = ['KeyA','KeyB','KeyD','KeyC'];
for (const event of ['keydown','keyup']) window.addEventListener(event, e => {
  const shortcut = active === 'Arcade' ? shortcuts.indexOf(e.code) : -1;
  const i = shortcut >= 0 ? shortcut : e.code === 'Space' ? 3 : codes.indexOf(e.code);
  if (dialog.open || i < 0 || e.altKey || e.ctrlKey || e.metaKey) return;
  if (e.code === 'Space' && e.target.matches('button:focus-visible') && e.type === 'keydown') return;
  e.preventDefault();
  if (!e.repeat) {
    const index = e.type === 'keydown' ? roles.indexOf(i) : keys.findIndex(key => key.sources.has(e.code));
    if (index >= 0) requestKey(index,e.code,e.type === 'keydown');
  }
});
window.addEventListener('blur',releaseAll);
// После щелчка по панели пробел снова управляет верхней кнопкой. Для Tab оставляем фокус.
document.addEventListener('click', e => {
  if (e.detail && !dialog.open && document.activeElement?.matches('button')) document.activeElement.blur();
});
document.addEventListener('visibilitychange',() => { releaseAll(); prevTime = 0; });
$('pause').onclick = () => { if (uno) setPaused(!paused); };
$('pairAction').onclick = () => keys[roles.indexOf(3)].button.click();
$('reset').onclick = () => { if (uno) start(active); };
$('guide').onclick = () => { releaseAll(); dialog.showModal(); };
$('open').onclick = () => $('file').click();
$('file').onchange = async e => {
  const file = e.target.files[0];
  e.target.value = '';
  if (!file) return;
  try {
    if (file.size > 256000 || !/\.hex$/i.test(file.name)) throw Error('Выберите файл .hex для Uno R3.');
    const hex = await file.text();
    const previous = files['@file'];
    files['@file'] = { title:file.name, hex };
    try { start('@file'); }
    catch (err) {
      if (previous) files['@file'] = previous;
      else delete files['@file'];
      throw err;
    }
  } catch (err) { report(err); }
};
if (Object.keys(files).length) start(files.Arcade ? 'Arcade' : (files.Pairs ? 'Pairs' : Object.keys(files)[0]));
else report(Error('Нет прошивок. Выполните Build.cmd или откройте файл HEX.'));
requestAnimationFrame(tick);
