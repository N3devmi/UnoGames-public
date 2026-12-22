const fs = require('node:fs');
const path = require('node:path');
const name = process.argv[2] || '';
if (!/^[A-Za-z][A-Za-z0-9_]{0,40}$/.test(name)) {
  console.error('Начните имя с латинской буквы. Можно добавить цифры и знак подчёркивания. Попробуйте node tools/new.cjs Puzzle');
  process.exit(1);
}
const games = path.join(__dirname, '..', 'games');
const folder = path.join(games, name);
if (fs.existsSync(folder)) {
  console.error('Папка уже есть. Выберите другое имя.');
  process.exit(1);
}
fs.mkdirSync(folder);
fs.copyFileSync(path.join(games, 'Buttons', 'Buttons.ino'), path.join(folder, name + '.ino'), fs.constants.COPYFILE_EXCL);
console.log('Готов шаблон games/' + name + '/' + name + '.ino\nСборка командой node tools/build.cjs ' + name);
