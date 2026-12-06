#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "platform/api/platform.h"

namespace nt::platform {
namespace {

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

// Quoting rules of CommandLineToArgvW / the MSVC runtime.
std::wstring quoteArg(const std::wstring& a) {
    if (!a.empty() && a.find_first_of(L" \t\n\v\"") == std::wstring::npos) return a;
    std::wstring q = L"\"";
    for (auto it = a.begin();; ++it) {
        std::size_t backslashes = 0;
        while (it != a.end() && *it == L'\\') {
            ++it;
            ++backslashes;
        }
        if (it == a.end()) {
            q.append(backslashes * 2, L'\\');
            break;
        }
        if (*it == L'"') {
            q.append(backslashes * 2 + 1, L'\\');
            q.push_back(L'"');
        } else {
            q.append(backslashes, L'\\');
            q.push_back(*it);
        }
    }
    q.push_back(L'"');
    return q;
}

class WindowsProcess final : public IProcess {
public:
    WindowsProcess() {
        // Make Python-based tools (yt-dlp) emit UTF-8 on pipes.
        SetEnvironmentVariableA("PYTHONIOENCODING", "utf-8");
        SetEnvironmentVariableA("PYTHONUTF8", "1");
    }

    int run(const std::string& program, const std::vector<std::string>& args,
            const LineHandler& onLine, const std::atomic<bool>* cancel) override {
        SECURITY_ATTRIBUTES sa{};
        sa.nLength = sizeof sa;
        sa.bInheritHandle = TRUE;

        HANDLE rd = nullptr;
        HANDLE wr = nullptr;
        if (!CreatePipe(&rd, &wr, &sa, 0)) return kSpawnFailed;
        SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

        HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                                 OPEN_EXISTING, 0, nullptr);

        std::wstring cmd = quoteArg(widen(program));
        for (const auto& a : args) {
            cmd.push_back(L' ');
            cmd += quoteArg(widen(a));
        }

        STARTUPINFOW si{};
        si.cb = sizeof si;
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = nul;
        si.hStdOutput = wr;
        si.hStdError = wr;

        PROCESS_INFORMATION pi{};
        const BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE,
                                       CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
        CloseHandle(wr);
        if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
        if (!ok) {
            CloseHandle(rd);
            return kSpawnFailed;
        }

        std::string buffer;
        char chunk[4096];
        bool killed = false;

        auto flushLines = [&] {
            std::size_t pos;
            while ((pos = buffer.find('\n')) != std::string::npos) {
                std::size_t end = pos;
                if (end > 0 && buffer[end - 1] == '\r') --end;
                if (onLine) onLine(std::string_view(buffer).substr(0, end));
                buffer.erase(0, pos + 1);
            }
        };

        for (;;) {
            if (cancel && cancel->load() && !killed) {
                TerminateProcess(pi.hProcess, 1);
                killed = true;
            }
            DWORD avail = 0;
            if (!PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr)) break;
            if (avail == 0) {
                if (WaitForSingleObject(pi.hProcess, 40) == WAIT_OBJECT_0) {
                    if (!PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr) || avail == 0) break;
                } else {
                    continue;
                }
            }
            DWORD n = 0;
            const DWORD want = std::min<DWORD>(avail, sizeof chunk);
            if (!ReadFile(rd, chunk, want, &n, nullptr) || n == 0) break;
            buffer.append(chunk, n);
            flushLines();
        }
        if (!buffer.empty() && onLine) {
            if (buffer.back() == '\r') buffer.pop_back();
            onLine(buffer);
        }

        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = 0;
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        CloseHandle(rd);

        if (killed) return kCancelled;
        return static_cast<int>(code);
    }
};

}  // namespace

std::unique_ptr<IProcess> createProcess() { return std::make_unique<WindowsProcess>(); }

}  // namespace nt::platform
