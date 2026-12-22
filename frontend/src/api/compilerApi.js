const API_BASE = import.meta.env.VITE_API_BASE || '';

async function parseJsonResponse(response) {
  let data = null;
  try {
    data = await response.json();
  } catch {
    data = null;
  }
  return data;
}

export async function checkBackendHealth() {
  const response = await fetch(`${API_BASE}/api/health`);
  const data = await parseJsonResponse(response);
  if (!response.ok || !data) {
    throw new Error('Backend health check failed.');
  }
  return data;
}

export async function fetchExamples() {
  const response = await fetch(`${API_BASE}/api/examples`);
  const data = await parseJsonResponse(response);
  if (!response.ok || !data || !Array.isArray(data.examples)) {
    throw new Error(data?.error || 'Could not load example programs.');
  }
  return data.examples;
}

export async function compileSource(code) {
  const response = await fetch(`${API_BASE}/api/compile`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ code })
  });
  const data = await parseJsonResponse(response);
  if (!response.ok || !data) {
    throw new Error(
      data?.error || 'Unable to reach the compiler backend. Make sure the server is running on port 3001.'
    );
  }
  return data;
}
