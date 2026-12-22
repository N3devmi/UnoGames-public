const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { Uno } = require('../sim/uno.cjs');
const menuContent = require('./menu.cjs');
const { Arcade } = JSON.parse(fs.readFileSync('sim/firmware.js', 'utf8').slice('window.firmware = '.length));
const [left, right, down, up] = Arcade.pins;
const defaults = [left, right, up, down];
const positions = [17, 49, 113, 81]; // Номера выводов ←, →, ОК, ↓ при проверке раскладки.

function boot(eeprom, held = []) {
  const uno = new Uno(Arcade.hex, 2.315, eeprom);
  for (const pin of held) uno.press(pin, true);
  uno.run(1700);
  assert.equal(uno.outputs, 0);
  for (const pin of held) uno.press(pin, false);
  if (held.length) uno.run(160);
  return uno;
}

function tap(uno, ...pins) {
  for (const pin of pins) uno.press(pin, true);
  uno.run(82);
  for (const pin of pins) uno.press(pin, false);
  uno.run(148);
}

function pixels(uno, x, y, w, h) {
  let bits = '';
  for (let j = y; j < y + h; j++)
    for (let i = x; i < x + w; i++) bits += uno.display.pixel(i, j);
  return bits;
}
const row = (uno, i) => pixels(uno, 8, 13 + 10 * i, 112, 1) === '1'.repeat(112);
const label = (uno, index) => pixels(uno, positions[index], 15, 12, 10);
const screen = uno => Buffer.from(uno.display.frame);

function* layouts(pins) {
  if (!pins.length) yield [];
  for (const pin of pins)
    for (const tail of layouts(pins.filter(other => other !== pin))) yield [pin, ...tail];
}

test('Снег движется только в полях меню, обе темы и быстрые нажатия работают', () => {
  const normal=boot();
  const darkSetup=boot();
  for (const key of [left,up,down,down,up]) tap(darkSetup,key);
  const dark=boot(darkSetup.eeprom);
  const stable=menuContent(normal);
  const highlight=screen(normal).subarray(13*16,23*16);
  const phases=new Set();
  for(let i=0;i<15;i++) {
    normal.run(100);
    dark.run(100);
    assert.deepEqual(menuContent(normal),stable);
    assert.deepEqual(menuContent(dark,true),stable);
    assert.deepEqual(screen(normal).subarray(13*16,23*16),highlight);
    phases.add(screen(normal).toString('hex'));
  }
  assert.ok(phases.size>=13);
  for(const [key,expected] of [[right,1],[right,2],[left,1],[down,2],[right,3],[right,4]]) {
    normal.press(key,true);
    normal.run(70);
    normal.press(key,false);
    normal.run(75);
    assert.ok(row(normal,expected));
  }
  tap(normal,up);
  const settings=screen(normal);
  normal.run(510);
  assert.deepEqual(screen(normal),settings);
});

test('Настройки из меню. Выход на первом шаге, отмена, смена ОК и возврат назад', () => {
  const uno = boot();
  tap(uno, left);
  assert.ok(row(uno, 4));
  tap(uno, up);
  tap(uno, right);
  const settings = screen(uno);
  assert.equal(pixels(uno,8,26,112,1),'1'.repeat(112));
  tap(uno, up);
  assert.deepEqual(screen(uno), screen(boot(undefined,[left,right])));
  uno.press(left,true);
  uno.press(right,true);
  uno.run(1150);
  uno.press(left,false);
  uno.press(right,false);
  uno.run(120);
  assert.deepEqual(screen(uno),settings);
  const changed = [right, left, down, up];
  for (const confirm of [right,down]) {
    tap(uno, up);
    for (const pin of changed) tap(uno,pin);
    assert.ok(uno.eeprom.memory.every(v => v === 255));
    tap(uno,confirm);
    if (confirm === right) assert.deepEqual(screen(uno),settings);
  }
  uno.run(1100);
  assert.equal(pixels(uno,8,26,112,1),'1'.repeat(112));
  tap(uno, left); // Новая → выбирает «Тёмная тема».
  tap(uno, left); // «Назад».
  tap(uno, down); // Новая ОК подтверждает.
  assert.ok(row(uno,4));
  tap(uno,left);
  assert.ok(row(uno,0));
  assert.deepEqual(menuContent(boot(uno.eeprom)),menuContent(uno));
});

test('Тёмная тема. Переключение, удержание ОК, перезапуск и независимая запись кнопок', () => {
  const normal = boot();
  const inverse = uno => screen(uno).map(byte => byte ^ 0xff);
  const uno = boot();
  for (const pin of [left, up, right, down]) tap(uno, pin);
  const before = screen(uno);
  assert.equal(pixels(uno,8,38,112,1),'1'.repeat(112));
  assert.ok(uno.eeprom.memory.every(v => v === 255));
  uno.press(up,true);
  uno.run(1150);
  uno.press(up,false);
  uno.run(120);
  assert.ok(uno.eeprom.memory.slice(0,-5).every(v => v === 255));
  assert.ok(uno.eeprom.memory.slice(-4).every(v => v === 255));
  assert.equal(pixels(uno,8,38,112,1),'0'.repeat(112));
  const dark = boot(uno.eeprom);
  assert.deepEqual(menuContent(dark,true),menuContent(normal));
  for (const pin of [right,up,up,up]) {
    tap(dark,pin);
    tap(normal,pin);
    if (pin===right) assert.deepEqual(menuContent(dark,true),menuContent(normal));
    else assert.deepEqual(screen(dark),inverse(normal));
  }
  tap(uno,up);
  assert.deepEqual(screen(uno),before);
  assert.deepEqual(screen(boot(uno.eeprom)),screen(boot()));
  tap(uno,up);
  const wizard = boot(uno.eeprom,[left,right]);
  const lightWizard = boot(undefined,[left,right]);
  assert.deepEqual(screen(wizard),inverse(lightWizard));
  for (const pin of [right,left,down,up,down]) tap(wizard,pin);
  const record = wizard.eeprom.memory.slice(-4);
  const mapped = boot(wizard.eeprom);
  assert.deepEqual(menuContent(mapped,true),menuContent(boot()));
  for (const pin of [right,down,left,left,down]) tap(mapped,pin);
  assert.deepEqual(screen(mapped),before);
  assert.deepEqual(mapped.eeprom.memory.slice(-4),record);
  mapped.eeprom.memory[1019] = 0; // Неизвестное значение темы.
  const restored = boot(mapped.eeprom);
  assert.ok(row(restored,0));
  tap(restored,right);
  assert.ok(row(restored,4));
});

test('Настройка на Uno. Все 24 разводки, номера на экране и запуск после выключения', () => {
  const original = boot(undefined, [left, right]);
  for (const pin of defaults) tap(original, pin);
  const labels = new Map(defaults.map((pin, i) => [pin, label(original, i)]));
  assert.equal(new Set(labels.values()).size, 4);
  let count = 0;
  for (const pins of layouts(defaults)) {
    const [a, b, c, d] = pins;
    const wizard = boot(undefined, [a, b]);
    for (const pin of pins) tap(wizard, pin);
    for (const [i, id] of pins.entries()) assert.equal(label(wizard, i), labels.get(id), pins.join());
    assert.ok(wizard.eeprom.memory.every(v => v === 255), 'До подтверждения запись запрещена');
    tap(wizard, c);
    assert.ok(wizard.eeprom.memory.slice(0, -4).every(v => v === 255));
    assert.ok(wizard.eeprom.memory.slice(-4).some(v => v !== 255));
    const uno = boot(wizard.eeprom);
    assert.ok(row(uno, 0));
    for (const [pin, expected] of [[a,4],[b,0],[d,1],[a,0]]) {
      tap(uno, pin);
      assert.ok(row(uno, expected), 'Меню после D' + pin + ' при раскладке ' + pins);
    }
    tap(uno, c);
    assert.ok(!row(uno, 0), 'ОК открывает игру');
    assert.equal(uno.outputs, 0);
    count++;
  }
  assert.equal(count, 24);
});

test('Настройка на Uno. Повтор, двойное нажатие, заново, сохранение, отмена и сбой памяти', () => {
  const normal = menuContent(boot());
  assert.deepEqual(menuContent(boot(undefined, [up])), normal);
  const wizard = boot(undefined, [4, 7]);
  const first = screen(wizard);
  const progress = () => pixels(wizard, 106, 0, 22, 11);
  const changed = [up, down, right, left];
  tap(wizard, up);
  const second = progress();
  tap(wizard, up);
  assert.equal(progress(), second);
  tap(wizard, down, left);
  assert.equal(progress(), second);
  for (const pin of changed.slice(1)) tap(wizard, pin);
  tap(wizard, left); // ↓ — начать заново.
  assert.deepEqual(screen(wizard), first);
  for (const pin of changed) tap(wizard, pin);
  tap(wizard, right, left); // Случайное нажатие двух кнопок на экране проверки.
  assert.ok(wizard.eeprom.memory.every(v => v === 255));
  tap(wizard, right); // ОК — сохранить.
  wizard.run(1100);
  const saved = menuContent(wizard);
  assert.deepEqual(saved, normal, 'Оформление меню не зависит от раскладки');
  const bytes = Buffer.from(wizard.eeprom.memory);
  const again = boot(wizard.eeprom, [5, 6]);
  for (const pin of defaults) tap(again, pin);
  tap(again, left); // ← — отмена. Активной остаётся предыдущая настройка.
  assert.deepEqual(menuContent(again), saved);
  assert.deepEqual(Buffer.from(again.eeprom.memory), bytes);
  const reboot = boot(again.eeprom);
  assert.deepEqual(menuContent(reboot), saved);
  tap(reboot, down); // После переназначения это →.
  tap(reboot, down);
  assert.ok(row(reboot, 2));
  tap(reboot, right);
  reboot.run(3150);
  const hidden = pixels(reboot, 4, 4, 8, 8);
  tap(reboot, right);
  assert.notEqual(pixels(reboot, 4, 4, 8, 8), hidden, 'ОК открывает карту в «Найди пары»');
  function checkFallback() {
    const restored = boot(again.eeprom);
    assert.deepEqual(menuContent(restored), normal);
    tap(restored, left);
    assert.ok(row(restored, 4), 'При ошибке EEPROM работает исходная раскладка');
  }
  again.eeprom.memory[1023] ^= 1;
  checkFallback();
  again.eeprom.memory.set([0,255], 1022); // Все четыре роли у D4, контрольный байт при этом верен.
  checkFallback();
});
