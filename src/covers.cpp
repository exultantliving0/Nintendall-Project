#include "covers.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cstring>
#include <condition_variable>
#include <deque>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>
#include <vector>

#include "http.hpp"
#include "png.hpp"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP  // custom covers (made into PNG pictures)
#define STBI_ONLY_GIF
#define STBI_NO_STDIO
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace fs = std::filesystem;

namespace {

constexpr auto kRetryMissing = std::chrono::hours(24 * 7);  // look again for covers that weren't found
constexpr auto kIndexAge = std::chrono::hours(24 * 30);     // refresh libretro's list of names monthly

struct Request {
    std::string key;  // the game's path
    System system;
    std::string fileName, title;
    fs::path folder;  // the console's Box Covers and Manuals folder
};

struct Image {
    std::string key;
    unsigned generation = 0;
    std::vector<uint8_t> rgba;
    int w = 0, h = 0;
    fs::path file;  // the picture it came from ("" = no cover)
    bool retry = false;  // couldn't be looked up (no internet, or the server had a problem): try again later
};

const char* kCoverExts[] = {".png", ".jpg", ".jpeg"};

// ---------------------------------------------------------------------------
// Files

bool readFile(const fs::path& p, std::vector<uint8_t>& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), {});
    return true;
}

void writeFile(const fs::path& p, const void* data, size_t size) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    const fs::path tmp = p.u8string() + ".part";
    {
        std::ofstream f(tmp, std::ios::binary);
        f.write(static_cast<const char*>(data), std::streamsize(size));
        if (!f) return;
    }
    fs::rename(tmp, p, ec);
}

bool olderThan(const fs::path& p, fs::file_time_type::duration age) {
    std::error_code ec;
    const auto t = fs::last_write_time(p, ec);
    return ec || fs::file_time_type::clock::now() - t > age;
}

std::string safeFileName(const std::string& s) {
    std::string out;
    for (const unsigned char c : s) {
        if (out.size() >= 120) break;
        out += (std::isalnum(c) || c >= 0x80 || std::strchr(" -_.()[]!,&'+", char(c))) ? char(c) : '_';
    }
    return out;
}

bool isImage(const std::vector<uint8_t>& b) {
    return (b.size() > 8 && b[0] == 0x89 && b[1] == 'P' && b[2] == 'N' && b[3] == 'G') ||
           (b.size() > 3 && b[0] == 0xFF && b[1] == 0xD8 && b[2] == 0xFF);
}

// ---------------------------------------------------------------------------
// Pictures

// Shrinks an RGBA picture to dw x dh, averaging every source pixel each one covers (sharp, no
// shimmer). Colors are weighted by alpha so see-through edges don't go dark. Both passes go along
// the rows (fast on big pictures).
std::vector<uint8_t> resizeArea(const uint8_t* src, int w, int h, int dw, int dh) {
    // Which source pixels each output pixel covers along one side, and how much of each.
    struct Span {
        int first = 0;
        std::vector<float> weights;
    };
    auto spans = [](int n, int dn) {
        std::vector<Span> out(static_cast<size_t>(dn));
        const double step = double(n) / dn;
        for (int i = 0; i < dn; ++i) {
            const double a = i * step, b = a + step;
            out[size_t(i)].first = int(a);
            for (int j = int(a); j < n && j < b; ++j)
                out[size_t(i)].weights.push_back(float((std::min(b, double(j + 1)) - std::max(a, double(j))) / step));
        }
        return out;
    };
    const std::vector<Span> xs = spans(w, dw), ys = spans(h, dh);

    // Horizontal pass into floats (premultiplied by alpha).
    std::vector<float> mid(size_t(dw) * h * 4);
    std::vector<float> row(size_t(w) * 4);
    for (int y = 0; y < h; ++y) {
        const uint8_t* p = src + size_t(y) * w * 4;
        for (int x = 0; x < w; ++x, p += 4) {
            const float a = p[3] / 255.0f;
            float* r = &row[size_t(x) * 4];
            r[0] = p[0] * a;
            r[1] = p[1] * a;
            r[2] = p[2] * a;
            r[3] = p[3];
        }
        float* m = &mid[size_t(y) * dw * 4];
        for (int x = 0; x < dw; ++x, m += 4) {
            const Span& sp = xs[size_t(x)];
            const float* r = &row[size_t(sp.first) * 4];
            for (const float wt : sp.weights) {
                m[0] += wt * r[0];
                m[1] += wt * r[1];
                m[2] += wt * r[2];
                m[3] += wt * r[3];
                r += 4;
            }
        }
    }
    // Vertical pass, one output row at a time.
    std::vector<uint8_t> out(size_t(dw) * dh * 4);
    std::vector<float> acc(size_t(dw) * 4);
    for (int y = 0; y < dh; ++y) {
        std::fill(acc.begin(), acc.end(), 0.0f);
        const Span& sp = ys[size_t(y)];
        for (size_t k = 0; k < sp.weights.size(); ++k) {
            const float wt = sp.weights[k];
            const float* m = &mid[size_t(sp.first + int(k)) * dw * 4];
            for (size_t i = 0; i < acc.size(); ++i) acc[i] += wt * m[i];
        }
        uint8_t* o = &out[size_t(y) * dw * 4];
        for (int x = 0; x < dw; ++x, o += 4) {
            const float* c = &acc[size_t(x) * 4];
            const float a = c[3] / 255.0f;
            for (int k = 0; k < 3; ++k) o[k] = uint8_t(std::clamp(a > 0 ? c[k] / a : 0.0f, 0.0f, 255.0f) + 0.5f);
            o[3] = uint8_t(std::clamp(c[3], 0.0f, 255.0f) + 0.5f);
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// libretro thumbnails: thumbnails.libretro.com/<system>/Named_Boxarts/<No-Intro name>.png

const char* libretroSystem(System s) {
    switch (s) {
    case System::NES: return "Nintendo - Nintendo Entertainment System";
    case System::FDS: return "Nintendo - Family Computer Disk System";
    case System::SNES: return "Nintendo - Super Nintendo Entertainment System";
    case System::N64: return "Nintendo - Nintendo 64";
    case System::GB: return "Nintendo - Game Boy";
    case System::GBC: return "Nintendo - Game Boy Color";
    case System::GBA: return "Nintendo - Game Boy Advance";
    case System::NDS: return "Nintendo - Nintendo DS";
    case System::GameCube: return "Nintendo - GameCube";
    case System::Wii: return "Nintendo - Wii";
    case System::WiiU: return "Nintendo - Wii U";
    case System::N3DS: return "Nintendo - Nintendo 3DS";
    default: return nullptr;
    }
}

// The plain letter for an accented one (second byte of its UTF-8 after 0xC3): é -> e. 0 = not a letter.
char plainLetter(unsigned char b) {
    static const char* const map = "aaaaaaaceeeeiiiidnooooo/ouuuuyty";  // 0xA0..0xBF (lowercase)
    if (b == 0x9F) return 's';                                               // ß
    if (b >= 0x80 && b <= 0x9E) b = static_cast<unsigned char>(b + 0x20);  // uppercase -> lowercase
    if (b < 0xA0 || b > 0xBF) return 0;
    const char c = map[b - 0xA0];
    return c == '/' ? 0 : c;
}

// The words of a game's name before its (tags), lowercase, without "the":
// "Legend of Zelda, The (USA)" and "The Legend of Zelda" both give {legend, of, zelda}.
std::vector<std::string> nameWords(const std::string& s) {
    std::vector<std::string> words;
    std::string w;
    auto flush = [&] {
        if (!w.empty() && w != "the") words.push_back(w);
        w.clear();
    };
    for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const char plain = c == 0xC3 && i + 1 < s.size() ? plainLetter(static_cast<unsigned char>(s[i + 1])) : 0;
        if (c == '(' || c == '[') break;
        if (c == '&') {
            flush();
            w = "and";
            flush();
        } else if (plain) {
            w += plain;  // "Pokémon" = "Pokemon"
            ++i;
        } else if (std::isalnum(c) || c >= 0x80) {
            w += char(std::tolower(c));
        } else if (c != '\'' && c != '.') {  // "Bros." = "Bros", "Kirby's" = "Kirbys"
            flush();
        }
    }
    flush();
    return words;
}

std::string joinWords(const std::vector<std::string>& w) {
    std::string out;
    for (const auto& x : w) out += x;
    return out;
}

struct Index {
    std::vector<std::string> names;
    std::unordered_map<std::string, std::vector<size_t>> byKey;  // joined name words -> names
    // The words before " - " in names with a subtitle: "Donkey Kong Country 2 - Diddy's Kong
    // Quest" is found as "donkeykongcountry2".
    std::unordered_map<std::string, std::vector<size_t>> bySeries;
};

void buildIndex(Index& idx) {
    for (size_t i = 0; i < idx.names.size(); ++i) {
        const std::string& n = idx.names[i];
        idx.byKey[joinWords(nameWords(n))].push_back(i);
        const size_t dash = n.find(" - ");
        if (dash != std::string::npos && dash < n.find('(')) {
            const std::vector<std::string> series = nameWords(n.substr(0, dash));
            if (series.size() >= 2) idx.bySeries[joinWords(series)].push_back(i);
        }
    }
}

std::string urlDecode(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size() && std::isxdigit(static_cast<unsigned char>(s[i + 1])) &&
            std::isxdigit(static_cast<unsigned char>(s[i + 2]))) {
            out += char(std::stoi(s.substr(i + 1, 2), nullptr, 16));
            i += 2;
        } else {
            out += s[i];
        }
    }
    return out;
}

// Names (without .png) linked from the server's folder listing.
std::vector<std::string> parseListing(const std::vector<uint8_t>& html) {
    std::vector<std::string> names;
    const std::string text(html.begin(), html.end());
    size_t at = 0;
    while ((at = text.find("href=\"", at)) != std::string::npos) {
        at += 6;
        const size_t end = text.find('"', at);
        if (end == std::string::npos) break;
        const std::string href = text.substr(at, end - at);
        at = end;
        if (href.size() > 4 && href.compare(href.size() - 4, 4, ".png") == 0 && href.find('/') == std::string::npos) {
            std::string name = urlDecode(href.substr(0, href.size() - 4));
            for (size_t p; (p = name.find("&amp;")) != std::string::npos;) name.replace(p, 5, "&");
            names.push_back(name);
        }
    }
    return names;
}

// libretro's thumbnails are also on GitHub, one repository per console, named like the console with
// "_" for spaces: github.com/libretro-thumbnails/Nintendo_-_Nintendo_64. Used when the server
// doesn't have a list or a cover (it was empty for a while in December 2026).
std::string githubRepo(const char* sys) {
    std::string r = sys;
    std::replace(r.begin(), r.end(), ' ', '_');
    return r;
}

std::string githubBoxarts(const char* sys) {
    return "https://raw.githubusercontent.com/libretro-thumbnails/" + githubRepo(sys) + "/master/Named_Boxarts/";
}

// GitHub's list of the files in the repository's Named_Boxarts folder (one request, JSON).
std::string githubListUrl(const char* sys) {
    return "https://api.github.com/repos/libretro-thumbnails/" + githubRepo(sys) + "/git/trees/master:Named_Boxarts";
}

void appendUtf8(std::string& out, unsigned cp) {
    if (cp < 0x80) {
        out += char(cp);
    } else if (cp < 0x800) {
        out += char(0xC0 | (cp >> 6));
        out += char(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += char(0xE0 | (cp >> 12));
        out += char(0x80 | ((cp >> 6) & 0x3F));
        out += char(0x80 | (cp & 0x3F));
    } else {
        out += char(0xF0 | (cp >> 18));
        out += char(0x80 | ((cp >> 12) & 0x3F));
        out += char(0x80 | ((cp >> 6) & 0x3F));
        out += char(0x80 | (cp & 0x3F));
    }
}

// Names (without .png) in GitHub's list of files: every "path": "....png".
std::vector<std::string> parseGitTree(const std::vector<uint8_t>& json) {
    std::vector<std::string> names;
    const std::string text(json.begin(), json.end());
    auto hex4 = [&](size_t at, unsigned& v) {
        if (at + 4 > text.size()) return false;
        v = 0;
        for (size_t k = at; k < at + 4; ++k) {
            const char c = text[k];
            if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
            v = v * 16 + unsigned(std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : std::tolower(c) - 'a' + 10);
        }
        return true;
    };
    size_t at = 0;
    while ((at = text.find("\"path\"", at)) != std::string::npos) {
        at += 6;
        while (at < text.size() && (text[at] == ' ' || text[at] == ':')) ++at;
        if (at >= text.size() || text[at] != '"') continue;
        std::string name;
        bool ok = false;
        for (++at; at < text.size(); ++at) {
            const char c = text[at];
            if (c == '"') {
                ok = true;
                break;
            }
            if (c != '\\') {
                name += c;
                continue;
            }
            if (++at >= text.size()) break;
            const char e = text[at];
            unsigned cp = 0;
            if (e == 'u' && hex4(at + 1, cp)) {
                at += 4;
                unsigned lo = 0;
                if (cp >= 0xD800 && cp < 0xDC00 && at + 2 < text.size() && text[at + 1] == '\\' && text[at + 2] == 'u' &&
                    hex4(at + 3, lo)) {
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    at += 6;
                }
                appendUtf8(name, cp);
            } else {
                name += e == 'n' ? '\n' : e == 't' ? '\t' : e;  // \" \\ \/ as they are
            }
        }
        if (ok && name.size() > 4 && name.compare(name.size() - 4, 4, ".png") == 0 && name.find('/') == std::string::npos)
            names.push_back(name.substr(0, name.size() - 4));
    }
    return names;
}

// A "(...)" tag naming a region: "(Europe)", "(USA, Europe)", "(PAL)", "(E)"...
bool isRegionTag(const std::string& tag) {
    for (const char* r : {"USA", "Europe", "Japan", "World", "Asia", "Australia", "Brazil", "Canada", "China", "France",
                          "Germany", "Italy", "Korea", "Netherlands", "Spain", "Sweden", "UK", "PAL", "NTSC"})
        if (tag.find(r) != std::string::npos) return true;
    for (const char* r : {"(E)", "(U)", "(J)", "(UE)", "(JU)", "(EU)", "(JUE)"})
        if (tag == r) return true;
    return false;
}

// A region tag of the name says USA: "(USA)", "(USA, Europe)", "(Japan, USA)"...
bool isUsaRegion(const std::string& name) {
    for (size_t a = name.find('('); a != std::string::npos; a = name.find('(', a + 1)) {
        const size_t b = name.find(')', a);
        if (b == std::string::npos) break;
        const std::string tag = name.substr(a, b - a + 1);
        if (isRegionTag(tag) && tag.find("USA") != std::string::npos) return true;
    }
    return false;
}

// A list of languages, like "(En,Fr,De)": says nothing about which box it is.
bool isLanguageTag(const std::string& tag) {
    if (tag.size() < 4 || tag.front() != '(' || tag.back() != ')') return false;
    const std::string in = tag.substr(1, tag.size() - 2);
    size_t i = 0;
    while (i < in.size()) {
        if (i + 2 > in.size() || !std::isupper(static_cast<unsigned char>(in[i])) ||
            !std::islower(static_cast<unsigned char>(in[i + 1])))
            return false;
        i += 2;
        if (i < in.size() && in[i] != ',') return false;
        ++i;
    }
    return true;
}

// Picks the best-looking entry: the USA box first (then a World one), and the plain release: tags
// the file has ("(Rev 1)") count for it, other tags against it ("(Virtual Console)", "(Collector's
// Edition)", "(Mega Man X Legacy Collection)" are re-releases with other boxes). Hacks, betas and
// prototypes only for a file that is one too.
int score(const std::string& name, const std::string& fileName) {
    if (name == fileName) return 1 << 30;
    auto has = [](const std::string& s, const char* t) { return s.find(t) != std::string::npos; };
    int sc = 0;
    for (size_t a = fileName.find('('); a != std::string::npos; a = fileName.find('(', a + 1)) {
        const size_t b = fileName.find(')', a);
        if (b == std::string::npos) break;
        const std::string tag = fileName.substr(a, b - a + 1);
        if (!isRegionTag(tag) && !isLanguageTag(tag) && has(name, tag.c_str())) sc += 40;
    }
    for (size_t a = name.find('('); a != std::string::npos; a = name.find('(', a + 1)) {
        const size_t b = name.find(')', a);
        if (b == std::string::npos) break;
        const std::string tag = name.substr(a, b - a + 1);
        if (!isRegionTag(tag) && !isLanguageTag(tag) && !has(fileName, tag.c_str())) sc -= 15;
    }
    if (isUsaRegion(name)) sc += 100;
    else if (has(name, "(World")) sc += 60;
    for (const char* bad : {"[h", "[b", "[t", "(Beta", "(Proto", "(Demo", "(Sample", "(Pirate", "(Unl", "(Hack", "[a"})
        if (has(name, bad) && !has(fileName, bad)) sc -= 50;
    return sc * 1000 - int(std::min<size_t>(name.size(), 999));  // then the shortest name
}

// True for a USA release: "(USA)", "(USA, Europe)", "(Japan, USA)"..., and "(World)" (one release
// for every country, the USA one included: "Super Mario Bros. (World)").
bool isUsaName(const std::string& name) {
    for (size_t a = name.find('('); a != std::string::npos; a = name.find('(', a + 1)) {
        const size_t b = name.find(')', a);
        if (b == std::string::npos) break;
        const std::string tag = name.substr(a, b - a + 1);
        if (isRegionTag(tag) && (tag.find("USA") != std::string::npos || tag.find("World") != std::string::npos))
            return true;
    }
    return false;
}

// A word that makes another game of a series: "2", "3D", "II", "64"...
bool isSequelWord(const std::string& w) {
    if (!w.empty() && std::isdigit(static_cast<unsigned char>(w[0]))) return true;
    static const char* const roman[] = {"ii", "iii", "iv", "v", "vi", "vii", "viii", "ix", "x", "xi", "xii"};
    return std::any_of(std::begin(roman), std::end(roman), [&](const char* r) { return w == r; });
}

// The names matching a game's name, USA releases only.
//  - The same words ("Legend of Zelda, The (USA)" for "The Legend of Zelda.nes"). If the list has
//    the game but not its USA release, there's no match: guessing would pick another game.
//  - Otherwise close names: every word of the game's name is in the cover's name, which has at most
//    2 more, and none that make it another game of the series ("Pokemon Red" -> "Pokemon - Red
//    Version", never "Super Mario Bros." -> "Super Mario Bros. 2"). Fewest extra words wins.
std::vector<size_t> findNames(const Index& idx, const std::string& fileName, const std::string& title) {
    std::vector<size_t> found;
    bool listed = false;  // the game is in the list (in any region)
    for (const std::string& n : {fileName, title}) {
        const auto it = idx.byKey.find(joinWords(nameWords(n)));
        if (it == idx.byKey.end()) continue;
        listed = true;
        for (const size_t i : it->second)
            if (isUsaName(idx.names[i])) found.push_back(i);
        if (!found.empty()) return found;
    }
    if (listed) return {};
    // The game's name followed by a subtitle: "Donkey Kong Country 2" -> "Donkey Kong Country 2 -
    // Diddy's Kong Quest (USA)", "Super Mario Land 2" -> "Super Mario Land 2 - 6 Golden Coins".
    for (const std::string& n : {fileName, title}) {
        const auto it = idx.bySeries.find(joinWords(nameWords(n)));
        if (it == idx.bySeries.end()) continue;
        for (const size_t i : it->second)
            if (isUsaName(idx.names[i])) found.push_back(i);
        if (!found.empty()) return found;
    }
    for (const std::string& n : {fileName, title}) {
        // Close names: every word of the game's name is in the cover's name, which has at most 2
        // more ("Pokemon Red" -> "Pokemon - Red Version"). Fewest extra words wins.
        const std::vector<std::string> want = nameWords(n);
        if (want.size() < 2) continue;
        const std::set<std::string> wantSet(want.begin(), want.end());
        size_t bestExtra = 3;
        for (size_t i = 0; i < idx.names.size(); ++i) {
            if (!isUsaName(idx.names[i])) continue;
            const std::vector<std::string> w = nameWords(idx.names[i]);
            if (w.size() < want.size() || w.size() - want.size() > 2 || w.size() - want.size() > bestExtra) continue;
            const std::set<std::string> have(w.begin(), w.end());
            if (!std::all_of(wantSet.begin(), wantSet.end(), [&](const std::string& x) { return have.count(x) > 0; }))
                continue;
            if (std::any_of(w.begin(), w.end(), [&](const std::string& x) { return !wantSet.count(x) && isSequelWord(x); }))
                continue;  // another game of the series
            if (w.size() - want.size() < bestExtra) {
                bestExtra = w.size() - want.size();
                found.clear();
            }
            found.push_back(i);
        }
        if (!found.empty()) break;
    }
    return found;
}

// The cover's name for a game: its USA release ("" if the list has none).
std::string bestMatch(const Index& idx, const std::string& fileName, const std::string& title) {
    const std::vector<size_t> found = findNames(idx, fileName, title);
    std::string best;
    int bestScore = 0;
    for (const size_t i : found) {
        const int sc = score(idx.names[i], fileName);
        if (best.empty() || sc > bestScore) {
            best = idx.names[i];
            bestScore = sc;
        }
    }
    return best;
}

}  // namespace

// ============================================================================
// The download thread

// The note of where a game's downloaded cover came from (its web address).
static fs::path coverSourceFile(const fs::path& cacheDir, System system, const std::string& fileName) {
    return cacheDir / systemInfo(system).key / ("from - " + safeFileName(fileName) + ".url");
}

struct Covers::Shared {
    std::mutex mutex;
    std::condition_variable wake, wakeDownloads;
    std::deque<Request> queue;      // newest last: what's on screen now is read first
    std::deque<Request> downloads;  // covers that aren't in the folder yet (one thread downloads)
    std::vector<Image> done;
    unsigned generation = 0;
    bool stop = false;
    fs::path cacheDir;

    // Used only by the thread.
    std::map<System, Index> indexes;
    std::map<System, std::chrono::steady_clock::time_point> indexRetry;  // list unavailable: not asked again before then
    std::atomic<int> boxW{0}, boxH{0};  // the size covers are shown at (set by the home screen)
    std::chrono::steady_clock::time_point offlineUntil;  // no internet: wait a minute before trying again

    bool githubFirst = false;  // the libretro server lacked what GitHub had: GitHub first from now on

    bool offline() const { return std::chrono::steady_clock::now() < offlineUntil; }
    void run(bool downloader);
    Image load(const Request& r);  // only on the download thread (it may download)
    std::vector<uint8_t> download(const Request& r, bool& reached);
    std::string downloadedFrom;  // the web address of the cover download() returned
    const Index& index(System s);
    int get(const std::string& url, std::vector<uint8_t>& body, bool& reached) {
        if (offline()) return 0;
        const int status = httpGet(url, body);
        if (status != 0) reached = true;
        else offlineUntil = std::chrono::steady_clock::now() + std::chrono::minutes(1);
        return status;
    }
};

// Makes the picture's pixels, at the size the covers are shown at.
static void decode(Image& img, const std::vector<uint8_t>& bytes, int bw, int bh);

// Readers (a few threads) read covers already in the folder and pass the others to the download
// thread, so covers on screen don't wait behind downloads.
void Covers::Shared::run(bool downloader) {
    std::deque<Request>& from = downloader ? downloads : queue;
    std::condition_variable& signal = downloader ? wakeDownloads : wake;
    for (;;) {
        Request r;
        unsigned gen;
        {
            std::unique_lock<std::mutex> lock(mutex);
            signal.wait(lock, [&] { return stop || !from.empty(); });
            if (stop) return;
            r = std::move(from.back());
            from.pop_back();
            gen = generation;
        }
        Image img;
        if (downloader) {
            img = load(r);
        } else {
            const fs::path have = findCoverFile(r.folder, r.fileName);
            std::vector<uint8_t> bytes;
            if (have.empty()) {
                std::lock_guard<std::mutex> lock(mutex);
                if (stop) return;
                if (gen == generation) {
                    downloads.push_back(std::move(r));
                    wakeDownloads.notify_one();
                }
                continue;
            }
            if (readFile(have, bytes)) img.file = have;
            decode(img, bytes, boxW, boxH);
        }
        img.key = r.key;
        img.generation = gen;
        std::lock_guard<std::mutex> lock(mutex);
        if (stop) return;
        done.push_back(std::move(img));
    }
}

const Index& Covers::Shared::index(System s) {
    static const Index empty;
    auto it = indexes.find(s);
    if (it != indexes.end()) return it->second;
    if (const auto r = indexRetry.find(s); r != indexRetry.end() && std::chrono::steady_clock::now() < r->second)
        return empty;
    const char* sys = libretroSystem(s);
    if (!sys) return empty;

    const fs::path file = cacheDir / "names" / (std::string(sys) + ".txt");
    std::vector<std::string> names;
    bool reached = true;
    if (olderThan(file, kIndexAge)) {
        std::vector<uint8_t> body;
        reached = false;
        if (get("https://thumbnails.libretro.com/" + urlEncode(sys) + "/Named_Boxarts/", body, reached) == 200) {
            names = parseListing(body);
        }
        if (names.empty()) {  // the server didn't list them: GitHub's copy
            body.clear();
            if (get(githubListUrl(sys), body, reached) == 200) names = parseGitTree(body);
            if (!names.empty()) githubFirst = true;
        }
        if (!names.empty()) {
            std::string text;
            for (const auto& n : names) text += n + "\n";
            writeFile(file, text.data(), text.size());
        }
    }
    if (names.empty()) {  // fresh enough, or the download failed: use the saved list
        std::ifstream f(file);
        for (std::string line; std::getline(f, line);)
            if (!line.empty()) names.push_back(line);
    }
    if (names.empty()) {
        // Offline, or the server had a problem: ask again
        // in a couple of minutes, rather than going without covers until Nintendall restarts.
        indexRetry[s] = std::chrono::steady_clock::now() + std::chrono::minutes(2);
        return empty;
    }
    Index& idx = indexes[s];
    idx.names = std::move(names);
    buildIndex(idx);
    return idx;
}

std::vector<uint8_t> Covers::Shared::download(const Request& r, bool& reached) {
    std::vector<uint8_t> body;
    const char* sys = libretroSystem(r.system);
    if (!sys) return {};
    const Index& idx = index(r.system);
    if (idx.names.empty()) return {};  // the list isn't available yet: tried again later
    const std::string name = bestMatch(idx, r.fileName, r.title);
    if (name.empty()) {
        reached = true;  // no USA cover in the list
        return {};
    }
    // libretro's server, or its copy on GitHub. A file there can be a link to another one (the
    // same box for two names): GitHub then gives the other file's name.
    auto fetch = [&](bool github, std::string& url) {
        body.clear();
        url = github ? githubBoxarts(sys) + urlEncode(name) + ".png"
                     : "https://thumbnails.libretro.com/" + urlEncode(sys) + "/Named_Boxarts/" + urlEncode(name) + ".png";
        int status = get(url, body, reached);
        if (github && status == 200 && !isImage(body) && !body.empty() && body.size() < 300) {
            std::string target(body.begin(), body.end());
            while (!target.empty() && std::isspace(static_cast<unsigned char>(target.back()))) target.pop_back();
            if (const size_t slash = target.rfind('/'); slash != std::string::npos) target.erase(0, slash + 1);
            body.clear();
            url = githubBoxarts(sys) + urlEncode(target);
            status = get(url, body, reached);
        }
        return status == 200 && isImage(body) ? 200 : status == 200 ? -1 : status;
    };
    std::string url;
    const int first = fetch(githubFirst, url);
    if (first == 200) {
        downloadedFrom = url;
        return body;
    }
    const int second = fetch(!githubFirst, url);
    if (second == 200) {
        if (!githubFirst && first == 404) githubFirst = true;
        downloadedFrom = url;
        return body;
    }
    // Neither has it: there's no cover. Anything else (offline, server trouble): tried again later.
    if (first != 404 || second != 404) reached = false;
    return {};
}

Image Covers::Shared::load(const Request& r) {
    Image img;
    std::vector<uint8_t> bytes;
    std::error_code ec;

    // A picture in the Box Covers and Manuals folder is always used as it is: never replaced or removed.
    const fs::path have = findCoverFile(r.folder, r.fileName);
    if (!have.empty()) {
        if (readFile(have, bytes)) img.file = have;
    } else {
        // No picture yet: download the USA cover in the best quality there is (unless it was
        // looked for in the last week and doesn't exist), and save it in the Box Covers and Manuals folder.
        // ("usa3": notes from older versions don't count: their matching missed "(World)" covers,
        // and they took the libretro server's word, which lacked every cover for a while.)
        const fs::path none = cacheDir / systemInfo(r.system).key / ("usa3 - " + safeFileName(r.fileName) + ".none");
        if (fs::exists(none, ec) && !olderThan(none, kRetryMissing)) return img;
        bool reached = false;
        bytes = download(r, reached);
        if (bytes.empty()) {
            if (reached) writeFile(none, "", 0);  // the servers answered: there's no cover
            else img.retry = true;
            return img;
        }
        // Named like the game, unless the player put a picture there meanwhile.
        if (const fs::path mine = findCoverFile(r.folder, r.fileName); !mine.empty()) {
            if (!readFile(mine, bytes)) return img;
            img.file = mine;
        } else {
            const bool png = bytes.size() > 4 && bytes[0] == 0x89 && bytes[1] == 'P';
            img.file = r.folder / fs::u8path(r.fileName + (png ? ".png" : ".jpg"));
            if (fs::exists(img.file, ec)) {  // a file is there already: it's used, never written over
                if (!readFile(img.file, bytes)) return img;
            } else {
                writeFile(img.file, bytes.data(), bytes.size());
                // Where it came from (the Discord status shows the cover from there).
                writeFile(coverSourceFile(cacheDir, r.system, r.fileName), downloadedFrom.data(), downloadedFrom.size());
            }
        }
    }
    decode(img, bytes, boxW, boxH);
    return img;
}

static void decode(Image& img, const std::vector<uint8_t>& bytes, int bw, int bh) {
    if (bytes.empty()) return;
    int w = 0, h = 0, n = 0;
    stbi_uc* px = stbi_load_from_memory(bytes.data(), int(bytes.size()), &w, &h, &n, 4);
    if (!px) return;
    // Made exactly the size of the box it's shown in: every cover of a console is the same size
    // (sharp, and hundreds of covers fit in memory). Covers a little narrower or wider are stretched.
    if (bw > 0 && bh > 0 && (w > bw || h > bh)) {
        img.w = bw;
        img.h = bh;
        img.rgba = resizeArea(px, w, h, img.w, img.h);
    } else {
        img.rgba.assign(px, px + size_t(w) * h * 4);
        img.w = w;
        img.h = h;
    }
    stbi_image_free(px);
}

// ============================================================================

bool decodePicture(const std::vector<uint8_t>& bytes, int maxW, int maxH, std::vector<uint8_t>& rgba, int& w, int& h) {
    if (!isImage(bytes)) return false;
    int iw = 0, ih = 0, n = 0;
    stbi_uc* px = stbi_load_from_memory(bytes.data(), int(bytes.size()), &iw, &ih, &n, 4);
    if (!px) return false;
    const double f = std::min({1.0, double(maxW) / iw, double(maxH) / ih});
    if (f < 1.0) {
        w = std::max(1, int(iw * f + 0.5));
        h = std::max(1, int(ih * f + 0.5));
        rgba = resizeArea(px, iw, ih, w, h);
    } else {
        w = iw;
        h = ih;
        rgba.assign(px, px + size_t(iw) * ih * 4);
    }
    stbi_image_free(px);
    return true;
}

fs::path findCoverFile(const fs::path& dir, const std::string& fileName) {
    if (dir.empty() || fileName.empty()) return {};
    std::error_code ec;
    for (const char* ext : kCoverExts) {
        const fs::path p = dir / fs::u8path(fileName + ext);
        if (fs::is_regular_file(p, ec)) return p;
    }
    return {};
}

std::string addCustomCover(const fs::path& dir, const std::string& fileName, const fs::path& picture) {
    std::error_code ec;
    std::vector<uint8_t> bytes;
    {
        std::ifstream f(picture, std::ios::binary);
        if (!f) return "Couldn't open that picture.";
        bytes.assign(std::istreambuf_iterator<char>(f), {});
    }
    // PNG and JPEG pictures are copied as they are; others (BMP, GIF) are made into PNG pictures.
    const bool png = bytes.size() > 8 && bytes[0] == 0x89 && bytes[1] == 'P' && bytes[2] == 'N' && bytes[3] == 'G';
    const bool jpg = bytes.size() > 3 && bytes[0] == 0xFF && bytes[1] == 0xD8 && bytes[2] == 0xFF;
    std::string ext = png ? ".png" : ".jpg";
    if (!png && !jpg) {
        int w = 0, h = 0, n = 0;
        stbi_uc* px = bytes.empty() ? nullptr : stbi_load_from_memory(bytes.data(), int(bytes.size()), &w, &h, &n, 3);
        if (!px) return "That isn't a picture Nintendall can use: pick a PNG or JPEG picture.";
        bytes = encodePng(w, h, px);
        stbi_image_free(px);
        if (bytes.empty()) return "Couldn't use that picture.";
        ext = ".png";
    }
    const fs::path old = findCoverFile(dir, fileName);
    if (!old.empty() && fs::equivalent(old, picture, ec)) return "That picture is already this game's cover.";

    fs::create_directories(dir, ec);
    const fs::path dest = dir / fs::u8path(fileName + ext);
    const fs::path tmp = dest.u8string() + ".part";
    {
        std::ofstream f(tmp, std::ios::binary);
        f.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
        if (!f) {
            f.close();
            fs::remove(tmp, ec);
            return "Couldn't save the cover in the Box Covers and Manuals folder.";
        }
    }
    // The player asked for it: the game's old cover (any kind of picture) is replaced.
    for (const char* e : kCoverExts) {
        const fs::path old = dir / fs::u8path(fileName + e);
        if (fs::is_regular_file(old, ec)) fs::remove(old, ec);
    }
    fs::rename(tmp, dest, ec);
    if (ec) {
        fs::remove(tmp, ec);
        return "Couldn't save the cover in the Box Covers and Manuals folder.";
    }
    return "";
}

// Loaded covers kept in memory (as textures), for every console seen: about 1,500 covers at the
// normal size. Past that, the ones drawn longest ago are let go.
constexpr size_t kMemoryLimit = size_t(192) << 20;

void Covers::reload(const LibraryGame& game) {
    const auto it = textures_.find(game.path.u8string());
    if (it == textures_.end()) return;
    if (it->second.tex) SDL_DestroyTexture(it->second.tex);
    bytes_ -= it->second.bytes;
    textures_.erase(it);
}

Covers::~Covers() {
    if (!shared_) return;
    std::lock_guard<std::mutex> lock(shared_->mutex);
    shared_->stop = true;
    shared_->wake.notify_all();
    shared_->wakeDownloads.notify_all();
}

void Covers::start(const fs::path& cacheDir) {
    if (shared_) return;
    shared_ = std::make_shared<Shared>();
    shared_->cacheDir = cacheDir;
    // The threads keep their own reference: quitting during a download is safe.
    const unsigned cores = std::thread::hardware_concurrency();
    const unsigned readers = std::clamp(cores > 1 ? cores - 1 : 2u, 2u, 4u);
    for (unsigned i = 0; i < readers; ++i) std::thread([s = shared_] { s->run(false); }).detach();
    std::thread([s = shared_] { s->run(true); }).detach();
}

void Covers::setDisplaySize(int w, int h) {
    if (!shared_ || (std::abs(w - shared_->boxW) <= 1 && std::abs(h - shared_->boxH) <= 1)) return;
    shared_->boxW = w;
    shared_->boxH = h;
    // Covers on screen are made again at the new size; meanwhile the old ones are shown stretched.
    restart();
    for (auto& [key, e] : textures_)
        if (e.tex) e.stale = true;
}

void Covers::request(const LibraryGame& g, bool soon) {
    if (!shared_) return;
    std::lock_guard<std::mutex> lock(shared_->mutex);
    Request r{g.path.u8string(), g.system, g.fileName, g.title, folder_};
    if (soon) shared_->queue.push_front(std::move(r));  // after the covers on screen
    else shared_->queue.push_back(std::move(r));
    shared_->wake.notify_one();
}

SDL_Texture* Covers::get(const LibraryGame& g) {
    const std::string key = g.path.u8string();
    const Uint32 now = SDL_GetTicks();
    const auto it = textures_.find(key);
    if (it != textures_.end()) {
        Entry& e = it->second;
        e.lastUsed = now;
        if (e.stale && !e.loading) {
            e.loading = true;
            request(g, false);
        }
        if (e.loading || e.tex || e.retryAt == 0 || SDL_TICKS_PASSED(now, e.retryAt) == SDL_FALSE) return e.tex;
        textures_.erase(it);  // look for it again
    }
    textures_[key].lastUsed = now;
    request(g, false);
    return nullptr;
}

void Covers::prefetch(const LibraryGame& g) {
    const std::string key = g.path.u8string();
    const Uint32 now = SDL_GetTicks();
    const auto it = textures_.find(key);
    if (it != textures_.end()) {
        Entry& e = it->second;
        e.lastUsed = now;  // about to be on screen: kept
        if (e.stale && !e.loading) {
            e.loading = true;
            request(g, true);
        }
        return;
    }
    textures_[key].lastUsed = now;
    request(g, true);
}

void Covers::recheck(const std::vector<LibraryGame>& games) {
    // The folder's pictures, read once (not three looks per game): the name each game's picture
    // would have, as findCoverFile gives it, and its time. Windows' file names ignore case.
    auto fold = [](std::string s) {
#ifdef _WIN32
        for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
#endif
        return s;
    };
    struct Found {
        int ext = 0;  // in kCoverExts: the first one wins, like findCoverFile
        fs::file_time_type time{};
    };
    std::unordered_map<std::string, Found> have;
    std::error_code ec;
    if (!fs::is_directory(folder_, ec)) return;
    for (fs::directory_iterator it(folder_, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (!it->is_regular_file(e2)) continue;
        const fs::path& p = it->path();
        const std::string ext = fold(p.extension().u8string());
        const auto known = std::find_if(std::begin(kCoverExts), std::end(kCoverExts), [&](const char* x) { return ext == x; });
        if (known == std::end(kCoverExts)) continue;
        const int rank = int(known - std::begin(kCoverExts));
        const std::string key = fold(p.stem().u8string());
        const auto old = have.find(key);
        if (old != have.end() && old->second.ext <= rank) continue;
        have[key] = {rank, it->last_write_time(e2)};
    }
    if (ec) return;  // couldn't read the folder: look next time

    for (const LibraryGame& g : games) {
        const auto it = textures_.find(g.path.u8string());
        if (it == textures_.end() || it->second.loading) continue;
        const auto f = have.find(fold(g.fileName));
        const fs::path now = f == have.end() ? fs::path() : folder_ / fs::u8path(g.fileName + kCoverExts[f->second.ext]);
        const auto time = f == have.end() ? fs::file_time_type{} : f->second.time;
        if (now.u8string() == it->second.file && time == it->second.time) continue;
        // Added, replaced or deleted: load it again.
        if (it->second.tex) SDL_DestroyTexture(it->second.tex);
        bytes_ -= it->second.bytes;
        textures_.erase(it);
    }
}

void Covers::update(SDL_Renderer* renderer) {
    if (!shared_) return;
    std::vector<Image> done;
    unsigned gen;
    {
        std::lock_guard<std::mutex> lock(shared_->mutex);
        done.swap(shared_->done);
        gen = shared_->generation;
    }
    for (Image& img : done) {
        if (img.generation != gen) continue;
        const auto it = textures_.find(img.key);
        if (it == textures_.end() || !it->second.loading) continue;
        Entry& e = it->second;
        e.loading = false;
        e.stale = false;
        if (img.retry) e.retryAt = SDL_GetTicks() + 3 * 60 * 1000;  // offline or server trouble: in 3 minutes
        e.file = img.file.u8string();
        std::error_code ec;
        e.time = img.file.empty() ? fs::file_time_type{} : fs::last_write_time(img.file, ec);
        SDL_Texture* t = nullptr;
        if (!img.rgba.empty()) {
            t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, img.w, img.h);
            if (t) {
                SDL_UpdateTexture(t, nullptr, img.rgba.data(), img.w * 4);
                SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
                SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
            }
        }
        if (e.tex) SDL_DestroyTexture(e.tex);  // the old size's
        bytes_ -= e.bytes;
        e.tex = t;
        e.bytes = t ? size_t(img.w) * size_t(img.h) * 4 : 0;
        bytes_ += e.bytes;
    }
    trim();
}

void Covers::trim() {
    if (bytes_ <= kMemoryLimit) return;
    // The covers not drawn in the last couple of seconds, oldest first.
    const Uint32 now = SDL_GetTicks();
    std::vector<std::pair<Uint32, std::string>> old;
    for (const auto& [key, e] : textures_)
        if (e.tex && now - e.lastUsed > 2000) old.emplace_back(e.lastUsed, key);
    std::sort(old.begin(), old.end());
    for (const auto& [used, key] : old) {
        if (bytes_ <= kMemoryLimit * 3 / 4) break;  // some room, so this doesn't run every frame
        const auto it = textures_.find(key);
        SDL_DestroyTexture(it->second.tex);
        bytes_ -= it->second.bytes;
        textures_.erase(it);
    }
}

void Covers::restart() {
    if (shared_) {
        std::lock_guard<std::mutex> lock(shared_->mutex);
        shared_->queue.clear();
        shared_->downloads.clear();
        shared_->done.clear();
        ++shared_->generation;
    }
    // Covers that were on their way: asked for again when they're needed.
    for (auto it = textures_.begin(); it != textures_.end();) {
        Entry& e = it->second;
        if (e.loading && !e.tex) {
            it = textures_.erase(it);
            continue;
        }
        e.loading = false;
        ++it;
    }
}

void Covers::switchConsole() { restart(); }

void Covers::clear() {
    for (auto& [key, e] : textures_)
        if (e.tex) SDL_DestroyTexture(e.tex);
    textures_.clear();
    bytes_ = 0;
    restart();
}

std::string coverUrl(const fs::path& cacheDir, System system, const std::string& fileName, const std::string& title) {
    // Discord takes addresses of up to 256 characters.
    auto fits = [](const std::string& url) { return url.size() <= 256 ? url : std::string(); };
    // The address the game's cover was downloaded from.
    {
        std::ifstream f(coverSourceFile(cacheDir, system, fileName));
        std::string url;
        if (std::getline(f, url) && url.rfind("https://", 0) == 0) return fits(url);
    }
    // Covers downloaded before Nintendall noted that: found again in the list of names.
    const char* sys = libretroSystem(system);
    if (!sys) return {};
    std::ifstream f(cacheDir / "names" / (std::string(sys) + ".txt"));
    Index idx;
    for (std::string line; std::getline(f, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) idx.names.push_back(line);
    }
    buildIndex(idx);
    const std::string best = bestMatch(idx, fileName, title);
    return best.empty() ? std::string()
                        : fits("https://thumbnails.libretro.com/" + urlEncode(sys) + "/Named_Boxarts/" + urlEncode(best) + ".png");
}
