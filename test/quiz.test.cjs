const assert = require('node:assert/strict');
const test = require('node:test');
const {Board,codes,rows} = require('./quiz-board.cjs');
function open(game,training=false) {
  const b=new Board();
  if (!game) b.type('B');
  b.choose(game,training);
  return b;
}
function expire(b) {
  b.advance(b.data.left+5);
  b.run(155);
  assert.equal(b.data.left,0);
  assert.equal(b.data.state,'finished');
}
test('Дешифратор. Попытки, удержание, переполнение millis, запрет досрочного выхода',()=>{
  const b=open(0);
  b.advance(0xffffffff-500-b.now());
  b.type('B');
  b.expectState('input',0);
  const challenge=b.bits(0,14,128,50);
  b.type('C');
  b.expectState('error',0);
  assert.equal(b.data.errors,1);
  assert.equal(b.data.count,0);
  assert.equal(b.data.budget,170000);
  b.run(940);
  assert.equal(b.bits(0,14,128,50),challenge);
  assert.ok(b.now()<2000 && b.data.left<169000 && b.data.left>168000);
  b.type('A');
  b.expectState('input',1);
  b.pressKey('B',true);b.run(420);
  assert.equal(b.data.entry,'1');
  b.pressKey('B',false);b.run(65);
  b.type('BB');
  b.expectState('input',2);
  b.pressKey('A',true);b.pressKey('D',true);
  b.run(90);b.advance(3450);b.run(130);
  b.pressKey('A',false);b.pressKey('D',false);b.run(80);
  b.expectState('input',2);
  assert.equal(b.data.count,0);
  expire(b);
  b.expectState('finished',2);
  const snap=Buffer.from(b.display.ram);
  b.type('CD');b.advance(60000);b.run(135);
  assert.deepEqual(Buffer.from(b.display.ram),snap);
  b.back();
  b.choose(0);
  b.type('A');
  b.advance(175000);
  b.run(90);b.type('D');
  b.expectState('finished',0);
  assert.equal(b.data.left,0);
  assert.equal(b.data.errors,1);
});
test('Зимняя полоса меню и единые обозначения в квизе и на экранах итога',()=>{
  const b=new Board();
  const border=b.bits(0,0,128,10);
  assert.ok(border.includes('1'));
  for(let y=0;y<10;y++) {
    const line=b.bits(0,y,128,1);
    assert.equal(line,[...line].reverse().join(''));
  }
  b.type('B');
  assert.equal(b.bits(0,0,128,10),border);
  b.choose(0); b.type('C'); b.finishFrame();
  const controls=b.bits(0,53,128,9);
  const exit=()=>b.bits(0,55,128,9);
  expire(b);
  const decoderExit=exit();
  b.back(); b.type('A'); b.choose(1); b.type('C'); b.skipShow();
  for (const [col,x,y] of [[0,6,47],[1,46,47],[2,69,53],[3,69,41]]) {
    const icon=Array.from({length:9},(_,j)=>controls.slice(j*128+3+32*col,j*128+15+32*col)).join('');
    assert.equal(b.bits(x,y,12,9),icon);
  }
  expire(b);
  assert.equal(exit(),decoderExit);
});
test('Память. Показ, удержание при переходе, каталог, стирание, новые одинаковые повторы',()=>{
  const b=open(1);
  let fixedRetry;
  for(let n=0;n<2;n++) {
    if(n) b.choose(1);
    b.type('B');
    b.expectState('show',0);
    assert.equal(b.data.target,rows[0]);
    b.type('ADC');
    b.pressKey('C',true);
    b.run(75);
    b.skipShow();
    b.run(110);
    assert.equal(b.data.count,0);
    b.pressKey('C',false);b.run(85);
    b.type('D');
    assert.equal(b.data.count,0);
    b.type('AC');
    assert.equal(b.data.entry,'7');
    b.type('BD');
    assert.equal(b.data.count+b.data.selected,0);
    b.type('CCC');
    b.expectState('error',0);
    assert.equal(b.data.budget,115000);
    assert.equal(b.data.errors,1);
    b.run(950);
    b.expectState('show',0);
    assert.equal(b.data.count,0);
    const retry=b.data.target;
    assert.equal(retry.length,3);
    assert.equal(new Set(retry).size,3);
    assert.notEqual(retry,rows[0]);
    if(n) assert.equal(retry,fixedRetry);
    fixedRetry=retry;
    b.skipShow();
    b.restore(retry);
    b.expectState('show',1);
    assert.equal(b.data.target,rows[1]);
    expire(b);
    b.expectState('finished',1);
    b.back();
  }
});
test('Память. Стрелки выбора, ОК и подсказка выхода на дисплее',()=>{
  const b=open(1);
  b.type('C'); b.skipShow();
  const left=b.bits(6,47,12,9);
  const down=b.bits(70,53,9,9);
  assert.equal(b.bits(6,51,12,1),'1'.repeat(12));
  assert.equal(b.bits(6,47,12,1),'000010000000');
  assert.equal(b.bits(46,47,12,9),[...left].reverse().join(''));
  assert.equal(b.bits(70,61,9,1),'000010000');
  assert.equal(b.bits(69,42,11,7),[
    '01110010001','10001010010','10001010100','10001011000',
    '10001010100','10001010010','01110010001',
  ].join(''));
  expire(b);
  assert.equal(b.bits(11,55,12,9),left);
  assert.equal(b.bits(36,55,9,9),down);
});
test('Память. Истечение при вводе и штраф, превышающий остаток',()=>{
  const b=open(1);
  b.type('A'); b.skipShow();
  b.type('C');
  expire(b);
  b.expectState('finished',0);
  b.back();b.choose(1);b.type('D');b.skipShow();
  b.type('CC');
  b.advance(b.data.left-1200);b.run(80);
  b.type('C');
  b.expectState('finished',0);
  assert.equal(b.data.left,0);
  assert.equal(b.data.errors,1);
});
test('Тренировка. Расчёт по семи правилам, допустимость рядов, случайные задания',()=>{
  const b=open(0,true);
  const variants = new Set();
  for(let game=0;game<=1;game++) {
    if(game)b.type('A');
    for(let n=0;n<2;n++) {
      if(n||game)b.choose(game,true);
      b.type('D');
      const list=[];
      for(let i=0;i<5;i++){
        const s=b.data;
        if(!game) {
          b.expectState('input',i);
          const num=s.number,mark=s.symbol,word=s.word;
          assert.ok(mark<4);
          const numeric=['','A','AA','AAA','C','CC','CCC','BBB','BBBB','BBBBB','DD','DDD','DDDD'];
          if(i===1)assert.ok(num>=1&&num<=12);
          if(i===2||i===3)assert.ok(num>=1&&num<=9&&word<4);
          if(i===4)assert.ok(num>=1000&&num<=9999&&word<2);
          const sum=[...String(num)].reduce((a,c)=>a+Number(c),0);
          const expected=[
            'ABCD'[mark],
            numeric[num],
            'ABCD'[word].repeat([2,3,4,1][mark])+numeric[num],
            (num%2?'ABCD':'BCDA')[word].repeat(mark===3?3:2)+(num%2?'BBA':'DDA'),
            (sum%2?'D':'C').repeat(mark===0?4:3)+(word?'CC':'AA')+(num%10>=6?'BB':'D')
          ][i];
          assert.equal([...s.target].map(d=>'ABCD'[d]).join(''),expected);
          list.push(expected);b.type(expected);
        } else {
          b.expectState('show',i);
          assert.equal(s.target.length,i+3);
          assert.match(s.target,/^[0-7]+$/);
          if(i<3)assert.equal(new Set(s.target).size,i+3);
          b.skipShow();
          if(!i) {
            b.type('CCC');b.run(950);
            assert.notEqual(b.data.target,s.target);
            assert.equal(new Set(b.data.target).size,3);
            b.skipShow();
          }
          list.push(b.data.target);
          b.restore(b.data.target);
        }
      }
      variants.add(list.join(':'));
      b.expectState('finished',5);
      assert.ok(b.data.left>0);
      b.back();
    }
  }
  assert.equal(variants.size,4);
});
test('Турнир. Оба режима, все пять команд из ТЗ и последний ряд из семи пиктограмм',()=>{
  const b=open(0);
  b.type('D');
  for(const [i,answer] of codes.entries()) {
    b.expectState('input',i);
    b.type(answer);
    assert.equal(b.display.changes,b.display.frameEnd);
  }
  b.expectState('finished',5);
  b.back();
  b.type('A');b.choose(1);b.type('D');
  const icons=new Map();
  for(const [i,line] of rows.entries()) {
    b.expectState('show',i);
    assert.equal(b.data.target,line);
    for(const [index,name] of [...line].entries()) {
      const px=b.bits(65-9*line.length+index*18,36,16,16);
      assert.ok(px.includes('1'));
      if(icons.has(name))assert.equal(icons.get(name),px);
      icons.set(name,px);
    }
    b.skipShow();
    b.restore(line);
  }
  assert.equal(new Set(icons.values()).size,8);
  b.expectState('finished',5);
  b.back();
});
