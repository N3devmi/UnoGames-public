// Страница без сервера и внешних зависимостей. Запускается прямо из Проводника.
const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(__dirname, '..');
const read = file => fs.readFileSync(path.join(root, file), 'utf8');
const notices = ['licenses/AVR8js.txt', 'licenses/U8glib.txt'].map(read).join('\n');
const html = read('sim/page.html')
  .replace('<link rel="stylesheet" href="style.css">', () => '<style>' + read('sim/style.css') + '</style>')
  .replace(/<script src="(firmware|runtime)\.js"><\/script>/g, (_, name) =>
    '<script>\n' + read('sim/' + name + '.js').replace(/<\/script/gi, '<\\/script') + '\n</script>')
  .replace('</body>', () => '<script type="text/plain" id="licenses">\n' + notices + '\n</script>\n</body>');
fs.writeFileSync(path.join(root, 'simulator.html'), html);

// Отдельную игру можно передать одним файлом вместе с тем же эмулятором.
const script = read('sim/firmware.js');
const images = JSON.parse(script.slice('window.firmware = '.length));
for (const name of ['Dinosaur', 'Solitaire']) {
  if (!images[name]) continue;
  fs.mkdirSync(path.join(root, 'output'), { recursive: true });
  const single = 'window.firmware = ' + JSON.stringify({[name]: images[name]});
  fs.writeFileSync(path.join(root, 'output', name+'.html'), html.replace(script, () => single));
}
