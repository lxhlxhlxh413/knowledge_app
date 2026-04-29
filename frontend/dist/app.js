/**
 * @file app.js
 * @brief Main application logic for M1: knowledge base management UI.
 *        Handles: create/list/open/delete KB, modal forms, status bar updates.
 */

(function() {
  'use strict';

  // ─── State ──────────────────────────────────────────
  const state = {
    activeKbId: null,
    activeKbName: '',
    kbList: [],
    currentView: 'list', // list | grid
    currentPanel: 'preview' // preview | edit | ai
  };

  // ─── DOM References ────────────────────────────────
  const $ = (sel) => document.querySelector(sel);
  const $$ = (sel) => document.querySelectorAll(sel);

  const els = {
    kbList:          $('#kbList'),
    docList:         $('#docList'),
    docCount:        $('#docCount'),
    modalCreateKb:   $('#modalCreateKb'),
    formCreateKb:    $('#formCreateKb'),
    btnCancelKb:      $('#btnCancelKb'),
    btnNewKB:         $('#btnNewKB'),
    globalSearch:     $('#globalSearch'),
    statusText:       $('#statusText'),
    connectionStatus: $('#connectionStatus'),
    chatMessages:     $('#chatMessages'),
    aiInput:          $('#aiInput'),
    btnAiSend:        $('#btnAiSend'),
  };

  // ─── Init ──────────────────────────────────────────
  async function init() {
    setStatus('正在连接引擎...');
    await checkConnection();
    await loadKBList();
    bindEvents();
    setStatus('就绪');
  }

  // ─── Connection Check ─────────────────────────────
  async function checkConnection() {
    try {
      const result = await Bridge.system.ping();
      setConnectionStatus(true);
      console.log('[App] Connected to engine:', result);
    } catch (e) {
      console.warn('[App] Engine not available, using fallback mode');
      setConnectionStatus(false);
    }
  }

  function setConnectionStatus(ok) {
    if (!els.connectionStatus) return;
    els.connectionStatus.textContent = ok ? '已连接' : '离线模式';
    els.connectionStatus.className = ok ? 'badge badge-ok' : 'badge badge-error';
  }

  // ─── Knowledge Base Operations ─────────────────────

  /** Load and render KB list from backend */
  async function loadKBList() {
    try {
      const result = await Bridge.kb.list();
      state.kbList = result.items || [];
      renderKBList();

      if (state.activeKbId && !state.kbList.find(k => k.id === state.activeKbId)) {
        state.activeKbId = null;
        state.activeKbName = '';
      }
    } catch (e) {
      console.error('[App] Failed to load KB list:', e);
      setStatus('加载知识库列表失败');
    }
  }

  /** Render sidebar KB list */
  function renderKBList() {
    if (!els.kbList) return;

    if (state.kbList.length === 0) {
      els.kbList.innerHTML = '<li class="empty-hint">暂无知识库，点击右上角 "新建 KB"</li>';
      return;
    }

    els.kbList.innerHTML = state.kbList.map(kb => `
      <li class="${kb.id === state.activeKbId ? 'active' : ''}"
          data-kb-id="${kb.id}">
        <span class="kb-icon">${kb.icon || '📚'}</span>
        <span class="kb-name">${escHtml(kb.name)}</span>
        <span class="kb-count">${kb.doc_count || 0}</span>
      </li>
    `).join('');
  }

  /** Create new KB */
  async function handleCreateKB(e) {
    e.preventDefault();

    const form = e.target;
    const data = {
      name:        form.name.value.trim(),
      description: form.description.value.trim(),
      icon:        form.icon.value,
      path:        form.path.value.trim()
    };

    if (!data.name || !data.path) {
      alert('名称和存储路径不能为空');
      return;
    }

    setStatus('创建知识库中...');
    closeModal();

    try {
      const result = await Bridge.kb.create(data);

      if (result.success) {
        setStatus('知识库创建成功: ' + data.name);
        // Auto-open the newly created KB
        await openKB(result.kb_id);
        await loadKBList(); // refresh list
      } else {
        setStatus('创建失败: ' + (result.message || '未知错误'));
        alert('创建失败: ' + (result.message || '未知错误'));
      }
    } catch (err) {
      setStatus('创建失败: ' + err.message);
      alert('错误: ' + err.message);
    }
  }

  /** Open / select a KB */
  async function openKB(kbId) {
    try {
      const result = await Bridge.kb.open(kbId);
      if (result.success) {
        state.activeKbId = kbId;
        state.activeKbName = result.name || '';
        els.docCount.textContent = result.doc_count || 0;
        renderKBList();
        setStatus('已打开: ' + state.activeKbName);

        // Clear right panel
        clearRightPanel();
      }
    } catch (e) {
      console.error('[App] Open KB error:', e);
    }
  }

  /** Delete a KB with confirmation */
  async function deleteKB(kbId, name) {
    if (!confirm(`确定删除知识库「${name}」吗？此操作不可恢复。`)) return;

    setStatus('删除中...');
    try {
      await Bridge.kb.delete(kbId, true); // hard delete for M1
      if (state.activeKbId === kbId) {
        state.activeKbId = null;
        state.activeKbName = '';
        els.docCount.textContent = '0';
        clearRightPanel();
      }
      await loadKBList();
      setStatus('已删除: ' + name);
    } catch (e) {
      setStatus('删除失败: ' + e.message);
      alert('删除失败: ' + e.message);
    }
  }

  // ─── UI Helpers ────────────────────────────────────

  function showCreateModal() {
    if (els.modalCreateKb) els.modalCreateKb.classList.remove('hidden');
    els.formCreateKb?.name?.focus();
  }

  function closeModal() {
    if (els.modalCreateKb) els.modalCreateKb.classList.add('hidden');
    els.formCreateKb?.reset();
  }

  function clearRightPanel() {
    const preview = $('#panelPreview');
    if (preview) preview.innerHTML = '<div class="empty-state"><p>📄</p><p>选择一篇文档以预览</p></div>';
  }

  function setStatus(text) {
    if (els.statusText) els.statusText.textContent = text;
  }

  function escHtml(str) {
    const div = document.createElement('div');
    div.textContent = str;
    return div.innerHTML;
  }

  // ─── Event Bindings ────────────────────────────────
  function bindEvents() {
    // Toolbar buttons
    els.btnNewKB?.addEventListener('click', showCreateModal);
    els.btnCancelKb?.addEventListener('click', closeModal);

    // Form submit
    els.formCreateKb?.addEventListener('submit', handleCreateKB);

    // Click outside modal to close
    els.modalCreateKb?.addEventListener('click', (e) => {
      if (e.target === els.modalCreateKb) closeModal();
    });

    // KB list clicks (delegated)
    els.kbList?.addEventListener('click', async (e) => {
      const li = e.target.closest('li[data-kb-id]');
      if (!li) return;
      await openKB(li.dataset.kbId);
    });

    // Panel tabs
    $$('.panel-tab').forEach(tab => {
      tab.addEventListener('click', () => {
        const panel = tab.dataset.panel;
        if (!panel) return;

        state.currentPanel = panel;
        $$('.panel-tab').forEach(t => t.classList.remove('active'));
        $$('.panel-content').forEach(c => c.classList.add('hidden'));
        tab.classList.add('active');
        $(`#panel${panel.charAt(0).toUpperCase()+panel.slice(1)}`)?.classList.remove('hidden');
      });
    });

    // View mode tabs
    $$('.view-tabs .tab').forEach(tab => {
      tab.addEventListener('click', () => {
        state.currentView = tab.dataset.mode || 'list';
        $$('.view-tabs .tab').forEach(t => t.classList.remove('active'));
        tab.classList.add('active');
      });
    });

    // Global search shortcut Ctrl+K
    document.addEventListener('keydown', (e) => {
      if ((e.ctrlKey || e.metaKey) && e.key === 'k') {
        e.preventDefault();
        els.globalSearch?.focus();
        els.globalSearch?.select();
      }
      if (e.key === 'Escape') {
        closeModal();
      }
    });

    // Quick nav
    $$('.quick-nav a').forEach(link => {
      link.addEventListener('click', (e) => {
        e.preventDefault();
        setStatus('视图: ' + link.textContent.trim());
      });
    });
  }

  // ─── Start ─────────────────────────────────────────
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }

})();
