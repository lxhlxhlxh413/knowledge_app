/**
 * @file bridge.js
 * @brief Frontend Bridge API - communicates with C++ backend via WebView2 postMessage.
 *
 * Usage:
 *   Bridge.send('kb:create', { name: 'My KB', path: 'D:\\KB' })
 *     .then(result => { console.log(result) })
 *
 * Protocol:
 *   → { id: uuid, command: 'module:action', params: {...} }
 *   ← { id: uuid, success: bool, data/error, ... }
 */

const Bridge = (() => {
  let requestId = 0;
  const pendingCallbacks = new Map();

  // ─── Send message to C++ backend ──────────────────────
  function send(command, params = {}) {
    return new Promise((resolve, reject) => {
      const id = `req_${++requestId}_${Date.now()}`;

      const message = {
        id: id,
        command: command,
        params: params
      };

      // Store callback for response
      pendingCallbacks.set(id, { resolve, reject });

      // Send to native via WebView2 window.chrome.webview.postMessage
      if (window.chrome && window.chrome.webview) {
        window.chrome.webview.postMessage(JSON.stringify(message));
      } else {
        // Development fallback: mock response
        handleFallbackResponse(id, command);
      }
    });
  }

  // ─── Handle incoming message from backend ─────────────
  function onMessage(event) {
    try {
      const data = typeof event === 'string' ? JSON.parse(event) : event;
      const cb = pendingCallbacks.get(data.id || data.request_id);

      if (cb) {
        pendingCallbacks.delete(data.id || data.request_id);

        if (data.error && data.error !== false) {
          cb.reject(new Error(data.message || 'Unknown error'));
        } else {
          cb.resolve(data);
        }
      }
    } catch (e) {
      console.error('[Bridge] Failed to parse incoming:', e);
    }
  }

  // ─── Fallback for development without WebView2 ──────────
  function handleFallbackResponse(id, command) {
    setTimeout(() => {
      let result;

      switch (command) {
        case 'system:ping':
          result = { id, success: true, pong: true };
          break;
        case 'system:info':
          result = { id, success: true, version: '0.1.0-M1', platform: 'windows', db_open: true };
          break;
        case 'kb:list':
          result = { id, success: true, items: [] };
          break;
        default:
          result = { id, error: true, message: `[Mock] ${command} not implemented` };
      }

      onMessage(result);
    }, 50); // Simulate async latency
  }

  // ─── Register listener for WebView2 messages ────────────
  if (window.chrome && window.chrome.webview) {
    window.chrome.webview.addEventListener('message', (e) => {
      onMessage(e.data);
    });
  }

  // ─── Convenience API wrappers ─────────────────────────

  /** Knowledge Base API */
  const kb = {
    create: (opts) => send('kb:create', opts),
    list: ()       => send('kb:list'),
    open:  (id)    => send('kb:open',  { kb_id: id }),
    delete:(id,hard=false) => send('kb:delete', { kb_id: id, hard_delete: hard }),
  };

  /** Document API */
  const doc = {
    import: (paths)   => send('doc:import',  { file_paths: paths }),
    list:   (opts)    => send('doc:list',    opts || {}),
    get:    (id)      => send('doc:get',     { doc_id: id }),
    save:   (id,content)=> send('doc:save',  { doc_id: id, content }),
    delete: (id)      => send('doc:delete',  { doc_id: id }),
  };

  /** Search API */
  const search = {
    keyword: (query, opts) => send('search:keyword', { query, ...opts }),
    semantic: (query, k=5) => send('search:semantic', { query, top_k: k }),
    hybrid:  (query, a=0.4, k=10) => send('search:hybrid', { query, alpha:a, top_k:k }),
  };

  /** System API */
  const system = {
    info: () => send('system:info'),
    ping: () => send('system:ping'),
  };

  return {
    send, onMessage,
    kb, doc, search, system,

    // Raw access
    _pendingCount: () => pendingCallbacks.size,
  };
})();

// Export for use in app.js
window.Bridge = Bridge;
