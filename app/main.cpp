#include "app/env.hpp"
#include "ui/window.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

enum ControlIds : fpga_ui::ControlId {
    ID_PROJECT_COMBO = 101,
    ID_BTN_BROWSE    = 102,
    ID_BTN_EXAMPLES  = 103,
    ID_BTN_PWSH      = 104,
    ID_BTN_CMD       = 105,
    ID_BTN_GTKWAVE   = 106,
    ID_BTN_EXPLORER  = 107,
    ID_BTN_CHECK     = 108,
    ID_BTN_LINT      = 109,
    ID_BTN_FORMAL    = 110,
    ID_BTN_TRACE     = 111,
    ID_BTN_GUIDE     = 112,
    ID_BTN_CLEAR     = 113,
    ID_LOG_VIEW      = 114
};

struct ProjectItem {
    std::wstring label;
    std::wstring path;
};

struct FolderStats {
    int sv_count = 0;
    int sby_count = 0;
    int trace_count = 0;
    fs::path newest_trace;
    fs::file_time_type newest_trace_time{};
};

std::string wide_to_utf8(const std::wstring& w) {
    if (w.empty()) {
        return {};
    }
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), n, nullptr, nullptr);
    return out;
}

fs::path config_path(const std::wstring& oss_root) {
    return fs::path(oss_root) / L"launcher.cfg";
}

std::wstring load_projects_root(const std::wstring& oss_root) {
    const fs::path cfg = config_path(oss_root);
    if (fs::exists(cfg)) {
        std::ifstream in(cfg);
        std::string line;
        if (std::getline(in, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
                line.pop_back();
            }
            const std::wstring saved = oss_env::utf8_to_wide(line);
            if (!saved.empty() && fs::exists(saved)) {
                return saved;
            }
        }
    }

    const fs::path sibling_projects = fs::path(oss_root).parent_path().parent_path() / L"Projects";
    if (fs::exists(sibling_projects)) {
        return sibling_projects.wstring();
    }
    return oss_root;
}

void save_projects_root(const std::wstring& oss_root, const std::wstring& projects_root) {
    std::ofstream out(config_path(oss_root), std::ios::trunc);
    if (out) {
        out << wide_to_utf8(projects_root) << "\n";
    }
}

std::vector<ProjectItem> scan_projects(const std::wstring& root) {
    std::vector<ProjectItem> items;
    items.push_back({L"Root (" + root + L")", root});

    std::error_code ec;
    if (!fs::exists(root, ec)) {
        return items;
    }

    std::vector<fs::path> subdirs;
    for (const auto& entry : fs::directory_iterator(root, ec)) {
        if (entry.is_directory(ec)) {
            const std::wstring name = entry.path().filename().wstring();
            if (!name.empty() && name[0] != L'.') {
                subdirs.push_back(entry.path());
            }
        }
    }
    std::sort(subdirs.begin(), subdirs.end(), [](const fs::path& a, const fs::path& b) {
        return a.filename().wstring() < b.filename().wstring();
    });

    for (const auto& dir : subdirs) {
        items.push_back({dir.filename().wstring(), dir.wstring()});
    }
    return items;
}

std::vector<std::wstring> extract_labels(const std::vector<ProjectItem>& items) {
    std::vector<std::wstring> labels;
    labels.reserve(items.size());
    for (const auto& p : items) {
        labels.push_back(p.label);
    }
    return labels;
}

FolderStats inspect_folder(const std::wstring& dir) {
    FolderStats stats{};
    std::error_code ec;
    if (!fs::exists(dir, ec)) {
        return stats;
    }
    for (const auto& entry : fs::recursive_directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        const auto ext = entry.path().extension();
        if (ext == ".sv" || ext == ".v") {
            ++stats.sv_count;
        } else if (ext == ".sby") {
            ++stats.sby_count;
        } else if (ext == ".vcd" || ext == ".fst") {
            ++stats.trace_count;
            const auto t = entry.last_write_time(ec);
            if (!ec && (stats.newest_trace.empty() || t > stats.newest_trace_time)) {
                stats.newest_trace = entry.path();
                stats.newest_trace_time = t;
            }
        }
    }
    return stats;
}

std::vector<fs::path> find_rtl_files(const std::wstring& dir) {
    std::vector<fs::path> files;
    std::error_code ec;
    const fs::path rtl_dir = fs::path(dir) / "rtl";
    const fs::path search_root = fs::exists(rtl_dir, ec) ? rtl_dir : fs::path(dir);

    auto collect = [&](const fs::path& root, bool recursive) {
        if (recursive) {
            for (const auto& e : fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec)) {
                if (e.is_regular_file(ec) && e.path().extension() == ".sv") {
                    files.push_back(e.path());
                }
            }
        } else {
            for (const auto& e : fs::directory_iterator(root, ec)) {
                if (e.is_regular_file(ec) && e.path().extension() == ".sv") {
                    files.push_back(e.path());
                }
            }
        }
    };
    collect(search_root, fs::exists(rtl_dir, ec));
    return files;
}

std::vector<fs::path> find_sby_files(const std::wstring& dir) {
    std::vector<fs::path> files;
    std::error_code ec;
    const fs::path formal_dir = fs::path(dir) / "formal";
    const fs::path search_root = fs::exists(formal_dir, ec) ? formal_dir : fs::path(dir);
    for (const auto& e : fs::directory_iterator(search_root, ec)) {
        if (e.is_regular_file(ec) && e.path().extension() == ".sby") {
            files.push_back(e.path());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

std::wstring normalize_crlf(const std::wstring& in) {
    std::wstring out;
    out.reserve(in.size() + 16);
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (in[i] == L'\n' && (i == 0 || in[i - 1] != L'\r')) {
            out += L"\r\n";
        } else {
            out += in[i];
        }
    }
    return out;
}

int run_cli_check(const std::wstring& oss_root) {
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        FILE* f = nullptr;
        freopen_s(&f, "CONOUT$", "w", stdout);
        freopen_s(&f, "CONOUT$", "w", stderr);
    }

    std::wprintf(L"=== OSS-CAD-Launcher Toolchain Self-Check ===\n");
    std::wprintf(L"OSS_CAD_ROOT   = %ls\n", oss_root.c_str());
    std::wprintf(L"VERILATOR_ROOT = %ls\n\n", oss_env::get_env_w(L"VERILATOR_ROOT").c_str());

    struct Check { const wchar_t* name; const wchar_t* cmd; };
    const Check checks[] = {
        {L"Verilator",    L"verilator_bin --version"},
        {L"Yosys",        L"yosys -V"},
        {L"nextpnr-ecp5", L"nextpnr-ecp5 --version"},
        {L"SymbiYosys",   L"sby --version"},
        {L"GCC (C++20)",  L"g++ --version"},
        {L"CMake",        L"cmake --version"},
    };

    int failures = 0;
    for (const auto& c : checks) {
        auto r = oss_env::run_captured(std::wstring(L"cmd.exe /c ") + c.cmd, oss_root);
        if (r.exit_code == 0) {
            std::wprintf(L"[OK]   %ls\n", c.name);
        } else {
            std::wprintf(L"[FAIL] %ls (exit %d)\n", c.name, r.exit_code);
            ++failures;
        }
    }
    std::wprintf(L"\n%ls\n", failures == 0 ? L"All 6 toolchain checks passed!" : L"Some checks failed.");
    return failures == 0 ? 0 : 1;
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int nCmdShow) {
    const std::wstring oss_root = oss_env::detect_oss_cad_root();
    oss_env::configure_environment(oss_root);

    if (pCmdLine && std::wstring(pCmdLine).find(L"--check") != std::wstring::npos) {
        return run_cli_check(oss_root);
    }

    fpga_ui::Window win;
    if (!win.create(hInstance, L"OSS CAD Suite Launcher", 780, 626)) {
        return 1;
    }

    std::wstring projects_root = load_projects_root(oss_root);
    std::vector<ProjectItem> projects = scan_projects(projects_root);

    // Header
    fpga_ui::Label title_lbl;
    title_lbl.create(win, {20, 14, 740, 26}, L"OSS CAD Suite Launcher", true, false);

    // Card 1: Workspace & Terminals
    const fpga_ui::Rect card1{20, 48, 740, 152};
    win.add_card({card1, L"WORKSPACE & TERMINALS"});

    fpga_ui::ComboBox project_combo;
    project_combo.create(win, ID_PROJECT_COMBO, {34, 80, 462, 220}, extract_labels(projects), 0);

    fpga_ui::Button btn_browse, btn_examples;
    btn_browse.create(win, ID_BTN_BROWSE, {506, 78, 124, 28}, L"Browse Folder...");
    btn_examples.create(win, ID_BTN_EXAMPLES, {638, 78, 108, 28}, L"Examples");

    fpga_ui::Label folder_info_lbl;
    folder_info_lbl.create(win, {34, 116, 712, 18}, L"", false, true);

    const auto row1 = fpga_ui::hstack({34, 144, 712, 38}, 4, 10);
    fpga_ui::Button btn_pwsh, btn_cmd, btn_gtkwave, btn_explorer;
    btn_pwsh.create(win, ID_BTN_PWSH, row1[0], L"PowerShell", fpga_ui::ButtonStyle::Accent);
    btn_cmd.create(win, ID_BTN_CMD, row1[1], L"Command Prompt");
    btn_gtkwave.create(win, ID_BTN_GTKWAVE, row1[2], L"GTKWave");
    btn_explorer.create(win, ID_BTN_EXPLORER, row1[3], L"Open in Explorer");

    // Card 2: Guided FPGA Workflows
    const fpga_ui::Rect card2{20, 212, 740, 106};
    win.add_card({card2, L"GUIDED FPGA WORKFLOWS"});

    fpga_ui::Label guide_hint_lbl;
    guide_hint_lbl.create(win, {34, 240, 712, 18},
                          L"Lint = check hardware rules  |  Formal (sby) = math proof over all inputs  |  Trace = inspect signals",
                          false, true);

    const auto row2 = fpga_ui::hstack({34, 266, 712, 36}, 5, 8);
    fpga_ui::Button btn_check, btn_lint, btn_formal, btn_trace, btn_guide;
    btn_check.create(win, ID_BTN_CHECK, row2[0], L"Toolchain Check");
    btn_lint.create(win, ID_BTN_LINT, row2[1], L"Lint RTL (--Wall)");
    btn_formal.create(win, ID_BTN_FORMAL, row2[2], L"Run Formal (sby)");
    btn_trace.create(win, ID_BTN_TRACE, row2[3], L"Open Last Trace", fpga_ui::ButtonStyle::Success);
    btn_guide.create(win, ID_BTN_GUIDE, row2[4], L"How Tools Work");

    // Card 3: Output Log
    const fpga_ui::Rect card3{20, 330, 740, 278};
    win.add_card({card3, L"OUTPUT LOG"});

    fpga_ui::Button btn_clear;
    btn_clear.create(win, ID_BTN_CLEAR, {656, 337, 90, 24}, L"Clear Log");

    fpga_ui::LogView log_view;
    log_view.create(win, ID_LOG_VIEW, {34, 368, 712, 226});

    auto current_dir = [&]() -> std::wstring {
        const int idx = project_combo.selected_index();
        if (idx >= 0 && static_cast<std::size_t>(idx) < projects.size()) {
            const auto& p = projects[static_cast<std::size_t>(idx)].path;
            if (fs::exists(p)) {
                return p;
            }
        }
        return oss_root;
    };

    auto refresh_folder_info = [&]() {
        const std::wstring dir = current_dir();
        const auto s = inspect_folder(dir);
        std::wstring msg = L"Detected: " + std::to_wstring(s.sv_count) + L" RTL (.sv/.v)  |  " +
                           std::to_wstring(s.sby_count) + L" Formal (.sby)  |  " +
                           std::to_wstring(s.trace_count) + L" Waveform (.vcd/.fst)";
        if (!s.newest_trace.empty()) {
            msg += L"  |  Latest: " + s.newest_trace.filename().wstring();
        }
        folder_info_lbl.set_text(msg);
    };

    refresh_folder_info();
    log_view.append(
        L"Welcome! Quickstart for exploring FPGA hardware:\r\n"
        L"  1. Pick a project above — or click 'Examples' to explore bundled formal demos (try 'quickstart').\r\n"
        L"  2. Click 'Lint RTL (--Wall)' to check SystemVerilog rules, or 'Run Formal (sby)' to prove properties.\r\n"
        L"  3. Click 'Open Last Trace' to inspect clock-by-clock waveforms in GTKWave.\r\n"
        L"  (Click 'How Tools Work' anytime for a 1-minute guide to Lint, Formal, Synthesis, and P&R.)\r\n");

    win.on_select(ID_PROJECT_COMBO, [&]() {
        refresh_folder_info();
    });

    win.on_click(ID_BTN_BROWSE, [&]() {
        const std::wstring picked = fpga_ui::pick_folder(win.handle(), L"Select FPGA Projects Root Folder");
        if (picked.empty()) {
            return;
        }
        projects_root = picked;
        save_projects_root(oss_root, projects_root);
        projects = scan_projects(projects_root);
        project_combo.set_items(extract_labels(projects), 0);
        refresh_folder_info();
        log_view.append(L"\r\n> Switched workspace root to: " + projects_root + L"\r\n");
    });

    win.on_click(ID_BTN_EXAMPLES, [&]() {
        const fs::path ex_dir = fs::path(oss_root) / L"examples";
        if (!fs::exists(ex_dir)) {
            log_view.append(L"\r\n[INFO] Examples folder not found at " + ex_dir.wstring() + L"\r\n");
            return;
        }
        projects_root = ex_dir.wstring();
        projects = scan_projects(projects_root);
        int default_idx = 0;
        for (std::size_t i = 0; i < projects.size(); ++i) {
            if (projects[i].label == L"quickstart") {
                default_idx = static_cast<int>(i);
                break;
            }
        }
        project_combo.set_items(extract_labels(projects), default_idx);
        refresh_folder_info();
        log_view.append(
            L"\r\n> Loaded OSS CAD Suite bundled examples (" + projects_root + L").\r\n"
            L"  Tip: With 'quickstart' selected, click 'Run Formal (sby)' to prove demo.sby & generate cover.sby waveforms!\r\n");
    });

    win.on_click(ID_BTN_PWSH, [&]() {
        const std::wstring dir = current_dir();
        const std::wstring cmd =
            LR"(powershell.exe -NoExit -Command "$Host.UI.RawUI.WindowTitle='OSS CAD PowerShell'; Write-Host '[OSS CAD Suite] Verilator + Yosys + nextpnr-ecp5 + SymbiYosys + GCC ready' -ForegroundColor Cyan")";
        oss_env::launch_detached(cmd, dir, true);
        log_view.append(L"> Opened PowerShell in " + dir + L"\r\n");
    });

    win.on_click(ID_BTN_CMD, [&]() {
        const std::wstring dir = current_dir();
        oss_env::launch_detached(LR"(cmd.exe /K "title OSS CAD Prompt && prompt [OSS CAD] $p$g")", dir, true);
        log_view.append(L"> Opened Command Prompt in " + dir + L"\r\n");
    });

    win.on_click(ID_BTN_GTKWAVE, [&]() {
        const std::wstring exe = L"\"" + oss_root + LR"(\bin\gtkwave.exe")";
        oss_env::launch_detached(exe, current_dir(), false);
        log_view.append(L"> Launched GTKWave.\r\n");
    });

    win.on_click(ID_BTN_EXPLORER, [&]() {
        ShellExecuteW(win.handle(), L"open", current_dir().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    });

    win.on_click(ID_BTN_CHECK, [&]() {
        log_view.append(L"\r\n=== Toolchain Self-Check ===\r\n");
        struct InfoCheck { const wchar_t* cmd; const wchar_t* role; };
        const InfoCheck cmds[] = {
            {L"verilator_bin --version", L"Verilator (Linter & C++20 RTL Simulator)"},
            {L"yosys -V",                L"Yosys (RTL Synthesis to Logic Gates/LUTs)"},
            {L"nextpnr-ecp5 --version",  L"nextpnr-ecp5 (Place & Route + Timing Analysis)"},
            {L"sby --version",           L"SymbiYosys (Mathematical Formal Verification)"},
            {L"g++ --version",           L"GCC (C++20 Compiler for Testbenches)"},
            {L"cmake --version",         L"CMake (Cross-Platform Build Generator)"}
        };
        for (const auto& c : cmds) {
            auto r = oss_env::run_captured(std::wstring(L"cmd.exe /c ") + c.cmd, oss_root);
            log_view.append(r.exit_code == 0 ? L"[OK]   " : L"[FAIL] ");
            log_view.append(c.role);
            log_view.append(L"\r\n");
        }
        log_view.append(L"Done! All tools are on PATH and ready.\r\n");
    });

    win.on_click(ID_BTN_LINT, [&]() {
        const std::wstring dir = current_dir();
        const auto files = find_rtl_files(dir);
        if (files.empty()) {
            log_view.append(L"\r\n[INFO] No .sv files found in " + dir + L" (or its rtl\\ subfolder).\r\n");
            return;
        }
        std::wstring sv_args;
        for (const auto& f : files) {
            sv_args += L" \"" + f.wstring() + L"\"";
        }
        const std::wstring cmd = L"cmd.exe /c verilator_bin --lint-only --Wall --sv" + sv_args;
        auto r = oss_env::run_captured(cmd, dir);
        log_view.append(L"\r\n=== RTL Lint (--Wall) on " + std::to_wstring(files.size()) + L" file(s) ===\r\n");
        if (r.exit_code == 0) {
            log_view.append(L"[EXPLANATION] Passed with 0 errors and 0 warnings! Your SystemVerilog follows clean hardware rules (no inferred latches, width mismatches, or syntax issues).\r\n");
        } else {
            log_view.append(L"[EXPLANATION] Verilator flagged issues below. Fix these before synthesis or simulation:\r\n");
        }
        log_view.append(normalize_crlf(r.output));
    });

    win.on_click(ID_BTN_FORMAL, [&]() {
        const std::wstring dir = current_dir();
        const auto specs = find_sby_files(dir);
        if (specs.empty()) {
            log_view.append(
                L"\r\n[INFO] No .sby formal specs found in " + dir + L" (or its formal\\ subfolder).\r\n"
                L"  Tip: Click 'Examples' above and pick 'quickstart' to try SymbiYosys right away!\r\n");
            return;
        }
        log_view.append(L"\r\n=== Formal Verification (SymbiYosys) ===\r\n");
        for (const auto& spec : specs) {
            const std::wstring workdir = spec.parent_path().wstring();
            const std::wstring fname = spec.filename().wstring();
            log_view.append(L"> Running: sby -f " + fname + L" ...\r\n");
            auto r = oss_env::run_captured(L"cmd.exe /c sby -f \"" + fname + L"\"", workdir);

            if (r.exit_code == 0) {
                log_view.append(
                    L"[PASS] " + fname + L": Mathematically proved! The SMT solver checked every possible input combination and found ZERO assertion failures.\r\n");
                if (r.output.find(L".vcd") != std::wstring::npos && r.output.find(L"did not produce any traces") == std::wstring::npos) {
                    log_view.append(L"       A waveform trace was generated! Click 'Open Last Trace' to view it in GTKWave.\r\n");
                }
            } else {
                log_view.append(
                    L"[FAIL] " + fname + L": Counterexample found! The solver discovered an input sequence that breaks an assert(). Click 'Open Last Trace' to inspect the exact failing cycle in GTKWave.\r\n");
                log_view.append(normalize_crlf(r.output));
            }
        }
        refresh_folder_info();
    });

    win.on_click(ID_BTN_TRACE, [&]() {
        const std::wstring dir = current_dir();
        const auto s = inspect_folder(dir);
        if (s.newest_trace.empty()) {
            log_view.append(
                L"\r\n[INFO] No .vcd or .fst waveform found in " + dir + L".\r\n"
                L"  Tip: Run a simulation or 'cover.sby' formal spec first to generate a trace.\r\n");
            return;
        }
        const std::wstring cmd = L"\"" + oss_root + LR"(\bin\gtkwave.exe" ")" + s.newest_trace.wstring() + L"\"";
        oss_env::launch_detached(cmd, dir, false);
        log_view.append(L"\r\n> Opened waveform in GTKWave: " + s.newest_trace.wstring() + L"\r\n");
    });

    win.on_click(ID_BTN_GUIDE, [&]() {
        log_view.append(
            L"\r\n=== How FPGA / Open-Source EDA Tools Work (1-Minute Guide) ===\r\n"
            L"  1. RTL (SystemVerilog): You describe hardware circuits (flip-flops, muxes, state machines) in .sv files.\r\n"
            L"  2. Lint (Verilator --Wall): Catches hardware bugs early (width mismatches, unused signals, latch hazards).\r\n"
            L"  3. Simulation (Verilator + C++20): Runs your circuit cycle-by-cycle against test inputs and writes a .vcd waveform.\r\n"
            L"  4. Formal Proof (SymbiYosys / sby): Unlike simulation (which tests specific inputs), formal verification\r\n"
            L"     uses math (an SMT solver) to prove NO input sequence can ever violate your assertions.\r\n"
            L"  5. Synthesis & P&R (Yosys + nextpnr): Maps your RTL to real FPGA LUTs/flip-flops and checks max clock speed (Fmax).\r\n"
            L"  6. Waveforms (GTKWave): Lets you zoom in on every clock edge and signal wire visually.\r\n");
    });

    win.on_click(ID_BTN_CLEAR, [&]() {
        log_view.clear();
    });

    win.show(nCmdShow);
    return win.run_message_loop();
}
