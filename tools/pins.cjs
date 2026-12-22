const fs = require('node:fs');
const path = require('node:path');

function readPins() {
  const file = path.join(__dirname, '../libraries/UnoPad/src/ControllerPins.h');
  const config = fs.readFileSync(file, 'utf8');
  const pins = {};
  for (const direction of ['LEFT', 'RIGHT', 'UP', 'DOWN']) {
    const line = config.match(new RegExp('^#define\\s+PAD_' + direction + '\\s+([4-7])\\b', 'm'));
    if (!line) throw new Error('В ControllerPins.h укажите номер от 4 до 7 для PAD_' + direction);
    pins[direction] = Number(line[1]);
  }
  if (new Set(Object.values(pins)).size !== 4)
    throw new Error('В ControllerPins.h номера кнопок должны быть разными');
  return pins;
}

module.exports = { readPins };
