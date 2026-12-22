const { execFileSync } = require('node:child_process');
const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(__dirname, '..');
const dir = path.join(root, '.tools');
const exe = path.join(dir, 'arduino-cli.exe');
const env = {
  ...process.env,
  ARDUINO_DIRECTORIES_DATA: path.join(dir, 'data'),
  ARDUINO_DIRECTORIES_USER: path.join(dir, 'sketchbook'),
  ARDUINO_DIRECTORIES_DOWNLOADS: path.join(dir, 'staging'),
  ARDUINO_BUILD_CACHE_PATH: path.join(dir, 'cache'),
  ARDUINO_UPDATER_ENABLE_NOTIFICATION: 'false',
  ARDUINO_METRICS_ENABLED: 'false',
};
function cli(args, capture = false) {
  try {
    return execFileSync(exe, [...args, '--no-color'], {
      env, cwd: root, encoding: 'utf8', stdio: capture ? 'pipe' : 'inherit', maxBuffer: 8 * 1024 * 1024,
    });
  } catch (e) {
    if (capture) {
      let log;
      try { log = JSON.parse(e.stdout); } catch {}
      console.error(log?.compiler_err || log?.error || e.stderr || e.message);
    }
    process.exit(1);
  }
}
function requireCli() {
  if (!fs.existsSync(exe)) {
    console.error('Нет Arduino CLI. Сначала выполните node tools/setup.cjs');
    process.exit(1);
  }
}
if (require.main === module) {
  requireCli();
  cli(process.argv.slice(2));
}
module.exports = { cli, requireCli, dir, root, exe };
