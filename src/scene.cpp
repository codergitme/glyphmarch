#include "scene.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace gm {

Vec3 Camera::rayDirection(double ndcX, double ndcY, double aspect) const {
    const Vec3 forward = (target - position).normalized();
    const Vec3 right = forward.cross(up).normalized();
    const Vec3 camUp = right.cross(forward).normalized();

    const double halfHeight = std::tan(fovDeg * 0.5 * kPi / 180.0);
    const double halfWidth = halfHeight * aspect;

    return (forward + right * (ndcX * halfWidth) + camUp * (ndcY * halfHeight)).normalized();
}

const std::vector<SceneInfo>& Scene::availableScenes() {
    static const std::vector<SceneInfo> kScenes = {
        {SceneId::Citadel, "citadel",
         "Sunset monolith sanctuary with a glowing octahedron core and reflective basin."},
        {SceneId::Sculpture, "sculpture",
         "Museum-lit CSG gallery with carved cube, twisted torus, and metallic orbs."},
        {SceneId::Arcade, "arcade",
         "Retro synthwave horizon with crystalline pillars, neon grid, and twilight sun."},
    };
    return kScenes;
}

bool Scene::parseSceneName(const std::string& name, SceneId& outId) {
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (const auto& info : availableScenes()) {
        if (info.name == lower) {
            outId = info.id;
            return true;
        }
    }
    return false;
}

Scene::Scene(SceneId id) : id_(id) {
    switch (id) {
        case SceneId::Citadel: {
            name_ = "citadel";
            camera_.position = {5.8, 3.1, 7.2};
            camera_.target = {0.0, 1.45, 0.0};
            camera_.fovDeg = 46.0;

            sun_.direction = Vec3{-0.58, 0.30, -0.76}.normalized();
            sun_.color = {1.0, 0.72, 0.42};
            sun_.intensity = 2.5;
            sun_.shadowSoftness = 14.0;

            sky_.zenith = {0.03, 0.06, 0.18};
            sky_.horizon = {0.92, 0.38, 0.18};
            sky_.sunColor = {1.0, 0.85, 0.55};
            sky_.fogColor = {0.34, 0.18, 0.18};
            sky_.fogDensity = 0.014;
            sky_.sunSize = 0.9965;
            maxDistance_ = 95.0;

            // 0: Dark obsidian water/slate basin
            materials_.push_back(Material{
                .albedo = {0.07, 0.09, 0.12},
                .roughness = 0.08,
                .metallic = 0.25,
                .reflectivity = 0.55,
            });
            // 1: Warm sandstone stone / monoliths
            materials_.push_back(Material{
                .albedo = {0.52, 0.39, 0.30},
                .roughness = 0.78,
                .metallic = 0.0,
                .reflectivity = 0.04,
            });
            // 2: Brushed antique bronze frame
            materials_.push_back(Material{
                .albedo = {0.82, 0.62, 0.32},
                .roughness = 0.24,
                .metallic = 0.92,
                .reflectivity = 0.45,
            });
            // 3: Emissive cyan-gold energy core
            materials_.push_back(Material{
                .albedo = {0.2, 0.95, 0.92},
                .roughness = 0.15,
                .metallic = 0.0,
                .reflectivity = 0.2,
                .emission = {0.7, 3.8, 3.6},
            });
            // 4: Floating chrome satellite spheres
            materials_.push_back(Material{
                .albedo = {0.88, 0.90, 0.94},
                .roughness = 0.12,
                .metallic = 0.96,
                .reflectivity = 0.72,
            });
            break;
        }
        case SceneId::Sculpture: {
            name_ = "sculpture";
            camera_.position = {4.4, 2.75, 5.4};
            camera_.target = {0.0, 1.15, 0.0};
            camera_.fovDeg = 44.0;

            sun_.direction = Vec3{0.55, 0.72, 0.42}.normalized();
            sun_.color = {1.0, 0.94, 0.86};
            sun_.intensity = 1.65;
            sun_.shadowSoftness = 18.0;

            sky_.zenith = {0.14, 0.20, 0.34};
            sky_.horizon = {0.58, 0.63, 0.72};
            sky_.sunColor = {1.0, 0.96, 0.88};
            sky_.fogColor = {0.42, 0.48, 0.58};
            sky_.fogDensity = 0.014;
            sky_.sunSize = 0.997;
            maxDistance_ = 75.0;

            // 0: Studio checkerboard floor
            materials_.push_back(Material{
                .albedo = {0.78, 0.78, 0.80},
                .roughness = 0.35,
                .metallic = 0.0,
                .reflectivity = 0.16,
                .checkerboard = true,
                .checkerColor = {0.16, 0.18, 0.22},
                .checkerScale = 1.0,
            });
            // 1: Terracotta ceramic carved cube
            materials_.push_back(Material{
                .albedo = {0.82, 0.32, 0.22},
                .roughness = 0.42,
                .metallic = 0.05,
                .reflectivity = 0.12,
            });
            // 2: Brushed gold twisted torus
            materials_.push_back(Material{
                .albedo = {0.95, 0.74, 0.30},
                .roughness = 0.18,
                .metallic = 0.95,
                .reflectivity = 0.55,
            });
            // 3: Mirror sphere
            materials_.push_back(Material{
                .albedo = {0.92, 0.94, 0.98},
                .roughness = 0.04,
                .metallic = 1.0,
                .reflectivity = 0.85,
            });
            // 4: Cobalt matte pedestal
            materials_.push_back(Material{
                .albedo = {0.18, 0.32, 0.58},
                .roughness = 0.55,
                .metallic = 0.05,
                .reflectivity = 0.08,
            });
            break;
        }
        case SceneId::Arcade: {
            name_ = "arcade";
            camera_.position = {0.0, 1.9, 6.6};
            camera_.target = {0.0, 1.35, -8.0};
            camera_.fovDeg = 54.0;

            sun_.direction = Vec3{0.0, 0.18, -0.98}.normalized();
            sun_.color = {1.0, 0.45, 0.65};
            sun_.intensity = 2.2;
            sun_.shadowSoftness = 12.0;

            sky_.zenith = {0.03, 0.02, 0.10};
            sky_.horizon = {0.38, 0.06, 0.36};
            sky_.sunColor = {1.0, 0.62, 0.18};
            sky_.fogColor = {0.16, 0.04, 0.22};
            sky_.fogDensity = 0.024;
            sky_.sunSize = 0.992;
            sky_.drawSynthSun = true;
            maxDistance_ = 110.0;

            // 0: Reflective neon grid floor
            materials_.push_back(Material{
                .albedo = {0.03, 0.02, 0.06},
                .roughness = 0.12,
                .metallic = 0.25,
                .reflectivity = 0.45,
                .grid = true,
                .gridColor = {0.95, 0.16, 0.78},
                .gridScale = 1.0,
            });
            // 1: Dark obsidian pillar
            materials_.push_back(Material{
                .albedo = {0.08, 0.07, 0.16},
                .roughness = 0.22,
                .metallic = 0.65,
                .reflectivity = 0.35,
            });
            // 2: Cyan neon ring emission
            materials_.push_back(Material{
                .albedo = {0.1, 0.9, 1.0},
                .roughness = 0.1,
                .metallic = 0.0,
                .reflectivity = 0.0,
                .emission = {0.2, 2.8, 3.6},
            });
            // 3: Magenta monolith beacon
            materials_.push_back(Material{
                .albedo = {1.0, 0.18, 0.72},
                .roughness = 0.1,
                .metallic = 0.0,
                .reflectivity = 0.0,
                .emission = {3.2, 0.35, 1.8},
            });
            break;
        }
    }
}

sdf::Hit Scene::map(const Vec3& p) const {
    switch (id_) {
        case SceneId::Citadel:
            return mapCitadel(p);
        case SceneId::Sculpture:
            return mapSculpture(p);
        case SceneId::Arcade:
            return mapArcade(p);
    }
    return {};
}

sdf::Hit Scene::mapCitadel(const Vec3& p) const {
    // Subtle concentric ripples on the reflective basin floor.
    const double r = Vec2{p.x, p.z}.length();
    const double ripple = 0.012 * std::sin(r * 5.0) * std::exp(-r * 0.14);
    sdf::Hit res{sdf::plane(p, {0.0, 1.0, 0.0}, -ripple), 0};

    // Stepped smooth-blended sandstone plinth.
    const double base1 = sdf::cylinder(p - Vec3{0.0, 0.20, 0.0}, 2.45, 0.20);
    const double base2 = sdf::cylinder(p - Vec3{0.0, 0.45, 0.0}, 1.72, 0.18);
    const double plinth = sdf::opSmoothUnion(base1, base2, 0.16);
    res = sdf::Hit::nearest(res, {plinth, 1});

    // Bronze sanctuary box-frame rotated slightly for visual depth.
    const Vec3 fp = rotateY(p - Vec3{0.0, 1.78, 0.0}, 0.42);
    const double frame = sdf::boxFrame(fp, {1.12, 1.12, 1.12}, 0.12);
    res = sdf::Hit::nearest(res, {frame, 2});

    // Glowing floating octahedron core inside the sanctuary.
    const Vec3 cp = rotateX(rotateY(p - Vec3{0.0, 1.80, 0.0}, 0.78), 0.35);
    const double core = sdf::octahedron(cp, 0.62);
    res = sdf::Hit::nearest(res, {core, 3});

    // Outer flanking monolith pillars forming a semicircular colonnade behind the sanctuary.
    double monoliths = 1e9;
    for (int i = 0; i < 6; ++i) {
        const double angle = -1.65 + i * 0.66;
        const double rad = 6.2;
        const Vec3 center{std::sin(angle) * rad, 0.0, -std::cos(angle) * rad - 1.2};
        const double height = 2.0 + 0.75 * std::sin(i * 1.4 + 0.4);
        Vec3 mp = rotateY(p - center, angle);
        const double col = sdf::roundBox(mp - Vec3{0.0, height, 0.0}, {0.42, height, 0.42}, 0.06);
        const double notch = sdf::box(mp - Vec3{0.0, height * 1.25, 0.0}, {0.55, 0.14, 0.18});
        monoliths = sdf::opUnion(monoliths, sdf::opSmoothSubtract(col, notch, 0.05));
    }
    res = sdf::Hit::nearest(res, {monoliths, 1});

    // Orbiting chrome spheres catching sunset and cyan core reflections.
    const double s1 = sdf::sphere(p - Vec3{-2.15, 1.45, 1.25}, 0.44);
    const double s2 = sdf::sphere(p - Vec3{2.25, 2.35, -0.75}, 0.36);
    const double s3 = sdf::sphere(p - Vec3{1.55, 0.82, 2.15}, 0.28);
    res = sdf::Hit::nearest(res, {std::min({s1, s2, s3}), 4});

    return res;
}

sdf::Hit Scene::mapSculpture(const Vec3& p) const {
    sdf::Hit res{sdf::plane(p, {0.0, 1.0, 0.0}, 0.0), 0};

    // Cobalt pedestal.
    const double ped = sdf::roundBox(p - Vec3{0.0, 0.32, 0.0}, {1.6, 0.32, 1.6}, 0.05);
    res = sdf::Hit::nearest(res, {ped, 4});

    // Carved terracotta cube (rounded box minus central sphere and side cylinders).
    const Vec3 qp = rotateY(p - Vec3{0.0, 1.55, 0.0}, 0.52);
    const double outer = sdf::roundBox(qp, {0.92, 0.92, 0.92}, 0.12);
    const double carveSphere = sdf::sphere(qp, 1.18);
    const double carved = sdf::opSmoothSubtract(outer, carveSphere, 0.06);
    res = sdf::Hit::nearest(res, {carved, 1});

    // Floating twisted golden torus hovering around the sculpture.
    const Vec3 tp = sdf::opTwistY(rotateX(p - Vec3{0.0, 1.55, 0.0}, 0.38), 0.7);
    const double ring = sdf::torus(tp, 1.55, 0.13);
    res = sdf::Hit::nearest(res, {ring, 2});

    // Mirror spheres perched around the gallery.
    const double m1 = sdf::sphere(p - Vec3{0.0, 1.55, 0.0}, 0.48);
    const double m2 = sdf::sphere(p - Vec3{-2.4, 0.65, 1.15}, 0.65);
    const double m3 = sdf::sphere(p - Vec3{2.3, 0.45, 1.35}, 0.45);
    res = sdf::Hit::nearest(res, {std::min({m1, m2, m3}), 3});

    return res;
}

sdf::Hit Scene::mapArcade(const Vec3& p) const {
    sdf::Hit res{sdf::plane(p, {0.0, 1.0, 0.0}, 0.0), 0};

    // Repeating corridor pillars along Z, mirrored symmetrically on X.
    const double zRepeat = 5.5;
    const Vec3 rp{std::abs(p.x) - 3.6, p.y, std::fmod(p.z + 2.75 + 550.0, zRepeat) - 2.75};
    const double pillar = sdf::roundBox(rp - Vec3{0.0, 2.2, 0.0}, {0.42, 2.2, 0.42}, 0.05);
    res = sdf::Hit::nearest(res, {pillar, 1});

    // Glowing vertical strips recessed onto each pillar.
    const double strip = sdf::box(rp - Vec3{-0.40, 2.1, 0.0}, {0.04, 1.65, 0.08});
    res = sdf::Hit::nearest(res, {strip, 2});

    // Central floating neon gateway arches receding toward the horizon.
    const Vec3 ap{p.x, p.y - 2.15, std::fmod(p.z + 5.5 + 550.0, 11.0) - 5.5};
    const double arch = sdf::torus(rotateX(ap, kPi * 0.5), 2.9, 0.11);
    res = sdf::Hit::nearest(res, {arch, 3});

    // Distant central monolith diamond framing the synthwave sun.
    const Vec3 mp = rotateY(p - Vec3{0.0, 1.65, -3.5}, 0.785);
    const double diamond = sdf::octahedron(mp, 0.85);
    res = sdf::Hit::nearest(res, {diamond, 2});

    return res;
}

Material Scene::evaluateMaterial(int materialId, const Vec3& p) const {
    if (materialId < 0 || static_cast<std::size_t>(materialId) >= materials_.size()) {
        return Material{};
    }
    Material m = materials_[static_cast<std::size_t>(materialId)];

    if (m.checkerboard) {
        const double s = m.checkerScale;
        const int check = (static_cast<int>(std::floor(p.x * s)) +
                           static_cast<int>(std::floor(p.z * s))) &
                          1;
        if (check != 0) {
            m.albedo = m.checkerColor;
            m.reflectivity *= 0.4;
        }
    }

    if (m.grid) {
        const double s = m.gridScale;
        const double gx = std::abs(fract(p.x * s + 0.5) - 0.5);
        const double gz = std::abs(fract(p.z * s + 0.5) - 0.5);
        const double line = std::min(gx, gz);
        const double distFade = std::exp(-std::abs(p.z) * 0.032);
        const double glow = (1.0 - smoothstep(0.015, 0.055, line)) * distFade;
        m.emission += m.gridColor * (glow * 2.4);
    }

    // Subtle procedural sandstone grain on the Citadel monoliths.
    if (id_ == SceneId::Citadel && materialId == 1) {
        const double grain = fbm2D(p.x * 1.8 + p.z * 0.7, p.y * 2.6, 4);
        m.albedo = m.albedo * (0.78 + 0.44 * grain);
    }

    return m;
}

}  // namespace gm
