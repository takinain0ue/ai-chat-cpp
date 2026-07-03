#pragma once
#include <string>
#include <vector>
#include <stdexcept>

// ─── 跨平台 HTTP 客户端 ───────────────────────────────────────────────────────
// Windows: 使用 WinHTTP API（零外部依赖，MinGW 自带）
// Linux/macOS: 使用 libcurl
// ──────────────────────────────────────────────────────────────────────────────

class HttpClient {
public:
    struct Response {
        long        status_code = 0;
        std::string body;
        std::string error;
        bool ok() const { return status_code >= 200 && status_code < 300; }
    };

    HttpClient() {
#ifdef _WIN32
        // WinHTTP 无需全局初始化
#else
        curl_global_init(CURL_GLOBAL_ALL);
#endif
    }
    ~HttpClient() {
#ifndef _WIN32
        curl_global_cleanup();
#endif
    }

    Response post(const std::string& url,
                  const std::string& json_body,
                  const std::vector<std::string>& headers) const;

    Response get(const std::string& url,
                 const std::vector<std::string>& headers = {}) const;
};

// ─── Windows 实现：WinHTTP ────────────────────────────────────────────────────
#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>

struct WinHttpHandle {
    HINTERNET h = nullptr;
    ~WinHttpHandle() { if (h) WinHttpCloseHandle(h); }
    WinHttpHandle() = default;
    WinHttpHandle(HINTERNET handle) : h(handle) {}
    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;
    WinHttpHandle(WinHttpHandle&& other) noexcept : h(other.h) { other.h = nullptr; }
    WinHttpHandle& operator=(WinHttpHandle&& other) noexcept {
        if (h) WinHttpCloseHandle(h);
        h = other.h;
        other.h = nullptr;
        return *this;
    }
    operator HINTERNET() const { return h; }
    bool valid() const { return h != nullptr; }
};

static std::string winhttp_error(DWORD code) {
    switch (code) {
        case 12002: return "Timeout (" + std::to_string(code) + ")";
        case 12007: return "DNS resolution failed (" + std::to_string(code) + ") - check the hostname or your network";
        case 12015: return "Secure connection failed (" + std::to_string(code) + ") - SSL/TLS error";
        case 12017: return "Connection refused (" + std::to_string(code) + ")";
        case 12029: return "Connection failed (" + std::to_string(code) + ") - check network/proxy";
        case 12030: return "Connection closed (" + std::to_string(code) + ")";
        default:    return "Unknown error (" + std::to_string(code) + ")";
    }
}

// URL 解析辅助
struct ParsedUrl {
    std::wstring host;
    std::wstring path;
    int          port = 0;
    bool         https = true;
    bool         valid = false;
};

static ParsedUrl parse_url(const std::string& url) {
    ParsedUrl r;
    std::wstring wurl(url.begin(), url.end());

    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);

    wchar_t host[256] = {0};
    wchar_t path[1024] = {0};
    uc.lpszHostName     = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath      = path;
    uc.dwUrlPathLength  = 1024;
    uc.dwSchemeLength   = (DWORD)-1;

    if (!WinHttpCrackUrl(wurl.c_str(), (DWORD)wurl.size(), 0, &uc)) {
        return r;
    }

    r.host   = host;
    r.path   = path;
    r.port   = (int)uc.nPort;
    r.https  = (uc.nScheme == INTERNET_SCHEME_HTTPS);
    r.valid  = true;
    return r;
}

HttpClient::Response HttpClient::post(const std::string& url,
                       const std::string& json_body,
                       const std::vector<std::string>& headers) const
{
    Response resp;

    ParsedUrl pu = parse_url(url);
    if (!pu.valid) {
        resp.error = "Failed to parse URL";
        return resp;
    }

    WinHttpHandle hSession = WinHttpOpen(L"ai-chat-cpp/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession.valid()) {
        resp.error = "WinHttpOpen failed: " + winhttp_error(GetLastError());
        return resp;
    }

    WinHttpHandle hConnect = WinHttpConnect(hSession, pu.host.c_str(),
        (INTERNET_PORT)pu.port, 0);
    if (!hConnect.valid()) {
        resp.error = "WinHttpConnect failed: " + winhttp_error(GetLastError());
        return resp;
    }

    DWORD flags = pu.https ? WINHTTP_FLAG_SECURE : 0;
    WinHttpHandle hRequest = WinHttpOpenRequest(hConnect, L"POST", pu.path.c_str(),
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!hRequest.valid()) {
        resp.error = "WinHttpOpenRequest failed: " + winhttp_error(GetLastError());
        return resp;
    }

    WinHttpSetTimeouts(hRequest,
        120000,
        10000,
        120000,
        120000
    );

    std::wstring all_headers;
    for (const auto& h : headers) {
        std::wstring wh(h.begin(), h.end());
        all_headers += wh + L"\r\n";
    }

    BOOL bResult = WinHttpSendRequest(hRequest,
        all_headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : all_headers.c_str(),
        (DWORD)-1,
        (LPVOID)json_body.c_str(), (DWORD)json_body.size(),
        (DWORD)json_body.size(), 0);

    if (!bResult) {
        DWORD err = GetLastError();
        std::string host(pu.host.begin(), pu.host.end());
        resp.error = "WinHttpSendRequest failed: " + winhttp_error(err) + "\n"
                     "  Host: " + host;
        return resp;
    }

    bResult = WinHttpReceiveResponse(hRequest, nullptr);
    if (!bResult) {
        DWORD err = GetLastError();
        resp.error = "WinHttpReceiveResponse failed: " + std::to_string(err);
        return resp;
    }

    DWORD statusCode = 0;
    DWORD statusCodeSize = sizeof(statusCode);
    WinHttpQueryHeaders(hRequest,
        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusCodeSize,
        WINHTTP_NO_HEADER_INDEX);
    resp.status_code = (long)statusCode;

    DWORD bytesAvailable = 0;
    while (WinHttpQueryDataAvailable(hRequest, &bytesAvailable) && bytesAvailable > 0) {
        std::vector<char> buffer(bytesAvailable + 1, 0);
        DWORD bytesRead = 0;
        if (WinHttpReadData(hRequest, buffer.data(), bytesAvailable, &bytesRead)) {
            resp.body.append(buffer.data(), bytesRead);
        }
    }

    return resp;
}

// ─── WinHTTP GET 实现 ───────────────────────────────────────────────────────
HttpClient::Response HttpClient::get(const std::string& url,
                      const std::vector<std::string>& headers) const
{
    Response resp;

    ParsedUrl pu = parse_url(url);
    if (!pu.valid) {
        resp.error = "Failed to parse URL";
        return resp;
    }

    WinHttpHandle hSession = WinHttpOpen(L"ai-chat-cpp/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession.valid()) {
        resp.error = "WinHttpOpen failed: " + winhttp_error(GetLastError());
        return resp;
    }

    WinHttpHandle hConnect = WinHttpConnect(hSession, pu.host.c_str(),
        (INTERNET_PORT)pu.port, 0);
    if (!hConnect.valid()) {
        resp.error = "WinHttpConnect failed: " + winhttp_error(GetLastError());
        return resp;
    }

    DWORD flags = pu.https ? WINHTTP_FLAG_SECURE : 0;
    WinHttpHandle hRequest = WinHttpOpenRequest(hConnect, L"GET", pu.path.c_str(),
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!hRequest.valid()) {
        resp.error = "WinHttpOpenRequest failed: " + winhttp_error(GetLastError());
        return resp;
    }

    WinHttpSetTimeouts(hRequest, 120000, 10000, 120000, 120000);

    std::wstring all_headers;
    for (const auto& h : headers) {
        std::wstring wh(h.begin(), h.end());
        all_headers += wh + L"\r\n";
    }

    BOOL bResult = WinHttpSendRequest(hRequest,
        all_headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : all_headers.c_str(),
        (DWORD)-1,
        WINHTTP_NO_REQUEST_DATA, 0, 0, 0);

    if (!bResult) {
        DWORD err = GetLastError();
        std::string host(pu.host.begin(), pu.host.end());
        resp.error = "WinHttpSendRequest failed: " + winhttp_error(err) + "\n"
                     "  Host: " + host;
        return resp;
    }

    bResult = WinHttpReceiveResponse(hRequest, nullptr);
    if (!bResult) {
        resp.error = "WinHttpReceiveResponse failed: " + std::to_string(GetLastError());
        return resp;
    }

    DWORD statusCode = 0;
    DWORD statusCodeSize = sizeof(statusCode);
    WinHttpQueryHeaders(hRequest,
        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusCodeSize,
        WINHTTP_NO_HEADER_INDEX);
    resp.status_code = (long)statusCode;

    DWORD bytesAvailable = 0;
    while (WinHttpQueryDataAvailable(hRequest, &bytesAvailable) && bytesAvailable > 0) {
        std::vector<char> buffer(bytesAvailable + 1, 0);
        DWORD bytesRead = 0;
        if (WinHttpReadData(hRequest, buffer.data(), bytesAvailable, &bytesRead)) {
            resp.body.append(buffer.data(), bytesRead);
        }
    }

    return resp;
}

// ─── Linux/macOS 实现：libcurl ────────────────────────────────────────────────
#else

#include <curl/curl.h>

static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t total = size * nmemb;
    static_cast<std::string*>(userp)->append(static_cast<char*>(contents), total);
    return total;
}

HttpClient::Response HttpClient::post(const std::string& url,
                       const std::string& json_body,
                       const std::vector<std::string>& headers) const
{
    Response resp;
    CURL* curl = curl_easy_init();
    if (!curl) {
        resp.error = "curl_easy_init failed";
        return resp;
    }

    struct curl_slist* hlist = nullptr;
    for (const auto& h : headers)
        hlist = curl_slist_append(hlist, h.c_str());

    std::string response_body;

    curl_easy_setopt(curl, CURLOPT_URL,            url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST,           1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS,     json_body.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE,  (long)json_body.size());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER,     hlist);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,  WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA,      &response_body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT,        120L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);

    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        resp.error = curl_easy_strerror(res);
    } else {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &resp.status_code);
        resp.body = response_body;
    }

    curl_slist_free_all(hlist);
    curl_easy_cleanup(curl);
    return resp;
}

// ─── libcurl GET 实现 ───────────────────────────────────────────────────────
HttpClient::Response HttpClient::get(const std::string& url,
                      const std::vector<std::string>& headers) const
{
    Response resp;
    CURL* curl = curl_easy_init();
    if (!curl) {
        resp.error = "curl_easy_init failed";
        return resp;
    }

    struct curl_slist* hlist = nullptr;
    for (const auto& h : headers)
        hlist = curl_slist_append(hlist, h.c_str());

    std::string response_body;

    curl_easy_setopt(curl, CURLOPT_URL,            url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPGET,        1L);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER,     hlist);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,  WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA,      &response_body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT,        120L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);

    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        resp.error = curl_easy_strerror(res);
    } else {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &resp.status_code);
        resp.body = response_body;
    }

    curl_slist_free_all(hlist);
    curl_easy_cleanup(curl);
    return resp;
}

#endif
