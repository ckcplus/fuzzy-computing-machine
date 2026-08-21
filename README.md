# Qt AI 智能助手

基于 Qt 6 框架开发的桌面端多模态 AI 智能助手，综合运用大语言模型（LLM）、视觉语言模型（VLM）、检索增强生成（RAG）、AI Agent 工具调用等主流 AI 技术，实现文本对话、图像理解、知识库问答、多步推理任务自动化等智能交互功能。

## ✨ 功能特性

### 智能对话（LLM）
- 流式输出，打字机效果（自适应 UI 节流渲染）
- 多轮对话，上下文记忆（滑动窗口 + Token 裁剪）
- Markdown 渲染 + 代码高亮（C++/Python/JS/JSON）
- 对话历史持久化（SQLite）
- 多模型切换（Qwen2.5 / DeepSeek / Llama3 等）
- 顶部工具栏一键切换模型

### 图像理解（VLM）
- 拖拽 / 点击上传图片
- OCR 文字提取、物体检测、场景理解
- 基于图片的视觉问答
- Base64 编码传输，支持流式响应

### RAG 知识库
- 支持 TXT / Markdown / DOCX 文档导入
- 智能分块（512 token，重叠 50 token）
- 本地 Embedding 向量化（bge-small-zh）
- SQLite 向量存储 + 余弦相似度检索
- 知识库管理界面：文档列表、分块预览、进度条
- 拖拽导入文档

### AI Agent 工具调用
- 天气查询（模拟）
- 数学计算器
- 网络搜索
- Python 代码执行
- 知识库检索
- Function Calling 多轮自动推理
- 工具调用过程实时展示面板

## 🏗️ 架构设计

```
┌─────────────────────────────────────────────────┐
│                  UI 交互层                        │
│  对话界面 + 知识库管理 + 模型切换 + Agent 日志     │
├─────────────────────────────────────────────────┤
│                  AI 引擎层                        │
│  LLM 对话 | VLM 图像 | Embedding | Agent 路由    │
├─────────────────────────────────────────────────┤
│                  数据层                          │
│  SQLite 向量存储 | 对话历史 | 知识库文件          │
└─────────────────────────────────────────────────┘
```

## 📦 环境要求

| 依赖 | 版本 | 说明 |
|------|------|------|
| Qt | 6.5+ | Core / Widgets / Network / Sql |
| CMake | 3.16+ | 构建系统 |
| MSVC | 2019+ | C++ 编译器 |
| Ollama | 0.1+ | 本地模型服务 |

详细安装说明见 [docs/DEPENDENCIES.md](docs/DEPENDENCIES.md)

## 🚀 快速开始

### 1. 安装 Ollama 并下载模型

下载 [Ollama](https://ollama.com/) 并安装，然后拉取模型：

```bash
# 对话模型（必选）
ollama pull qwen2.5:1.5b

# 视觉模型（图像理解）
ollama pull qwen3-vl:4b

# Embedding 模型（RAG 知识库）
ollama pull bge-small-zh
```

或直接运行脚本：
```bash
scripts\download_models.bat
```

### 2. 编译

```bash
# 方式一：Qt Creator（推荐）
# 用 Qt Creator 打开 CMakeLists.txt，点击构建运行

# 方式二：命令行
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.5.3/msvc2019_64" -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### 3. 部署依赖 DLL

编译完成后，运行 windeployqt 将 Qt DLL 复制到 exe 目录：

```bash
D:\Qt\6.5.3\msvc2019_64\bin\windeployqt.exe --release untitled1.exe
```

### 4. 运行

双击 `untitled1.exe` 即可启动。确保 Ollama 服务正在运行。

## 🔑 API 密钥配置

本项目默认使用本地 Ollama，**无需任何 API 密钥**。

如需切换到云端 API（通义千问 / DeepSeek / OpenAI），请参考 [docs/API_KEYS.md](docs/API_KEYS.md) 配置密钥。

**安全提示：**
- 严禁将真实 API 密钥上传到 GitHub
- 使用 `.env.example` 作为模板，在本地创建 `.env` 文件
- `.gitignore` 已配置忽略 `.env`、`config.ini`、`data.db` 等敏感文件

## ⚙️ 配置说明

应用内「设置 → 首选项」可配置：

| 配置项 | 默认值 | 说明 |
|--------|-------|------|
| Ollama 地址 | `http://localhost:11434` | 本地服务地址 |
| 对话模型 | `qwen2.5:1.5b` | LLM 模型 |
| 视觉模型 | `qwen3-vl:4b` | VLM 模型 |
| Embedding 模型 | `bge-small-zh` | 向量化模型 |
| 系统提示词 | 你是一个智能AI助手… | 角色设定 |
| 上下文窗口 | 2048 | 历史 Token 上限 |
| RAG 知识库 | 关 | 对话时检索知识库 |
| AI Agent | 关 | 工具调用模式 |

顶部工具栏也可快速切换模型和开关 RAG / Agent。

## 📁 项目结构

```
untitled1/
├── CMakeLists.txt              # CMake 构建配置
├── main.cpp                    # 程序入口
├── README.md                   # 本文件
├── .gitignore                  # Git 忽略规则
├── .env.example                # API 密钥模板
├── scripts/
│   └── download_models.bat     # 模型下载脚本
├── docs/
│   ├── DEPENDENCIES.md         # 依赖安装说明
│   ├── API_KEYS.md             # API 密钥配置说明
│   └── GIT_GUIDE.md            # Git 推送指南
└── src/
    ├── stdext_compat.h         # MSVC 兼容补丁
    ├── ChatMessage.h           # 消息数据结构
    ├── ILLMProvider.h          # LLM 抽象接口
    ├── ITool.h                 # Agent 工具接口
    ├── OllamaProvider.h/cpp    # Ollama 流式对话
    ├── VisionEngine.h/cpp      # VLM 图像理解
    ├── EmbeddingService.h/cpp  # Embedding 向量化
    ├── Database.h/cpp          # SQLite 持久化
    ├── VectorStore.h/cpp       # 向量存储与检索
    ├── DocumentImporter.h/cpp  # 文档导入解析
    ├── TextChunker.h/cpp       # 文本分块
    ├── RagManager.h/cpp        # RAG 流程管理
    ├── ToolRegistry.h/cpp      # 工具注册表
    ├── AgentRouter.h/cpp       # Agent 路由引擎
    ├── Tools.h/cpp             # 工具实现
    ├── MarkdownRenderer.h/cpp  # Markdown 渲染
    ├── CodeHighlighter.h/cpp   # 代码高亮
    ├── MessageBubble.h/cpp     # 消息气泡
    ├── MessageInput.h/cpp      # 输入区
    ├── ChatWidget.h/cpp        # 对话界面
    ├── KnowledgeBaseWidget.h/cpp  # 知识库管理
    └── MainWindow.h/cpp        # 主窗口
```

## 🛠️ 扩展开发

### 添加新的 LLM 提供商

继承 `ILLMProvider`，实现 `chat()`、`abort()`、`setModel()` 等方法。

### 添加新的 Agent 工具

继承 `ITool`，实现 `name()`、`description()`、`parameters()`、`execute()`，在 `ToolRegistry::registerDefaultTools()` 中注册。

### 切换到云端 API

修改 `OllamaProvider` 的请求 URL 和认证头，对接 OpenAI 兼容格式。详见 [docs/API_KEYS.md](docs/API_KEYS.md)。

## 📄 许可证

MIT License
