#include "core/ytdlp_parse.h"

#include <algorithm>
#include <exception>
#include <filesystem>

namespace nt {
namespace {

std::string_view trim(std::string_view s) {
    auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (!s.empty() && ws(s.front())) s.remove_prefix(1);
    while (!s.empty() && ws(s.back())) s.remove_suffix(1);
    return s;
}

std::string cleanField(std::string_view s) {
    s = trim(s);
    if (s.empty() || s == "N/A" || s.starts_with("Unknown") || s == "NA") return {};
    return std::string(s);
}

}  // namespace

std::string stripAnsi(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\x1b' && i + 1 < s.size() && s[i + 1] == '[') {
            i += 2;
            while (i < s.size() && !((s[i] >= '@' && s[i] <= '~'))) ++i;
            continue;
        }
        out.push_back(s[i]);
    }
    return out;
}

std::optional<Progress> parseProgressLine(std::string_view rawLine) {
    const std::string line = stripAnsi(rawLine);
    constexpr std::string_view tag = "NT_P ";
    if (!std::string_view(line).starts_with(tag)) return std::nullopt;

    std::string_view rest = std::string_view(line).substr(tag.size());
    std::string_view parts[3];
    for (int i = 0; i < 3; ++i) {
        const auto bar = rest.find('|');
        parts[i] = rest.substr(0, bar);
        rest = (bar == std::string_view::npos) ? std::string_view{} : rest.substr(bar + 1);
    }

    Progress p;
    std::string pct(trim(parts[0]));
    if (!pct.empty() && pct.back() == '%') pct.pop_back();
    try {
        std::size_t used = 0;
        const double v = std::stod(pct, &used);
        if (used == pct.size() && v >= 0.0) p.percent = v > 100.0 ? 100.0 : v;
    } catch (const std::exception&) {
    }
    p.speed = cleanField(parts[1]);
    p.eta = cleanField(parts[2]);
    return p;
}

std::optional<std::string> parseTitleLine(std::string_view rawLine) {
    const std::string line = stripAnsi(rawLine);
    constexpr std::string_view tag = "NT_T ";
    if (!std::string_view(line).starts_with(tag)) return std::nullopt;
    auto t = trim(std::string_view(line).substr(tag.size()));
    if (t.empty()) return std::nullopt;
    return std::string(t);
}

std::optional<VideoInfo> parseInfoLine(std::string_view line) {
    const auto p1 = line.find('\t');
    if (p1 == std::string_view::npos) return std::nullopt;
    const auto p2 = line.find('\t', p1 + 1);
    if (p2 == std::string_view::npos) return std::nullopt;
    VideoInfo v;
    v.title = std::string(trim(line.substr(0, p1)));
    v.duration = cleanField(line.substr(p1 + 1, p2 - p1 - 1));
    v.thumbnail = cleanField(line.substr(p2 + 1));
    if (v.title.empty()) return std::nullopt;
    return v;
}

bool isErrorLine(std::string_view line) { return stripAnsi(line).starts_with("ERROR"); }

std::vector<std::string> buildInfoArgs(std::string_view url) {
    return {"--no-playlist", "--no-warnings", "--skip-download",
            "--print", "%(title)s\t%(duration_string)s\t%(thumbnail)s",
            std::string(url)};
}

std::vector<std::string> buildDownloadArgs(const DownloadTask& task) {
    std::vector<std::string> a = {
        "--no-playlist", "--newline", "--no-warnings",
        "--progress",
        "--progress-template", "download:NT_P %(progress._percent_str)s|%(progress._speed_str)s|%(progress._eta_str)s",
        "--print", "before_dl:NT_T %(title)s",
        "--concurrent-fragments", "4",
        "--windows-filenames", "--trim-filenames", "180",
        // Scratch directory per format: parallel jobs never share files and retries can resume.
        "-P", workDirFor(task),
        "-o", "%(title)s.%(ext)s",
    };

    const std::string& f = task.format;
    auto video = [&](const char* height) {
        if (height) {
            const std::string h = std::string("[height<=") + height + "]";
            a.insert(a.end(), {"-f", "bv*" + h + "+ba/b" + h + "/b"});
        } else {
            a.insert(a.end(), {"-f", "bv*+ba/b"});
        }
        a.insert(a.end(), {"--merge-output-format", "mp4"});
    };

    if (f == "mp3") {
        a.insert(a.end(), {"-x", "--audio-format", "mp3", "--audio-quality", "0"});
    } else if (f == "m4a") {
        a.insert(a.end(), {"-f", "ba[ext=m4a]/ba", "-x", "--audio-format", "m4a"});
    } else if (f == "mp4-1080") {
        video("1080");
    } else if (f == "mp4-720") {
        video("720");
    } else if (f == "mp4-480") {
        video("480");
    } else {
        video(nullptr);
    }

    a.push_back(task.url);
    return a;
}


std::string workDirFor(const DownloadTask& task) {
    return (std::filesystem::path(task.outputDir) / ".nevara" / (task.format.empty() ? "mp4" : task.format))
        .generic_string();
}

std::vector<std::string> finalizeDownload(const std::string& workDir, const std::string& outputDir) {
    namespace fs = std::filesystem;
    std::vector<std::string> moved;
    std::error_code ec;
    if (!fs::is_directory(workDir, ec)) return moved;
    fs::create_directories(outputDir, ec);

    auto isPartial = [](const std::string& name) {
        for (const char* suf : {".part", ".ytdl", ".temp", ".tmp"})
            if (name.size() >= std::char_traits<char>::length(suf) &&
                name.compare(name.size() - std::char_traits<char>::length(suf), std::string::npos, suf) == 0)
                return true;
        return false;
    };

    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(workDir, ec))
        if (e.is_regular_file(ec) && !isPartial(e.path().filename().string())) files.push_back(e.path());
    std::sort(files.begin(), files.end());

    for (const auto& src : files) {
        fs::path dst = fs::path(outputDir) / src.filename();
        for (int n = 1; fs::exists(dst, ec); ++n) {
            dst = fs::path(outputDir) /
                  (src.stem().string() + " (" + std::to_string(n) + ")" + src.extension().string());
        }
        fs::rename(src, dst, ec);
        if (ec) {  // different filesystem: copy + delete
            ec.clear();
            fs::copy_file(src, dst, ec);
            if (!ec) fs::remove(src, ec);
        }
        if (!ec) moved.push_back(dst.generic_string());
    }

    fs::remove(workDir, ec);                                  // only succeeds when empty
    fs::remove(fs::path(workDir).parent_path(), ec);          // .nevara
    return moved;
}

}  // namespace nt
