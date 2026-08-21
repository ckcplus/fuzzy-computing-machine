@echo off
chcp 65001 >nul
echo ========================================
echo   Qt AI 助手 - 模型下载脚本
echo ========================================
echo.

where ollama >nul 2>nul
if %errorlevel% neq 0 (
    echo [错误] 未检测到 Ollama，请先安装 Ollama
    echo 下载地址: https://ollama.com/download
    echo.
    pause
    exit /b 1
)

echo [1/3] 下载对话模型 qwen2.5:1.5b ...
ollama pull qwen2.5:1.5b
if %errorlevel% neq 0 (
    echo [警告] 对话模型下载失败，稍后可手动重试
)
echo.

echo [2/3] 下载视觉模型 qwen3-vl:4b ...
ollama pull qwen3-vl:4b
if %errorlevel% neq 0 (
    echo [警告] 视觉模型下载失败，图像理解功能将不可用
)
echo.

echo [3/3] 下载 Embedding 模型 bge-small-zh ...
ollama pull bge-small-zh
if %errorlevel% neq 0 (
    echo [警告] Embedding 模型下载失败，知识库功能将不可用
)
echo.

echo ========================================
echo   模型下载完成！
echo ========================================
echo.
echo 可用模型列表：
ollama list
echo.
pause
