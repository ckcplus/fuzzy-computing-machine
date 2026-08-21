# 推送到 Gitee / GitHub 操作指南

## 步骤一：安装 Git

1. 下载 [Git for Windows](https://git-scm.com/download/win)
2. 双击安装，一路默认即可（Next → Install）
3. 安装完成后，打开 PowerShell 验证：
   ```bash
   git --version
   ```

## 步骤二：配置 Git 账号信息

```bash
git config --global user.name "你的用户名"
git config --global user.email "你的邮箱"
```

## 步骤三：在 Gitee / GitHub 上创建远程仓库

### Gitee（国内推荐）

1. 打开 [gitee.com](https://gitee.com)，注册/登录账号
2. 点击右上角「+」→ 「新建仓库」
3. 填写信息：
   - 仓库名称：`qt-ai-assistant`
   - 是否开源：公开 / 私有（自选）
   - **不要勾选**「使用 Readme 初始化仓库」、「添加 .gitignore」、「添加 LICENCE」
4. 点击「创建」，复制仓库地址（形如 `https://gitee.com/你的用户名/qt-ai-assistant.git`）

### GitHub

1. 打开 [github.com](https://github.com)，注册/登录账号
2. 点击右上角「+」→ 「New repository」
3. 填写信息：
   - Repository name: `qt-ai-assistant`
   - Public / Private（自选）
   - **不要勾选** "Add a README file"、"Add .gitignore"、"Choose a license"
4. 点击「Create repository」，复制仓库地址（形如 `https://github.com/你的用户名/qt-ai-assistant.git`）

## 步骤四：初始化本地仓库并推送

在项目根目录（`untitled1/`）下打开 PowerShell，依次执行：

```bash
# 1. 初始化 Git 仓库
git init

# 2. 添加所有文件（.gitignore 已配置好，会自动忽略 build 目录等）
git add .

# 3. 提交
git commit -m "Initial commit: Qt AI Assistant with LLM, VLM, RAG and Agent"

# 4. 关联远程仓库（把下面的地址替换成你自己的）
git remote add origin https://gitee.com/你的用户名/qt-ai-assistant.git

# 5. 推送到远程仓库
git push -u origin master
```

> 如果 Gitee/GitHub 要求登录验证，输入你的用户名和密码（或 Token）即可。

## 步骤五：后续更新代码

以后修改了代码，只需执行这三条命令即可同步到远程：

```bash
git add .
git commit -m "修改说明"
git push
```

## 推荐：使用 SSH 免密推送

每次 push 都输密码很麻烦，推荐配置 SSH Key：

### 1. 生成 SSH Key

```bash
ssh-keygen -t ed25519 -C "你的邮箱"
```

一路回车，默认保存在 `C:\Users\你的用户名\.ssh\id_ed25519.pub`

### 2. 添加到 Gitee / GitHub

- **Gitee**: 设置 → SSH 公钥 → 粘贴 `id_ed25519.pub` 内容
- **GitHub**: Settings → SSH and GPG keys → New SSH key → 粘贴

### 3. 修改远程地址为 SSH

```bash
git remote set-url origin git@gitee.com:你的用户名/qt-ai-assistant.git
```

之后 push 就不用输密码了。

## 常见问题

### Q: 提示 "fatal: remote origin already exists"

说明已经关联过远程仓库，先删掉再加：
```bash
git remote remove origin
git remote add origin 你的仓库地址
```

### Q: 提示 "src refspec master does not match any"

说明没有提交记录，先执行 `git add .` 和 `git commit -m "init"`

### Q: 提示 "error: failed to push some refs"

远程仓库有本地没有的提交（比如你在网页上创建了 README），先拉取：
```bash
git pull --rebase origin master
git push
```

### Q: Gitee 推送速度慢

Gitee 国内访问很快，GitHub 可能需要代理。也可以同时推送到两个平台：
```bash
git remote set-url --add origin https://github.com/你的用户名/qt-ai-assistant.git
git push
```
