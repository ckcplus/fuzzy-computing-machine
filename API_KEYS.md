# API 密钥配置说明

## 重要安全提示

**严禁将真实 API 密钥上传到 GitHub 仓库！**

本项目的 `.gitignore` 已配置忽略以下文件：
- `.env` — 本地环境变量（含真实密钥）
- `config.ini` — 应用配置文件（含真实密钥）
- `secrets.h` — 硬编码密钥头文件

请使用 `.env.example` 作为模板，在本地创建 `.env` 文件填入真实密钥。

---

## 1. 本地部署方案（Ollama）— 无需 API 密钥

本项目默认使用本地 Ollama 服务，**完全不需要任何 API 密钥**：

```
Ollama 地址: http://localhost:11434
```

所有模型在本地运行，数据不离开本机，适合隐私敏感场景和离线使用。

---

## 2. 云端 API 方案（可选）

如需切换到云端 API，需配置对应平台的 API 密钥。

### 通义千问（阿里云 DashScope）

1. 注册阿里云账号，开通 DashScope 服务
2. 获取 API Key：[DashScope 控制台](https://dashscope.console.aliyun.com/apiKey)
3. 本地配置：

```bash
# .env 文件（不要上传！）
DASHSCOPE_API_KEY=sk-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
DASHSCOPE_BASE_URL=https://dashscope.aliyuncs.com/compatible-mode/v1
```

### DeepSeek

1. 注册 DeepSeek 账号：[platform.deepseek.com](https://platform.deepseek.com/)
2. 创建 API Key
3. 本地配置：

```bash
# .env 文件（不要上传！）
DEEPSEEK_API_KEY=sk-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
DEEPSEEK_BASE_URL=https://api.deepseek.com/v1
```

### OpenAI / GPT-4o（图像理解）

1. 注册 OpenAI 账号：[platform.openai.com](https://platform.openai.com/)
2. 创建 API Key
3. 本地配置：

```bash
# .env 文件（不要上传！）
OPENAI_API_KEY=sk-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
OPENAI_BASE_URL=https://api.openai.com/v1
```

### Embedding API（云端向量化，可选）

如果不想本地部署 bge-small-zh 模型，可使用云端 Embedding API：

```bash
# .env 文件（不要上传！）
EMBEDDING_API_KEY=sk-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
EMBEDDING_BASE_URL=https://dashscope.aliyuncs.com/compatible-mode/v1
EMBEDDING_MODEL=text-embedding-v2
```

---

## 3. 配置文件格式

在应用「设置 → 首选项」中可直接填写 API 地址和模型名称，密钥通过环境变量传入。

### config.ini 示例（不要上传！）

```ini
[ollama]
url=http://localhost:11434
model=qwen2.5:1.5b

[vision]
model=qwen3-vl:4b

[embedding]
model=bge-small-zh

[cloud]
provider=ollama
# provider=dashscope
# provider=deepseek
# provider=openai

[rag]
enabled=false
chunk_size=512
chunk_overlap=50
top_k=3

[agent]
enabled=false
max_rounds=5
```

---

## 4. 切换云端 API 的代码修改

如需从本地 Ollama 切换到云端 API，修改 `OllamaProvider` 的请求地址和认证头即可：

```cpp
// 本地 Ollama（默认）
req.setUrl(QUrl("http://localhost:11434/api/chat"));

// 云端 API（OpenAI 兼容格式）
req.setUrl(QUrl("https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions"));
req.setRawHeader("Authorization", QString("Bearer %1").arg(apiKey).toUtf8());
```

`apiKey` 从环境变量读取：
```cpp
QString apiKey = qgetenv("DASHSCOPE_API_KEY");
```

---

## 5. 安全检查清单

上传代码到 GitHub 前，请确认：

- [ ] `.env` 文件在 `.gitignore` 中（已配置）
- [ ] `config.ini` 文件在 `.gitignore` 中（已配置）
- [ ] 没有在代码中硬编码任何 API Key
- [ ] 没有 `sk-` 开头的字符串出现在源码中
- [ ] `.env.example` 中只有占位符 `xxxxxxxx`，没有真实密钥
- [ ] `data.db` 数据库文件在 `.gitignore` 中（已配置）
