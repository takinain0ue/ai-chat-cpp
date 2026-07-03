#pragma once
#include <string>
#include <cstdlib>

inline void ltrim(std::string& s) {
    s.erase(0, s.find_first_not_of(" \t\r\n"));
}

inline void rtrim(std::string& s) {
    s.erase(s.find_last_not_of(" \t\r\n") + 1);
}

inline std::string trim(const std::string& s) {
    std::string res = s;
    ltrim(res);
    rtrim(res);
    return res;
}

// 将文件路径中的 home 目录替换为 ~，避免泄露用户名
inline std::string mask_path(const std::string& path) {
#ifdef _WIN32
    const char* home = getenv("USERPROFILE");
#else
    const char* home = getenv("HOME");
#endif
    if (!home || !*home) return path;
    std::string h(home);
    if (path.size() >= h.size() && path.compare(0, h.size(), h) == 0)
        return "~" + path.substr(h.size());
    return path;
}

// 自动修复 base_url：
//   1. 补全 https:// 前缀
//   2. 去除末尾的 /chat/completions 等 API 路径
//   3. 确保末尾有 /v1
inline std::string normalize_base_url(const std::string& url) {
    std::string u = trim(url);
    if (u.empty()) return u;

    // 去除末尾斜杠
    while (!u.empty() && u.back() == '/') u.pop_back();

    // 去除常见 API 子路径
    if (u.size() >= 17 && u.substr(u.size() - 17) == "/chat/completions")
        u = u.substr(0, u.size() - 17);
    else if (u.size() >= 12 && u.substr(u.size() - 12) == "/completions")
        u = u.substr(0, u.size() - 12);

    // 补全协议
    if (u.find("://") == std::string::npos)
        u = "https://" + u;

    // 确保末尾有 /v1
    if (u.size() < 3 || u.substr(u.size() - 3) != "/v1")
        u += "/v1";

    return u;
}
