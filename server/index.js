const express = require('express');
const cors = require('cors');
const { spawn } = require('child_process');
const fs = require('fs');
const path = require('path');

const app = express();
const PORT = Number(process.env.PORT) || 3001;
const MAX_SOURCE_BYTES = 256 * 1024;
const COMPILE_TIMEOUT_MS = 5000;

const ROOT_DIR = path.resolve(__dirname, '..');
const EXAMPLES_DIR = path.join(ROOT_DIR, 'examples');
const COMPILER_BIN = path.join(
  ROOT_DIR,
  process.platform === 'win32' ? 'minicc.exe' : 'minicc'
);

const EXAMPLE_LIST = [
  { id: 'simple-declaration', label: 'Simple Declaration', filename: '01_declaration.src' },
  { id: 'valid-program', label: 'Valid Program', filename: '02_valid_program.src' },
  { id: 'lexical-errors', label: 'Lexical Errors', filename: '03_lexical_errors.src' },
  { id: 'syntax-errors', label: 'Syntax Errors', filename: '04_syntax_errors.src' },
  { id: 'mixed-errors', label: 'Mixed Errors', filename: '05_mixed_errors.src' }
];

app.use(cors());
app.use(express.json({ limit: '512kb' }));

function compilerExists() {
  try {
    return fs.statSync(COMPILER_BIN).isFile();
  } catch {
    return false;
  }
}

app.get('/api/health', (_req, res) => {
  res.json({
    ok: true,
    compilerReady: compilerExists(),
    binary: path.basename(COMPILER_BIN)
  });
});

app.get('/api/examples', (_req, res) => {
  try {
    const examples = EXAMPLE_LIST.map((item) => {
      const filePath = path.join(EXAMPLES_DIR, item.filename);
      const raw = fs.readFileSync(filePath, 'utf8').replace(/\r\n/g, '\n');
      return {
        id: item.id,
        label: item.label,
        filename: item.filename,
        code: raw
      };
    });
    res.json({ examples });
  } catch (err) {
    res.status(500).json({
      error: 'Failed to load example files from the examples directory.',
      details: err.message
    });
  }
});

app.post('/api/compile', (req, res) => {
  const code = req.body ? req.body.code : undefined;

  if (typeof code !== 'string') {
    res.status(400).json({ error: 'Request body must include a string field "code".' });
    return;
  }

  if (Buffer.byteLength(code, 'utf8') > MAX_SOURCE_BYTES) {
    res.status(413).json({ error: 'Source code exceeds the 256 KB limit.' });
    return;
  }

  if (!compilerExists()) {
    res.status(500).json({
      error: `Compiler binary not found (${path.basename(COMPILER_BIN)}). Run "npm run build:compiler" first.`
    });
    return;
  }

  let finished = false;
  let stdout = '';
  let stderr = '';

  const child = spawn(COMPILER_BIN, ['--json', '-'], {
    stdio: ['pipe', 'pipe', 'pipe'],
    windowsHide: true
  });

  const timer = setTimeout(() => {
    if (finished) return;
    finished = true;
    child.kill();
    res.status(504).json({ error: 'Compiler execution timed out.' });
  }, COMPILE_TIMEOUT_MS);

  child.stdout.on('data', (chunk) => {
    stdout += chunk.toString('utf8');
  });

  child.stderr.on('data', (chunk) => {
    stderr += chunk.toString('utf8');
  });

  child.on('error', (err) => {
    if (finished) return;
    finished = true;
    clearTimeout(timer);
    res.status(500).json({
      error: 'Failed to execute the C++11 compiler binary.',
      details: err.message
    });
  });

  child.on('close', (exitCode) => {
    if (finished) return;
    finished = true;
    clearTimeout(timer);

    if (exitCode !== 0 && exitCode !== 1) {
      res.status(500).json({
        error: `Compiler exited unexpectedly with code ${exitCode}.`,
        details: stderr.trim() || 'No error output.'
      });
      return;
    }

    try {
      const result = JSON.parse(stdout);
      res.json(result);
    } catch (err) {
      res.status(500).json({
        error: 'Failed to parse JSON output from the C++11 compiler.',
        details: err.message
      });
    }
  });

  child.stdin.on('error', () => {
    // Ignore EPIPE if process closes stdin early; close handler reports outcome.
  });

  child.stdin.write(code, 'utf8');
  child.stdin.end();
});

app.use((err, _req, res, _next) => {
  if (err && err.type === 'entity.too.large') {
    res.status(413).json({ error: 'Request payload is too large.' });
    return;
  }
  if (err instanceof SyntaxError && 'body' in err) {
    res.status(400).json({ error: 'Invalid JSON request body.' });
    return;
  }
  res.status(500).json({ error: 'Internal server error.' });
});

app.listen(PORT, () => {
  console.log(`Mini Compiler API listening on http://localhost:${PORT}`);
  console.log(`Using compiler binary: ${COMPILER_BIN} (ready: ${compilerExists()})`);
});
