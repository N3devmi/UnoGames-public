const {
  CPU, avrInstruction, AVRADC, adcConfig, AVRTimer, timer0Config, timer1Config, timer2Config,
  AVRIOPort, portBConfig, portCConfig, portDConfig, PinState, AVRSPI, spiConfig,
  AVREEPROM, EEPROMMemoryBackend,
} = require('avr8js');

// Строки Intel HEX от avr-objcopy. Проверяем контрольную сумму до запуска.
function parseHex(source) {
  const memory = new Uint8Array(32768).fill(255);
  let base = 0, bytes = 0, end = false, reset = false;
  const invalid = () => { throw Error('Нужен файл .ino.hex для Arduino Uno R3 без загрузчика.'); };
  for (const line of source.trim().split(/\r?\n/)) {
    if (end || !/^:(?:[\da-f]{2}){5,260}$/i.test(line)) invalid();
    const row = line.slice(1).match(/../g).map(n => parseInt(n, 16));
    const [size, hi, lo, type] = row;
    if (row.length !== size + 5 || (row.reduce((a,b) => a+b, 0) & 255)) invalid();
    const addr = base + (hi << 8) + lo;
    if (type === 0) {
      if (addr + size > 32256) invalid();
      memory.set(row.slice(4, -1), addr);
      if (addr === 0 && size) reset = true;
      bytes += size;
    } else if (type === 1 && !size) end = true;
    else if ((type === 2 || type === 4) && size === 2)
      base = (row[4] * 256 + row[5]) * (type === 4 ? 65536 : 16);
    else if (type !== 3 && type !== 5) invalid();
  }
  if (!end || !reset) invalid();
  return { words: new Uint16Array(memory.buffer), bytes };
}

// Графический режим ST7920, как в U8glib. Один байт передаётся двумя полубайтами.
// Адреса X = 8..15 соответствуют второй половине экрана, строкам 32..63.
class Display {
  ram = new Uint8Array(1024);
  frame = new Uint8Array(1024);
  changes = 0;
  frameEnd = -1;
  high = null;
  vertical = true;
  col = 0;
  row = 0;
  data = false;

  write(b) {
    if (b === 0xf8 || b === 0xfa) {
      this.high = null;
      this.data = b === 0xfa;
      return;
    }
    if (this.high === null) {
      this.high = b & 0xf0;
      return;
    }
    const value = this.high | (b >>> 4);
    this.high = null;
    if (this.data) {
      const offset = (this.row + (this.col >= 16 ? 32 : 0)) * 16 + (this.col & 15);
      this.ram[offset] = value;
      this.col = (this.col + 1) & 31;
      this.changes++;
      // Последний байт строки 63 завершает полный графический кадр U8glib.
      if (this.row === 31 && this.col === 0) {
        this.frame.set(this.ram);
        this.frameEnd = this.changes;
      }
    } else if (value & 0x80) {
      if (this.vertical) this.row = value & 31;
      else this.col = (value & 15) * 2;
      this.vertical = !this.vertical;
    } else {
      this.vertical = true;
      if (value === 1) { this.ram.fill(0); this.changes++; }
    }
  }

  pixel(x, y, data = this.ram) {
    return (data[y * 16 + (x >> 3)] >> (7 - (x & 7))) & 1;
  }
}

class Uno {
  display = new Display();
  outputs = 0;

  constructor(hex, a0 = Math.random() * 5, eeprom = new EEPROMMemoryBackend(1024)) {
    const { words, bytes } = parseHex(hex);
    this.bytes = bytes;
    const cpu = this.cpu = new CPU(words, 2048);
    this.eeprom = eeprom;
    new AVREEPROM(cpu, eeprom);
    const portB = new AVRIOPort(cpu, portBConfig);
    new AVRIOPort(cpu, portCConfig);
    this.buttons = new AVRIOPort(cpu, portDConfig);
    this.buttons.addListener(() => { this.outputs |= cpu.data[portDConfig.DDR] & 0xf0; });
    for (let pin = 4; pin <= 7; pin++) this.press(pin, false);
    for (const config of [timer0Config, timer1Config, timer2Config]) new AVRTimer(cpu, config);
    const adc = new AVRADC(cpu, adcConfig);
    adc.channelValues[0] = a0;
    const spi = new AVRSPI(cpu, spiConfig, 16e6);
    spi.onByte = value => {
      if (portB.pinState(2) === PinState.High) this.display.write(value); // D10 = PB2
      cpu.addClockEvent(() => spi.completeTransfer(0), spi.transferCycles);
    };
  }

  press(pin, down) { this.buttons.setPin(pin, !down); }

  run(ms) {
    const cpu = this.cpu;
    const end = cpu.cycles + Math.round(16000 * ms);
    while (cpu.cycles < end) {
      avrInstruction(cpu);
      cpu.tick();
    }
  }
}

module.exports = { Uno, parseHex };
