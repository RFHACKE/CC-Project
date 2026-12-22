import { useEffect, useMemo, useState } from 'react';
import CodeEditor from './components/CodeEditor.jsx';
import ResultsPanel from './components/ResultsPanel.jsx';
import {
  checkBackendHealth,
  compileSource,
  fetchExamples
} from './api/compilerApi.js';
import { DEFAULT_CODE, FALLBACK_EXAMPLES } from './data/defaultCode.js';
import './App.css';

function LogoMark() {
  return (
    <svg
      width="24"
      height="24"
      viewBox="0 0 24 24"
      fill="none"
      aria-hidden="true"
    >
      <rect
        x="2"
        y="2"
        width="20"
        height="20"
        rx="5"
        stroke="currentColor"
        strokeWidth="1.8"
      />
      <path
        d="M8.5 9L5.5 12L8.5 15"
        stroke="currentColor"
        strokeWidth="1.8"
        strokeLinecap="round"
        strokeLinejoin="round"
      />
      <path
        d="M15.5 9L18.5 12L15.5 15"
        stroke="currentColor"
        strokeWidth="1.8"
        strokeLinecap="round"
        strokeLinejoin="round"
      />
      <path
        d="M13 7.5L11 16.5"
        stroke="currentColor"
        strokeWidth="1.8"
        strokeLinecap="round"
      />
    </svg>
  );
}

export default function App() {
  const [code, setCode] = useState(DEFAULT_CODE);
  const [examples, setExamples] = useState(FALLBACK_EXAMPLES);
  const [activeExampleId, setActiveExampleId] = useState(null);
  const [result, setResult] = useState(null);
  const [compiledCode, setCompiledCode] = useState(null);
  const [activeTab, setActiveTab] = useState('overview');
  const [isRunning, setIsRunning] = useState(false);
  const [apiError, setApiError] = useState('');
  const [backendStatus, setBackendStatus] = useState('checking');

  useEffect(() => {
    let active = true;

    checkBackendHealth()
      .then((health) => {
        if (!active) return;
        setBackendStatus(health.compilerReady ? 'online' : 'missing-binary');
      })
      .catch(() => {
        if (!active) return;
        setBackendStatus('offline');
      });

    fetchExamples()
      .then((items) => {
        if (!active || items.length === 0) return;
        setExamples(items);
      })
      .catch(() => {
        // Keep fallback examples so buttons remain usable even if server is offline.
      });

    return () => {
      active = false;
    };
  }, []);

  const isStale = result !== null && compiledCode !== code;

  const errorLines = useMemo(() => {
    if (!result || isStale) return [];
    const lines = [];
    for (const err of result.lexicalErrors || []) lines.push(err.line);
    for (const err of result.syntaxErrors || []) lines.push(err.line);
    return lines;
  }, [result, isStale]);

  async function runCompiler(targetTab = 'overview') {
    setActiveTab(targetTab);
    setApiError('');
    setIsRunning(true);

    try {
      const data = await compileSource(code);
      setResult(data);
      setCompiledCode(code);
      setBackendStatus('online');
    } catch (err) {
      setApiError(
        err.message || 'Failed to connect to the C++11 compiler backend.'
      );
      setBackendStatus('offline');
    } finally {
      setIsRunning(false);
    }
  }

  function handlePhaseClick(tab) {
    if (!result || isStale) {
      runCompiler(tab);
    } else {
      setActiveTab(tab);
    }
  }

  function handleSelectExample(example) {
    setCode(example.code);
    setActiveExampleId(example.id);
    setApiError('');
  }

  function handleCodeChange(nextCode) {
    setCode(nextCode);
    setActiveExampleId(null);
  }

  function handleClear() {
    setCode('');
    setActiveExampleId(null);
    setResult(null);
    setCompiledCode(null);
    setApiError('');
  }

  const statusText =
    backendStatus === 'online'
      ? 'Compiler Ready'
      : backendStatus === 'missing-binary'
        ? 'Binary Missing'
        : backendStatus === 'offline'
          ? 'Backend Offline'
          : 'Connecting…';

  return (
    <div className="app-shell">
      <div className="container">
        <header className="app-header">
          <div className="brand">
            <div className="brand-logo">
              <LogoMark />
            </div>
            <div>
              <div className="title-row">
                <h1 className="app-title">Mini Compiler</h1>
                <span className="cpp-badge">C++11</span>
              </div>
              <p className="app-subtitle">Lexical and Syntax Analyzer</p>
            </div>
          </div>

          <div
            className={`connection-badge conn-${backendStatus}`}
            title="C++11 backend status"
          >
            <span className="conn-dot" aria-hidden="true" />
            <span>{statusText}</span>
          </div>
        </header>

        <section className="examples-bar" aria-label="Example programs">
          <span className="examples-label">Examples:</span>
          <div className="examples-list">
            {examples.map((ex) => (
              <button
                key={ex.id}
                type="button"
                className={`example-btn${
                  activeExampleId === ex.id ? ' active' : ''
                }`}
                onClick={() => handleSelectExample(ex)}
              >
                {ex.label}
              </button>
            ))}
          </div>
        </section>

        <CodeEditor
          code={code}
          onChange={handleCodeChange}
          onClear={handleClear}
          errorLines={errorLines}
        />

        <div className="actions-bar">
          <button
            type="button"
            className="btn btn-primary"
            onClick={() => runCompiler('overview')}
            disabled={isRunning}
          >
            {isRunning ? 'Running…' : 'Run Compiler'}
          </button>
          <button
            type="button"
            className="btn btn-secondary"
            onClick={() => handlePhaseClick('lexical')}
            disabled={isRunning}
          >
            Lexical Analysis
          </button>
          <button
            type="button"
            className="btn btn-secondary"
            onClick={() => handlePhaseClick('syntax')}
            disabled={isRunning}
          >
            Syntax Analysis
          </button>
        </div>

        {apiError && (
          <div className="api-alert" role="alert">
            <strong>Backend Error:</strong> {apiError}
          </div>
        )}

        <ResultsPanel
          result={result}
          activeTab={activeTab}
          onTabChange={setActiveTab}
          isRunning={isRunning}
          isStale={isStale}
        />
      </div>
    </div>
  );
}
