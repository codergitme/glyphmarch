#pragma once

#include "math.hpp"
#include "scene.hpp"

#include <functional>
#include <vector>

namespace gm {

struct RenderConfig {
    int width = 640;
    int height = 360;
    int aaSamples = 2;        // N x N supersampling grid (1 = off, 2 = 4x, etc.)
    int maxSteps = 128;       // Max raymarching iterations per ray
    int maxReflections = 2;   // Maximum recursive reflection bounces
    int threads = 0;          // 0 = auto-detect hardware concurrency
    double surfaceEps = 1e-3;
};

struct Framebuffer {
    int width = 0;
    int height = 0;
    std::vector<PixelRGB> pixels;

    Framebuffer() = default;
    Framebuffer(int w, int h) : width(w), height(h), pixels(static_cast<std::size_t>(w * h)) {}

    PixelRGB& at(int x, int y) {
        return pixels[static_cast<std::size_t>(y * width + x)];
    }
    const PixelRGB& at(int x, int y) const {
        return pixels[static_cast<std::size_t>(y * width + x)];
    }
};

class Renderer {
public:
    using ProgressCallback = std::function<void(int completedRows, int totalRows)>;

    explicit Renderer(const Scene& scene, RenderConfig config = {});

    Framebuffer render(const ProgressCallback& onProgress = nullptr) const;

    // Public helpers for testing and inspection
    sdf::Hit traceRay(const Vec3& origin, const Vec3& dir, double maxDist, double& outT) const;
    Vec3 computeNormal(const Vec3& p) const;

private:
    Color shadeSky(const Vec3& dir) const;
    Color traceColor(const Vec3& origin, const Vec3& dir, int bounce) const;
    double softShadow(const Vec3& origin, const Vec3& dir, double maxDist) const;
    double ambientOcclusion(const Vec3& p, const Vec3& normal) const;

    const Scene& scene_;
    RenderConfig config_;
};

}  // namespace gm
