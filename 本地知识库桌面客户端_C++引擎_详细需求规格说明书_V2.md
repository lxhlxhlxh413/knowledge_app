# 本地知识库桌面客户端

## 需求规格说明书（详细版）

**技术方案：C++ 引擎层 + WebView 渲染层（非Qt架构）**  
**版本：V2.0 | 日期：2026-04-28 | 状态：详细需求版**

---

# 1. 引言

## 1.1 项目概述

"本地知识库桌面客户端"是一款面向个人用户和团队的本地化知识管理工具，采用 **C++** 作为核心引擎语言，系统 **WebView** 作为渲染层，实现数据完全存储于本地、AI 能力基于本地推理的隐私优先型知识管理系统。

**本方案不使用 Qt 框架。**

GUI 层采用操作系统原生 WebView：
- **Windows**: WebView2 (Edge Chromium)
- **macOS**: WKWebView
- **Linux**: WebKitGTK

前端使用 HTML+CSS+JavaScript 实现界面交互；后端核心引擎全部由 C++ 编写，通过 IPC 或内嵌模式与前端通信。

### 架构优势

| 优势 | 说明 |
|------|------|
| UI 开发效率高 | 利用成熟前端生态：Markdown 编辑器(Tiptap)、图表库(D3.js)、图谱可视化(Cytoscape.js) |
| C++ 性能极致 | 引擎层专注数据处理、索引构建、AI 推理等计算密集任务 |
| 前后端解耦 | 各自独立迭代，降低耦合风险 |
| 部署简单 | 仅需分发一个可执行文件 + 资源包，无需 Qt 运行时 |

## 1.2 目标读者

- 产品经理 — 确认功能范围与优先级
- 系统架构师 — 设计技术方案与模块划分
- C++ 开发工程师 — 实现后端引擎各模块
- 前端开发工程师 — 实现 WebView 层交互界面
- 测试工程师 — 制定测试用例与验收标准
- 项目经理 — 规划里程碑与资源分配

---

# 2. 系统架构设计

## 2.1 整体架构概览

系统采用 **"前后端分离的嵌入式架构"**，分为两层：

```
┌─────────────────────────────────────────────────────────────┐
│                        渲染层 (Frontend)                     │
│  ┌──────────────────┐  ┌──────────────────┐                 │
│  │  WebView2(Win)   │  │ WKWebView(Mac)   │  WebKitGTK(Linux)│
│  │  + HTML/TS/CSS   │  │  + HTML/TS/CSS   │  + HTML/TS/CSS    │
│  └────────┬─────────┘  └────────┬─────────┘                  │
│           │ postMessage / CDP / webkit API                   │
│           └────────────────┬────────────────────────────────┘ │
│                            ▲                                 │
└────────────────────────────│---------------------------------┘
                             │ Bridge (IPC / In-process)
                             ▼
┌─────────────────────────────────────────────────────────────┐
│                      引擎层 (Backend - C++)                   │
│                                                             │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐   │
│  │ Storage  │  │ Indexer  │  │  Parser  │  │  Search  │   │
│  │ (SQLite) │  │(FTS5+    │  │(PDF/MD/  │  │(Keyword  │   │
│  │          │  │ Faiss)   │  │ Office)  │  │+Semantic│   │
│  └──────────┘  └──────────┘  └──────────┘  └────┬─────┘   │
│                                             │              │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐     │              │
│  │ AIEngine │  │FileSystem│  │ Security │     │              │
│  │(llama.cpp│  │(Monitor/ │  │(AES-256  │     │              │
│  │ +ONNX RT)│  │ Backup)  │  │ Encrypt) │     │              │
│  └──────────┘  └──────────┘  └──────────┘     │              │
│                                    ┌──────────┴──────┐       │
│                                    │     Bridge      │       │
│                                    │ (JsBridge/API)  │       │
│                                    └─────────────────┘       │
└─────────────────────────────────────────────────────────────┘
```

## 2.2 进程模型

| 维度 | 单进程内嵌模式 | 双进程 IPC 模式 |
|------|---------------|----------------|
| **通信方式** | 函数调用（C++ 直接调用 JS 绑定） | Named Pipe / WebSocket / HTTP |
| **性能** | 零拷贝、最低延迟 | 有序列化开销，但引擎崩溃不影响 UI |
| **稳定性** | 引擎崩溃导致整体退出 | 隔离性好，引擎崩溃可重启 |
| **复杂度** | 中等（需管理线程安全） | 较高（需定义 IPC 协议） |
| **推荐阶段** | MVP ~ M3 | M4 正式发布 |

> **建议**：MVP 阶段采用单进程快速迭代；M4 重构为双进程保障稳定性。

## 2.3 引擎层模块划分

| 模块 | 核心类 | 职责 |
|------|--------|------|
| **Storage** | `KnowledgeDB`, `DocumentDAO`, `FolderDAO`, `TagDAO` | SQLite 数据库操作封装，CRUD 接口 |
| **Indexer** | `FTSIndexer`, `VectorIndexer`, `Chunker` | 全文索引(FTS5)、向量索引(Faiss/hnswlib)、文本分块 |
| **Parser** | `DocumentParser`, `PdfParser`, `MdParser`, `OfficeParser` | 多格式文件内容提取与结构化解析 |
| **Search** | `SearchEngine`, `HybridRanker`, `QueryParser` | 关键词搜索、语义搜索、混合排序 |
| **AIEngine** | `LLMService`, `EmbeddingService`, `RAGPipeline` | LLM 推理、嵌入生成、RAG 流水线 |
| **FileSystem** | `FileWatcher`, `FileManager`, `BackupManager` | 文件监控、导入导出、备份还原、加密 |
| **Bridge** | `JsBridge` / `IPCHandler` | 暴露给前端的 API 绑定层 |

---

# 3. 详细功能需求

## 3.1 [F01] 知识库管理

### F01-01 创建知识库

**功能描述**：用户创建一个逻辑知识容器，物理上对应一个独立目录。

**目录结构**：
```
{storage_path}/
├── data.kdb        # SQLite 主数据库
├── files/           # 原始文件存储
├── vectors/         # Faiss 向量索引文件
├── models/          # AI 模型缓存（可选）
└── backups/         # 备份文件
```

**输入项校验**：

| 字段 | 类型 | 校验规则 | 默认值/示例 |
|------|------|---------|-----------|
| 名称 | string | 必填，1-50 字符，不允许 `/\\:*?"<>|` | "我的研究资料" |
| 描述 | string(可选) | 最长 500 字符 | "关于 ML 论文的整理" |
| 图标 | emoji/内置 ID | 从预设列表选择 | 📚 |
| 存储路径 | filesystem path | 必须为空目录或不存在（自动创建），需读写权限 | `C:\Users\xxx\Knowledge\research` |

**处理流程（伪代码）**：

```cpp
// 前端触发
Bridge.receive("kb:create", {name, desc, icon, path})

// 引擎侧处理流程:
//  Step 1: 校验路径合法性与权限
validatePath(path);  // 抛出异常: 无权限/非空/不合法

//  Step 2: 创建目录结构
createDirectory(path);
createSubdirs({path}/files, {path}/vectors, ...);

//  Step 3: 初始化 SQLite 数据库
Database db;
db.open({path}/data.kdb);
db.execute(SQL_SCHEMA);  // 建表语句

//  Step 4: 插入 knowledge_base 记录
string kbId = generateUUID();
db.insert("knowledge_bases", {
    id: kbId,
    name: name,
    description: desc,
    icon: icon,
    storage_path: path,
    created_at: now()
});

// Step 5: 返回结果
return {success: true, kb_id: kbId};

// 前端响应: 更新侧边栏 → 切换到新知识库视图
```

**异常处理**：

| 异常场景 | 处理方式 |
|---------|---------|
| 路径无写权限 | 提示「没有该目录的写入权限」，引导更换路径 |
| 目录非空 | 提示「目录不为空，请选择空目录」 |
| 同名 KB 已存在 | 提示用户重命名 |

### F01-02 打开与切换知识库

```cpp
Bridge.receive("kb:open", {kb_id})
→ 查找 kb_id 对应数据路径
→ 打开/切换 SQLite 连接至 data.kdb
→ 加载向量索引（如存在）
→ 返回元信息: {doc_count, tag_count, last_update_time}
→ 前端刷新文档列表 + 更新标题栏
```

### F01-03 知识库设置与删除

- **设置项**：修改名称/描述/图标、配置默认嵌入模型、配置索引策略(实时/手动)、设置备份计划、启用 AES-256 加密(需设密码)
- **删除**：二次确认弹窗 → 可选「移入回收站保留 30 天」或「永久删除释放磁盘空间」

---

## 3.2 [F02] 文档导入与管理

### F02-01 多格式文件导入

支持将多种格式的外部文件导入到当前知识库中，同时进行内容解析、元数据提取、建立索引。这是系统的**核心入口功能**。

#### 支持格式矩阵

| 格式类别 | 扩展名 | 解析引擎 | 提取内容 |
|---------|--------|---------|---------|
| **纯文本** | .txt, .md, .rst, .org, .csv, .adoc | 直接读取 UTF-8 | 全文文本 |
| **PDF** | .pdf | MuPDF (libmupdf) | 每页文本 + 元数据(页数/作者/标题) |
| **Word** | .docx | PODOFO/OOXML 解析 ZIP 内 XML | 正文文本 + 样式层级 |
| **Excel** | .xlsx | OpenXLSX/OpenCSV | Sheet 数据转为表格文本 |
| **PPT** | .pptx | OOXML 解析 slide XML | 每页文本框内容拼接 |
| **网页** | .html, URL 粘贴 | HTML 清洗(Gumbo-parser) | 正文文本 + 标题 |
| **代码** | 50+ 语言源码文件 | 读取源码 + 提取注释 | 源码文本 + 语言类型标注 |
| **图片/扫描件** | .png, .jpg, .tiff | Tesseract OCR (可选) | OCR 识别出的文字文本 |

#### 四种导入方式

```
(A) 拖拽导入: 文件拖入窗口放置区 → ondrop → FileList → Bridge('doc:import', files)

(B) 文件对话框: 点击「导入」→ 系统选择器 → 选定后传入引擎

(C) 粘贴导入: Ctrl+V 粘贴剪贴板(文本/图片/URL) → 自动识别类型创建文档

(D) 监控文件夹: 配置监控路径 → FileSystemWatcher 检测新文件 → 自动触发导入
```

#### 导入完整流程图

```
  用户操作            文件暂存           内容解析           数据入库+索引
  ┌──────┐           ┌────────┐         ┌────────┐         ┌────────┐
  │前端  │  ───────▶  │复制到   │ ──────▶ │按格式  │ ──────▶ │写入DB  │
  │触发  │           │files/  │         │路由解析│         │建立索引│
  └──────┘           └────────┘         └────────┘         └───┬────┘
                                                           │
                                              ┌──────────────┘
                                              ▼
                                   ┌──────────────────────┐
                                   │ 返回 doc_id          │
                                   │ 通知前端刷新列表      │
                                   └──────────────────────┘
```

#### importDocument() 核心伪代码

```cpp
Result DocumentManager::importDocument(KnowledgeBase* kb, const FilePath& srcPath)
{
    // ═══ Step 1: 复制原始文件到知识库 files/ 目录 ═══
    auto destPath = kb->storagePath() / "files" / (generateUUID() + srcPath.extension());
    fileCopy(srcPath, destPath);

    // ═══ Step 2: 根据扩展名路由到对应解析器 ═══
    string ext = srcPath.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    auto parser = ParserFactory::create(ext);
    ParseResult parsed = parser->parse(destPath);

    // parsed.content   = 提取出的纯文本
    // parsed.metadata = 结构化元数据 map<string,string>

    // ═══ Step 3: 内容哈希去重检测 ═══
    string contentHash = sha256(parsed.content);
    if (auto existing = db->findByHash(contentHash)) {
        return Result::duplicate(existing->id);
    }

    // ═══ Step 4: 写入 SQLite 数据库 ═══
    Document doc;
    doc.id         = generateUUID();
    doc.kbId       = kb->id();
    doc.title      = extractTitle(parsed).value_or(srcPath.filename().string());
    doc.fileType   = ext;
    doc.filePath   = destPath.string();
    doc.fileSize   = fileSize(destPath);
    doc.contentHash= contentHash;
    doc.rawContent = parsed.content;   // 全文存入 DB
    doc.metadata   = jsonSerialize(parsed.metadata);
    doc.createdAt = doc.updatedAt = currentTime();
    
    db->documents().insert(doc);

    // ═══ Step 5: 异步建立索引（不阻塞返回）═══
    threadPool->enqueue([this, doc]() {
        ftsIndexer_->indexDocument(doc);        // 全文索引 (FTS5)
        vectorIndexer_->embedAndIndex(doc);    // 向量索引 (Faiss)
    });

    return Result::success(doc.id);
}
```

### F02-02 文档预览与编辑

| 文件类型 | 渲染方式 | 能力说明 |
|---------|---------|---------|
| **Markdown(.md)** | Tiptap / CodeMirror 富文本编辑器 | 所见即所得 + 源码模式切换，GFM 语法、KaTeX 数学公式、Mermaid 图 |
| **PDF** | pdf.js (WebView 内嵌) | 翻页/缩放/高亮标注/文字选择/书签，只读预览 |
| **Office(.docx/.xlsx/.pptx)** | 转 HTML 后 WebView 渲染 | 只读预览，显示格式化内容 |
| **代码文件** | CodeMirror 只读 + 语法高亮 | 50+ 语言、行号、代码折叠 |
| **纯文本(.txt)** | CodeMirror 纯文本模式 | 可直接编辑，保存写回 |
| **图片** | `<img>` 标签渲染 | 缩放/旋转/原图查看 |

**自动保存机制**：

```
用户编辑输入
    ↓ debounce 200ms 无操作
    ↓
Bridge('doc:save', {doc_id, content})
    ↓
引擎处理:
    ① 更新 documents 表 raw_content, updated_at
    ② 写入 document_versions 版本快照表
    ③ 异步标记 FTS 索引 + 向量索引为 dirty（后续批量重建）
    ④ 返回 {success, version_number}
```

**版本历史策略**：最近 20 个版本保留完整内容；更早版本仅存储 diff 增量。

### F02-03 文档属性与元数据

| 属性 | 来源 | 说明 |
|------|------|------|
| title | 自动(文件名) + 手动编辑 | 文档标题 |
| file_type | 自动 | 扩展名标识 (.md/.pdf/.docx...) |
| file_size | 自动 | 字节大小 |
| created_at / updated_at | 自动 | 时间戳 |
| author | 手动 / PDF 元数据提取 | 文档作者 |
| keywords | 手动 / AI 建议 | 逗号分隔关键词 |
| summary | 手动 / AI 自动生成 | 内容摘要(≤500字) |
| custom_fields | 模板 + 手填写 | JSON 键值对（文献模板含 DOI/ISBN 等） |
| content_hash (SHA-256) | 自动计算 | 内容指纹，用于去重和完整性校验 |

---

## 3.3 [F03] 智能搜索与检索

### F03-01 全文搜索 (FTS5)

基于 SQLite FTS5 的关键词检索，支持中文分词、布尔查询、模糊匹配、结果高亮。

**FTS 索引构建**：
```cpp
void FTSIndexer::indexDocument(const Document& doc) {
    db->exec(
        "INSERT INTO fts_docs(rowid, kb_id, title, content, file_type) "
        "VALUES(?, ?, ?, ?, ?)",
        doc.id, doc.kbId, doc.title, doc.rawContent, doc.fileType
    );
}
```

**搜索核心伪代码**：
```cpp
SearchResult SearchEngine::keywordSearch(const string& query, SearchOptions& opts)
{
    // 1. 解析查询（布尔 AND/OR/NOT, 引号精确匹配）
    QueryAST ast = QueryParser::parse(query);
    string ftsQuery = ast.toFTS5Syntax();

    // 2. FTS5 查询（BM25 排序）
    string sql =
        "SELECT rowid, rank, "
        "  highlight(fts_docs, 2, '<mark>', '</mark>', '...', 20) AS snippet "
        "FROM fts_docs "
        "WHERE fts_docs MATCH ? AND kb_id = ? "
        "ORDER BY rank LIMIT ? OFFSET ?";

    auto rows = db->query(sql, ftsQuery, currentKbId, opts.limit, opts.offset);

    // 3. 组装结果（含高亮片段）
    SearchResult result;
    for (auto& row : rows) {
        result.hits.emplace_back(
            row["rowid"],           // doc_id
            stod(row["rank"]),      // BM25 分数
            row["snippet"]          // 高亮片段
        );
    }
    return result;
}
```
> ⏱ 性能目标：**10 万篇文档 < 500ms**

### F03-02 语义搜索（向量检索）

**原理流程**：

```
文档分 chunk → ONNX 嵌入模型(bge-m3)向量化 → Faiss/HNSW 索引存储
                                                    ↓
用户自然语言查询 → 同一向量化模型编码 → Faiss ANN Top-K 召回 → 按文档聚合去重
```

**语义搜索伪代码**：
```cpp
SemanticResult SearchEngine::semanticSearch(const string& query, int topK)
{
    // 1. 查询向量化
    vector<float> queryVec = embeddingService_->encode(query);  // dim=1024

    // 2. Faiss ANN 搜索（多召回 3×Top-K，后续精排）
    long* indices   = new long[topK * 3];
    float* distances = new float[topK * 3];
    faissIndex_->search(1, queryVec.data(), topK * 3, distances, indices);

    // 3. 按 document_id 聚合，取最高相似度
    map<string /*docId*/, float> docScores;

    for (int i = 0; i < topK * 3; ++i) {
        auto chunk = chunkStore_->getByIndex(indices[i]);
        float similarity = 1.0f / (1.0f + distances[i]);  // [0,1]
        if (similarity > docScores[chunk.docId])
            docScores[chunk.docId] = similarity;
    }

    delete[] indices;
    delete[] distances;

    return SemanticResult(topKByValue(docScores, topK));
}
```

### F03-03 混合搜索 (Hybrid Search)

融合 BM25 关键词得分和向量语义相似度：

```
final_score = α × normalize(bm25_score) + (1-α) × normalize(vector_similarity)

  α 默认值 = 0.4（略微偏向语义相关性）
  用户可在设置面板调节 α ∈ [0, 1]
  normalize() 采用 Min-Max 归一化映射到 [0, 1]
```

---

## 3.4 [F04] AI 对话与智能问答

### F04-01 RAG 智能问答

基于 **检索增强生成(Retrieval-Augmented Generation)** 技术：先从知识库检索相关片段作为上下文(context)，注入 LLM prompt 中生成有据可查的回答。

**RAG Pipeline 完整流程**：

```
                    ┌──────────────────────────────────────────┐
  用户问题 ────────▶│              查询改写 / 意图理解          │
                    └──────────────┬───────────────────────┘
                                   │
                    ┌──────────────▼───────────────────────┐
                    │         检索器 (混合搜索)             │
                    │  FTS5(BM25) + Faiss(Semantic)        │
                    │  召回 Top-10 chunks                │
                    └──────────────┬───────────────────────┘
                                   │
                    ┌──────────────▼───────────────────────┐
                    │         上下文组装                   │
                    │  将检索到的 chunk 注入 Prompt 模板     │
                    └──────────────┬───────────────────────┘
                                   │
                    ┌──────────────▼───────────────────────┐
                    │      LLM 推理引擎 (llama.cpp)         │
                    │      本地大语言模型生成答案             │
                    └──────────────┬───────────────────────┘
                                   │
                                   ▼
                    ┌───────────────────────────────────────┐
                    │      流式输出 + 来源引用标注           │
                    │      打字机效果 + 可点击引用链接        │
                    └───────────────────────────────────────┘
```

**RAG Prompt 模板**：
```cpp
string buildRAGPrompt(const string& contextChunks, const string& userQuery)
{
    return R"(你是一个专业的知识助手。
请根据以下参考资料回答用户的问题。
如果参考资料中没有相关信息，请明确说明不要编造。

【参考资料]
{context_chunks}   ← 动态填入检索到的文档片段，每段标注来源文档

【用户问题】
{user_query}

请给出清晰、有条理的回答，并注明信息来源。)";
}
```

**流式输出机制**：

```
llama.cpp token 回调
    ↓
收集每个 token
    ↓
Bridge.postMessage({type:"token", content: piece})  ←── 推送到前端
    ↓
前端逐字追加到对话气泡（打字机效果）
    ↓
检测到 [SOURCE:doc_id] 标记 → 渲染为可点击的蓝色来源链接
```

### F04-02 本地 LLM 集成 (llama.cpp)

集成 **llama.cpp** 作为 GGUF 格式开源模型的推理引擎。

**模型管理能力**：

| 功能 | 说明 |
|------|------|
| **模型下载** | 内置 HuggingFace 模型商店，HTTP 多线程下载 + 断点续传 + 进度回调 |
| **模型列表** | 扫描 models/ 目录，解析 GGUF 头信息（层数/维度/GQA 参数） |
| **加载/卸载** | 切换活跃模型时释放旧模型显存/内存 (`llama_free`) |
| **参数调节** | temperature / top_p / max_tokens / context_window |
| **硬件加速** | CUDA(NVIDIA) > Metal(Apple Silicon) > Vulkan > CPU(CPPBLAS/CLBLAST) |

**llama.cpp 流式聊天推理循环（核心伪代码）**：

```cpp
void LLMService::chatStream(
    const ChatMessages& messages,           // 对话历史
    std::function<void(std::string)> onToken, // 每个 token 的回调
    std::function<void()> onComplete)          // 完成时的回调
{
    // ═══ 1. 将对话历史编码为模型所需格式 ═══
    std::vector<int> tokens = tokenizer_->applyChatTemplate(messages);

    // ═══ 2. 批量评估 prompt tokens（只做一次）═══
    llama_eval(ctx_, tokens.data(), tokens.size(), 0, nThreads_);

    // ═══ 3. 自回归生成循环（逐 token 输出）═══
    int nPredicted = 0;
    while (nPredicted < maxTokens_) {
        // 采样下一个 token（greedy 或 nucleus sampling）
        int nextToken = llama_sample_token_greedy(ctx_);
        // 也可用: llama_sample_top_p / llama_sample_temperature

        // EOS 检测
        if (nextToken == llama_token_eos(model_))
            break;

        // 将新 token 追加到上下文并继续推理
        llama_eval(ctx_, &nextToken, 1, nPredicted + nPrompt_, nThreads_);

        // 解码为文本并通过回调推送
        std::string piece = tokenizer_->decode(nextToken);
        onToken(piece);  // → Bridge → 前端打字机效果

        nPredicted++;
    }

    onComplete();
}
```

### F04-03 AI 辅助功能

| 功能 | 说明 | 触发方式 |
|------|------|---------|
| **智能摘要** | 一句话概括 / 段落摘要 / 要点列表 | 选中文档 → 点击「AI 摘要」 |
| **关键信息提取** | 抽取实体(人名/地名/组织/日期)/关键结论/行动项 | JSON 结构化输出 |
| **智能标签建议** | 基于 embedding 聚类推荐最相关的 5 个标签 | 分析文档内容后一键采纳 |
| **文档关联发现** | 「与此文档相关的其他内容」 | 向量相似度 Top-10 推荐 |
| **写作辅助** | 续写 / 润色 / 翻译(中英互译) | 编辑器内选中文字右键操作 |

---

## 3.5 [F05] 组织与导航

### F05-01 文件夹层级管理

多层树形文件夹结构（adjacency list 自引用）：

```sql
CREATE TABLE folders (
    id          TEXT PRIMARY KEY,   -- UUID
    kb_id       TEXT NOT NULL REFERENCES knowledge_bases(id),
    parent_id   TEXT REFERENCES folders(id),  -- NULL 表示顶级
    name        TEXT NOT NULL,
    sort_order  INTEGER DEFAULT 0,
    created_at  TEXT DEFAULT (datetime('now'))
);
```

前端左侧边栏以 TreeView 展示；支持拖拽移动；面包屑导航。

### F05-02 标签系统

扁平化分类体系，一篇文档归属多个标签（M:N 多对多关系）：

```sql
-- 标签定义
CREATE TABLE tags (
    id       TEXT PRIMARY KEY,
    kb_id    TEXT NOT NULL,
    name     TEXT NOT NULL,
    color    TEXT DEFAULT '#808080',
    group_name TEXT,               -- 命名空间/分组
    created_at TEXT DEFAULT (datetime('now'))
);

-- 文档-标签关联（中间表）
CREATE TABLE document_tags (
    doc_id  TEXT NOT NULL REFERENCES documents(id),
    tag_id  TEXT NOT NULL REFERENCES tags(id),
    PRIMARY KEY (doc_id, tag_id)
);
```

支持：颜色标识、分组（命名空间）、嵌套父子标签、交集/并集筛选。

### F05-03 双向链接与知识图谱

Markdown 中使用 `[[文档标题]]` 语法创建内部链接：

```
工作流: 输入 [[ ]] → 前端实时补全候选 → 保存时引擎解析 → links 表记录 source→target
       → 反向链接面板: SELECT * FROM links WHERE target_doc_id = ?
```

**知识图谱可视化**：D3.js force-directed layout 绘制节点(文档)和连线(链接关系)。引擎一次性返回 JSON 图谱数据：

```json
{
  "nodes": [
    {"id":"d1","title":"深度学习综述","tags":["ML","论文"],"linkCount":5},
    {"id":"d2","title":"Transformer架构","tags":["ML"],"linkCount":3}
  ],
  "edges": [
    {"source":"d1","target":"d2","type":"cite"}
  ]
}
```

---

## 3.6 [F06] 系统功能

### F06-01 全局设置

| 类别 | 设置项 |
|------|--------|
| **外观** | 浅色主题 / 深色主题 / 跟随系统 |
| **语言** | 简体中文 / English |
| **存储** | 默认知识库存储路径 |
| **快捷键** | 导出/导入快捷键配置 (JSON) |
| **启动** | 开机自启 / 最小化托盘 / 恢复上次状态 |
| **编辑器** | 字体 / 字号 / Tab 宽度 / 行号 / 自动保存间隔 |
| **搜索** | 默认模式(关键词/语义/混合) / 结果数 / α 权重 |

### F06-02 数据安全与备份

| 功能 | 说明 |
|------|------|
| **自动备份** | 可配置定时(每天/每周)，后台执行 |
| **备份内容** | SQLite DB + 向量索引 + 配置（不含 files 大文件） |
| **增量备份** | 仅复制有变化的页面(利用 WAL 日志或 mtime 判断) |
| **手动备份** | 随时触发 → 生成带时间戳的 .zip |
| **还原** | 选择备份 → 校验完整性 → 替换数据 → 重启引擎 |
| **加密**(可选) | AES-256-GCM 全库加密；启动需输密码；锁定屏清除密钥 |
| **回收站** | 删除文件可恢复；30 天后自动清理 |

---

# 4. 非功能需求

## 4.1 性能指标

| 指标 | 目标值 | 测量条件 | 备注 |
|------|--------|---------|------|
| 应用冷启动 | **< 3 秒** | SSD，不含模型加载 | WebView 初始化为主瓶颈 |
| 全文搜索 (FTS) | **< 500ms** | 10 万文档 | FTS5 + BM25 原生高效 |
| 语义搜索 | **< 2 秒** | 10 万 chunks, CPU 推理 | 取决于 embedding 模型速度 |
| AI 问答首字 | **< 5 秒** | 7B 模型, CPU, context~4K | GPU 可降至 < 1s |
| 文档打开 | **< 1 秒** | 文本 < 1MB / PDF < 10MB | PDF 首次渲染较慢 |
| 内存占用(基础) | **< 200MB** | 空闲状态，不含模型 | 引擎 + WebView + 索引 |

## 4.2 安全性要求

- **数据本地原则**：所有数据默认存储在本地设备，未经用户许可不得外传
- **加密存储**：AES-256-GCM 全库加密，密码派生 PBKDF2(SHA-256, 100000 轮)
- **操作确认**：删除操作需二次确认；清空回收站需额外密码确认
- **会话安全**：可配置闲置超时自动锁定；锁定后需重新输入密码
- **日志脱敏**：运行日志不记录文档正文、密码、AI 对话内容
- **依赖审计**：第三方库固定版本哈希锁死，定期审计 CVE 漏洞

---

# 5. C++ 技术栈详细选型（非 Qt 方案）

## 5.1 技术栈全景

| 领域 | 选型 | 选型理由 |
|------|------|---------|
| **语言标准** | C++17 / 部分 C++20 | 主流编译器全覆盖；C++20 features 按需启用 |
| **GUI/渲染** | 系统 WebView2(Win) / WKWebView(Mac) / WebKitGTK(Linux) | 零依赖 Qt；OS 原生；前端生态自由发挥 |
| **WebView 桥接** | WebView2 C++ SDK / WKWebView ObjC++ bridge / WebKitGTK JSC | 各平台原生 postMessage 双向通信 |
| **构建系统** | CMake 3.20+ + vcpkg | IDE 无关(CLVS/Xcode/CLion)；vcpkg 二进制缓存加速 CI |
| **数据库** | SQLite3 amalgamation (C API) / sqlite-moderncpp (wrapper) | 单文件零依赖；amalgamation 直接嵌入项目 |
| **全文搜索** | SQLite FTS5 + jieba-cpp (中文分词) | FTS5 内置无额外进程；jieba 做 tokenize 预处理 |
| **向量检索** | hnswlib (纯 C++ 头文件库) / Faiss (Meta) | hnswlib 轻量易集成；Faiss 适合百万级大规模 |
| **嵌入模型推理** | ONNX Runtime C++ API | 跨平台统一 API；运行 bge-m3/m3e/text2vec ONNX 模型；支持 GPU |
| **LLM 推理** | llama.cpp (llama.h C API) | 社区最活跃 GGUF 推理引擎；CUDA/Metal/Vulkan/CPU |
| **PDF 解析** | MuPDF (libmupdf, C API) | 速度最快的开源 PDF 库 |
| **Office 文档** | minizip + rapidxml/tinyxml2 (.docx/.xlsx/.pptx) | OOXML 本质是 ZIP + XML |
| **Markdown** | cmark-gfm (GitHub C 库, CommonMark) | C 语言零依赖；输出 HTML 供 WebView |
| **HTML 清洗** | Gumbo-parser (Google) / libxml2 HTMLparser | 网页导入时去除标签/样式/脚本 |
| **OCR** | Tesseract C++ API / PaddleOCR C++ inference | Tesseract 成熟通用；PaddleOCR 中文精度更高 |
| **JSON** | nlohmann/json (header-only) / RapidJSON | 配置/元数据/IPC 序列化 |
| **HTTP** | libcurl (C) / cpp-httplib (header-only) | 模型下载(HuggingFace)、URL 抓取 |
| **日志** | spdlog (header-only, 异步) | C++ 事实标准；控制台+文件双输出 |
| **单元测试** | Google Test (gtest) + Google Mock (gmock) | 生态完善；IDE 集成好 |
| **线程池** | CTPL (lightweight) / BS::thread_pool (modern C++17) | 异步任务调度 |
| **加密** | OpenSSL EVP / Botan (modern C++) | AES-256-GCM / SHA-256 / PBKDF2 |

## 5.2 项目目录结构建议

```
knowledge-desktop/                 # 项目根目录
├── CMakeLists.txt                # 顶层 CMake 配置
├── vcpkg.json                    # 依赖声明
├── src/                          # C++ 引擎源码
│   ├── main.cpp                  # 入口(main函数，初始化 WebView)
│   ├── core/                     # 核心业务逻辑
│   │   ├── storage/              # 存储层 (SQLite DAO)
│   │   │   ├── database.h/cpp
│   │   │   ├── knowledge_dao.h/cpp
│   │   │   ├── document_dao.h/cpp
│   │   │   ├── folder_dao.h/cpp
│   │   │   ├── tag_dao.h/cpp
│   │   │   └── link_dao.h/cpp
│   │   ├── indexer/              # 索引引擎
│   │   │   ├── fts_indexer.h/cpp  # FTS5 全文索引
│   │   │   ├── vector_indexer.h/cpp  # Faiss/hnswlib 向量索引
│   │   │   └── chunker.h/cpp     # 文本分块策略
│   │   ├── parser/               # 文档解析器
│   │   │   ├── base_parser.h      # 解析器基类接口
│   │   │   ├── parser_factory.h/cpp
│   │   │   ├── md_parser.h/cpp   # Markdown
│   │   │   ├── pdf_parser.h/cpp  # PDF (MuPDF)
│   │   │   ├── office_parser.h/cpp # Office (OOXML)
│   │   │   ├── html_parser.h/cpp # HTML 清洗
│   │   │   └── code_parser.h/cpp # 代码文件
│   │   ├── search/               # 搜索引擎
│   │   │   ├── search_engine.h/cpp
│   │   │   ├── query_parser.h/cpp
│   │   │   └── hybrid_ranker.h/cpp
│   │   ├── ai/                    # AI 引擎
│   │   │   ├── llm_service.h/cpp  # LLM 推理 (llama.cpp)
│   │   │   ├── embedding_service.h/cpp  # ONNX 嵌入
│   │   │   └── rag_pipeline.h/cpp # RAG 流水线编排
│   │   ├── fs/                    # 文件系统
│   │   │   ├── file_watcher.h/cpp # 文件夹监控
│   │   │   ├── file_manager.h/cpp # 导入导出
│   │   │   └── backup_manager.h/cpp
│   │   └── security/             # 安全模块
│   │       └── encryptor.h/cpp    # AES-256 加解密
│   ├── bridge/                   # 前后端通信桥梁
│   │   ├── js_bridge.h/cpp        # 统一 Bridge 接口
│   │   ├── command_registry.h/cpp # 命令注册表 (字符串→处理函数)
│   │   └── platform/              # 平台特定实现
│   │       ├── win_webview2_bridge.h/cpp
│   │       ├── mac_wkwebview_bridge.mm
│   │       └── linux_webkitgtk_bridge.h/cpp
│   └── utils/                     # 工具类
│       ├── logger.h (spdlog wrapper)
│       ├── config.h/cpp            # 配置管理 (JSON)
│       ├── uuid_generator.h/cpp
│       └── hash_utils.h.cpp       # SHA-256 等
├── frontend/                     # 前端资源 (HTML/TS/CSS)
│   ├── index.html                 # 主入口 HTML
│   ├── package.json
│   ├── src/                       # 前端源码
│   │   ├── api/                  # Bridge API 封装
│   │   ├── components/           # UI 组件
│   │   ├── views/                # 页面视图
│   │   ├── stores/               # 状态管理
│   │   └── styles/               # 全局样式/主题
│   └── dist/                      # 构建产物 (嵌入 C++ 资源)
├── third_party/                  # vendored 头文件库
│   ├── sqlite3/                   # SQLite amalgamation
│   ├── llama.cpp/                 # llama.h / llama.cpp
│   ├── hnswlib/                   # hnswlib.h
│   ├── nlohmann/                 # json.hpp
│   ├── spdlog/                    # spdlog headers
│   └── cmark/                     # cmark-gfm headers
├── tests/                        # 单元测试 & 集成测试
├── resources/                    # 应用资源 (图标/默认配置等)
└── scripts/                      # 构建脚本 / CI 配置
```

---

# 6. 界面布局设计

## 6.1 三栏主布局

```
┌──────────────────────────────────────────────────────────────────┐
│  搜索框 ████████████ [新建KB] [导入] [设置] ⚙️              │
├────────────┬──────────────────────┬─────────────────────────────┤
│            │                      │                              │
│  左侧边栏  │    中间文档列表       │      右侧详情区           │
│  (240px)   │    (320px 可调宽)     │      (弹性空间)            │
│            │                      │                              │
│ [知识库树] │ [视图: 列表|网格|看板] │ [预览] [编辑] [AI对话] [图谱]│
│ ├─📚研究   │ [排序↓] [筛选⏷] [搜索🔍]│                              │
│ │  ├─论文  │ ┌──────────────────┐  │  ┌──────────────────────┐  │
│ │  └─笔记  │ │ 📄 深度学习综述   │  │  │ # 深度学习综述        │  │
│ ├─📚工作   │ │    标签: ML, 论文 │  │  │                      │  │
│ │  └─方案  │ │    2026-04-28     │  │  │ 本文综述了...        │  │
│ [标签面板]  │ └──────────────────┘  │  │  相关工作包括...      │  │
│ ├─ ML      │ ┌──────────────────┐  │  │                      │  │
│ ├─ NLP     │ │ 📄 Transformer  │  │  └──────────────────────┘  │
│ └─ CV      │ │    标签: ML, 架构 │  │                              │
│            │ └──────────────────┘  │  ┌──────────────────────┐  │
│ [快捷入口]  │ [◀ 1 2 3 ... 50 ▶]  │  │ 💬 AI 对话           │  │
│ ○ 最近     │ 共 50 件 | 12 标签   │  │ ┌──────────────────┐  │  │
│ ★ 收藏     │                      │  │ │ 请帮我总结这篇论  │  │  │
│ 🗑️ 回收站  │                      │  │ │ 文的核心贡献...   │  │  │
│ ⚙️ 设置    │                      │  │ └──────────────────┘  │  │
│            │                      │  │ [来源: d1][来源:d3]  │  │
└────────────┴──────────────────────┴─────────────────────────────┘
```

## 6.2 关键交互流程

- **全局搜索 (Command Palette)**：`Ctrl+K` → 居中弹出搜索框 → 即时搜索(防抖 200ms) → 下拉结果(键盘 ↑↓ 导航, Enter 打开) → `Escape` 关闭
- **拖拽导入**：文件拖入任意区域 → 高亮边框动画 → 松手后触发导入
- **AI 对话**：右侧面板输入框 → Enter 发送 → 打字机效果流式输出 → 来源链接可点击跳转原文档

---

# 7. 开发里程碑规划

| 阶段 | 里程碑 | 主要交付物 |
|------|--------|----------|
| **M1** | 骨架搭建 | CMake 工程 + WebView 窗口创建 + Bridge 通道基础 + SQLite 初始化 + 知识库 CRUD |
| **M2** | 文档核心 | 文件导入(MD/TXT/PDF) + 文档列表展示 + MD 编辑器(Tiptap) + PDF 预览(pdf.js) + 文件夹树 + FTS 全文搜索 |
| **M3** | 组织完善 | 标签系统 + 元数据面板 + 备份还原 + 版本历史 + 暗色主题 + 设置页面 |
| **M4** | AI 能力 | llama.cpp 集成(模型下载/加载/推理) + ONNX 嵌入模型 + Faiss/hnswlib 向量索引 + 语义搜索 + RAG 问答(流式输出) + AI 摘要/标签建议 |
| **M5** | 知识网络 | 双向链接 `[[ ]]` + 反向链接面板 + D3.js 知识图谱可视化 + 混合搜索 + OCR(可选) |
| **M6** | 打磨发布 | 性能优化 + AES-256 加密功能 + 多语言 UI | 安装包打包(NSIS/dmg/AppImage) + 用户手册 + 全面测试覆盖 |

---

# 附录

## A. Bridge IPC 通信协议一览

命令命名规范：**`模块:动作`**

| 命令 | 请求参数 | 返回数据 |
|------|---------|---------|
| `kb:create` | `{name, desc, icon, path}` | `{success, kb_id}` |
| `kb:list` | `{}` | `[{id, name, icon, doc_count, ...}]` |
| `kb:open` | `{kb_id}` | `{kb_info}` |
| `kb:delete` | `{kb_id}` | `{success}` |
| `doc:import` | `{file_paths[], folder_id?}` | `[{doc_id, title, status}]` |
| `doc:list` | `{folder_id?, tag_ids?, page, size, sort_by}` | `{total, items[]}` |
| `doc:get` | `{doc_id}` | `{doc 完整属性 + raw_content}` |
| `doc:save` | `{doc_id, content, metadata?}` | `{success, version_num}` |
| `doc:delete` | `{doc_id}` | `{success}` |
| `doc:preview` | `{doc_id}` | `{content_html, file_type}` |
| `search:keyword` | `{query, filters?, page, size}` | `{total, hits[], time_ms}` |
| `search:semantic` | `{query, top_k}` | `{results[]}` |
| `search:hybrid` | `{query, alpha, top_k}` | `{results[] 含三路得分}` |
| `ai:chat` | `{messages[], model_config?, stream:true}` | stream: `{type:'token'\|'done', ...}` |
| `ai:summarize` | `{doc_id, length}` | `{summary_text}` |
| `ai:tags-suggest` | `{doc_id, count:5}` | `[{tag_name, confidence}]` |
| `tag:*` | `(CRUD 标准参数)` | `(CRUD 标准返回)` |
| `folder:tree` | `{kb_id}` | `树形 JSON [{id,name,parent_id,children[]}]` |
| `graph:data` | `{kb_id, depth?:2}` | `{nodes[], edges[]}` |
| `backup:*` | `(备份操作参数)` | `(备份操作结果)` |
| `model:*` | `(模型管理参数)` | `(模型列表/进度/结果)` |

## B. 参考产品

| 产品 | 特点 | 差异化机会 |
|------|------|-----------|
| **Obsidian** | 本地优先 + 双向链接标杆 | AI 能力弱；无原生 RAG |
| **Notion** | All-in-One workspace | 云端依赖；离线受限 |
| **Anything LLM** | 本地 RAG 参考实现 | Electron 重量级；定制性有限 |
| **Logseq** | 大纲 + 知识图谱 | 无 AI 集成 |
| **本产品** | **C++ 引擎 + 本地 AI + 跨平台一致** | **性能 + 隐私 + 功能完整性** |

## C. 修订记录

| 版本 | 日期 | 作者 | 修订内容 |
|------|------|------|---------|
| V2.0 | 2026-04-28 | PM | 详细版：非Qt 架构(C++ 引擎+WebView)，含功能说明/流程伪代码/技术栈/API 协议 |
| V1.0 | 2026-04-28 | PM | 初版(Qt 6 方案，已废弃) |
