/*
 * ai-chat-cpp — 支持自定义 API Key / Base URL 的 AI 对话终端工具
 * Windows: 零外部依赖（WinHTTP + nlohmann/json 自动下载）
 * Linux/macOS: 依赖 libcurl + nlohmann/json
 *
 * 构建: 见 ../CMakeLists.txt 或 README.md
 */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <stdexcept>
#include <iomanip>

#include "config.h"
#include "chat_engine.h"
#include "terminal.h"
#include "utils.h"
#include "http_server.h"
#include "web_ui.h"

// ─── 默认配置文件路径 ──────────────────────────────────────────────────────────
static std::string default_config_path() {
    const char* home = nullptr;
#ifdef _WIN32
    home = getenv("USERPROFILE");
#else
    home = getenv("HOME");
#endif
    std::string base = home ? std::string(home) : ".";
    return base + "/.ai-chat/config.ini";
}

// ─── 打印 BANNER ──────────────────────────────────────────────────────────────
static void print_banner() {
    Terminal::title(" AI Chat — C++ Edition ");
    std::cout << Color::DIM
              << "  OpenAI 兼容 API | 支持自定义 Base URL & API Key\n"
              << "  输入 /help 查看可用命令\n"
              << Color::RESET;
    Terminal::separator();
}

// ─── 打印帮助 ──────────────────────────────────────────────────────────────────
static void print_help() {
    Terminal::title("可用命令");
    struct Cmd { std::string cmd, desc; };
    std::vector<Cmd> cmds = {
        {"/help",               "显示此帮助"},
        {"/config",             "查看当前配置"},
        {"/set key <value>",    "设置 api_key"},
        {"/set url <value>",    "设置 base_url"},
        {"/set model <value>",  "设置模型名称 (如 gpt-4o, deepseek-chat)"},
        {"/set temp <value>",   "设置 temperature (0.0~2.0)"},
        {"/set tokens <value>", "设置 max_tokens"},
        {"/set system <text>",  "设置 system prompt"},
        {"/web [port]",         "启动 Web UI 服务器"},
        {"/web stop",           "关闭 Web UI 服务器"},
        {"/save",               "保存配置到默认文件"},
        {"/load [path]",        "从文件加载配置"},
        {"/history",            "查看对话历史"},
        {"/reset",              "重置对话历史"},
        {"/clear",              "清空屏幕"},
        {"/exit | /quit",       "退出程序"},
    };
    for (const auto& c : cmds) {
        std::cout << "  " << Color::YELLOW
                  << std::left << std::setw(26) << c.cmd
                  << Color::RESET << Color::DIM << c.desc << Color::RESET << "\n";
    }
    Terminal::separator();
}

// ─── 处理 /set 子命令 ─────────────────────────────────────────────────────────
static bool handle_set(const std::string& args, Config& cfg) {
    if (args.empty()) {
        std::cout << Color::RED << "用法: /set <key> <value>\n" << Color::RESET;
        return false;
    }
    size_t sp = args.find(' ');
    std::string key   = (sp == std::string::npos) ? args : args.substr(0, sp);
    std::string value = (sp == std::string::npos) ? "" : args.substr(sp + 1);

    key   = trim(key);
    value = trim(value);

    if (key == "key") {
        cfg.api_key = value;
        std::cout << Color::GREEN << "api_key 已更新\n" << Color::RESET;
    } else if (key == "url") {
        cfg.base_url = normalize_base_url(value);
        std::cout << Color::GREEN << "base_url 已更新: " << cfg.base_url << "\n" << Color::RESET;
    } else if (key == "model") {
        cfg.model = value;
        std::cout << Color::GREEN << "model 已更新: " << value << "\n" << Color::RESET;
    } else if (key == "temp") {
        try {
            cfg.temperature = std::stod(value);
            std::cout << Color::GREEN << "temperature 已更新: " << cfg.temperature << "\n" << Color::RESET;
        } catch (...) { std::cout << Color::RED << "无效数值\n" << Color::RESET; }
    } else if (key == "tokens") {
        try {
            cfg.max_tokens = std::stoi(value);
            std::cout << Color::GREEN << "max_tokens 已更新: " << cfg.max_tokens << "\n" << Color::RESET;
        } catch (...) { std::cout << Color::RED << "无效数值\n" << Color::RESET; }
    } else if (key == "system") {
        cfg.system_prompt = value;
        std::cout << Color::GREEN << "system_prompt 已更新\n" << Color::RESET;
    } else {
        std::cout << Color::RED << "未知设置项: " << key << "\n" << Color::RESET;
        return false;
    }
    return true;
}

// ─── 模式选择对话框 ──────────────────────────────────────────────────────────
static int show_mode_menu() {
    Terminal::clear();
    Terminal::title(" 选择运行模式 ");
    std::cout << "\n"
              << "  " << Color::BOLD << Color::GREEN << "[1]" << Color::RESET
              << "  CLI 命令行模式\n"
              << "      在终端中直接对话，支持 /set /config /history 等命令\n\n"
              << "  " << Color::BOLD << Color::CYAN << "[2]" << Color::RESET
              << "  Web UI 网页模式\n"
              << "      启动本地 HTTP 服务器，通过浏览器访问网页界面\n\n"
              << Color::DIM << "  ──────────────────────────────────────────\n"
              << Color::RESET;
    while (true) {
        std::string choice = Terminal::readline("  请选择 [1/2] (默认=1): ", Color::YELLOW);
        choice = trim(choice);
        if (choice.empty() || choice == "1") return 1;
        if (choice == "2") return 2;
        std::cout << Color::RED << "  无效选择，请输入 1 或 2\n" << Color::RESET;
    }
}

// ─── 启动/关闭 Web UI（全局状态） ───────────────────────────────────────────
static HttpServer* g_web_server = nullptr;

static bool start_web_ui(ChatEngine& engine, Config& cfg, int port) {
    if (g_web_server) {
        std::cout << Color::YELLOW << "Web UI 已在运行中 (端口 " << g_web_server->port() << ")\n" << Color::RESET;
        return true;
    }
    g_web_server = new HttpServer(port);
    setup_web_routes(*g_web_server, engine, cfg);

    if (!g_web_server->start()) {
        std::cerr << Color::RED << "[错误] 无法启动 Web 服务器，端口 " << port << " 可能已被占用\n" << Color::RESET;
        delete g_web_server;
        g_web_server = nullptr;
        return false;
    }

    std::cout << "\n"
              << Color::GREEN << Color::BOLD << "  Web UI 已启动！\n"
              << Color::RESET << Color::DIM
              << "  请在浏览器中打开: " << Color::CYAN << "http://localhost:" << port << Color::RESET << "\n"
              << "  输入 /web stop 关闭 Web UI\n"
              << Color::RESET << "\n";
    return true;
}

static void stop_web_ui() {
    if (!g_web_server) {
        std::cout << Color::DIM << "Web UI 未在运行\n" << Color::RESET;
        return;
    }
    g_web_server->stop();
    delete g_web_server;
    g_web_server = nullptr;
    std::cout << Color::DIM << "Web UI 已关闭\n" << Color::RESET;
}

// ─── 主程序 ────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
#ifdef _WIN32
    // 设置 UTF-8 输出（Windows）
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    Terminal::enable_vt100_windows();
#endif

    // ── 解析命令行参数 ─────────────────────────────────────────────────────────
    std::string config_path = default_config_path();
    int web_port = 8080;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if ((a == "--config" || a == "-c") && i + 1 < argc)
            config_path = argv[++i];
        else if ((a == "--port" || a == "-p") && i + 1 < argc)
            web_port = std::atoi(argv[++i]);
        else if (a == "--help" || a == "-h") {
            std::cout << "用法: ai-chat [选项]\n\n"
                      << "    --config, -c <path>  指定配置文件路径\n"
                      << "    --port, -p <n>       Web UI 端口号（默认 8080）\n"
                      << "    --help, -h           显示此帮助\n\n"
                      << "  启动后可通过对话框选择 CLI 或 Web UI 模式\n";
            return 0;
        }
    }

    // ── 加载配置 ───────────────────────────────────────────────────────────────
    Config cfg;
    if (std::filesystem::exists(config_path)) {
        cfg = Config::load(config_path);
        std::cout << Color::DIM << "[已加载配置: " << mask_path(config_path) << "]\n" << Color::RESET;
    }

    // ── 模式选择 ───────────────────────────────────────────────────────────────
    int mode = show_mode_menu();

    // ── Web UI 模式 ────────────────────────────────────────────────────────────
    if (mode == 2) {
        ChatEngine engine(cfg);
        HttpServer server(web_port);
        setup_web_routes(server, engine, cfg);

        if (!server.start()) {
            std::cerr << Color::RED << "[错误] 无法启动 Web 服务器，端口 " << web_port << " 可能已被占用\n" << Color::RESET;
            return 1;
        }

        std::cout << Color::GREEN << Color::BOLD
                  << "  Web UI 已启动！\n"
                  << Color::RESET << Color::DIM
                  << "  请在浏览器中打开: " << Color::CYAN << "http://localhost:" << web_port << Color::RESET << "\n"
                  << "  按 Enter 退出\n"
                  << Color::RESET << "\n";

        std::string dummy;
        std::getline(std::cin, dummy);

        server.stop();
        std::cout << Color::DIM << "Web UI 已关闭\n" << Color::RESET;
        return 0;
    }

    // ── CLI 模式 ────────────────────────────────────────────────────────────────
    print_banner();

    if (!cfg.valid()) {
        std::cout << Color::YELLOW
                  << "首次运行，请配置 API 信息（也可之后用 /set 命令修改）:\n"
                  << Color::RESET;
        std::string key = Terminal::readline("  API Key: ", Color::CYAN);
        if (!key.empty()) cfg.api_key = key;

        std::string url = Terminal::readline(
            "  Base URL [" + cfg.base_url + "]: ", Color::CYAN);
        if (!url.empty()) cfg.base_url = normalize_base_url(url);

        std::string model = Terminal::readline(
            "  Model [" + cfg.model + "]: ", Color::CYAN);
        if (!model.empty()) cfg.model = model;

        cfg.save(config_path);
        std::cout << Color::GREEN << "[配置已保存至 " << mask_path(config_path) << "]\n" << Color::RESET;
        Terminal::separator();
    }

    ChatEngine engine(cfg);
    std::cout << Color::DIM
              << "模型: " << cfg.model << "  |  Base URL: " << cfg.base_url << "\n"
              << Color::RESET;
    Terminal::separator();

    // ── 主对话循环 ─────────────────────────────────────────────────────────────
    while (true) {
        std::cout << "\n" << Color::BOLD << Color::GREEN
                  << "You [" << (engine.turn_count() + 1) << "] > "
                  << Color::RESET;

        std::string input;
        if (!std::getline(std::cin, input)) break;

        input = trim(input);

        if (input.empty()) continue;

        // ── 命令处理 ────────────────────────────────────────────────────────────
        if (input[0] == '/') {
            std::string cmd, rest;
            size_t sp = input.find(' ');
            cmd  = (sp == std::string::npos) ? input : input.substr(0, sp);
            rest = (sp == std::string::npos) ? "" : input.substr(sp + 1);

            if (cmd == "/exit" || cmd == "/quit") {
                std::cout << Color::DIM << "再见！\n" << Color::RESET;
                break;
            } else if (cmd == "/help") {
                print_help();
            } else if (cmd == "/config") {
                Terminal::title("当前配置");
                cfg.print();
                Terminal::separator();
            } else if (cmd == "/set") {
                if (handle_set(rest, cfg))
                    engine.update_config(cfg);
            } else if (cmd == "/save") {
                cfg.save(config_path);
                std::cout << Color::GREEN << "[已保存: " << mask_path(config_path) << "]\n" << Color::RESET;
            } else if (cmd == "/load") {
                std::string path = rest.empty() ? config_path : rest;
                if (std::filesystem::exists(path)) {
                    cfg = Config::load(path);
                    engine.update_config(cfg);
                    std::cout << Color::GREEN << "[已加载: " << mask_path(path) << "]\n" << Color::RESET;
                } else {
                    std::cout << Color::RED << "文件不存在: " << mask_path(path) << "\n" << Color::RESET;
                }
            } else if (cmd == "/history") {
                Terminal::title("对话历史");
                engine.show_history();
                Terminal::separator();
            } else if (cmd == "/reset") {
                engine.reset();
            } else if (cmd == "/clear") {
                Terminal::clear();
                print_banner();
            } else if (cmd == "/web") {
                // 从 CLI 切换到 Web UI
                int port = web_port;
                if (!rest.empty()) {
                    std::string arg = trim(rest);
                    if (arg == "stop") {
                        stop_web_ui();
                        continue;
                    }
                    try { port = std::stoi(arg); } catch (...) { port = web_port; }
                }
                start_web_ui(engine, cfg, port);
            } else {
                std::cout << Color::RED << "未知命令: " << cmd
                          << "  (输入 /help 查看帮助)\n" << Color::RESET;
            }
            continue;
        }

        // ── 发送消息给 AI ────────────────────────────────────────────────────────
        if (!cfg.valid()) {
            std::cout << Color::RED
                      << "请先设置 API Key: /set key <your-api-key>\n"
                      << Color::RESET;
            continue;
        }

        std::cout << Color::DIM << "[正在请求...]\n" << Color::RESET;
        try {
            std::string reply = engine.chat(input);
            std::cout << "\n"
                      << Color::BOLD << Color::BLUE << "AI > " << Color::RESET
                      << reply << "\n";
        } catch (const std::exception& e) {
            std::cout << Color::RED << "[错误] " << e.what() << "\n" << Color::RESET;
        }
    }

    return 0;
}
