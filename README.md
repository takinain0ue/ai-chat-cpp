# AI Chat — C++ 终端版

> 纯 C++17 编写的高性能 OpenAI 兼容 AI 对话工具，支持自定义 API Key / Base URL，Windows 零外部依赖。

```
  ════════════════════════════════════════════════════════════════
    AI Chat — C++ Edition
    OpenAI 兼容 API | 支持自定义 Base URL & API Key
    输入 /help 查看可用命令
  ════════════════════════════════════════════════════════════════

  You [1] > 你好，请帮我搜索今天的热点新闻
  [正在请求...]

  AI > 以下是今天的热点新闻汇总：
       1. ...
       2. ...
```

---

## 核心特性

| 特性 | 说明 |
|------|------|
| **联网搜索** | 支持模型的联网搜索能力，实时获取最新信息 |
| **模型切换** | 运行时动态切换模型，无需重启（`/set model`） |
| **Base URL 自动修复** | 输入 `api.openai.com` 自动补全为 `https://api.openai.com/v1` |
| **多轮对话** | 保留完整上下文历史，支持自动截断防止 token 超限 |
| **配置文件** | INI 格式，自动保存到 `~/.ai-chat/config.ini` |
| **隐私保护** | 路径自动脱敏，API Key 掩码显示，错误信息不泄露敏感数据 |
| **彩色终端** | ANSI 颜色输出，Windows 10+ VT100 兼容 |
| **跨平台** | Windows / macOS / Linux 全平台支持 |
| **Windows 零依赖** | 使用 WinHTTP API，无需安装任何第三方库 |

---

## 功能介绍

### 联网搜索

本工具支持 OpenAI 兼容的联网搜索功能。当模型（如 `gpt-4o`、`deepseek-chat` 等）具备联网搜索能力时，可直接在对话中请求实时信息：

```
You [1] > 搜索 2024 年诺贝尔物理学奖得主
[正在请求...]

AI > 2024 年诺贝尔物理学奖授予了...
```

> **提示**：联网搜索能力取决于您使用的模型和 API 提供商。部分模型（如 DeepSeek）需要开启联网搜索开关，部分模型（如 GPT-4o）默认支持。

### 模型选择

支持运行时动态切换模型，无需重启程序：

```bash
# 查看当前模型
/config

# 切换到 GPT-4o
/set model gpt-4o

# 切换到 DeepSeek
/set model deepseek-chat

# 切换到 Ollama 本地模型
/set model llama3
```

### 运行时命令

| 命令 | 说明 |
|------|------|
| `/set key <api-key>` | 设置 API Key |
| `/set url <base-url>` | 设置 Base URL（自动补全协议和路径） |
| `/set model <name>` | 切换模型 |
| `/set temp <0.0-2.0>` | 调节 temperature |
| `/set tokens <n>` | 设置 max_tokens |
| `/set system <text>` | 修改 system prompt |
| `/config` | 查看当前配置 |
| `/save` | 保存配置到文件 |
| `/load [path]` | 从文件加载配置 |
| `/history` | 查看对话历史 |
| `/reset` | 重置对话历史 |
| `/clear` | 清空屏幕 |
| `/help` | 显示帮助 |
| `/exit` 或 `/quit` | 退出程序 |

### Base URL 自动修复

工具会自动修复常见 URL 输入错误：

| 输入 | 自动修复为 |
|------|-----------|
| `api.openai.com` | `https://api.openai.com/v1` |
| `api.deepseek.com/v1/chat/completions` | `https://api.deepseek.com/v1` |
| `localhost:11434/v1` | `http://localhost:11434/v1` |

### 隐私保护

- **路径脱敏**：配置文件路径中的用户目录自动替换为 `~`
- **API Key 掩码**：`/config` 命令显示 `sk-xxxx...xxxx` 格式
- **错误安全**：HTTP 错误只显示主机名，不暴露完整 URL

---

## 依赖

### Windows

| 依赖 | 用途 | 说明 |
|------|------|------|
| **WinHTTP** | HTTP/HTTPS 请求 | Windows 内置，**无需安装** |
| **nlohmann/json** v3.11 | JSON 解析 | Header-only，**已内置**在 `src/nlohmann/` 中 |
| **C++17** | 文件系统等 | GCC 9+ / Clang 10+ / MSVC 2019+ |

> Windows 上 **零外部依赖**，直接编译即可运行。

### Linux / macOS

| 依赖 | 用途 | 安装方式 |
|------|------|---------|
| **libcurl** ≥ 7.65 | HTTP/HTTPS 请求 | 包管理器 |
| **nlohmann/json** v3.11 | JSON 解析 | **已内置**在 `src/nlohmann/` 中 |
| **C++17** | 文件系统等 | GCC 9+ / Clang 10+ |

---

## 安装依赖（仅 Linux/macOS）

### macOS

```bash
brew install curl cmake
```

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install -y libcurl4-openssl-dev cmake build-essential
```

### Arch Linux

```bash
sudo pacman -S curl cmake gcc
```

---

## 构建

### Windows — 快速构建（推荐）

```bash
# 在项目根目录执行
g++ -std=c++17 -O2 -static -Isrc src/main.cpp -o ai-chat.exe -lwinhttp
```

或双击运行 `build.bat`。

### Windows — CMake + MinGW

```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
mingw32-make -j4
# 可执行文件: build/bin/ai-chat.exe
```

### Windows — CMake + Ninja（CLion 自带）

```bash
mkdir build && cd build
cmake .. -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja
```

### Linux / macOS

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
# 可执行文件: build/bin/ai-chat
```

---

## 使用方法

### 直接运行

```bash
./ai-chat                    # 首次运行进入引导配置
./ai-chat --config /path/to/custom-config.ini   # 指定配置文件
./ai-chat --help             # 查看命令行帮助
```

### 首次配置

首次运行时会交互式引导您配置 API 信息：

```
  API Key: sk-xxxxxxxxxxxxxxxx
  Base URL [https://api.openai.com/v1]:
  Model [gpt-4o]:
  [配置已保存至 ~/.ai-chat/config.ini]
```

### 配置文件格式

位置：`~/.ai-chat/config.ini`（可通过 `--config` 覆盖）

```ini
# AI Chat Config
api_key=sk-xxxxxxxxxxxxxxxxxxxxxxxx
base_url=https://api.openai.com/v1
model=gpt-4o
max_tokens=4096
temperature=0.7
system_prompt=You are a helpful assistant.
max_history=50
```

---

## 常用服务配置

### OpenAI

```ini
base_url=https://api.openai.com/v1
model=gpt-4o
api_key=sk-xxxxxxxxxxxxxxxx
```

### DeepSeek（支持联网搜索）

```ini
base_url=https://api.deepseek.com/v1
model=deepseek-chat
api_key=sk-xxxxxxxxxxxxxxxx
```

### Ollama（本地运行）

```ini
base_url=http://localhost:11434/v1
api_key=ollama
model=llama3
```

### Azure OpenAI

```ini
base_url=https://<your-resource>.openai.azure.com/openai/deployments/<deployment>
api_key=<your-azure-key>
model=gpt-4o
```

### 讯飞 Spark

```ini
base_url=https://spark-api-open.xf-yun.com/v1
model=generalv3.5
```

### 通义千问（阿里云）

```ini
base_url=https://dashscope.aliyuncs.com/compatible-mode/v1
model=qwen-plus
```

### 智谱 GLM

```ini
base_url=https://open.bigmodel.cn/api/paas/v4
model=glm-4
```

---

## 项目结构

```
ai-chat-cpp/
├── CMakeLists.txt           # CMake 构建配置
├── build.bat                # Windows 快速构建脚本
├── config.example.ini       # 配置文件示例
├── README.md
└── src/
    ├── main.cpp             # 主程序入口 + 对话循环
    ├── config.h             # 配置结构体（加载/保存/打印）
    ├── chat_engine.h        # 对话引擎（API 调用/历史管理）
    ├── http_client.h        # 跨平台 HTTP 客户端（WinHTTP/libcurl）
    ├── terminal.h           # 终端颜色 + 输入工具
    ├── utils.h              # 字符串工具 + URL 自动修复 + 路径脱敏
    └── nlohmann/
        └── json.hpp         # nlohmann/json v3.11.3（header-only）
```

---

## 技术架构

### HTTP 后端

| 平台 | HTTP 库 | 原因 |
|------|---------|------|
| Windows | WinHTTP API | 系统内置，零外部依赖 |
| Linux/macOS | libcurl | 平台标准，稳定可靠 |

`http_client.h` 通过 `#ifdef _WIN32` 自动选择后端，对上层代码完全透明。

### 设计要点

- **RAII 资源管理**：WinHTTP 句柄使用 RAII 包装器自动管理生命周期
- **配置健壮性**：INI 解析使用 try-catch 保护数值转换，格式错误不崩溃
- **对话历史截断**：`max_history` 控制最大消息数，自动删除旧消息防止 token 超限
- **隐私优先**：路径脱敏、API Key 掩码、错误信息不泄露敏感数据

---

## 许可

MIT License