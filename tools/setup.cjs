// Восстановление портативного набора на Windows x64, например после переноса проекта.
const fs = require('node:fs');
const path = require('node:path');
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const { cli, dir, exe } = require('./arduino.cjs');
const file = 'arduino-cli_1.6.1_Windows_64bit.zip';
const sha = 'af2575009a30a0e7963985322857c8ec2439f8ed026c06f293219ee314f99d87';
if (!fs.existsSync(exe)) {
  fs.mkdirSync(dir, { recursive: true });
  const archive = path.join(dir, file);
  execFileSync('curl.exe', ['-fL', '--retry', '2', '-o', archive, 'https://downloads.arduino.cc/arduino-cli/' + file], { stdio: 'inherit' });
  if (createHash('sha256').update(fs.readFileSync(archive)).digest('hex') !== sha)
    throw Error('Контрольная сумма Arduino CLI не совпала. Распаковка отменена.');
  execFileSync('tar.exe', ['-xf', archive, '-C', dir]);
}
cli(['core', 'update-index']);
cli(['core', 'install', 'arduino:avr@1.8.8']);
cli(['lib', 'update-index']);
cli(['lib', 'install', 'U8glib@1.19.1']);
