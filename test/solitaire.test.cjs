const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { Uno } = require('../sim/uno.cjs');
const address = require('./elf.cjs')('Solitaire');
const { Solitaire } = JSON.parse(fs.readFileSync('sim/firmware.js','utf8').slice('window.firmware = '.length));
assert.ok(fs.readFileSync('.tools/build/Solitaire/Solitaire.ino.hex','utf8').trim()===Solitaire.hex);
const [left,right,down,ok]=Solitaire.pins;

function start() {
  const uno = new Uno(Solitaire.hex,2.4);
  uno.run(1670);
  // Контрольные позиции загружаем в Game. Все ходы выполняет HEX через кнопки.
  const data = uno.cpu.data;
  const game = data.subarray(address('game'),address('game')+309);
  const col = i => game.subarray(i*21,i*21+21);
  const cards = i => [...col(i).slice(0,col(i)[19])];
  const key = pin => {
    uno.press(pin,true); uno.run(80);
    uno.press(pin,false); uno.run(104);
    assert.equal(uno.outputs,0);
  };
  const cursor = () => data[address('cursor')];
  function go(slot) {
    if ((cursor()<7)!==(slot<7)) key(down);
    const n=(slot-cursor()+7)%7;
    for(let i=0;i<Math.min(n,7-n);i++) key(n<=3 ? right : left);
    assert.equal(cursor(),slot);
  }
  function choose(slot) { go(slot); key(ok); }
  function position(columns,deck=[],houses=[0,0,0,0]) {
    game.fill(0);
    for(const [i,pile] of columns.entries()) {
      col(i).set(pile);
      col(i)[19]=pile.length;
    }
    game.set(deck,147);
    game[172]=deck.length;
    game.set(houses,173);
  }
  const undo = () => { choose(2); key(down); key(ok); };
  return {uno,game,col,cards,key,choose,position,undo,view:()=>data[address('view')],selected:()=>data[address('source')]};
}

test('Косынка. 52 разные карты, выдача по одной, возврат колоды, отмена и новая раздача',()=>{
  const b=start();
  const original=b.game.slice(0,173);
  const all=[...b.game.slice(147,171)];
  for(let i=0;i<7;i++) {
    assert.equal(b.col(i)[20],i);
    assert.equal(b.cards(i).length,i+1);
    all.push(...b.cards(i));
  }
  assert.deepEqual(all.sort((a,b)=>a-b),Array.from({length:52},(_,i)=>i));
  for(let i=1;i<=24;i++) {b.key(ok);assert.equal(b.game[171],i);}
  b.key(ok);
  assert.deepEqual(b.game.slice(0,173),original);
  b.undo();
  assert.equal(b.game[171],24);
  for(const confirm of [false,true]) {
    b.choose(2);b.key(left);b.key(ok);
    assert.equal(b.view(),2);
    if(confirm)b.key(right);
    b.key(ok);
    assert.equal(b.view(),0);
    assert.equal(b.game[171],confirm?0:24);
  }
  assert.notDeepEqual(b.game.slice(0,173),original);
});

test('Косынка. Перенос серии, чередование цветов, открытие, отмена и пустая колонка',()=>{
  const b=start();
  // Закрытая карта, красная дама и чёрный валет. Два короля разных цветов.
  b.position([[8,11,23],[12],[25],[],[38,50]]);
  b.col(0)[20]=1;
  b.choose(7);b.choose(8);
  assert.equal(b.selected(),7);
  assert.deepEqual(b.cards(0),[8,11,23]);
  b.choose(9);
  assert.deepEqual(b.cards(2),[25,11,23]);
  assert.deepEqual(b.cards(0),[8]);
  assert.equal(b.col(0)[20],0);
  b.undo();
  assert.deepEqual(b.cards(2),[25]);
  assert.deepEqual(b.cards(0),[8,11,23]);
  assert.equal(b.col(0)[20],1);
  b.choose(7);b.choose(10);
  assert.deepEqual(b.cards(3),[]);
  b.choose(7);
  b.choose(11);b.choose(10);
  assert.deepEqual(b.cards(3),[38,50]);
  assert.deepEqual(b.cards(4),[]);
});

test('Косынка. Масти и порядок в домах, возврат в игру, восстановление сброса и победа',()=>{
  const b=start();
  b.position([[14]],[0,1,2]);
  b.choose(0);b.choose(1);b.choose(4); // Туз червей не идёт в пики.
  assert.equal(b.game[171],1);
  b.choose(3);
  assert.equal(b.game[173],1);
  assert.deepEqual([...b.game.slice(147,149)],[1,2]);
  b.choose(3);b.choose(7);
  assert.deepEqual(b.cards(0),[14,0]);
  b.undo();b.undo();
  assert.deepEqual([...b.game.slice(147,150)],[0,1,2]);
  assert.equal(b.game[171],1);
  assert.equal(b.game[172],3);
  b.position([[51]],[],[13,13,13,12]);
  b.choose(7);b.choose(6);
  assert.equal(b.view(),3);
  assert.deepEqual([...b.game.slice(173,177)],[13,13,13,13]);
  b.key(ok);
  assert.equal(b.view(),0);
  assert.equal(b.game[172],24);
});
