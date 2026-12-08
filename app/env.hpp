#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include <filesystem>
#include <string>
#include <vector>

namespace oss_env {

namespace fs = std::filesystem;

inline std::wstring get_exe_dir() {
    wchar_t buf[MAX_PATH]{};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len == 0) {
        return {};
    }
    return fs::path(buf).parent_path().wstring();
}

inline std::wstring detect_oss_cad_root() {
    return get_exe_dir();
}

inline std::wstring get_env_w(const wchar_t* name) {
    DWORD len = GetEnvironmentVariableW(name, nullptr, 0);
    if (len == 0) {
        return {};
    }
    std::wstring buf(len, L'\0');
    DWORD written = GetEnvironmentVariableW(name, buf.data(), len);
    buf.resize(written);
    return buf;
}

inline void set_env_w(const wchar_t* name, const std::wstring& val) {
    SetEnvironmentVariableW(name, val.c_str());
}

inline void configure_environment(const std::wstring& oss_root) {
    const std::wstring root_slash = oss_root + L"\\";
    set_env_w(L"YOSYSHQ_ROOT", root_slash);
    set_env_w(L"VERILATOR_ROOT", oss_root + LR"(\share\verilator)");
    set_env_w(L"SSL_CERT_FILE", oss_root + LR"(\etc\cacert.pem)");
    set_env_w(L"PYTHON_EXECUTABLE", oss_root + LR"(\lib\python3.exe)");
    set_env_w(L"QT_PLUGIN_PATH", oss_root + LR"(\lib\qt6\plugins)");
    set_env_w(L"QT_LOGGING_RULES", L"*=false");
    set_env_w(L"GTK_EXE_PREFIX", root_slash);
    set_env_w(L"GTK_DATA_PREFIX", root_slash);
    set_env_w(L"GDK_PIXBUF_MODULEDIR", oss_root + LR"(\lib\gdk-pixbuf-2.0\2.10.0\loaders)");
    set_env_w(L"GDK_PIXBUF_MODULE_FILE", oss_root + LR"(\lib\gdk-pixbuf-2.0\2.10.0\loaders.cache)");
    set_env_w(L"OPENFPGALOADER_SOJ_DIR", oss_root + LR"(\share\openFPGALoader)");

    const std::wstring old_path = get_env_w(L"PATH");
    const std::wstring new_path =
        oss_root + LR"(\bin;)" +
        oss_root + LR"(\lib;)" +
        old_path;
    set_env_w(L"PATH", new_path);
}

struct CaptureResult {
    int exit_code = -1;
    std::wstring output;
};

inline std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) {
        return {};
    }
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) {
        n = MultiByteToWideChar(CP_ACP, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
        std::wstring out(static_cast<std::size_t>(n), L'\0');
        MultiByteToWideChar(CP_ACP, 0, s.data(), static_cast<int>(s.size()), out.data(), n);
        return out;
    }
    std::wstring out(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), n);
    return out;
}

inline CaptureResult run_captured(const std::wstring& cmdline, const std::wstring& workdir) {
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE read_pipe = nullptr;
    HANDLE write_pipe = nullptr;
    if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) {
        return {-1, L"CreatePipe failed.\r\n"};
    }
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = write_pipe;
    si.hStdError = write_pipe;

    PROCESS_INFORMATION pi{};
    std::wstring mutable_cmd = cmdline;
    CaptureResult res{};

    if (!CreateProcessW(
            nullptr, mutable_cmd.data(),
            nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
            nullptr, workdir.empty() ? nullptr : workdir.c_str(),
            &si, &pi)) {
        CloseHandle(write_pipe);
        CloseHandle(read_pipe);
        return {-1, L"Failed to start command.\r\n"};
    }
    CloseHandle(write_pipe);

    std::string raw;
    char buf[4096];
    DWORD bytes_read = 0;
    while (ReadFile(read_pipe, buf, sizeof(buf), &bytes_read, nullptr) && bytes_read > 0) {
        raw.append(buf, bytes_read);
    }
    CloseHandle(read_pipe);

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    res.exit_code = static_cast<int>(code);
    res.output = utf8_to_wide(raw);
    return res;
}

inline bool launch_detached(const std::wstring& cmdline, const std::wstring& workdir, bool new_console) {
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    std::wstring mutable_cmd = cmdline;
    DWORD flags = new_console ? CREATE_NEW_CONSOLE : 0;

    if (!CreateProcessW(
            nullptr, mutable_cmd.data(),
            nullptr, nullptr, FALSE, flags,
            nullptr, workdir.empty() ? nullptr : workdir.c_str(),
            &si, &pi)) {
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

} // namespace oss_env

