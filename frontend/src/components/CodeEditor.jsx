import { useMemo, useRef } from 'react';

export default function CodeEditor({ code, onChange, onClear, errorLines }) {
  const gutterRef = useRef(null);
  const textareaRef = useRef(null);

  const lineCount = useMemo(() => {
    const count = code.split('\n').length;
    return Math.max(count, 1);
  }, [code]);

  const errorLineSet = useMemo(() => new Set(errorLines || []), [errorLines]);

  function handleScroll(e) {
    if (gutterRef.current) {
      gutterRef.current.scrollTop = e.target.scrollTop;
    }
  }

  function handleKeyDown(e) {
    if (e.key === 'Tab') {
      e.preventDefault();
      const el = textareaRef.current;
      if (!el) return;
      const start = el.selectionStart;
      const end = el.selectionEnd;
      const next = `${code.slice(0, start)}    ${code.slice(end)}`;
      onChange(next);
      requestAnimationFrame(() => {
        el.selectionStart = el.selectionEnd = start + 4;
      });
    }
  }

  return (
    <section className="card editor-card" aria-label="Source code editor">
      <div className="editor-header">
        <div className="editor-file">
          <span className="file-dot" aria-hidden="true" />
          <span className="file-name">source.src</span>
          <span className="editor-meta">
            {lineCount} {lineCount === 1 ? 'line' : 'lines'} · {code.length} chars
          </span>
        </div>
        <button
          type="button"
          className="btn btn-ghost btn-sm"
          onClick={onClear}
          disabled={!code.length}
        >
          Clear
        </button>
      </div>

      <div className="editor-body">
        <div className="line-numbers" ref={gutterRef} aria-hidden="true">
          {Array.from({ length: lineCount }, (_, idx) => {
            const lineNum = idx + 1;
            const hasError = errorLineSet.has(lineNum);
            return (
              <div
                key={lineNum}
                className={hasError ? 'line-number has-error' : 'line-number'}
              >
                {lineNum}
              </div>
            );
          })}
        </div>
        <textarea
          ref={textareaRef}
          className="code-textarea"
          value={code}
          onChange={(e) => onChange(e.target.value)}
          onScroll={handleScroll}
          onKeyDown={handleKeyDown}
          placeholder="Write or paste C-like source code here..."
          spellCheck={false}
          autoCapitalize="off"
          autoComplete="off"
          autoCorrect="off"
          aria-label="C-like source code input"
        />
      </div>
    </section>
  );
}
