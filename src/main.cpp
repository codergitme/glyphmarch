#include "output.hpp"
#include "renderer.hpp"
#include "scene.hpp"

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

void printUsage(const char* prog) {
    std::cout
        << "glyphmarch - zero-dependency C++20 SDF raymarching engine\n\n"
        << "Usage:\n"
        << "  " << prog << " [options]\n\n"
        << "Options:\n"
        << "  --scene <name>      Scene to render: citadel (default), sculpture, arcade\n"
        << "  --list-scenes       List available built-in scenes and exit\n"
        << "  --width <px>        Output width in pixels (default: 640, or 100 for ANSI/ASCII)\n"
        << "  --height <px>       Output height in pixels (default: 360, or 56 for ANSI/ASCII)\n"
        << "  --aa <n>            Supersampling grid N x N, 1..4 (default: 2)\n"
        << "  --bounces <n>       Max recursive reflection bounces, 0..5 (default: 2)\n"
        << "  --steps <n>         Max raymarch steps per ray (default: 128)\n"
        << "  --threads <n>       Worker threads (default: 0 = auto)\n"
        << "  --output <path>     Output image file path (default: out.ppm)\n"
        << "  --format <fmt>      Image format: ppm, tga (inferred from --output if omitted)\n"
        << "  --ansi              Print 24-bit truecolor ANSI half-blocks to stdout\n"
        << "  --ascii             Print monochrome ASCII luminance art to stdout\n"
        << "  --quiet             Suppress progress bar and timing output\n"
        << "  --help              Show this help message and exit\n";
}

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

bool parsePositiveInt(const std::string& val, int& out, int minVal = 1) {
    char* end = nullptr;
    const long parsed = std::strtol(val.c_str(), &end, 10);
    if (end == val.c_str() || *end != '\0' || parsed < minVal) {
        return false;
    }
    out = static_cast<int>(parsed);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    gm::SceneId sceneId = gm::SceneId::Citadel;
    gm::RenderConfig cfg;
    bool widthSet = false;
    bool heightSet = false;
    bool aaSet = false;
    std::string outputPath = "out.ppm";
    std::string format;
    bool modeAnsi = false;
    bool modeAscii = false;
    bool quiet = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto needValue = [&](const char* flag) -> std::string {
            if (i + 1 >= argc) {
                std::cerr << "error: missing value for " << flag << '\n';
                std::exit(2);
            }
            return argv[++i];
        };

        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "--list-scenes") {
            for (const auto& s : gm::Scene::availableScenes()) {
                std::cout << "  " << std::left << std::setw(12) << s.name << s.description << '\n';
            }
            return 0;
        } else if (arg == "--scene") {
            const std::string name = needValue("--scene");
            if (!gm::Scene::parseSceneName(name, sceneId)) {
                std::cerr << "error: unknown scene '" << name << "' (use --list-scenes)\n";
                return 2;
            }
        } else if (arg == "--width") {
            if (!parsePositiveInt(needValue("--width"), cfg.width, 1)) {
                std::cerr << "error: invalid --width\n";
                return 2;
            }
            widthSet = true;
        } else if (arg == "--height") {
            if (!parsePositiveInt(needValue("--height"), cfg.height, 1)) {
                std::cerr << "error: invalid --height\n";
                return 2;
            }
            heightSet = true;
        } else if (arg == "--aa") {
            if (!parsePositiveInt(needValue("--aa"), cfg.aaSamples, 1)) {
                std::cerr << "error: invalid --aa (expected 1..4)\n";
                return 2;
            }
            aaSet = true;
        } else if (arg == "--bounces") {
            if (!parsePositiveInt(needValue("--bounces"), cfg.maxReflections, 0)) {
                std::cerr << "error: invalid --bounces (expected 0..5)\n";
                return 2;
            }
        } else if (arg == "--steps") {
            if (!parsePositiveInt(needValue("--steps"), cfg.maxSteps, 16)) {
                std::cerr << "error: invalid --steps (expected >= 16)\n";
                return 2;
            }
        } else if (arg == "--threads") {
            if (!parsePositiveInt(needValue("--threads"), cfg.threads, 0)) {
                std::cerr << "error: invalid --threads (expected >= 0)\n";
                return 2;
            }
        } else if (arg == "--output" || arg == "-o") {
            outputPath = needValue("--output");
        } else if (arg == "--format") {
            format = needValue("--format");
        } else if (arg == "--ansi") {
            modeAnsi = true;
        } else if (arg == "--ascii") {
            modeAscii = true;
        } else if (arg == "--quiet" || arg == "-q") {
            quiet = true;
        } else {
            std::cerr << "error: unknown option '" << arg << "' (use --help)\n";
            return 2;
        }
    }

    if (modeAnsi && modeAscii) {
        std::cerr << "error: choose only one of --ansi or --ascii\n";
        return 2;
    }

    if (modeAnsi || modeAscii) {
        if (!widthSet) cfg.width = 100;
        if (!heightSet) cfg.height = 56;
        if (!aaSet) cfg.aaSamples = 1;
    }

    if (format.empty()) {
        format = endsWith(outputPath, ".tga") ? "tga" : "ppm";
    }
    if (!modeAnsi && !modeAscii && format != "ppm" && format != "tga") {
        std::cerr << "error: unsupported format '" << format << "' (expected ppm or tga)\n";
        return 2;
    }

    const gm::Scene scene(sceneId);
    const gm::Renderer renderer(scene, cfg);

    const auto start = std::chrono::steady_clock::now();
    gm::Renderer::ProgressCallback progress;
    if (!quiet && !modeAnsi && !modeAscii) {
        progress = [&](int done, int total) {
            const int pct = (100 * done) / total;
            const int barWidth = 28;
            const int filled = (barWidth * done) / total;
            std::cerr << "\rRendering " << scene.name() << " [";
            for (int i = 0; i < barWidth; ++i) {
                std::cerr << (i < filled ? '#' : '-');
            }
            std::cerr << "] " << std::setw(3) << pct << '%' << std::flush;
        };
    }

    const gm::Framebuffer fb = renderer.render(progress);
    const auto elapsed = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - start);

    if (progress) {
        std::cerr << '\n';
    }

    if (modeAnsi) {
        gm::output::printANSI(fb, std::cout);
        return 0;
    }
    if (modeAscii) {
        gm::output::printASCII(fb, std::cout);
        return 0;
    }

    const bool ok = (format == "tga") ? gm::output::writeTGA(fb, outputPath)
                                      : gm::output::writePPM(fb, outputPath);
    if (!ok) {
        std::cerr << "error: failed to write output to '" << outputPath << "'\n";
        return 1;
    }

    if (!quiet) {
        std::cerr << "Saved " << cfg.width << 'x' << cfg.height << ' ' << format
                  << " to " << outputPath << " (" << std::fixed << std::setprecision(2)
                  << elapsed.count() << "s, " << cfg.aaSamples << "x" << cfg.aaSamples
                  << " SSAA)\n";
    }
    return 0;
}
