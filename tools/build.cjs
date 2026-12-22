const fs = require('node:fs');
const path = require('node:path');
const { cli, requireCli, dir, root } = require('./arduino.cjs');
const { readPins } = require('./pins.cjs');
process.chdir(root);
const sketch = name => path.join('games', name, name + '.ino');
const names = fs.readdirSync('games').filter(name =>
  /^[A-Za-z][A-Za-z0-9_]*$/.test(name) && fs.existsSync(sketch(name)));
const [target, port, ...extra] = process.argv.slice(2);
if (extra.length || (target && !names.includes(target)) || (port && !/^COM[1-9]\d*$/i.test(port))) {
  console.error('Для сборки — node tools/build.cjs [имя игры]\nДля записи — node tools/build.cjs имя_игры COMномер');
  console.error('Доступные скетчи —', names.join(', '));
  process.exit(1);
}
requireCli();
// Порядок виртуальных кнопок в симуляторе. У каждого HEX своя раскладка.
const {LEFT, RIGHT, DOWN, UP} = readPins();
const pins = [LEFT, RIGHT, DOWN, UP];
const index = 'sim/firmware.js';
const prefix = 'window.firmware = ';
const images = target && fs.existsSync(index)
  ? JSON.parse(fs.readFileSync(index, 'utf8').slice(prefix.length)) : {};
for (const name of Object.keys(images)) if (!names.includes(name)) delete images[name];

const board = 'arduino:avr:uno';
const build = name => path.join(dir, 'build', name);
for (const name of target ? [target] : names) {
  console.log('\nСборка ' + name + '…');
  const result = JSON.parse(cli([
    'compile', '-b', board, '--build-path', build(name), '--libraries', 'libraries',
    '-j', '6', '--json', path.dirname(sketch(name)),
  ], true));
  if (result.compiler_err) console.warn(result.compiler_err);
  const sizes = result.builder_result.executable_sections_size;
  const flash = sizes.find(v => v.name === 'text').size;
  const ram = sizes.find(v => v.name === 'data').size;
  console.log('Flash ' + flash + ' / 32256 байт, SRAM ' + ram + ' / 2048 байт');
  const hex = fs.readFileSync(path.join(build(name), name + '.ino.hex'), 'utf8').trim();
  images[name] = { flash, ram, pins, hex };
}
fs.writeFileSync(index, prefix + JSON.stringify(images, null, 2) + '\n');
require('./pack.cjs');
console.log('\nОбновите страницу simulator.html для проверки.');
if (port) {
  console.log('Запись ' + target + ' на Uno R3 через ' + port);
  cli(['upload', '-b', board, '-p', port, '--input-file', path.join(build(target), target + '.ino.hex'), '--verify']);
}
