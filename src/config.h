#pragma once
#include <string>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <sstream>
#include "utils.h"

// ─── 配置结构体 ───────────────────────────────────────────────────────────────
struct Config {
    std::string api_key;
    std::string base_url    = "https://api.openai.com/v1";
    std::string model       = "gpt-4o";
    int         max_tokens  = 4096;
    double      temperature = 0.7;
    std::string system_prompt = "You are a helpful assistant.";
    int         max_history = 50;

    // 从文件加载（INI 格式，k=v）
    static Config load(const std::string& path) {
        Config cfg;
        std::ifstream f(path);
        if (!f.is_open()) return cfg;

        std::string line;
        while (std::getline(f, line)) {
            ltrim(line); rtrim(line);
            if (line.empty() || line[0] == '#') continue;

            auto pos = line.find('=');
            if (pos == std::string::npos) continue;

            std::string key   = line.substr(0, pos);
            std::string value = line.substr(pos + 1);
            ltrim(key); rtrim(key);
            ltrim(value); rtrim(value);

            if      (key == "api_key")       cfg.api_key       = value;
            else if (key == "base_url")      cfg.base_url      = normalize_base_url(value);
            else if (key == "model")         cfg.model         = value;
            else if (key == "max_tokens")    { try { cfg.max_tokens = std::stoi(value); } catch (...) {} }
            else if (key == "temperature")   { try { cfg.temperature = std::stod(value); } catch (...) {} }
            else if (key == "system_prompt") cfg.system_prompt = value;
            else if (key == "max_history")   { try { cfg.max_history = std::stoi(value); } catch (...) {} }
        }
        return cfg;
    }

    // 保存到文件
    void save(const std::string& path) const {
        // 确保目录存在
        std::filesystem::path p(path);
        if (p.has_parent_path())
            std::filesystem::create_directories(p.parent_path());

        std::ofstream f(path);
        if (!f.is_open()) {
            std::cerr << "[Config] Cannot write to: " << mask_path(path) << "\n";
            return;
        }
        f << "# AI Chat Config\n";
        f << "api_key="       << api_key       << "\n";
        f << "base_url="      << base_url      << "\n";
        f << "model="         << model         << "\n";
        f << "max_tokens="    << max_tokens    << "\n";
        f << "temperature="   << temperature   << "\n";
        f << "system_prompt=" << system_prompt << "\n";
        f << "max_history="   << max_history   << "\n";
    }

    // 打印当前配置（隐藏 api_key）
    void print() const {
        std::string masked_key = api_key.empty() ? "(not set)"
            : api_key.size() <= 4 ? api_key
            : api_key.substr(0, 8) + "..." + api_key.substr(api_key.size() - 4);
        std::cout << "  api_key      : " << masked_key     << "\n"
                  << "  base_url     : " << base_url       << "\n"
                  << "  model        : " << model          << "\n"
                  << "  max_tokens   : " << max_tokens     << "\n"
                  << "  temperature  : " << temperature    << "\n"
                  << "  system_prompt: " << system_prompt  << "\n"
                  << "  max_history  : " << max_history    << "\n";
    }

    bool valid() const { return !api_key.empty() && !base_url.empty(); }
};
