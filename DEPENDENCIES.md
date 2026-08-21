# 依赖安装说明

## 1. Qt 6 开发环境

### Windows

1. 下载 [Qt Online Installer](https://www.qt.io/download-qt-installer)
2. 注册 Qt 账号并登录（开源版免费）
3. 在安装向导中选择：
   - **Qt 6.5.3**（或更高版本）
     - MSVC 2019 64-bit
     - MinGW 11.2.0 64-bit（如果不用 MSVC）
     - Qt 5 Compatibility Module
   - **Developer and Designer Tools**
     - CMake
     - Ninja
     - Qt Creator

### Linux (Ubuntu)

```bash
sudo apt update
sudo apt install qt6-base-dev qt6-tools-dev cmake build-essential
```

## 2. 编译器

### 方式一：Visual Studio（推荐）

安装 [Visual Studio 2022](https://visualstudio.microsoft.com/) 社区版，勾选"使用 C++ 的桌面开发"工作负载。

### 方式二：MinGW

通过 Qt 安装器安装 MinGW 工具链即可。

## 3. CMake

- **Windows**: Qt 安装器自带，路径为 `Qt/Tools/CMake_64/bin/cmake.exe`
- **Linux**: `sudo apt install cmake`

## 4. Ollama

### Windows

1. 下载 [Ollama](https://ollama.com/download/windows) 安装程序
2. 双击安装，默认会在后台启动服务
3. 验证安装：打开 PowerShell 执行 `ollama --version`

### Linux

```bash
curl -fsSL https://ollama.com/install.sh | sh
```

### 验证服务

浏览器访问 `http://localhost:11434`，应显示 "Ollama is running"。

## 5. 模型下载

### 必选模型

```bash
# 对话模型（轻量，推荐入门）
ollama pull qwen2.5:1.5b

# 对话模型（高质量，需更大显存）
ollama pull qwen2.5:7b
```

### 可选模型

```bash
# 视觉模型（图像理解必需）
ollama pull qwen3-vl:4b

# Embedding 模型（RAG 知识库必需）
ollama pull bge-small-zh
```

### 显存需求参考

| 模型 | 量化等级 | 显存占用 | 推荐用途 |
|------|---------|---------|---------|
| qwen2.5:1.5b | Q4_K_M | ~1.2GB | 快速对话、低端 GPU/CPU |
| qwen2.5:7b | Q4_K_M | ~4.5GB | 高质量对话 |
| qwen3-vl:4b | Q4_K_M | ~3.5GB | 图像理解 |
| bge-small-zh | - | ~200MB | 文本向量化 |

## 6. Python（Agent 代码执行工具需要）

下载安装 [Python 3.10+](https://www.python.org/downloads/)，勾选 "Add Python to PATH"。

验证：
```bash
python --version
```

## 7. 常见问题

### Qt 编译时找不到 CMake

在 Qt Creator 中：工具 → 选项 → Kits → CMake，确保已检测到 CMake 可执行文件。

### Ollama 连接失败

- 确认 Ollama 服务正在运行
- 检查端口 11434 是否被占用
- 如果修改了端口，在应用设置中修改 Ollama 地址

### 模型下载慢

设置国内镜像：
```bash
# Windows PowerShell
$env:OLLAMA_HOST = "https://ollama.anhao.org"
ollama pull qwen2.5:1.5b
```

### 编译错误：stdext 相关

项目已包含 `stdext_compat.h` 兼容补丁，一般无需额外处理。如仍报错，请确保使用 MSVC 2019 或更高版本。
