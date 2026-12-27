#include "output.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <vector>

namespace gm::output {

bool writePPM(const Framebuffer& fb, const std::string& path) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }

    file << "P6\n" << fb.width << ' ' << fb.height << "\n255\n";
    std::vector<std::uint8_t> row(static_cast<std::size_t>(fb.width) * 3);
    for (int y = 0; y < fb.height; ++y) {
        for (int x = 0; x < fb.width; ++x) {
            const PixelRGB& p = fb.at(x, y);
            const std::size_t idx = static_cast<std::size_t>(x) * 3;
            row[idx] = p.r;
            row[idx + 1] = p.g;
            row[idx + 2] = p.b;
        }
        file.write(reinterpret_cast<const char*>(row.data()),
                   static_cast<std::streamsize>(row.size()));
    }
    return file.good();
}

bool writeTGA(const Framebuffer& fb, const std::string& path) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }

    // 18-byte uncompressed true-color TGA header (top-left origin).
    std::array<std::uint8_t, 18> header{};
    header[2] = 2;  // Uncompressed RGB
    header[12] = static_cast<std::uint8_t>(fb.width & 0xFF);
    header[13] = static_cast<std::uint8_t>((fb.width >> 8) & 0xFF);
    header[14] = static_cast<std::uint8_t>(fb.height & 0xFF);
    header[15] = static_cast<std::uint8_t>((fb.height >> 8) & 0xFF);
    header[16] = 24;    // Bits per pixel
    header[17] = 0x20;  // Top-left origin flag
    file.write(reinterpret_cast<const char*>(header.data()), header.size());

    std::vector<std::uint8_t> row(static_cast<std::size_t>(fb.width) * 3);
    for (int y = 0; y < fb.height; ++y) {
        for (int x = 0; x < fb.width; ++x) {
            const PixelRGB& p = fb.at(x, y);
            const std::size_t idx = static_cast<std::size_t>(x) * 3;
            // TGA stores channels in BGR order.
            row[idx] = p.b;
            row[idx + 1] = p.g;
            row[idx + 2] = p.r;
        }
        file.write(reinterpret_cast<const char*>(row.data()),
                   static_cast<std::streamsize>(row.size()));
    }
    return file.good();
}

void printANSI(const Framebuffer& fb, std::ostream& out) {
    for (int y = 0; y < fb.height; y += 2) {
        for (int x = 0; x < fb.width; ++x) {
            const PixelRGB top = fb.at(x, y);
            const PixelRGB bot = (y + 1 < fb.height) ? fb.at(x, y + 1) : top;
            out << "\033[38;2;" << static_cast<int>(top.r) << ';' << static_cast<int>(top.g)
                << ';' << static_cast<int>(top.b) << "m"
                << "\033[48;2;" << static_cast<int>(bot.r) << ';' << static_cast<int>(bot.g)
                << ';' << static_cast<int>(bot.b) << "m▀";
        }
        out << "\033[0m\n";
    }
}

void printASCII(const Framebuffer& fb, std::ostream& out) {
    constexpr std::string_view kRamp = " .'`^\",:;Il!i><~+_-?][}{1)(|\\/*tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$";
    for (int y = 0; y < fb.height; y += 2) {
        for (int x = 0; x < fb.width; ++x) {
            const PixelRGB top = fb.at(x, y);
            const PixelRGB bot = (y + 1 < fb.height) ? fb.at(x, y + 1) : top;
            const double r = 0.5 * (top.r + bot.r);
            const double g = 0.5 * (top.g + bot.g);
            const double b = 0.5 * (top.b + bot.b);
            const double luma = (0.2126 * r + 0.7152 * g + 0.0722 * b) / 255.0;
            const std::size_t idx = std::min(
                kRamp.size() - 1,
                static_cast<std::size_t>(std::max(0.0, luma) * static_cast<double>(kRamp.size() - 1)));
            out << kRamp[idx];
        }
        out << '\n';
    }
}

}  // namespace gm::output
