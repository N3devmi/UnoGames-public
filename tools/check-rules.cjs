// Прогон чистой игровой логики на AVR. С платой и COM-портами не работает.
const path = require('node:path');
const fs = require('node:fs');
const {cli, requireCli, dir, root} = require('./arduino.cjs');
const {Uno} = require('../sim/uno.cjs');
process.chdir(root);
requireCli();
const folder = path.join(dir,'tests','Rules');
cli(['compile','-b','arduino:avr:uno','--build-path',folder,'--libraries','libraries','test/Rules']);
const board = new Uno(fs.readFileSync(path.join(folder,'Rules.ino.hex'),'utf8'));
const status = () => board.cpu.data[0x3e]; // GPIOR0 на ATmega328P
for(let i=0; i<500 && !status(); ++i) board.run(10);
if(status()!==255) throw Error(status()?'Проверка №'+status()+' в test/Rules/Rules.ino':'Нет результата за 5 с');
console.log('OK. 15 групп проверок правил, времени, баллов и наборов для повторов.');
