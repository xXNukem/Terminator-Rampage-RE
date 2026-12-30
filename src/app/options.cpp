#include "app/options.h"
#include "persistence/storage.h"
#include "assets/packed_data.h"
#include "assets/flc.h"
#include "cinema/gallery.h"
#include "simulation/levels.h"
#include <algorithm>
#include <atomic>
#include <sstream>
#include <set>
#include <fstream>
#include <iomanip>
#include <memory>
#include <stdexcept>

namespace tr {
namespace fs = std::filesystem;
namespace {
int integer(const std::string& text, int low, int high) {
    std::size_t used = 0;
    const auto value = std::stoi(text, &used);
    if (used != text.size() || value < low || value > high) throw std::runtime_error("Out of range: " + text);
    return value;
}
bool valid(const Settings& s) {
    return s.width >= 320 && s.width <= 7680 && s.height >= 200 && s.height <= 4320 && s.aspect >= 0 &&
           s.aspect <= 4 && s.fov >= 45 && s.fov <= 120 && s.renderer >= 0 && s.renderer <= 2 &&
           s.limit >= 0 && s.limit <= 500 && s.sensitivity > 0 && s.sensitivity <= 20 && s.music >= 0 &&
           s.music <= 10 && s.sfx >= 0 && s.sfx <= 10 && s.scale >= 75 && s.scale <= 150;
}
}
Options::Options(int argc, char** argv, fs::path profile) {
    if (!profile.empty())
        home = std::move(profile);
    else {
        std::unique_ptr<char, decltype(&SDL_free)> path(SDL_GetPrefPath("Vortex", "TerminatorRampageRE"),
                                                        SDL_free);
        if (!path) throw std::runtime_error(SDL_GetError());
        home = fs::u8path(path.get());
    }
    std::ifstream in(home / "options.txt");
    Settings s;
    std::string dir;
    if (in >> std::quoted(dir) >> s.width >> s.height >> s.aspect >> s.fov >> s.renderer >> s.limit >>
            s.sensitivity >> s.music >> s.sfx >> s.scale >> s.fullscreen >> s.sync >> s.smooth >> s.invert &&
        valid(s)) {
        data = fs::u8path(dir);
        std::array<bool, SDL_SCANCODE_COUNT> taken{};
        for (auto& key : s.keys) {
            int k;
            if (!(in >> k) || k <= 0 || k >= SDL_SCANCODE_COUNT || !bindable(SDL_Scancode(k)) || taken[k]) {
                s.keys = Settings{}.keys;
                break;
            }
            key = SDL_Scancode(k);
            taken[k] = true;
        }
        // Older profiles end immediately after the seven bindings.
        int movement;
        if (in >> movement && movement >= 0 && movement <= int(Movement::uniform))
            s.movement = Movement(movement);
        settings = s;
    }
    for (int i = 1; i < argc; ++i) {
        const std::string opt = argv[i];
        auto arg = [&]() -> std::string {
            if (++i >= argc) throw std::runtime_error("Missing value: " + opt);
            return argv[i];
        };
        if (opt == "--data-dir") {
            if (browse) throw std::runtime_error("Choose --data-dir or --browse");
            explicitData = true;
            data = fs::u8path(arg());
        } else if (opt == "--browse") {
            if (explicitData) throw std::runtime_error("Choose --data-dir or --browse");
            browse = true;
        } else if (opt == "--level")
            level = integer(arg(), 1, 32);
        else if (opt == "--inspect-data")
            inspect = true;
        else if (opt == "--validate-assets")
            assets = true;
        else if (opt == "--validate-levels")
            levels = true;
        else if (opt == "--validate-scenes")
            scenes = true;
        else if (opt == "--skip-intro")
            skip = true;
        else if (opt == "--benchmark" || opt == "--benchmark-action" || opt == "--benchmark-action-fixed" ||
                 opt == "--benchmark-limited" || opt == "--benchmark-offscreen") {
            benchmark = true;
            fixedBench = opt == "--benchmark-action-fixed";
            actionBench = fixedBench || opt == "--benchmark-action";
            offscreen = opt == "--benchmark-offscreen";
            limited = opt == "--benchmark-limited";
        } else if (opt == "--hidpi")
            highDpi = true;
        else if (opt == "--headless")
            headless = true;
        else if (opt == "--play-flc")
            film = arg();
        else if (opt == "--play-voc")
            voice = arg();
        else if (opt == "--play-music")
            music = arg();
        else if (opt == "--capture")
            capture = fs::u8path(arg());
        else if (opt == "--frames")
            frames = integer(arg(), 1, 1000000);
        else if (opt == "--fov")
            settings.fov = integer(arg(), 45, 120);
        else if (opt == "--width")
            settings.width = integer(arg(), 320, 7680);
        else if (opt == "--height")
            settings.height = integer(arg(), 200, 4320);
        else if (opt == "--fps")
            settings.limit = integer(arg(), 0, 500);
        else if (opt == "--fullscreen")
            settings.fullscreen = true;
        else if (opt == "--windowed")
            settings.fullscreen = false;
        else if (opt == "--vsync")
            settings.sync = true;
        else if (opt == "--no-vsync")
            settings.sync = false;
        else if (opt == "--original") {
            settings.aspect = 0;
            settings.fov = 90;
            settings.scale = 100;
            original = true;
        } else if (opt == "--aspect") {
            const auto value = arg();
            if (value == "4:3")
                settings.aspect = 0;
            else if (value == "auto")
                settings.aspect = 1;
            else if (value == "16:9")
                settings.aspect = 2;
            else if (value == "21:9")
                settings.aspect = 3;
            else if (value == "32:9")
                settings.aspect = 4;
            else
                throw std::runtime_error("Invalid aspect");
        } else if (opt == "--renderer") {
            const auto value = arg();
            if (value == "auto")
                settings.renderer = 0;
            else if (value == "cpu")
                settings.renderer = 1;
            else if (value == "gpu")
                settings.renderer = 2;
            else
                throw std::runtime_error("Expected auto, cpu or gpu");
        } else if (opt == "--help" || opt == "-h")
            help = true;
        else
            throw std::runtime_error("Unknown option: " + opt);
    }
}
namespace {
std::string installationError(const fs::path& path) {
    try {
        if (path.empty() || !fs::is_directory(path)) return "Installation folder unavailable.";
        std::set<std::string> files;
        for (const auto& entry : fs::directory_iterator(path))
            if (entry.is_regular_file() && entry.file_size())
                files.insert(upper(entry.path().filename().u8string()));
        std::string missing;
        auto require = [&](const std::string& name) {
            if (!files.count(name)) missing += (missing.empty() ? "" : ", ") + name;
        };
        for (auto name : {"GLOBAL.BSA", "GAME.MIF", "RAMPAGE.EXE"}) require(name);
        for (int i = 0; i < Gallery::count; ++i) require(Gallery::file(i) + ".FLC");
        if (!missing.empty()) return "Missing or empty files: " + missing;
        Data assets(path);
        if (assets.count() != 1119 || assets.get("GLOBAL.BSA").size() != 8796434)
            return "Unsupported GLOBAL.BSA";
        menuPointer(assets);
        try {
            loadLevels(assets);
        } catch (const std::exception& e) {
            return std::string("Invalid GAME.MIF or GLOBAL.BSA: ") + e.what();
        }
        for (int i = 0; i < Gallery::count; ++i) {
            const auto name = Gallery::file(i) + ".FLC";
            try {
                Film film(assets.get(name));
                if (!film.next()) return "Empty movie: " + name;
            } catch (const std::exception& e) {
                return name + ": " + e.what();
            }
        }
        return {};
    } catch (const std::exception& e) {
        return e.what();
    }
}

fs::path chooseFolder(const std::string& message) {
    if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "The Terminator: Rampage RE",
                                  message.c_str(), nullptr))
        throw std::runtime_error(SDL_GetError());
    struct Selection {
        std::atomic_bool done{false};
        std::string result, error;
    } pick;
    SDL_ShowOpenFolderDialog(
        [](void* context, const char* const* names, int) {
            auto& out = *static_cast<Selection*>(context);
            if (!names) out.error = SDL_GetError();
            else if (*names) out.result = *names;
            out.done = true;
        },
        &pick, nullptr, nullptr, false);
    while (!pick.done) {
        SDL_PumpEvents();
        SDL_Delay(16);
    }
    if (!pick.error.empty()) throw std::runtime_error(pick.error);
    return fs::u8path(pick.result);
}
}

fs::path Options::besideApp(fs::path base) {
    base = base.lexically_normal();
    if (!base.has_filename()) base = base.parent_path();
    // SDL normally returns Contents/Resources on macOS.
    for (auto p = base; p != p.root_path(); p = p.parent_path())
        if (p.extension() == ".app") return p.parent_path();
    return base;
}

bool Options::locate(const Picker& picker, fs::path base) {
    constexpr auto prompt = "The Terminator: Rampage RE requires the original game files to run. "
                            "Please select the folder containing your original game installation.";
    std::string error;
    if (!explicitData && !browse) {
        if (base.empty()) {
            if (const char* path = SDL_GetBasePath()) base = fs::u8path(path);
        }
        const auto adjacent = besideApp(base);
        error = installationError(adjacent);
        if (error.empty()) data = adjacent;
        else error = installationError(data);
    } else if (!browse) {
        error = installationError(data);
    }
    bool selected = false;
    if (browse || !error.empty()) {
        if (headless || inspect || assets || levels || scenes || benchmark)
            throw std::runtime_error(error.empty() ? "Cannot browse in diagnostic mode" : error);
        if (!picker && !SDL_InitSubSystem(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
        std::string message = prompt;
        do {
            data = picker ? picker(message) : chooseFolder(message);
            if (data.empty()) return false;
            error = installationError(data);
            message = error + "\n\nPlease select another folder.";
        } while (!error.empty());
        selected = true;
    }
    data = fs::canonical(data);
    if (!capture.empty()) {
        auto parent = fs::weakly_canonical(fs::absolute(capture).parent_path());
        const auto relative = parent.lexically_relative(data);
        if ((!relative.empty() && *relative.begin() != "..") || fs::exists(capture))
            throw std::runtime_error("Capture must be a new file outside the installation");
    }
    if (selected) persist();
    return true;
}
void Options::persist() const {
    if (headless || benchmark || scenes || frames || level || !film.empty() || !music.empty() ||
        !voice.empty())
        return;
    const auto& s = settings;
    std::ostringstream out;
    out << std::quoted(data.u8string()) << '\n'
        << s.width << ' ' << s.height << ' ' << s.aspect << ' ' << s.fov << ' ' << s.renderer << ' '
        << s.limit << ' ' << s.sensitivity << ' ' << s.music << ' ' << s.sfx << ' ' << s.scale << ' '
        << s.fullscreen << ' ' << s.sync << ' ' << s.smooth << ' ' << s.invert;
    for (auto key : s.keys)
        out << ' ' << int(key);
    out << ' ' << int(s.movement);
    const auto text = out.str();
    storage::publish(home / "options.txt", Bytes(text.begin(), text.end()));
}
}
