// Снимок текущего Arcade для передачи. На компьютере получателя достаточно Arduino IDE.
const fs = require('node:fs');
const path = require('node:path');
const { execFileSync } = require('node:child_process');
const { readPins } = require('./pins.cjs');

const project = path.resolve(__dirname, '..');
const output = path.join(project, 'output');
const pad = path.join(project, 'libraries', 'UnoPad', 'src');
const display = path.join(project, '.tools', 'sketchbook', 'libraries', 'U8glib');
const template = path.join(__dirname, 'ide', 'START.html');

const intro = [
  '// КОНСОЛЬ ARCADE    Arduino Uno R3    ST7920 128x64',
  '//',
  '// 1. Подключите консоль. Выберите Arduino Uno и её порт. Нажмите «Загрузить».',
  '// 2. Откройте «Настройки» → «Настройка кнопок». Если номера неизвестны,',
  '//    включите консоль с любыми двумя зажатыми кнопками. Отпустите по подсказке.',
  '// 3. Нажмите по очереди ←, →, ОК, ↓. Для сохранения нажмите ОК ещё раз.',
  '//',
  '// Номера кнопок по умолчанию можно менять во вкладке ControllerPins.h.',
  '// Таймеры квиза находятся во вкладке NewYearConfig.h.',
  '// Переносите папку Arcade целиком, вместе с src.',
  '',
].join('\n');

function headers(folder) {
  return fs.readdirSync(folder).filter(name => name.endsWith('.h'));
}

// В корне остаются три вкладки IDE. Код из src компилируется вместе со скетчем.
const tabs = new Set(['ControllerPins.h', 'NewYearConfig.h']);
function localSource(file, files, needed) {
  // Угловые скобки в исходной библиотеке заменяем только для файлов комплекта.
  // Явные относительные пути исключают зависимость от копий в каталоге скетчей.
  const text = fs.readFileSync(file.from, 'utf8');
  const code = text.replace(/^#include [<"]([^>"]+)[>"]/gm, (line, name) => {
    const target = files.get(name);
    if (!target) return line;
    needed.add(target);
    const relative = path.posix.relative(path.posix.dirname(file.to), target.to);
    return '#include "' + relative + '"';
  });
  return file.to === 'Arcade.ino' ? intro + '\n' + code : code;
}

function exportSketch(directory, game = 'Arcade') {
  if (!/^[A-Za-z][A-Za-z0-9_]*$/.test(game)) throw new Error('Неверное имя скетча');
  const source = path.join(project, 'games', game);
  const files = new Map([['U8glib.h', { to: 'src/U8glib/U8glib.h' }]]);
  for (const folder of [pad, source]) {
    for (const name of headers(folder)) {
      if (files.has(name)) throw new Error('Два заголовка с именем ' + name);
      files.set(name, { from: path.join(folder, name), to: tabs.has(name) ? name : 'src/' + name });
    }
  }
  const sketch = path.join(directory, game);
  const bundled = path.join(sketch, 'src', 'U8glib');
  fs.mkdirSync(bundled, { recursive: true });
  fs.cpSync(path.join(display, 'src'), bundled, { recursive: true });
  fs.copyFileSync(path.join(display, 'license.txt'), path.join(bundled, 'license.txt'));
  // В процессе обхода добавляются только заголовки, подключённые скетчем и его зависимостями.
  const needed = new Set([{from:path.join(source, game+'.ino'), to:game+'.ino'}]);
  for (const file of needed) {
    if (file.from) fs.writeFileSync(path.join(sketch, file.to), localSource(file, files, needed));
  }
  if (game !== 'Arcade') return;
  const { LEFT, RIGHT, UP, DOWN } = readPins();
  const initial = JSON.stringify([LEFT, RIGHT, UP, DOWN]);
  const guide = fs.readFileSync(template, 'utf8').replace('__ARCADE_PINS__', initial);
  fs.writeFileSync(path.join(directory, 'START.html'), guide);
}

module.exports = { exportSketch };
if (require.main !== module) return;

fs.mkdirSync(output, { recursive: true });
// Ранее распакованный комплект может содержать рабочие настройки другой консоли.
let name = 'ArduinoIDE';
let version = 1;
while (fs.existsSync(path.join(output, name)) || fs.existsSync(path.join(output, name + '.zip'))) {
  name = 'ArduinoIDE-' + (++version);
}
const folder = path.join(output, name);
fs.mkdirSync(folder);
exportSketch(folder);
execFileSync('tar.exe', ['-a', '-c', '-f', name + '.zip', name], { cwd: output });
console.log('Папка для работы в Arduino IDE — ' + folder);
console.log('Архив для передачи — ' + folder + '.zip');
