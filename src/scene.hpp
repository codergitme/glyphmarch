#pragma once

#include "math.hpp"
#include "sdf.hpp"

#include <string>
#include <vector>

namespace gm {

struct Material {
    Color albedo{0.8, 0.8, 0.8};
    double roughness = 0.5;
    double metallic = 0.0;
    double reflectivity = 0.0;
    Color emission{0.0, 0.0, 0.0};
    bool checkerboard = false;
    Color checkerColor{0.15, 0.15, 0.18};
    double checkerScale = 1.0;
    bool grid = false;
    Color gridColor{0.95, 0.25, 0.75};
    double gridScale = 1.0;
};

struct Camera {
    Vec3 position{0.0, 2.0, 6.0};
    Vec3 target{0.0, 1.0, 0.0};
    Vec3 up{0.0, 1.0, 0.0};
    double fovDeg = 48.0;

    Vec3 rayDirection(double ndcX, double ndcY, double aspect) const;
};

struct Light {
    Vec3 direction;  // Normalized vector pointing *toward* the light source.
    Color color{1.0, 1.0, 1.0};
    double intensity = 1.0;
    double shadowSoftness = 16.0;
};

struct SkySettings {
    Color zenith{0.08, 0.16, 0.36};
    Color horizon{0.92, 0.58, 0.34};
    Color sunColor{1.0, 0.88, 0.65};
    Color fogColor{0.55, 0.42, 0.38};
    double fogDensity = 0.018;
    double sunSize = 0.996;
    bool drawSynthSun = false;
};

enum class SceneId {
    Citadel,
    Sculpture,
    Arcade,
};

struct SceneInfo {
    SceneId id;
    std::string name;
    std::string description;
};

class Scene {
public:
    explicit Scene(SceneId id);

    SceneId id() const { return id_; }
    const std::string& name() const { return name_; }
    const Camera& camera() const { return camera_; }
    const Light& sun() const { return sun_; }
    const SkySettings& sky() const { return sky_; }
    double maxDistance() const { return maxDistance_; }

    sdf::Hit map(const Vec3& p) const;
    Material evaluateMaterial(int materialId, const Vec3& p) const;

    static const std::vector<SceneInfo>& availableScenes();
    static bool parseSceneName(const std::string& name, SceneId& outId);

private:
    sdf::Hit mapCitadel(const Vec3& p) const;
    sdf::Hit mapSculpture(const Vec3& p) const;
    sdf::Hit mapArcade(const Vec3& p) const;

    SceneId id_;
    std::string name_;
    Camera camera_;
    Light sun_;
    SkySettings sky_;
    double maxDistance_ = 85.0;
    std::vector<Material> materials_;
};

}  // namespace gm
