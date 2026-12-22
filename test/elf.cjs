const fs = require('node:fs');

// Адреса переменных в ОЗУ для пошаговых тестов соответствующей прошивки AVR.
module.exports = function symbols(sketch) {
  const elf = fs.readFileSync(`.tools/build/${sketch}/${sketch}.ino.elf`);
  return function address(name) {
    const section = i => elf.readUInt32LE(32) + i * elf.readUInt16LE(46);
    for (let i=0;i<elf.readUInt16LE(48);i++) {
      const sh = section(i);
      if (elf.readUInt32LE(sh+4)!==2) continue;
      const table = elf.readUInt32LE(sh+16);
      const strings = elf.readUInt32LE(section(elf.readUInt32LE(sh+24))+16);
      for(let k=table;k<table+elf.readUInt32LE(sh+20);k+=elf.readUInt32LE(sh+36)) {
        const first=strings+elf.readUInt32LE(k);
        if (elf.toString('ascii',first,elf.indexOf(0,first))===name) return elf.readUInt32LE(k+4) & 65535;
      }
    }
    throw Error('Нет символа '+name);
  };
};
