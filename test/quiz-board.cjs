// Эмулятор исполняет ровно HEX сборника. Из ELF читаем только адреса для наблюдения.
// Пропускаем длинные ожидания сдвигом millis(), не изменяя игровые данные и код.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { Uno } = require('../sim/uno.cjs');
const image = JSON.parse(fs.readFileSync('sim/firmware.js','utf8').slice('window.firmware = '.length)).Arcade;
assert.equal(fs.readFileSync('.tools/build/Arcade/Arcade.ino.hex','utf8').trim()===image.hex,true,'Пересоберите Arcade');
const address = require('./elf.cjs')('Arcade');
const timer = address('timer0_millis');
const session = address('_ZN7NewYear5roundE');
const [A,B,D,C] = image.pins;
const key = {A,B,C,D};
const codes = ['A','BBB','AABBB','CCCDDA','DDDDAABB'];
const rows = ['012','4052','61370','251407','7306215'];
const reveal = [6000,5000,4000,4000,3000];
const menuRows = [1,0]; // В прошивке DECODER = 0, MEMORY = 1.
class Board extends Uno {
  constructor() {
    super(image.hex,2.315);
    this.ram = Buffer.from(this.cpu.data.buffer);
    this.run(1650);
    this.menu(0);
  }
  now() { return this.ram.readUInt32LE(timer); }
  advance(ms) {
    assert.ok(ms>=0);
    // Вне обработчика переполнения Timer0 и атомарного чтения millis().
    for (let n=0;!(this.cpu.data[95]&128) && n<1000;n++) this.run(0.001);
    assert.ok(this.cpu.data[95]&128);
    this.ram.writeUInt32LE((this.now()+ms)>>>0,timer);
  }
  get data() {
    const b=this.ram.subarray(session,session+47);
    return {
      game:b[0],state:['welcome','show','input','error','finished'][b[1]],training:b[2],
      passed:b[3],errors:b[4],retry:b[5],count:b[6],selected:b[7],
      number:b.readUInt16LE(8),symbol:b[10],word:b[11],
      target:[...b.subarray(12,12+b[21])].join(''),entry:[...b.subarray(22,22+b[6])].join(''),
      start:b.readUInt32LE(31),budget:b.readUInt32LE(35),since:b.readUInt32LE(39),left:b.readUInt32LE(43)
    };
  }
  pressKey(k,value) { this.press(key[k],value); }
  type(keys) {
    for(const k of keys) {
      this.pressKey(k,true); this.run(67);
      this.pressKey(k,false); this.run(57);
    }
  }
  bits(x,y,w,h) {
    let v='';
    for(let j=y;j<y+h;j++) for(let i=x;i<x+w;i++) v+=this.display.pixel(i,j);
    return v;
  }
  menu(row) {
    assert.equal(this.bits(0,11,128,1),'1'.repeat(128));
    assert.equal(this.bits(8,13+10*row,112,1),'1'.repeat(112));
  }
  choose(game,training=false) {
    this.menu(menuRows[game]);
    this.type(training?'CBC':'CC');
    assert.equal(this.data.state,'welcome');
    assert.equal(this.data.training,+training);
    assert.equal(this.data.game,game);
    assert.equal(this.data.passed+this.data.errors+this.data.count+this.data.left,0);
    assert.ok(this.display.pixel(5,51));
  }
  expectState(state,passed) {
    assert.equal(this.data.state,state);
    assert.equal(this.data.passed,passed);
    assert.equal(this.outputs,0);
    if (state==='finished') assert.equal(this.bits(0,0,128,1),'1'.repeat(128));
    if (state==='input'||state==='show'||state==='error') {
      for (let i=0;i<5;i++) assert.equal(this.display.pixel(56+16*i,5),+(i<passed));
    }
  }
  finishFrame() {
    for(let ms=0;ms<100 && this.display.changes!==this.display.frameEnd;ms++) this.run(1);
    assert.equal(this.display.changes,this.display.frameEnd,'Кадр ST7920 не завершён');
    this.run(1); // Дать прошивке записать время показа после последнего байта SPI.
  }
  skipShow() {
    this.finishFrame();
    const v=this.data;
    const age=(this.now()-v.since)>>>0;
    this.advance(reveal[v.passed]-age-10);
    this.run(5);
    this.expectState('show',v.passed);
    this.run(90);
    this.expectState('input',v.passed);
    this.finishFrame();
    assert.equal(this.data.count+this.data.selected,0);
  }
  restore(seq) {
    let index=0;
    for(const digit of seq) {
      let delta=(+digit-index+8)%8;
      this.type((delta<=4?'B'.repeat(delta):'A'.repeat(8-delta))+'C');
      index=+digit;
    }
  }
  back() {
    // Удержание для выхода принимается только после вывода итогов и отпускания кнопок.
    this.finishFrame();
    const game=this.data.game;
    this.pressKey('A',true);
    this.pressKey('D',true);
    this.run(85);
    this.advance(2880);
    this.run(5);
    this.expectState('finished',this.data.passed);
    this.run(158);
    this.pressKey('A',false);
    this.pressKey('D',false);
    this.run(60);
    this.menu(menuRows[game]);
  }
}

module.exports={Board,codes,rows,reveal};
