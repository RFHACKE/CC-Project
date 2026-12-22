const { spawn } = require('child_process');
const path = require('path');

const rootDir = path.resolve(__dirname, '..');
const isWin = process.platform === 'win32';
const npmCmd = isWin ? 'npm.cmd' : 'npm';

const server = spawn(npmCmd, ['--prefix', path.join(rootDir, 'server'), 'start'], {
  cwd: rootDir,
  stdio: 'inherit',
  shell: isWin
});

const frontend = spawn(npmCmd, ['--prefix', path.join(rootDir, 'frontend'), 'run', 'dev'], {
  cwd: rootDir,
  stdio: 'inherit',
  shell: isWin
});

function shutdown() {
  if (!server.killed) server.kill();
  if (!frontend.killed) frontend.kill();
}

process.on('SIGINT', () => {
  shutdown();
  process.exit(0);
});

process.on('SIGTERM', () => {
  shutdown();
  process.exit(0);
});

server.on('exit', (code) => {
  if (code !== null && code !== 0) {
    console.error(`Backend server exited with code ${code}`);
    shutdown();
    process.exit(code);
  }
});

frontend.on('exit', (code) => {
  if (code !== null && code !== 0) {
    console.error(`Frontend dev server exited with code ${code}`);
    shutdown();
    process.exit(code);
  }
});
