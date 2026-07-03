#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <stdexcept>
#include <cctype>
#include "config.h"
#include "http_client.h"
#include "utils.h"
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// ─── 消息结构 ─────────────────────────────────────────────────────────────────
struct Message {
    std::string role;     // "system" / "user" / "assistant"
    std::string content;
    std::string reasoning; // 深度思考内容（DeepSeek Reasoner 等）
};

// ─── 模型能力描述 ─────────────────────────────────────────────────────────────
struct ModelCapabilities {
    bool web_search = false;
    bool deep_thinking = false;
};

inline ModelCapabilities detect_model_capabilities(const std::string& model) {
    ModelCapabilities cap;
    std::string lower = model;
    for (auto& c : lower) c = (char)std::tolower((unsigned char)c);

    // 深度思考：reasoner 系列、o1/o3/o4 系列
    if (lower.find("reasoner") != std::string::npos ||
        lower.find("o1") != std::string::npos ||
        lower.find("o3") != std::string::npos ||
        lower.find("o4") != std::string::npos ||
        lower.find("deepseek-r1") != std::string::npos)
        cap.deep_thinking = true;

    // 联网搜索：DeepSeek chat、通义千问、GLM 等支持
    if (lower.find("deepseek") != std::string::npos ||
        lower.find("qwen") != std::string::npos ||
        lower.find("glm") != std::string::npos ||
        lower.find("gpt-4") != std::string::npos ||
        lower.find("gpt-3.5") != std::string::npos)
        cap.web_search = true;

    return cap;
}

// ─── ChatEngine：管理对话历史并调用 OpenAI 兼容 API ─────────────────────────
class ChatEngine {
public:
    explicit ChatEngine(const Config& cfg) : cfg_(cfg), http_() {
        // 加入 system prompt
        if (!cfg_.system_prompt.empty())
            history_.push_back({"system", cfg_.system_prompt});
    }

    // 重置对话（保留 system prompt）
    void reset() {
        history_.clear();
        if (!cfg_.system_prompt.empty())
            history_.push_back({"system", cfg_.system_prompt});
        std::cout << "[Chat reset]\n";
    }

    // 更新配置（无需重建对象）
    void update_config(const Config& cfg) {
        cfg_ = cfg;
    }

    // 设置联网搜索开关
    void set_search(bool on) { enable_search_ = on; }
    bool search_enabled() const { return enable_search_; }

    // 设置深度思考开关
    void set_thinking(bool on) { enable_thinking_ = on; }
    bool thinking_enabled() const { return enable_thinking_; }

    // 获取当前模型能力
    ModelCapabilities capabilities() const { return detect_model_capabilities(cfg_.model); }

    // 从 API 提供商获取模型列表（调用 /v1/models）
    std::vector<std::string> fetch_models() {
        std::vector<std::string> models;
        if (!cfg_.valid()) return models;

        // 构建 /v1/models URL
        std::string url = cfg_.base_url;
        if (!url.empty() && url.back() == '/') url.pop_back();
        url += "/models";

        std::vector<std::string> headers = {
            "Authorization: Bearer " + cfg_.api_key
        };

        try {
            auto resp = http_.get(url, headers);
            if (!resp.ok() || resp.body.empty()) return models;

            auto j = json::parse(resp.body);
            if (!j.contains("data") || !j["data"].is_array()) return models;

            for (const auto& m : j["data"]) {
                if (m.contains("id"))
                    models.push_back(m["id"].get<std::string>());
            }
        } catch (...) {
            // 获取失败时返回空列表，前端回退到默认列表
        }
        return models;
    }

    // 生成对话摘要（一次性调用，不影响对话历史）
    std::string summarize(const std::string& user_msg, const std::string& ai_reply) {
        if (!cfg_.valid()) return "";

        std::string url = cfg_.base_url;
        if (!url.empty() && url.back() == '/') url.pop_back();
        if (url.size() < 17 || url.substr(url.size() - 17) != "/chat/completions")
            url += "/chat/completions";

        json payload;
        payload["model"]       = cfg_.model;
        payload["max_tokens"]  = 50;
        payload["temperature"] = 0.3;

        std::string prompt = "用户: " + user_msg + "\n助手: " + ai_reply + "\n\n请用最多15个字总结以上对话的主题。只输出总结，不要其他内容。";

        json messages = json::array();
        messages.push_back({{"role", "system"}, {"content", "你是一个对话摘要助手。请用简洁的中文总结对话主题。"}});
        messages.push_back({{"role", "user"}, {"content", prompt}});
        payload["messages"] = messages;

        std::vector<std::string> headers = {
            "Content-Type: application/json",
            "Authorization: Bearer " + cfg_.api_key
        };

        try {
            auto resp = http_.post(url, payload.dump(), headers);
            if (!resp.ok() || resp.body.empty()) return "";

            auto j = json::parse(resp.body);
            std::string summary = j["choices"][0]["message"]["content"].get<std::string>();
            // 清理摘要
            if (summary.size() > 30) summary = summary.substr(0, 30);
            return summary;
        } catch (...) {
            return "";
        }
    }

    // 发送一条用户消息，返回 AI 回复
    std::string chat(const std::string& user_input) {
        history_.push_back({"user", user_input});

        if (cfg_.max_history > 0) {
            size_t system_count = 0;
            for (const auto& m : history_)
                if (m.role == "system") ++system_count;
            while (history_.size() > (size_t)cfg_.max_history) {
                auto it = history_.begin();
                while (it != history_.end() && it->role == "system") ++it;
                if (it != history_.end()) history_.erase(it);
                else break;
            }
        }

        // 构造请求 JSON
        json payload;
        payload["model"]       = cfg_.model;
        payload["max_tokens"]  = cfg_.max_tokens;
        payload["temperature"] = cfg_.temperature;

        // 联网搜索（DeepSeek 等支持）
        if (enable_search_) {
            std::string lower = cfg_.model;
            for (auto& c : lower) c = (char)std::tolower((unsigned char)c);
            if (lower.find("deepseek") != std::string::npos)
                payload["enable_search"] = true;
        }

        // 深度思考（reasoner 系列自动开启，无需额外参数）
        // 部分模型需要 thinking 参数
        if (enable_thinking_) {
            std::string lower = cfg_.model;
            for (auto& c : lower) c = (char)std::tolower((unsigned char)c);
            if (lower.find("claude") != std::string::npos)
                payload["thinking"] = json{{"type", "enabled"}, {"budget_tokens", 4000}};
        }

        json messages = json::array();
        for (const auto& m : history_) {
            messages.push_back({{"role", m.role}, {"content", m.content}});
        }
        payload["messages"] = messages;

        std::string url = cfg_.base_url;
        // 确保末尾有 /chat/completions
        if (!url.empty() && url.back() == '/') url.pop_back();
        if (url.size() < 17 || url.substr(url.size() - 17) != "/chat/completions")
            url += "/chat/completions";

        // 简单的 URL 校验
        if (url.find("://") == std::string::npos)
            throw std::runtime_error("Invalid URL: must start with http:// or https://\n"
                                     "  Use /set url <base_url> to fix (e.g. https://api.openai.com/v1)");

        std::vector<std::string> headers = {
            "Content-Type: application/json",
            "Authorization: Bearer " + cfg_.api_key
        };

        auto resp = http_.post(url, payload.dump(), headers);

        if (!resp.error.empty())
            throw std::runtime_error("HTTP error: " + resp.error);

        // 检测 HTML 响应（说明 URL 指向了网页而非 API 端点）
        std::string body_trimmed = resp.body;
        // 去掉前导空白
        size_t first_non_ws = body_trimmed.find_first_not_of(" \t\r\n");
        if (first_non_ws != std::string::npos)
            body_trimmed = body_trimmed.substr(first_non_ws);
        else
            body_trimmed = "";

        if (!body_trimmed.empty() && body_trimmed[0] == '<') {
            throw std::runtime_error(
                "Server returned HTML instead of JSON. Your Base URL is likely wrong.\n"
                "  Hint: Base URL should end with /v1 (e.g. https://api.openai.com/v1)\n"
                "  Use /set url <base_url> to fix."
            );
        }

        if (!resp.ok()) {
            // 尝试解析错误消息
            try {
                auto err_json = json::parse(resp.body);
                std::string msg = err_json.value("error", json::object()).value("message", resp.body);
                throw std::runtime_error("API error [" + std::to_string(resp.status_code) + "]: " + msg);
            } catch (const json::exception&) {
                // 非 JSON 错误响应，截断显示
                std::string snippet = resp.body.substr(0, 500);
                throw std::runtime_error("API error [" + std::to_string(resp.status_code) + "]: " + snippet);
            }
        }

        // 解析响应
        try {
            auto result = json::parse(resp.body);
            auto& msg = result["choices"][0]["message"];
            std::string reply = msg["content"].get<std::string>();

            // 获取深度思考内容（reasoning_content）
            std::string reasoning;
            if (msg.contains("reasoning_content"))
                reasoning = msg["reasoning_content"].get<std::string>();

            Message assistant_msg{"assistant", reply, reasoning};
            history_.push_back(assistant_msg);

            // 如果有深度思考内容，格式化返回
            if (!reasoning.empty())
                return "[思考过程]\n" + reasoning + "\n\n[回复]\n" + reply;
            return reply;
        } catch (const json::exception& e) {
            // 截断原始响应，避免刷屏
            std::string snippet = resp.body.substr(0, 500);
            throw std::runtime_error("JSON parse error: " + std::string(e.what()) +
                                     "\nRaw (first 500 chars): " + snippet);
        }
    }

    // 显示当前对话历史
    void show_history() const {
        if (history_.empty()) { std::cout << "(empty)\n"; return; }
        for (size_t i = 0; i < history_.size(); ++i) {
            const auto& m = history_[i];
            if (m.role == "system") continue;
            std::cout << "  [" << i << "] " << m.role << ": "
                      << (m.content.size() > 80 ? m.content.substr(0, 77) + "..." : m.content)
                      << "\n";
        }
    }

    // 获取对话历史（不含 system prompt，供 Web API 使用）
    std::vector<Message> get_history() const {
        std::vector<Message> result;
        for (const auto& m : history_)
            if (m.role != "system")
                result.push_back(m);
        return result;
    }

    size_t turn_count() const {
        size_t n = 0;
        for (const auto& m : history_)
            if (m.role == "user") ++n;
        return n;
    }

    // 估算当前对话的 token 使用量（粗略估计：英文 ~4 字符/token，中文 ~1.5 字符/token）
    size_t estimate_tokens() const {
        size_t total = 0;
        for (const auto& m : history_) {
            int chinese = 0, english = 0;
            for (size_t i = 0; i < m.content.size(); ) {
                unsigned char c = (unsigned char)m.content[i];
                if (c >= 0xE0 && i + 2 < m.content.size()) { chinese++; i += 3; }       // 3-byte UTF-8 (中文)
                else if (c >= 0xC0 && i + 1 < m.content.size()) { chinese++; i += 2; }  // 2-byte UTF-8
                else if (c >= 0x80) { english++; i++; }                                  // 续字节
                else { english++; i++; }                                                  // ASCII
            }
            total += (size_t)(chinese / 1.5) + (size_t)(english / 4.0);
            if (!m.reasoning.empty()) total += (size_t)(m.reasoning.size() / 4.0);
        }
        return total > 0 ? total : 1;
    }

private:
    Config              cfg_;
    std::vector<Message> history_;
    HttpClient          http_;
    bool                enable_search_   = false;
    bool                enable_thinking_ = false;
};
