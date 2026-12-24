// The handover from Neon Tide to Borderline, end to end on Windows (or Wine) without a graphics card: this program is the
// driver and also the game that takes over. The driver copies itself into a build folder as Borderline.exe, writes the
// record Borderline's own tools write (install.json), starts the real NeonTide.exe with a data folder of its own and
// checks which game ran, how often, from which folder, and what the log says.
// Build and run (a Visual Studio prompt, from the repository root, after build.bat):
//   cl /nologo /std:c++17 /utf-8 /O2 /EHsc tests\updater\handover_test.cpp /Fe:build\handover_test.exe /Fo:build\ user32.lib shell32.lib
//   build\handover_test.exe bin\NeonTide.exe
// It also goes through what a player sees: an older build installs this one, which hands over. The older build is a copy of
// this one with another commit, or a real one:
//   build\handover_test.exe new\NeonTide.exe <new's 40-digit commit> old\NeonTide.exe <old's 40-digit commit>
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include "../../src/platform/update_logic.cpp"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace Updater;

static int checks = 0, failures = 0;
#define EXPECT(cond) do { ++checks; if (!(cond)) { \
    ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #cond); std::fflush(stdout); \
} } while (0)

static std::string readFile(const std::wstring& path) {
    std::string out;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return out;
    std::vector<char> buf(1 << 20);
    DWORD got = 0;
    while (ReadFile(f, buf.data(), (DWORD)buf.size(), &got, nullptr) && got > 0) out.append(buf.data(), got);
    CloseHandle(f);
    return out;
}

static bool writeFile(const std::wstring& path, const std::string& data, bool append = false) {
    HANDLE f = CreateFileW(path.c_str(), append ? FILE_APPEND_DATA : GENERIC_WRITE, FILE_SHARE_READ, nullptr, append ? OPEN_ALWAYS : CREATE_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    BOOL ok = WriteFile(f, data.data(), (DWORD)data.size(), &wrote, nullptr);
    CloseHandle(f);
    return ok && wrote == data.size();
}

static bool exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

static std::string utf8(const std::wstring& w) {
    int n = w.empty() ? 0 : WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s((size_t)n, '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

static std::wstring fullPath(const std::wstring& p) {
    wchar_t buf[1024];
    DWORD n = GetFullPathNameW(p.c_str(), 1024, buf, nullptr);
    return n > 0 && n < 1024 ? std::wstring(buf, n) : p;
}

static void removeTree(const std::wstring& path) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((path + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            std::wstring name = fd.cFileName;
            if (name == L"." || name == L"..") continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) removeTree(path + L"\\" + name);
            else DeleteFileW((path + L"\\" + name).c_str());
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(path.c_str());
}

static size_t countOf(const std::string& text, const std::string& what) {
    size_t n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size())) n++;
    return n;
}

// ------------------------------------------------------------------------------------------------------------------
// The game that takes over: writes a line to ran.txt in the folder it was started in, then does what fake.txt next to it
// says: "ms=<how long it runs>", "exit=<exit code>", "window=1" (it shows a window meanwhile)
static LRESULT CALLBACK fakeWindow(HWND w, UINT m, WPARAM a, LPARAM b) { return DefWindowProcW(w, m, a, b); }

static int fakeGame(const std::wstring& self) {
    std::string orders = readFile(self.substr(0, self.find_last_of(L'\\')) + L"\\fake.txt");
    auto number = [&](const char* key) {
        size_t at = orders.find(key);
        return at == std::string::npos ? 0ul : std::strtoul(orders.c_str() + at + std::strlen(key), nullptr, 0);
    };
    if (number("window=")) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = fakeWindow;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"HandoverTestGame";
        RegisterClassW(&wc);
        CreateWindowExW(0, wc.lpszClassName, L"Handover test", WS_POPUP | WS_VISIBLE, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);
    }
    wchar_t cwd[1024] = {};
    GetCurrentDirectoryW(1024, cwd);
    writeFile(L"ran.txt", "ran in " + utf8(cwd) + "\r\n", true);
    ULONGLONG end = GetTickCount64() + number("ms=");
    while (GetTickCount64() < end) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        Sleep(10);
    }
    return (int)number("exit=");
}

// Makes the copy of this test a window program, as the real game is one: Windows gives a console program a visible console
// window of its own, which Neon Tide would take for the game's window
static bool makeWindowProgram(const std::wstring& exe) {
    std::string b = readFile(exe);
    DWORD pe = 0;
    if (b.size() < 0x40) return false;
    std::memcpy(&pe, &b[0x3C], sizeof(pe));
    size_t at = pe + sizeof(DWORD) + sizeof(IMAGE_FILE_HEADER) + offsetof(IMAGE_OPTIONAL_HEADER64, Subsystem);
    WORD subsystem = IMAGE_SUBSYSTEM_WINDOWS_GUI;
    if (at + sizeof(subsystem) > b.size()) return false;
    std::memcpy(&b[at], &subsystem, sizeof(subsystem));
    return writeFile(exe, b);
}

// ------------------------------------------------------------------------------------------------------------------
struct Run {
    HANDLE process = nullptr;
    ULONGLONG start = 0;
};

static Run startProgram(const std::wstring& exe, const std::wstring& args) {
    std::wstring cmd = L"\"" + exe + L"\" " + args;
    std::vector<wchar_t> line(cmd.begin(), cmd.end());
    line.push_back(L'\0');
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    Run r;
    r.start = GetTickCount64();
    if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        std::printf("cannot start %s (error %lu)\n", utf8(exe).c_str(), GetLastError());
        return r;
    }
    CloseHandle(pi.hThread);
    r.process = pi.hProcess;
    return r;
}

// The exit code; -1 when it did not start, -2 when it still ran after the timeout (then it is ended: with no graphics
// card Neon Tide's own start stops at a message box)
static int finish(Run& r, DWORD timeoutMs) {
    if (!r.process) return -1;
    DWORD code = 0;
    int result = -2;
    if (WaitForSingleObject(r.process, timeoutMs) == WAIT_OBJECT_0 && GetExitCodeProcess(r.process, &code)) result = (int)code;
    else {
        TerminateProcess(r.process, 99);
        WaitForSingleObject(r.process, 10000);
    }
    CloseHandle(r.process);
    r.process = nullptr;
    return result;
}

// Ends the programs that run from this exe (an update starts one that is not this test's child)
static void endPrograms(const std::wstring& exe) {
    HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e = {};
    e.dwSize = sizeof(e);
    for (BOOL ok = Process32FirstW(all, &e); ok; ok = Process32NextW(all, &e)) {
        HANDLE p = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID);
        wchar_t path[1024];
        DWORD n = 1024;
        if (p && QueryFullProcessImageNameW(p, 0, path, &n) && _wcsicmp(path, exe.c_str()) == 0 && TerminateProcess(p, 99)) WaitForSingleObject(p, 10000);
        if (p) CloseHandle(p);
    }
    CloseHandle(all);
}

struct Rig {
    std::wstring self, dir, data, build, neon;   // this program; the test's folder; --datadir; Borderline's folder; the exe
    std::string exeSha;
    long long exeSize = 0;
    std::string commit = std::string(40, 'a');

    std::wstring record() const { return data + L"\\Borderline\\install.json"; }
    std::wstring failedNote() const { return data + L"\\updates\\borderline_failed.txt"; }
    std::wstring startedNote() const { return data + L"\\updates\\borderline_started.txt"; }
    size_t ran() const { return countOf(readFile(build + L"\\ran.txt"), "ran in " + utf8(build) + "\r\n"); }
    size_t ranAnywhere() const { return countOf(readFile(build + L"\\ran.txt"), "ran in "); }
    std::string log() const { return readFile(data + L"\\log.txt"); }
    bool logHas(const char* text) const { return log().find(text) != std::string::npos; }
    void orders(const char* text) const { writeFile(build + L"\\fake.txt", text); }

    // The record as Borderline's publish step writes it; `from` and `to` change it
    void writeRecord(const std::string& from = "", const std::string& to = "") {
        std::string root = utf8(build), escaped;
        for (char c : root) escaped += c == '\\' ? std::string("\\\\") : std::string(1, c);
        std::string t = "{\r\n  \"product\": \"Borderline\",\r\n  \"version\": \"0.1.0\",\r\n  \"commit\": \"" + commit +
                        "\",\r\n  \"replaces\": [\"NeonTide\"],\r\n  \"root\": \"" + escaped + "\",\r\n  \"exe\": \"Borderline.exe\",\r\n  \"exe_size\": " +
                        std::to_string(exeSize) + ",\r\n  \"exe_sha256\": \"" + exeSha +
                        "\",\r\n  \"files\": [{\"path\": \"Borderline/Content/Paks/a.pak\", \"size\": 5}, {\"path\": \"Borderline.exe\", \"size\": " +
                        std::to_string(exeSize) + "}]\r\n}\r\n";
        if (!from.empty()) {
            size_t at = t.find(from);
            if (at == std::string::npos) std::printf("the record has no %s\n", from.c_str());
            else t.replace(at, from.size(), to);
        }
        writeFile(record(), t);
    }
    std::wstring args(const std::wstring& more) const { return L"--datadir=\"" + data + L"\" " + more; }
    int test(const std::wstring& more = L"") {
        Run r = startProgram(neon, args(L"--handover-test " + more));
        return finish(r, 60000);
    }
    // A usual start that opens Neon Tide: its log gets as far as the graphics, with or without a graphics card ("Direct3D 12
    // device created", or "Neon Tide requires Direct3D 12"). It is ended then.
    bool opensNeonTide() {
        DeleteFileW((data + L"\\log.txt").c_str());
        Run r = startProgram(neon, args(L"--update-url=http://127.0.0.1:9"));
        while (!logHas("Direct3D 12") && GetTickCount64() - r.start < 30000 && WaitForSingleObject(r.process, 100) == WAIT_TIMEOUT) {}
        finish(r, 0);
        return logHas("Direct3D 12");
    }
};

static bool waitUntil(DWORD timeoutMs, const std::vector<bool (*)(const Rig&, size_t)>& all, const Rig& rig, size_t n) {
    for (ULONGLONG end = GetTickCount64() + timeoutMs; GetTickCount64() < end; Sleep(50)) {
        bool ok = true;
        for (auto f : all) ok = ok && f(rig, n);
        if (ok) return true;
    }
    return false;
}
static bool ranTimes(const Rig& rig, size_t n) { return rig.ran() >= n; }

static void testHandover(Rig& rig) {
    // no record: Neon Tide starts, as on every PC without Borderline
    EXPECT(rig.test() == 1 && rig.ranAnywhere() == 0 && rig.logHas("there is no Borderline build on this PC"));
    EXPECT(rig.opensNeonTide());
    // a build that is ready takes its place, from its own folder, at every start
    rig.writeRecord();
    EXPECT(rig.test() == 0 && rig.ran() == 1 && rig.ranAnywhere() == 1);
    EXPECT(rig.logHas("Handover: started Borderline 0.1.0 (aaaaaaa)") && exists(rig.startedNote()) && !exists(rig.failedNote()));
    EXPECT(rig.test() == 0 && rig.ran() == 2);
    // a record in UTF-8 with a byte order mark (Windows PowerShell writes one)
    writeFile(rig.record(), "\xEF\xBB\xBF" + readFile(rig.record()));
    EXPECT(rig.test() == 0 && rig.ran() == 3);

    // the player's choice: Neon Tide
    EXPECT(rig.test(L"--neon-tide") == 1 && rig.test(L"--no-update") == 1 && rig.test(L"--autotest=1") == 1);
    writeFile(rig.data + L"\\settings.ini", "auto_update=0\n");
    EXPECT(rig.test() == 1 && rig.logHas("Automatic Updates is off"));
    DeleteFileW((rig.data + L"\\settings.ini").c_str());

    // a build that is not meant for players yet, or not whole
    rig.writeRecord("[\"NeonTide\"]", "[]");
    EXPECT(rig.test() == 1);
    rig.writeRecord("\"size\": 5", "\"size\": 6");
    EXPECT(rig.test() == 1 && rig.logHas("a.pak has 5 bytes instead of 6"));
    rig.writeRecord("a.pak", "b.pak");
    EXPECT(rig.test() == 1 && rig.logHas("b.pak is missing"));
    rig.writeRecord("a.pak", "../../../../a.pak");
    EXPECT(rig.test() == 1);
    rig.writeRecord("\"exe_size\": ", "\"exe_size\": 1");
    EXPECT(rig.test() == 1);
    rig.writeRecord(rig.exeSha, std::string(64, 'b'));
    EXPECT(rig.test() == 1 && rig.logHas("does not have its SHA-256"));
    writeFile(rig.record(), "{\"product\": \"Borderline\", ");
    EXPECT(rig.test() == 1 && rig.logHas("not JSON"));
    EXPECT(rig.ranAnywhere() == 3 && !exists(rig.failedNote()));

    // a build that does not start: Neon Tide does, and that build is not tried again by itself
    rig.writeRecord();
    rig.orders("exit=3");
    EXPECT(rig.test() == 2 && rig.ran() == 4 && exists(rig.failedNote()));
    EXPECT(rig.test() == 1 && rig.ran() == 4 && rig.logHas("it did not start last time (it closed after"));
    EXPECT(rig.opensNeonTide() && rig.ran() == 4);
    // "Start Borderline" in the main menu tries it again
    SetEnvironmentVariableW(L"NEONTIDE_HANDOVER", L"1");
    EXPECT(rig.test() == 2 && rig.ran() == 5);
    SetEnvironmentVariableW(L"NEONTIDE_HANDOVER", nullptr);
    // and so does a newer build, which forgets the note once it ran (here one of the same commit: another file, another size)
    rig.writeRecord("\"size\": 5}", "\"size\": 6}");
    writeFile(rig.build + L"\\Borderline\\Content\\Paks\\a.pak", "123456");
    rig.orders("exit=0");
    EXPECT(rig.test() == 0 && rig.ran() == 6 && !exists(rig.failedNote()));
    // Shift was down
    SetEnvironmentVariableW(L"NEONTIDE_HANDOVER", L"0");
    EXPECT(rig.test() == 1 && rig.ran() == 6 && rig.logHas("Shift was held down"));
    SetEnvironmentVariableW(L"NEONTIDE_HANDOVER", nullptr);
    writeFile(rig.build + L"\\Borderline\\Content\\Paks\\a.pak", "12345");

    // it runs already: a second start opens no second one (first without a window yet, then with one), and leaves the first
    // one's log alone. Next time the first message stays away even if the PC goes off meanwhile.
    for (int window = 0; window < 2; window++) {
        rig.writeRecord();
        rig.orders(window ? "window=1 ms=15000" : "ms=8000");
        DeleteFileW(rig.startedNote().c_str());
        size_t before = rig.ran();
        Run first = startProgram(rig.neon, rig.args(L"--handover-test"));
        EXPECT(waitUntil(30000, {ranTimes}, rig, before + 1) && exists(rig.startedNote()));
        ULONGLONG t = GetTickCount64();
        EXPECT(rig.test() == 0 && GetTickCount64() - t < 6000);
        EXPECT(rig.logHas("Borderline is running already") && rig.logHas("without a window yet") == (window == 0));
        if (window) {   // a usual second start ends by itself, too: no Neon Tide next to Borderline
            Run again = startProgram(rig.neon, rig.args(L"--update-url=http://127.0.0.1:9"));
            EXPECT(finish(again, 30000) == 0 && rig.logHas("the start that opened it looks for updates") && !rig.logHas("Direct3D 12"));
        }
        EXPECT(finish(first, 30000) == 0 && rig.ran() == before + 1);
        std::string log = rig.log();
        EXPECT(log.find('\0') == std::string::npos && log.find("Handover: started Borderline") < log.find("Handover: Borderline closed"));
    }

    // a new build that crashes, and its error box stays open for more than a minute: it did not start
    size_t before = rig.ran();
    rig.commit = std::string(40, 'd');
    rig.writeRecord();
    rig.orders("ms=61000 exit=3");
    Run slow = startProgram(rig.neon, rig.args(L"--handover-test"));
    EXPECT(finish(slow, 90000) == 2 && rig.ran() == before + 1 && exists(rig.failedNote()));
    DeleteFileW(rig.failedNote().c_str());
    rig.orders("exit=0");

    // a usual start, not a test run: Borderline runs, and afterwards this process looks for Neon Tide's updates (here at
    // an address where nobody answers) and ends without having opened a window
    before = rig.ran();
    Run start = startProgram(rig.neon, rig.args(L"--update-url=http://127.0.0.1:9"));
    EXPECT(finish(start, 90000) == 0 && rig.ran() == before + 1);
    std::string log = rig.log();
    size_t closed = log.find("Handover: Borderline closed");
    EXPECT(closed != std::string::npos && log.find("Updater: ", closed) != std::string::npos && log.find("no update check", closed) == std::string::npos);
}

// The whole way: the player's old build has the new one built and pending, installs it at this start, and the new build,
// which knows the handover, starts Borderline
static void testUpdateThenHandover(Rig& rig, const std::string& oldBytes, const std::string& oldCommit, const std::string& newCommit) {
    std::wstring game = rig.dir + L"\\game";
    CreateDirectoryW(game.c_str(), nullptr);
    std::wstring exe = game + L"\\NeonTide.exe", pending = exe + L".pending";
    std::string bytes = readFile(rig.neon);
    PortableSha256 h;
    h.add(bytes.data(), bytes.size());
    PendingInfo info;
    info.commit = newCommit;
    info.from = oldCommit;
    info.sha256 = h.hex();
    info.size = (long long)bytes.size();
    info.toolchain = "test";
    auto prepare = [&] { return writeFile(exe, oldBytes) && writeFile(pending, bytes) && writeFile(pending + L".json", pendingToJson(info)); };
    rig.writeRecord();
    size_t before = rig.ran();
    // the player holds Shift only for the moment the old build runs: the new one still opens Neon Tide (older builds do not
    // pass this on, so only a copy of this one is asked)
    if (oldBytes.size() == bytes.size()) {
        EXPECT(prepare());
        SetEnvironmentVariableW(L"NEONTIDE_HANDOVER", L"0");
        Run start = startProgram(exe, rig.args(L"--update-url=http://127.0.0.1:9"));
        SetEnvironmentVariableW(L"NEONTIDE_HANDOVER", nullptr);
        EXPECT(finish(start, 60000) == 0);
        for (int i = 0; i < 300 && !rig.logHas("Direct3D 12"); i++) Sleep(100);
        EXPECT(rig.logHas("Updater: now running") && rig.logHas("Shift was held down") && rig.logHas("Direct3D 12") && rig.ran() == before);
        endPrograms(exe);
    }
    EXPECT(prepare());
    Run start = startProgram(exe, rig.args(L"--update-url=http://127.0.0.1:9"));
    EXPECT(finish(start, 60000) == 0);
    EXPECT(waitUntil(60000, {ranTimes}, rig, before + 1));
    // the new build's process ends too, once its own look for updates is over: then its exe can be deleted
    std::string log;
    for (int i = 0; i < 600; i++) {
        log = rig.log();
        size_t closed = log.find("Handover: Borderline closed");
        if (closed != std::string::npos && log.find("Updater: ", closed) != std::string::npos) break;
        Sleep(100);
    }
    EXPECT(log.find("Updater: installed " + shortCommit(newCommit) + " over " + shortCommit(oldCommit)) != std::string::npos);
    EXPECT(log.find("Updater: now running " + shortCommit(newCommit)) != std::string::npos);
    EXPECT(log.find("Handover: started Borderline") != std::string::npos && rig.ran() == before + 1);
    EXPECT(readFile(exe) == bytes && !exists(pending));
    bool ended = false;
    for (int i = 0; i < 600 && !ended; i++) {
        ended = DeleteFileW(exe.c_str()) != 0;
        if (!ended) Sleep(100);
    }
    EXPECT(ended);
}

static int realMain() {
    wchar_t buf[1024];
    DWORD n = GetModuleFileNameW(nullptr, buf, 1024);
    std::wstring self(buf, n);
    size_t slash = self.find_last_of(L'\\');
    if (_wcsicmp(self.c_str() + slash + 1, L"Borderline.exe") == 0) return fakeGame(self);

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv || (argc != 2 && argc != 5)) {
        std::printf("usage: handover_test.exe <NeonTide.exe> [<its commit> <an older NeonTide.exe> <that one's commit>]\n");
        return 2;
    }
    Rig rig;
    rig.self = self;
    rig.neon = fullPath(argv[1]);
    wchar_t temp[1024];
    n = GetTempPathW(1024, temp);
    rig.dir = fullPath(std::wstring(temp, n) + L"neontide handover " + std::to_wstring(GetCurrentProcessId()));
    rig.data = rig.dir + L"\\data";
    rig.build = rig.dir + L"\\Builds\\Latest";
    removeTree(rig.dir);   // (left by a run that was ended)
    for (const wchar_t* d : {L"", L"\\data", L"\\data\\Borderline", L"\\data\\updates", L"\\Builds", L"\\Builds\\Latest", L"\\Builds\\Latest\\Borderline",
                             L"\\Builds\\Latest\\Borderline\\Content", L"\\Builds\\Latest\\Borderline\\Content\\Paks"})
        CreateDirectoryW((rig.dir + d).c_str(), nullptr);
    EXPECT(exists(rig.neon) && CopyFileW(self.c_str(), (rig.build + L"\\Borderline.exe").c_str(), FALSE) && makeWindowProgram(rig.build + L"\\Borderline.exe"));
    EXPECT(writeFile(rig.build + L"\\Borderline\\Content\\Paks\\a.pak", "12345"));
    std::string bytes = readFile(rig.build + L"\\Borderline.exe");
    PortableSha256 h;
    h.add(bytes.data(), bytes.size());
    rig.exeSha = h.hex();
    rig.exeSize = (long long)bytes.size();
    if (failures == 0) testHandover(rig);
    std::string commit = argc == 5 ? utf8(argv[2]) : std::string(), log = rig.log();
    if (commit.empty()) {   // the exe says it at the start of each log
        size_t at = log.find(", commit ");
        if (at != std::string::npos) commit = log.substr(at + 9, 40);
    }
    const bool update = isCommitSha(commit);
    if (failures == 0 && update) {
        std::string older = readFile(argc == 5 ? fullPath(argv[3]) : rig.neon), olderCommit = argc == 5 ? utf8(argv[4]) : std::string(40, '1');
        if (argc == 2)
            for (size_t at = older.find(commit); at != std::string::npos; at = older.find(commit, at + 40)) older.replace(at, 40, olderCommit);
        testUpdateThenHandover(rig, older, olderCommit, commit);
    }
    if (failures) std::printf("--- the last log ---\n%s--------------------\n", rig.log().c_str());
    removeTree(rig.dir);
    LocalFree(argv);
    if (failures) {
        std::printf("Handover test: %d of %d checks failed.\n", failures, checks);
        return 1;
    }
    std::printf("Handover test passed (%d checks, %s the update of an older build).\n", checks, update ? "with" : "without");
    return 0;
}

int main() { return realMain(); }
