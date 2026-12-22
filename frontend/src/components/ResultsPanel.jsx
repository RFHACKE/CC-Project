function buildCaret(sourceLine, column) {
  let pad = '';
  const text = sourceLine || '';
  for (let i = 1; i < column && i <= text.length; i++) {
    pad += text[i - 1] === '\t' ? '\\t' : ' ';
  }
  return `${pad}^`;
}

function tokenBadgeClass(type) {
  switch (type) {
    case 'KEYWORD':
      return 'badge badge-keyword';
    case 'IDENTIFIER':
      return 'badge badge-identifier';
    case 'INTEGER':
    case 'FLOAT':
      return 'badge badge-number';
    case 'STRING':
    case 'CHAR':
      return 'badge badge-string';
    case 'OPERATOR':
      return 'badge badge-operator';
    case 'DELIMITER':
      return 'badge badge-delimiter';
    case 'ERROR':
      return 'badge badge-error';
    default:
      return 'badge';
  }
}

function statusPillClass(status) {
  if (status === 'Syntax Valid') return 'status-pill status-valid';
  return 'status-pill status-error';
}

function ErrorCard({ err }) {
  const snippet = err.sourceLine ?? '';
  const hasSnippet = snippet.length > 0;
  const linePrefix = `${String(err.line).padStart(3, ' ')} | `;
  const blankPrefix = '    | ';

  return (
    <div className="error-item">
      <div className="error-item-header">
        <span className="error-code">{err.id}</span>
        <span className="error-location">
          Line {err.line}, Col {err.column}
        </span>
        <span className="error-message">{err.message}</span>
      </div>
      {hasSnippet && (
        <pre className="error-snippet">
          <code>
            {linePrefix}
            {snippet}
            {'\n'}
            {blankPrefix}
            <span className="error-caret">{buildCaret(snippet, err.column)}</span>
          </code>
        </pre>
      )}
    </div>
  );
}

export default function ResultsPanel({
  result,
  activeTab,
  onTabChange,
  isRunning,
  isStale
}) {
  const summary = result?.summary;
  const tokens = result?.tokens || [];
  const lexicalErrors = result?.lexicalErrors || [];
  const statements = result?.statements || [];
  const syntaxErrors = result?.syntaxErrors || [];

  const tabs = [
    { id: 'overview', label: 'Overview' },
    {
      id: 'lexical',
      label: 'Lexical Analysis',
      count: result ? tokens.length : null,
      hasError: lexicalErrors.length > 0
    },
    {
      id: 'syntax',
      label: 'Syntax Analysis',
      count: result ? statements.length : null,
      hasError: syntaxErrors.length > 0
    }
  ];

  return (
    <section className="card results-card" aria-label="Compiler results">
      <div className="tabs-bar" role="tablist" aria-label="Analysis result tabs">
        {tabs.map((tab) => {
          const isActive = activeTab === tab.id;
          return (
            <button
              key={tab.id}
              type="button"
              role="tab"
              aria-selected={isActive}
              className={`tab-btn${isActive ? ' active' : ''}`}
              onClick={() => onTabChange(tab.id)}
            >
              <span>{tab.label}</span>
              {tab.count !== null && (
                <span className={`tab-count${tab.hasError ? ' has-error' : ''}`}>
                  {tab.count}
                </span>
              )}
            </button>
          );
        })}
        {isStale && result && !isRunning && (
          <span className="stale-indicator">Code modified — click Run Compiler to refresh</span>
        )}
      </div>

      <div className="results-body" role="tabpanel">
        {isRunning && (
          <div className="empty-state">
            <div className="spinner" aria-hidden="true" />
            <p className="empty-title">Running C++11 compiler…</p>
            <p className="empty-sub">Executing lexical and syntax analysis on your source code.</p>
          </div>
        )}

        {!isRunning && !result && (
          <div className="empty-state">
            <div className="empty-icon" aria-hidden="true">
              &lt;/&gt;
            </div>
            <p className="empty-title">Ready to analyze</p>
            <p className="empty-sub">
              Click <strong>Run Compiler</strong>, <strong>Lexical Analysis</strong>, or{' '}
              <strong>Syntax Analysis</strong> to run the C++11 compiler on the code above.
            </p>
          </div>
        )}

        {!isRunning && result && activeTab === 'overview' && (
          <div className="overview-panel">
            <div
              className={`verdict-banner ${
                result.valid ? 'verdict-valid' : 'verdict-error'
              }`}
            >
              <div>
                <div className="verdict-label">Final Compiler Status</div>
                <div className="verdict-status">{result.status}</div>
              </div>
              <div className="verdict-detail">
                {result.valid
                  ? `All ${summary.statements} statement${
                      summary.statements === 1 ? '' : 's'
                    } parsed cleanly with no errors.`
                  : `${summary.lexicalErrors} lexical error${
                      summary.lexicalErrors === 1 ? '' : 's'
                    } and ${summary.syntaxErrors} syntax error${
                      summary.syntaxErrors === 1 ? '' : 's'
                    } detected.`}
              </div>
            </div>

            <div className="stats-grid">
              <div className="stat-card">
                <span className="stat-label">Total Tokens</span>
                <span className="stat-value accent-blue">{summary.totalTokens}</span>
              </div>
              <div className="stat-card">
                <span className="stat-label">Keywords</span>
                <span className="stat-value accent-purple">{summary.keywords}</span>
              </div>
              <div className="stat-card">
                <span className="stat-label">Identifiers</span>
                <span className="stat-value">{summary.identifiers}</span>
              </div>
              <div className="stat-card">
                <span className="stat-label">Operators</span>
                <span className="stat-value">{summary.operators}</span>
              </div>
              <div
                className={`stat-card${
                  summary.lexicalErrors > 0 ? ' stat-card-error' : ''
                }`}
              >
                <span className="stat-label">Lexical Errors</span>
                <span
                  className={`stat-value${
                    summary.lexicalErrors > 0 ? ' text-error' : ' text-valid'
                  }`}
                >
                  {summary.lexicalErrors}
                </span>
              </div>
              <div
                className={`stat-card${
                  summary.syntaxErrors > 0 ? ' stat-card-error' : ''
                }`}
              >
                <span className="stat-label">Syntax Errors</span>
                <span
                  className={`stat-value${
                    summary.syntaxErrors > 0 ? ' text-error' : ' text-valid'
                  }`}
                >
                  {summary.syntaxErrors}
                </span>
              </div>
            </div>
          </div>
        )}

        {!isRunning && result && activeTab === 'lexical' && (
          <div className="detail-panel">
            <div className="section-meta-row">
              <h3 className="panel-heading">Generated Token Table</h3>
              <span className="panel-meta">
                {tokens.length} {tokens.length === 1 ? 'token' : 'tokens'}
                {summary.commentsRemoved > 0
                  ? ` · ${summary.commentsRemoved} comment${
                      summary.commentsRemoved === 1 ? '' : 's'
                    } removed`
                  : ''}
              </span>
            </div>

            {lexicalErrors.length > 0 && (
              <div className="errors-box">
                <h4 className="errors-heading">
                  Lexical Errors ({lexicalErrors.length})
                </h4>
                <div className="errors-list">
                  {lexicalErrors.map((err) => (
                    <ErrorCard key={err.id} err={err} />
                  ))}
                </div>
              </div>
            )}

            {tokens.length === 0 ? (
              <p className="muted-note">No tokens were generated for this input.</p>
            ) : (
              <div className="table-wrap">
                <table className="data-table">
                  <thead>
                    <tr>
                      <th>No.</th>
                      <th>Lexeme</th>
                      <th>Token Type</th>
                      <th>Line</th>
                      <th>Column</th>
                    </tr>
                  </thead>
                  <tbody>
                    {tokens.map((tok) => (
                      <tr
                        key={`${tok.no}-${tok.line}-${tok.column}`}
                        className={tok.type === 'ERROR' ? 'row-error' : undefined}
                      >
                        <td className="mono muted">{tok.no}</td>
                        <td className="mono lexeme-cell">{tok.lexeme}</td>
                        <td>
                          <span className={tokenBadgeClass(tok.type)}>{tok.type}</span>
                        </td>
                        <td className="mono">{tok.line}</td>
                        <td className="mono">{tok.column}</td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            )}
          </div>
        )}

        {!isRunning && result && activeTab === 'syntax' && (
          <div className="detail-panel">
            <div className="section-meta-row">
              <h3 className="panel-heading">Statement Analysis</h3>
              <span className="panel-meta">
                {statements.length} {statements.length === 1 ? 'statement' : 'statements'}
              </span>
            </div>

            {syntaxErrors.length === 0 ? (
              <div className="ok-box">
                No syntax errors found. Every statement follows the grammar.
              </div>
            ) : (
              <div className="errors-box">
                <h4 className="errors-heading">
                  Syntax Errors ({syntaxErrors.length})
                </h4>
                <div className="errors-list">
                  {syntaxErrors.map((err) => (
                    <ErrorCard key={err.id} err={err} />
                  ))}
                </div>
              </div>
            )}

            {statements.length === 0 ? (
              <p className="muted-note">No statements were parsed.</p>
            ) : (
              <div className="table-wrap">
                <table className="data-table">
                  <thead>
                    <tr>
                      <th>Statement</th>
                      <th>Line</th>
                      <th>Syntax Result</th>
                    </tr>
                  </thead>
                  <tbody>
                    {statements.map((stmt, idx) => (
                      <tr
                        key={`${stmt.line}-${stmt.statement}-${idx}`}
                        className={
                          stmt.result !== 'Syntax Valid' ? 'row-error' : undefined
                        }
                      >
                        <td className="statement-cell">
                          <span
                            style={{
                              paddingLeft: `${Math.min(stmt.depth, 6) * 1.1}rem`
                            }}
                          >
                            {stmt.depth > 0 && (
                              <span className="indent-guide" aria-hidden="true">
                                └{' '}
                              </span>
                            )}
                            {stmt.statement}
                          </span>
                        </td>
                        <td className="mono">{stmt.line}</td>
                        <td>
                          <span className={statusPillClass(stmt.result)}>
                            {stmt.result}
                          </span>
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            )}
          </div>
        )}
      </div>
    </section>
  );
}
