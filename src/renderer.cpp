#include "renderer.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>
#include <vector>

namespace gm {

Renderer::Renderer(const Scene& scene, RenderConfig config)
    : scene_(scene), config_(config) {
    config_.width = std::max(1, config_.width);
    config_.height = std::max(1, config_.height);
    config_.aaSamples = std::clamp(config_.aaSamples, 1, 4);
    config_.maxSteps = std::max(16, config_.maxSteps);
    config_.maxReflections = std::clamp(config_.maxReflections, 0, 5);
}

sdf::Hit Renderer::traceRay(const Vec3& origin, const Vec3& dir, double maxDist,
                            double& outT) const {
    double t = 0.0;
    sdf::Hit lastHit;
    for (int i = 0; i < config_.maxSteps; ++i) {
        const Vec3 p = origin + dir * t;
        lastHit = scene_.map(p);
        if (lastHit.dist < config_.surfaceEps * (1.0 + t * 0.04)) {
            outT = t;
            return lastHit;
        }
        t += lastHit.dist;
        if (t > maxDist) {
            break;
        }
    }
    outT = maxDist;
    return {maxDist, -1};
}

// Tetrahedral finite difference normal estimation (4 SDF evaluations).
Vec3 Renderer::computeNormal(const Vec3& p) const {
    constexpr double h = 1e-3;
    const Vec3 k1{1.0, -1.0, -1.0};
    const Vec3 k2{-1.0, -1.0, 1.0};
    const Vec3 k3{-1.0, 1.0, -1.0};
    const Vec3 k4{1.0, 1.0, 1.0};

    return (k1 * scene_.map(p + k1 * h).dist +
            k2 * scene_.map(p + k2 * h).dist +
            k3 * scene_.map(p + k3 * h).dist +
            k4 * scene_.map(p + k4 * h).dist)
        .normalized();
}

// Inigo Quilez improved soft shadow marching.
double Renderer::softShadow(const Vec3& origin, const Vec3& dir, double maxDist) const {
    double res = 1.0;
    double t = 0.04;
    double prev = 1e20;
    const double k = scene_.sun().shadowSoftness;

    for (int i = 0; i < 48 && t < maxDist; ++i) {
        const double h = scene_.map(origin + dir * t).dist;
        if (h < 1e-4) {
            return 0.0;
        }
        const double y = h * h / (2.0 * prev);
        const double d = std::sqrt(std::max(0.0, h * h - y * y));
        res = std::min(res, k * d / std::max(1e-4, t - y));
        prev = h;
        t += clamp(h, 0.02, 0.65);
    }
    return clamp(res, 0.0, 1.0);
}

// 5-tap hemisphere ambient occlusion.
double Renderer::ambientOcclusion(const Vec3& p, const Vec3& normal) const {
    double occ = 0.0;
    double scale = 1.0;
    for (int i = 0; i < 5; ++i) {
        const double h = 0.03 + 0.14 * static_cast<double>(i);
        const double d = scene_.map(p + normal * h).dist;
        occ += (h - d) * scale;
        scale *= 0.78;
    }
    return clamp(1.0 - 2.6 * occ, 0.0, 1.0);
}

Color Renderer::shadeSky(const Vec3& dir) const {
    const auto& sky = scene_.sky();
    const double t = clamp(std::pow(std::max(0.0, dir.y), 0.55), 0.0, 1.0);
    Color col = mix(sky.horizon, sky.zenith, t);

    const double sunDot = std::max(0.0, dir.dot(scene_.sun().direction));
    col += sky.sunColor * (std::pow(sunDot, 10.0) * 0.35);

    if (sky.drawSynthSun) {
        // Stylized sliced synthwave sun disc sitting on the horizon.
        const double disc = smoothstep(sky.sunSize - 0.008, sky.sunSize + 0.002, sunDot);
        const double slice = smoothstep(0.05, 0.25, std::sin(dir.y * 140.0 + 0.5));
        const double stripeMask = (dir.y < 0.24) ? mix(0.18, 1.0, slice) : 1.0;
        const Color sunGrad = mix(Color{1.0, 0.18, 0.45}, sky.sunColor,
                                  clamp((dir.y - 0.06) / 0.24, 0.0, 1.0));
        col = mix(col, sunGrad * 2.2, disc * stripeMask);
    } else {
        col += sky.sunColor * (smoothstep(sky.sunSize, 1.0, sunDot) * 2.8);
    }

    return col;
}

Color Renderer::traceColor(const Vec3& origin, const Vec3& dir, int bounce) const {
    double t = 0.0;
    const sdf::Hit hit = traceRay(origin, dir, scene_.maxDistance(), t);
    const Color skyCol = shadeSky(dir);

    if (hit.materialId < 0) {
        return skyCol;
    }

    const Vec3 pos = origin + dir * t;
    const Vec3 normal = computeNormal(pos);
    const Vec3 viewDir = -dir;
    const Material mat = scene_.evaluateMaterial(hit.materialId, pos);

    const auto& sun = scene_.sun();
    const Vec3 lightDir = sun.direction;
    const Vec3 halfVec = (lightDir + viewDir).normalized();

    const double nDotL = std::max(0.0, normal.dot(lightDir));
    const double nDotV = std::max(0.0, normal.dot(viewDir));
    const double nDotH = std::max(0.0, normal.dot(halfVec));

    const double shadow = (nDotL > 0.0) ? softShadow(pos + normal * 0.015, lightDir, 28.0) : 0.0;
    const double ao = ambientOcclusion(pos, normal);

    // Lambert diffuse attenuated by metallic factor.
    const Color diffuse = mat.albedo * (1.0 - mat.metallic) * (nDotL * shadow * sun.intensity);

    // Blinn-Phong specular highlight scaled by surface smoothness.
    const double shininess = mix(180.0, 6.0, mat.roughness * mat.roughness);
    const Color specBase = mix(Color{0.04, 0.04, 0.04}, mat.albedo, mat.metallic);
    const double specStrength = std::pow(nDotH, shininess) * (1.0 - mat.roughness * 0.65);
    const Color specular = specBase * sun.color * (specStrength * nDotL * shadow * sun.intensity * 1.4);

    // Hemisphere ambient lighting (warm ground bounce + cool sky fill).
    const Color skyAmbient = scene_.sky().zenith * (0.35 + 0.65 * std::max(0.0, normal.y));
    const Color groundAmbient = scene_.sky().fogColor * (0.18 * (0.5 - 0.5 * normal.y));
    const Color ambient = mat.albedo * (skyAmbient + groundAmbient) * ao;

    // Scene-specific practical accent light from the Citadel's glowing core.
    Color localLight{0.0, 0.0, 0.0};
    if (scene_.id() == SceneId::Citadel && hit.materialId != 3) {
        const Vec3 toCore = Vec3{0.0, 1.80, 0.0} - pos;
        const double distSq = std::max(0.25, toCore.lengthSq());
        const Vec3 lDir = toCore / std::sqrt(distSq);
        const double coreNL = std::max(0.0, normal.dot(lDir));
        const double atten = 5.5 / (1.0 + distSq * 0.45);
        localLight += mat.albedo * Color{0.25, 0.95, 0.92} * (coreNL * atten);
    }

    Color color = ambient + diffuse * sun.color + specular + localLight + mat.emission;

    // Schlick Fresnel recursive reflections.
    if (bounce < config_.maxReflections && mat.reflectivity > 0.01) {
        const double f0 = mix(0.04, 0.92, mat.metallic);
        const double fresnel = f0 + (1.0 - f0) * std::pow(1.0 - nDotV, 5.0);
        const double reflWeight = clamp(mat.reflectivity * (0.35 + 0.65 * fresnel), 0.0, 0.92);

        const Vec3 reflDir = reflect(dir, normal).normalized();
        const Color reflCol = traceColor(pos + normal * 0.02, reflDir, bounce + 1);
        color = mix(color, reflCol * mix(Color{1.0}, mat.albedo, mat.metallic), reflWeight);
    }

    // Exponential atmospheric distance fog.
    const double fogAmount = 1.0 - std::exp(-t * scene_.sky().fogDensity);
    color = mix(color, scene_.sky().fogColor, clamp(fogAmount, 0.0, 1.0));

    return color;
}

Framebuffer Renderer::render(const ProgressCallback& onProgress) const {
    Framebuffer fb(config_.width, config_.height);
    const double aspect = static_cast<double>(config_.width) / static_cast<double>(config_.height);
    const int n = config_.aaSamples;
    const double invSamples = 1.0 / static_cast<double>(n * n);

    const unsigned hw = std::thread::hardware_concurrency();
    const int threadCount =
        (config_.threads > 0) ? config_.threads : static_cast<int>(std::max(1u, hw));

    std::atomic<int> nextRow{0};
    std::atomic<int> doneRows{0};

    auto worker = [&]() {
        while (true) {
            const int y = nextRow.fetch_add(1, std::memory_order_relaxed);
            if (y >= config_.height) {
                break;
            }
            for (int x = 0; x < config_.width; ++x) {
                Color accum{0.0, 0.0, 0.0};
                for (int sy = 0; sy < n; ++sy) {
                    for (int sx = 0; sx < n; ++sx) {
                        const double ox = (static_cast<double>(sx) + 0.5) / static_cast<double>(n);
                        const double oy = (static_cast<double>(sy) + 0.5) / static_cast<double>(n);
                        const double ndcX =
                            (2.0 * (static_cast<double>(x) + ox) / static_cast<double>(config_.width)) -
                            1.0;
                        const double ndcY =
                            1.0 -
                            (2.0 * (static_cast<double>(y) + oy) / static_cast<double>(config_.height));

                        const Vec3 dir = scene_.camera().rayDirection(ndcX, ndcY, aspect);
                        accum += traceColor(scene_.camera().position, dir, 0);
                    }
                }
                fb.at(x, y) = toPixelRGB(accum * invSamples);
            }

            const int completed = doneRows.fetch_add(1, std::memory_order_relaxed) + 1;
            if (onProgress && (completed % 8 == 0 || completed == config_.height)) {
                onProgress(completed, config_.height);
            }
        }
    };

    std::vector<std::thread> pool;
    pool.reserve(static_cast<std::size_t>(threadCount));
    for (int i = 0; i < threadCount; ++i) {
        pool.emplace_back(worker);
    }
    for (auto& th : pool) {
        th.join();
    }

    return fb;
}

}  // namespace gm
