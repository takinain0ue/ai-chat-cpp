#pragma once
#include <string>
#include <string_view>
#include <sstream>
#include <iostream>
#include <functional>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

// ─── ANSI 颜色辅助（终端彩色输出） ────────────────────────────────────────────
namespace Color {
#ifdef _WIN32
#endif
    inline constexpr std::string_view RESET   = "\033[0m";
    inline constexpr std::string_view BOLD    = "\033[1m";
    inline constexpr std::string_view DIM     = "\033[2m";
    inline constexpr std::string_view CYAN    = "\033[36m";
    inline constexpr std::string_view GREEN   = "\033[32m";
    inline constexpr std::string_view YELLOW  = "\033[33m";
    inline constexpr std::string_view RED     = "\033[31m";
    inline constexpr std::string_view MAGENTA = "\033[35m";
    inline constexpr std::string_view BLUE    = "\033[34m";
    inline constexpr std::string_view WHITE   = "\033[97m";
}

// ─── 终端工具 ──────────────────────────────────────────────────────────────────
class Terminal {
public:
    static void enable_vt100_windows() {
#ifdef _WIN32
        // 启用 Windows 10 VT100 支持
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut == INVALID_HANDLE_VALUE) return;
        DWORD mode = 0;
        GetConsoleMode(hOut, &mode);
        mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, mode);
#endif
    }

    // 清屏
    static void clear() {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }

    // 打印分隔线
    static void separator(char c = '-', int width = 60) {
        std::cout << Color::DIM << std::string(width, c) << Color::RESET << "\n";
    }

    // 打印带颜色的标题行
    static void title(const std::string& text) {
        std::cout << "\n" << Color::BOLD << Color::CYAN << text << Color::RESET << "\n";
        separator('=');
    }

    static void label(const std::string& text, std::string_view color = Color::GREEN) {
        std::cout << color << Color::BOLD << text << Color::RESET;
    }

    static std::string readline(const std::string& prompt,
                                std::string_view color = Color::GREEN) {
        label(prompt, color);
        std::string line;
        std::getline(std::cin, line);
        return line;
    }
};
