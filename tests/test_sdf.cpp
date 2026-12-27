#include "math.hpp"
#include "output.hpp"
#include "renderer.hpp"
#include "scene.hpp"
#include "sdf.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

int gFailures = 0;

void check(bool cond, const char* expr, int line) {
    if (!cond) {
        std::cerr << "[FAIL] line " << line << ": " << expr << '\n';
        ++gFailures;
    }
}

void checkNear(double actual, double expected, double tol, const char* label, int line) {
    if (std::abs(actual - expected) > tol) {
        std::cerr << "[FAIL] line " << line << ": " << label
                  << " got " << actual << ", expected " << expected
                  << " (tol " << tol << ")\n";
        ++gFailures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)
#define CHECK_NEAR(a, b, tol) checkNear((a), (b), (tol), #a " ~= " #b, __LINE__)

void testMath() {
    const gm::Vec3 a{1.0, 2.0, 3.0};
    const gm::Vec3 b{4.0, -1.0, 2.0};
    CHECK_NEAR(a.dot(b), 8.0, 1e-12);
    CHECK_NEAR(a.normalized().length(), 1.0, 1e-12);

    const gm::Vec3 x{1.0, 0.0, 0.0};
    const gm::Vec3 y{0.0, 1.0, 0.0};
    const gm::Vec3 z = x.cross(y);
    CHECK_NEAR(z.x, 0.0, 1e-12);
    CHECK_NEAR(z.y, 0.0, 1e-12);
    CHECK_NEAR(z.z, 1.0, 1e-12);

    const gm::Vec3 r = gm::rotateY(x, gm::kPi * 0.5);
    CHECK_NEAR(r.x, 0.0, 1e-12);
    CHECK_NEAR(r.z, 1.0, 1e-12);

    const gm::Color hdr{10.0, 2.0, 0.0};
    const gm::Color mapped = gm::acesToneMap(hdr);
    CHECK(mapped.x > 0.8 && mapped.x <= 1.0);
    CHECK(mapped.y > mapped.z);
    CHECK_NEAR(mapped.z, 0.0, 1e-12);

    const double n = gm::fbm2D(1.3, 2.7, 4);
    CHECK(n >= 0.0 && n <= 1.0);
}

void testSdfPrimitives() {
    using namespace gm::sdf;

    CHECK_NEAR(sphere({0.0, 0.0, 0.0}, 2.0), -2.0, 1e-12);
    CHECK_NEAR(sphere({2.0, 0.0, 0.0}, 2.0), 0.0, 1e-12);
    CHECK_NEAR(sphere({5.0, 0.0, 0.0}, 2.0), 3.0, 1e-12);

    CHECK_NEAR(plane({3.0, 1.5, -2.0}, {0.0, 1.0, 0.0}, 0.0), 1.5, 1e-12);
    CHECK_NEAR(box({0.0, 0.0, 0.0}, {1.0, 2.0, 3.0}), -1.0, 1e-12);
    CHECK_NEAR(box({2.0, 0.0, 0.0}, {1.0, 2.0, 3.0}), 1.0, 1e-12);

    CHECK_NEAR(torus({2.0, 0.0, 0.0}, 2.0, 0.5), -0.5, 1e-12);
    CHECK_NEAR(torus({2.5, 0.0, 0.0}, 2.0, 0.5), 0.0, 1e-12);

    CHECK_NEAR(cylinder({0.0, 0.0, 0.0}, 1.0, 2.0), -1.0, 1e-12);
    CHECK_NEAR(capsule({0.0, 0.0, 0.0}, {0.0, -1.0, 0.0}, {0.0, 1.0, 0.0}, 0.5), -0.5, 1e-12);
    CHECK_NEAR(octahedron({1.0, 0.0, 0.0}, 1.0), 0.0, 1e-6);

    // Smooth union should always be <= sharp union.
    const double d1 = sphere({-0.6, 0.0, 0.0}, 1.0);
    const double d2 = sphere({0.6, 0.0, 0.0}, 1.0);
    CHECK(opSmoothUnion(d1, d2, 0.4) <= opUnion(d1, d2) + 1e-12);
    CHECK(opSubtract(d1, d2) >= d1 - 1e-12);
    CHECK(opIntersect(d1, d2) >= d1 - 1e-12);
}

void testRendererAndScenes() {
    for (const auto& info : gm::Scene::availableScenes()) {
        gm::SceneId parsed{};
        CHECK(gm::Scene::parseSceneName(info.name, parsed));
        CHECK(parsed == info.id);

        gm::Scene scene(info.id);
        gm::RenderConfig cfg;
        cfg.width = 48;
        cfg.height = 28;
        cfg.aaSamples = 1;
        cfg.threads = 2;

        gm::Renderer renderer(scene, cfg);
        const gm::Framebuffer fb = renderer.render();
        CHECK(fb.width == 48 && fb.height == 28);

        // Verify the image is not completely blank/uniform.
        bool varies = false;
        const gm::PixelRGB first = fb.at(0, 0);
        for (const auto& px : fb.pixels) {
            if (px.r != first.r || px.g != first.g || px.b != first.b) {
                varies = true;
                break;
            }
        }
        CHECK(varies);

        // Ray straight down should hit geometry (normal should be unit length).
        double t = 0.0;
        const auto hit = renderer.traceRay({0.0, 10.0, 0.0}, {0.0, -1.0, 0.0}, 50.0, t);
        CHECK(hit.materialId >= 0);
        const gm::Vec3 n = renderer.computeNormal({0.0, 10.0 - t, 0.0});
        CHECK_NEAR(n.length(), 1.0, 1e-3);
    }
}

void testOutputs() {
    gm::Framebuffer fb(4, 4);
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            fb.at(x, y) = {static_cast<std::uint8_t>(x * 60),
                           static_cast<std::uint8_t>(y * 60), 128};
        }
    }

    const std::string ppmPath = "/tmp/glyphmarch_test.ppm";
    const std::string tgaPath = "/tmp/glyphmarch_test.tga";
    CHECK(gm::output::writePPM(fb, ppmPath));
    CHECK(gm::output::writeTGA(fb, tgaPath));

    {
        std::ifstream f(ppmPath, std::ios::binary | std::ios::ate);
        CHECK(f.good());
        CHECK(f.tellg() > 4 * 4 * 3);
    }
    {
        std::ifstream f(tgaPath, std::ios::binary | std::ios::ate);
        CHECK(f.good());
        CHECK(f.tellg() == 18 + 4 * 4 * 3);
    }

    std::remove(ppmPath.c_str());
    std::remove(tgaPath.c_str());

    std::ostringstream ansi;
    gm::output::printANSI(fb, ansi);
    CHECK(ansi.str().find("\033[38;2;") != std::string::npos);

    std::ostringstream ascii;
    gm::output::printASCII(fb, ascii);
    CHECK(!ascii.str().empty());
}

}  // namespace

int main() {
    testMath();
    testSdfPrimitives();
    testRendererAndScenes();
    testOutputs();

    if (gFailures == 0) {
        std::cout << "All glyphmarch tests passed.\n";
        return 0;
    }
    std::cerr << gFailures << " test(s) failed.\n";
    return 1;
}
