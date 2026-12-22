const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { Uno, parseHex } = require('../sim/uno.cjs');
const menuContent = require('./menu.cjs');
const { PinState } = require('avr8js');
const games = JSON.parse(fs.readFileSync('sim/firmware.js', 'utf8').slice('window.firmware = '.length));

function boot(name) {
  const uno = new Uno(games[name].hex, 2.315);
  assert.deepEqual([...games[name].pins].sort(), [4,5,6,7]);
  assert.equal(uno.bytes, games[name].flash);
  uno.run(1640);
  assert.ok(uno.display.changes >= 1024, 'Первый кадр ' + name);
  assert.equal(uno.outputs, 0, 'Кнопки D4–D7 нельзя переводить в OUTPUT');
  for (let pin = 4; pin <= 7; pin++)
    assert.equal(uno.buttons.pinState(pin), PinState.InputPullUp);
  return uno;
}
function tap(uno, pin) {
  uno.press(pin, true);
  uno.run(85);
  uno.press(pin, false);
  uno.run(78);
}
function getRect(uno, x, y, w, h, negative = 0) {
  let bits = '';
  for (let j = y; j < y + h; j++)
    for (let i = x; i < x + w; i++) bits += uno.display.pixel(i, j) ^ negative;
  return bits;
}
const card = (uno, i) => getRect(uno, (i%4)*16+4, (i>>2)*16+4, 8, 8,
  uno.display.pixel((i%4)*16, (i>>2)*16));

test('Проверка Intel HEX и сигнализация о конфликте D6', () => {
  assert.throws(() => parseHex(games.Pairs.hex.replace(/^:../, ':00')));
  assert.throws(() => parseHex(':00000001FF'));
  // sbi DDRD,6 ; rjmp .
  const uno = new Uno(':04000000569AFFCF3E\n:00000001FF');
  uno.run(1);
  assert.equal(uno.outputs, 1 << 6);
});
test('Кнопки D4–D7, дребезг и удержание', () => {
  const uno = boot('Buttons');
  const count = i => getRect(uno, i * 32, 48, 32, 16);
  const zero = count(0);
  for (let i = 0; i < 4; i++) {
    const pin = i+4;
    uno.press(pin, true);
    uno.run(12);
    uno.press(pin, false);
    uno.run(40);
    assert.equal(count(i), zero);
    uno.press(pin, true);
    uno.run(100);
    const one = count(i);
    assert.notEqual(one, zero);
    assert.equal(uno.display.pixel(i*32+4, 27), 1);
    uno.run(130);
    assert.equal(count(i), one);
    uno.press(pin, false);
    uno.run(85);
    assert.equal(uno.display.pixel(i*32+4, 27), 0);
    assert.equal(count(i), one);
    tap(uno, pin);
    assert.notEqual(count(i), one);
  }
  assert.equal(uno.outputs, 0);
});
test('Сборник. Направления в меню и на поле, верхняя кнопка подтверждает выбор', () => {
  const uno = boot('Arcade');
  const [left, right, down, up] = games.Arcade.pins;
  const menuRow = row => getRect(uno,8,13 + row*10,112,1) === '1'.repeat(112);
  assert.ok(menuRow(0));
  for (const [pin, row] of [[down,1], [left,0], [left,4], [right,0], [right,1], [down,2]]) {
    tap(uno,pin);
    assert.ok(menuRow(row), 'Строка меню после D' + pin);
  }
  tap(uno,up);
  const face = card(uno,4);
  uno.run(3100);
  const hidden = card(uno,4);
  assert.notEqual(hidden,face);
  for (const [pin, x, y] of [[right,1,0], [down,1,1], [left,0,1]]) {
    tap(uno,pin);
    assert.equal(uno.display.pixel(x*16,y*16),1,'Курсор после D' + pin);
    assert.equal(card(uno,y*4+x),hidden);
  }
  tap(uno,up);
  assert.equal(uno.display.pixel(0,16),1);
  assert.equal(card(uno,4),face);
  assert.equal(card(uno,0),hidden);
});
for (const name of ['Pairs','Arcade']) test(name + '. Показ поля, поиск на время и результат до нового нажатия ОК', () => {
  const uno = boot(name);
  const [left, right, down, ok] = games[name].pins;
  const field = () => Array.from({length:16}, (_,i) => card(uno, i));
  const clock = () => getRect(uno,70,50,54,12);
  const startButton = () => getRect(uno,24,43,80,1) === '1'.repeat(80);
  if (name === 'Arcade') {
    tap(uno,right);
    tap(uno,right);
  }
  const menuScreen = () => name==='Arcade' ? menuContent(uno) : Buffer.from(uno.display.ram);
  const menu = menuScreen();
  if (name === 'Pairs') {
    assert.ok(startButton());
    tap(uno,right);
  } else {
    assert.ok(!startButton());
    tap(uno,left);
    tap(uno,down);
  }
  uno.run(400);
  assert.deepEqual(menuScreen(),menu);

  // Держим ОК до начала поиска. Стартовое нажатие не должно открыть карточку.
  uno.press(ok,true);
  uno.run(160);
  const preview = field();
  assert.ok(!startButton());
  const distinct = new Set(preview);
  assert.equal(distinct.size, 8);
  const groups = [...distinct].map(face => preview.flatMap((f,i) => f === face ? [i] : []));
  assert.ok(groups.every(g => g.length === 2));
  tap(uno,down);
  uno.run(1640);
  assert.deepEqual(field(),preview);
  // Отсчёт показа начинается после подавления дребезга и вывода первого кадра.
  for (const visible of [false,true,false,true]) {
    uno.run(250);
    assert.deepEqual(field(),visible ? preview : Array(16).fill('0'.repeat(64)));
  }
  uno.run(240);
  uno.press(ok,false);
  uno.run(35);
  const hidden = card(uno, 0);
  assert.ok(!distinct.has(hidden));
  assert.equal(hidden.split('1').length - 1,4);
  assert.deepEqual(field(),Array(16).fill(hidden));
  assert.equal(uno.display.pixel(0,0),1);
  const zero = clock();
  const zeroDigit = getRect(uno,70,50,6,12);
  assert.ok(zeroDigit.includes('1'));
  for (const i of [1,3,4,6,7,8]) assert.equal(getRect(uno,70+6*i,50,6,12),zeroDigit);
  uno.run(330);
  assert.notEqual(clock(),zero);
  let pos = 0;
  function go(target) {
    while ((target + 16 - pos) % 16 >= 4 && (target + 16 - pos) % 16 <= 13) {
      tap(uno, down);
      pos = (pos + 4) % 16;
    }
    while (pos !== target) {
      const prev = (target + 16 - pos) % 16 > 8;
      tap(uno, prev ? left : right);
      pos = (pos + (prev ? 15 : 1)) % 16;
    }
    assert.equal(uno.display.pixel((pos%4)*16, (pos>>2)*16), 1);
  }
  function choose(i) {
    go(i);
    tap(uno, ok);
    assert.equal(card(uno,i), preview[i]);
  }
  choose(0);
  tap(uno,ok); // Дважды та же карточка не образует пару
  choose(groups[1][0]);
  assert.equal(card(uno,0), preview[0]);
  uno.run(1050);
  assert.equal(card(uno,0), hidden);
  assert.equal(card(uno,pos), hidden);
  for (const [a,b] of groups.slice(0,-1)) {
    choose(a);
    choose(b);
    assert.equal(card(uno,a),preview[a]);
  }
  const [a,b] = groups.at(-1);
  choose(a);
  go(b);
  assert.ok(!startButton());
  uno.press(ok, true);
  uno.run(150);
  assert.ok(startButton());
  const win = Buffer.from(uno.display.ram);
  assert.notDeepEqual(win,menu);
  // На экране результата есть три разряда миллисекунд, время не меняется.
  for (const i of [6,7,8]) assert.ok(getRect(uno,19+10*i,15,10,18).includes('1'));
  uno.run(1100);
  assert.ok(win.equals(uno.display.ram), 'Удержание ОК после последней пары');
  uno.press(ok, false);
  uno.run(85);

  for (const pin of [left, right, down]) tap(uno, pin);
  uno.press(left, true);
  uno.press(right, true);
  uno.run(1200);
  uno.press(left, false);
  uno.press(right, false);
  uno.run(10000);
  assert.ok(win.equals(uno.display.ram), 'Результат ждёт нового нажатия ОК');

  if (name === 'Arcade') {
    tap(uno, ok);
    assert.deepEqual(menuScreen(), menu);
  }
  tap(uno,ok);
  assert.ok(!startButton());
  assert.notDeepEqual(field(),preview);
  assert.equal(new Set(field()).size,8);
  uno.run(3030);
  assert.deepEqual(field(),Array(16).fill(hidden));
  assert.equal(clock(),zero);
  // Серия коротких нажатий рядом с границей периодического обновления таймера.
  for (let i=1; i<=12; ++i) {
    uno.press(down,true);
    uno.run(75);
    uno.press(down,false);
    uno.run(121);
    assert.equal(uno.display.pixel(0,(i%4)*16),1,'Переход вниз №' + i);
  }
  assert.equal(uno.outputs, 0);
});
test('Динозавр. Непрерывный бег, два прыжка, пауза, рост счёта и повторный забег', () => {
  const uno = boot('Dinosaur');
  const [,,down,ok] = games.Dinosaur.pins;
  const address = require('./elf.cjs')('Dinosaur');
  const ram = Buffer.from(uno.cpu.data.buffer);
  const distance = () => ram.readUInt32LE(address('_ZN6Runner8distanceE'));
  const best = () => ram.readUInt32LE(address('_ZN6Runner4bestE'));
  const jump = () => ram[address('_ZN6Runner4jumpE')];
  const advance = x => {
    for (let i=0;distance()<x && i<120;i++) uno.run(20);
    assert.ok(distance()>=x, 'Герой не дошёл до '+x);
  };
  const frame = () => Buffer.from(uno.display.frame);
  const hud = () => frame().subarray(0,160);
  const first = hud();
  advance(36);
  assert.notDeepEqual(hud(),first);
  tap(uno,down);
  const before = frame(), stopped = distance();
  uno.run(650);
  assert.deepEqual(frame(),before);
  assert.equal(distance(),stopped);
  tap(uno,down);
  for(const start of [75,148]) {
    advance(start);
    tap(uno,ok);
    const rising=jump();
    assert.ok(rising>0 && rising<25);
    uno.run(245);
    assert.ok(jump()>rising && jump()<50);
    assert.ok(frame().subarray(12*16,29*16).some(v=>v===255 || v===254));
    uno.run(600);
    assert.equal(jump(),0);
    assert.equal(best(),0);
  }
  advance(200);
  assert.ok(distance()>=200);
  for (let i=0;i<80 && !best();++i) uno.run(120);
  assert.ok(best()>=40);
  uno.run(220);
  assert.equal(best(),Math.floor(distance()/5));
  const record=best();
  tap(uno,ok);
  assert.ok(distance()<10);
  assert.equal(best(),record);
  assert.equal(uno.outputs,0);
});

test('Сборник. Тест ждёт четыре кнопки, затем возвращается в настройки', () => {
  const uno=boot('Arcade');
  const [left,,,ok] = games.Arcade.pins;
  tap(uno,left);
  const settings=menuContent(uno);
  tap(uno,ok);
  assert.equal(getRect(uno,8,14,112,1),'1'.repeat(112));
  const menu=Buffer.from(uno.display.ram);
  const marker = i => uno.display.pixel(i*32+4,32);
  uno.press(ok,true);
  uno.run(430);
  uno.press(ok,false);
  uno.run(95);
  const initial=Buffer.from(uno.display.ram);
  assert.notDeepEqual(initial,menu);
  for (let i=0;i<4;i++) assert.equal(marker(i),0);
  for (let pin=4;pin<=7;pin++) {
    if (pin === ok) continue;
    tap(uno,pin);
    assert.equal(marker(pin-4),1);
  }
  tap(uno,left);
  assert.equal(marker(ok-4),0);
  uno.press(ok,true);
  uno.run(250);
  assert.equal(marker(ok-4),1);
  uno.press(ok,false);
  uno.run(145);
  assert.equal(getRect(uno,24,43,80,1),'1'.repeat(80));
  const result=Buffer.from(uno.display.ram);
  uno.run(5650);
  assert.deepEqual(Buffer.from(uno.display.ram),result);
  uno.run(530);
  assert.deepEqual(Buffer.from(uno.display.ram),menu);
  tap(uno,ok);
  assert.deepEqual(Buffer.from(uno.display.ram),initial);
  for (const pin of [7,6,5,4]) tap(uno,pin);
  uno.run(65); // После отпускания последней кнопки ждём обе страницы результата.
  assert.deepEqual(Buffer.from(uno.display.ram),result);
  tap(uno,ok);
  assert.deepEqual(Buffer.from(uno.display.ram),menu);
  tap(uno,left);
  tap(uno,ok);
  assert.deepEqual(menuContent(uno),settings);
  assert.equal(uno.outputs,0);
});

test('Сборник. Выход удержанием влево и вправо из каждого режима, в том числе с паузы', () => {
  const uno=boot('Arcade');
  const [left,right,down,ok] = games.Arcade.pins;
  tap(uno,right);
  tap(uno,right);
  for(let mode=0;mode<3;++mode) {
    if (mode===2) tap(uno,ok); // Настройки → Тест кнопок
    const snapshot=()=>mode===2 ? Buffer.from(uno.display.frame) : menuContent(uno);
    const menu=snapshot();
    tap(uno,ok);
    if (mode===1) tap(uno,down);
    assert.notDeepEqual(snapshot(),menu);
    uno.press(left,true);
    uno.press(right,true);
    uno.run(740);
    assert.notDeepEqual(snapshot(),menu);
    uno.run(440);
    assert.deepEqual(snapshot(),menu);
    uno.press(left,false);
    uno.press(right,false);
    uno.run(120);
    assert.deepEqual(snapshot(),menu);
    tap(uno,right);
    assert.notDeepEqual(snapshot(), menu);
  }
  assert.equal(uno.outputs,0);
});

test('Сборник. Динозавр, пауза, столкновение и возврат по таймеру или ОК', () => {
  const uno=boot('Arcade');
  const [,right,down,ok] = games.Arcade.pins;
  for(let i=0;i<3;i++) tap(uno,right);
  const menu=menuContent(uno);
  const road = () => uno.display.frame.subarray(55*16,56*16).every(v=>v===255);
  for(const manual of [true,false]){
    tap(uno,ok);
    uno.run(340);
    assert.ok(road());
    if (manual) {
      tap(uno,down);
      const paused=Buffer.from(uno.display.frame);
      uno.run(680);
      assert.deepEqual(Buffer.from(uno.display.frame),paused);
      tap(uno,down);
    }
    uno.run(2100);
    assert.ok(!road());
    assert.equal(getRect(uno,24,43,80,1),'1'.repeat(80));
    assert.notDeepEqual(menuContent(uno),menu);
    if(manual) tap(uno,ok);
    else uno.run(6100);
    assert.deepEqual(menuContent(uno),menu);
  }
  assert.equal(uno.outputs,0);
});
