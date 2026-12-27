#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace gm {

constexpr double kPi = 3.14159265358979323846;

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    constexpr Vec2() = default;
    constexpr Vec2(double s) : x(s), y(s) {}
    constexpr Vec2(double x_, double y_) : x(x_), y(y_) {}

    constexpr Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator*(double s) const { return {x * s, y * s}; }
    constexpr Vec2 operator/(double s) const { return {x / s, y / s}; }
    constexpr Vec2 operator-() const { return {-x, -y}; }

    double length() const { return std::sqrt(x * x + y * y); }
    double dot(const Vec2& o) const { return x * o.x + y * o.y; }
};

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    constexpr Vec3() = default;
    constexpr Vec3(double s) : x(s), y(s), z(s) {}
    constexpr Vec3(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}

    constexpr Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr Vec3 operator*(const Vec3& o) const { return {x * o.x, y * o.y, z * o.z}; }
    constexpr Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    constexpr Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
    constexpr Vec3 operator-() const { return {-x, -y, -z}; }

    constexpr Vec3& operator+=(const Vec3& o) {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
    constexpr Vec3& operator*=(double s) {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }

    constexpr double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    constexpr Vec3 cross(const Vec3& o) const {
        return {
            y * o.z - z * o.y,
            z * o.x - x * o.z,
            x * o.y - y * o.x,
        };
    }

    constexpr double lengthSq() const { return x * x + y * y + z * z; }
    double length() const { return std::sqrt(lengthSq()); }

    Vec3 normalized() const {
        const double len = length();
        return (len > 1e-12) ? (*this / len) : Vec3{0.0, 0.0, 0.0};
    }
};

constexpr Vec3 operator*(double s, const Vec3& v) { return v * s; }
constexpr Vec2 operator*(double s, const Vec2& v) { return v * s; }

inline Vec3 absVec(const Vec3& v) {
    return {std::abs(v.x), std::abs(v.y), std::abs(v.z)};
}

inline Vec2 absVec(const Vec2& v) {
    return {std::abs(v.x), std::abs(v.y)};
}

inline Vec3 maxVec(const Vec3& a, const Vec3& b) {
    return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
}

inline Vec2 maxVec(const Vec2& a, const Vec2& b) {
    return {std::max(a.x, b.x), std::max(a.y, b.y)};
}

inline Vec3 minVec(const Vec3& a, const Vec3& b) {
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)};
}

inline double clamp(double x, double lo, double hi) {
    return std::max(lo, std::min(x, hi));
}

inline Vec3 clampVec(const Vec3& v, double lo, double hi) {
    return {clamp(v.x, lo, hi), clamp(v.y, lo, hi), clamp(v.z, lo, hi)};
}

inline double mix(double a, double b, double t) {
    return a + (b - a) * t;
}

inline Vec3 mix(const Vec3& a, const Vec3& b, double t) {
    return a * (1.0 - t) + b * t;
}

inline double smoothstep(double edge0, double edge1, double x) {
    const double t = clamp((x - edge0) / (edge1 - edge0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

inline Vec3 reflect(const Vec3& incident, const Vec3& normal) {
    return incident - normal * (2.0 * incident.dot(normal));
}

inline Vec2 rotate2D(const Vec2& p, double angleRad) {
    const double c = std::cos(angleRad);
    const double s = std::sin(angleRad);
    return {c * p.x - s * p.y, s * p.x + c * p.y};
}

inline Vec3 rotateX(const Vec3& p, double angleRad) {
    const Vec2 yz = rotate2D({p.y, p.z}, angleRad);
    return {p.x, yz.x, yz.y};
}

inline Vec3 rotateY(const Vec3& p, double angleRad) {
    const Vec2 xz = rotate2D({p.x, p.z}, angleRad);
    return {xz.x, p.y, xz.y};
}

inline Vec3 rotateZ(const Vec3& p, double angleRad) {
    const Vec2 xy = rotate2D({p.x, p.y}, angleRad);
    return {xy.x, xy.y, p.z};
}

// --- Procedural noise utilities ---

inline double fract(double x) {
    return x - std::floor(x);
}

inline double hash21(double x, double y) {
    double h = std::sin(x * 127.1 + y * 311.7) * 43758.5453123;
    return fract(h);
}

inline double hash31(const Vec3& p) {
    double h = std::sin(p.dot({127.1, 311.7, 74.7})) * 43758.5453123;
    return fract(h);
}

inline double valueNoise2D(double x, double y) {
    const double ix = std::floor(x);
    const double iy = std::floor(y);
    const double fx = x - ix;
    const double fy = y - iy;

    const double ux = fx * fx * (3.0 - 2.0 * fx);
    const double uy = fy * fy * (3.0 - 2.0 * fy);

    const double a = hash21(ix, iy);
    const double b = hash21(ix + 1.0, iy);
    const double c = hash21(ix, iy + 1.0);
    const double d = hash21(ix + 1.0, iy + 1.0);

    return mix(mix(a, b, ux), mix(c, d, ux), uy);
}

inline double fbm2D(double x, double y, int octaves = 5) {
    double value = 0.0;
    double amp = 0.5;
    double freq = 1.0;
    for (int i = 0; i < octaves; ++i) {
        value += amp * valueNoise2D(x * freq, y * freq);
        // Rotate each octave slightly to reduce grid alignment artifacts.
        const double nx = 0.8 * x - 0.6 * y;
        const double ny = 0.6 * x + 0.8 * y;
        x = nx;
        y = ny;
        freq *= 2.02;
        amp *= 0.5;
    }
    return value;
}

// --- Color & Tone Mapping ---

using Color = Vec3;

struct PixelRGB {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
};

// ACES Filmic tone mapping approximation (Narkowicz 2015)
inline Color acesToneMap(const Color& c) {
    constexpr double a = 2.51;
    constexpr double b = 0.03;
    constexpr double cc = 2.43;
    constexpr double d = 0.59;
    constexpr double e = 0.14;
    auto mapChannel = [](double x) {
        x = std::max(0.0, x);
        return clamp((x * (a * x + b)) / (x * (cc * x + d) + e), 0.0, 1.0);
    };
    return {mapChannel(c.x), mapChannel(c.y), mapChannel(c.z)};
}

inline double linearToSrgb(double c) {
    c = clamp(c, 0.0, 1.0);
    return (c <= 0.0031308) ? (12.92 * c) : (1.055 * std::pow(c, 1.0 / 2.4) - 0.055);
}

inline PixelRGB toPixelRGB(const Color& linearColor) {
    const Color mapped = acesToneMap(linearColor);
    return {
        static_cast<std::uint8_t>(std::lround(linearToSrgb(mapped.x) * 255.0)),
        static_cast<std::uint8_t>(std::lround(linearToSrgb(mapped.y) * 255.0)),
        static_cast<std::uint8_t>(std::lround(linearToSrgb(mapped.z) * 255.0)),
    };
}

}  // namespace gm
