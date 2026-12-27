#pragma once

#include "math.hpp"

#include <algorithm>
#include <cmath>

namespace gm::sdf {

// Result of evaluating a scene SDF: signed distance and material ID.
struct Hit {
    double dist = 1e9;
    int materialId = -1;

    static Hit nearest(const Hit& a, const Hit& b) {
        return (a.dist <= b.dist) ? a : b;
    }
};

// --- Exact & Bound SDF Primitives (after Inigo Quilez) ---

inline double sphere(const Vec3& p, double radius) {
    return p.length() - radius;
}

inline double plane(const Vec3& p, const Vec3& normal, double offset = 0.0) {
    return p.dot(normal) + offset;
}

inline double box(const Vec3& p, const Vec3& halfExtents) {
    const Vec3 q = absVec(p) - halfExtents;
    return maxVec(q, Vec3{0.0}).length() + std::min(std::max(q.x, std::max(q.y, q.z)), 0.0);
}

inline double roundBox(const Vec3& p, const Vec3& halfExtents, double radius) {
    const Vec3 q = absVec(p) - halfExtents + Vec3{radius};
    return maxVec(q, Vec3{0.0}).length() + std::min(std::max(q.x, std::max(q.y, q.z)), 0.0) - radius;
}

inline double torus(const Vec3& p, double majorRadius, double minorRadius) {
    const Vec2 q{Vec2{p.x, p.z}.length() - majorRadius, p.y};
    return q.length() - minorRadius;
}

inline double cylinder(const Vec3& p, double radius, double halfHeight) {
    const Vec2 d{Vec2{p.x, p.z}.length() - radius, std::abs(p.y) - halfHeight};
    return std::min(std::max(d.x, d.y), 0.0) + maxVec(d, Vec2{0.0}).length();
}

inline double capsule(const Vec3& p, const Vec3& a, const Vec3& b, double radius) {
    const Vec3 pa = p - a;
    const Vec3 ba = b - a;
    const double h = clamp(pa.dot(ba) / std::max(ba.lengthSq(), 1e-12), 0.0, 1.0);
    return (pa - ba * h).length() - radius;
}

inline double octahedron(const Vec3& p, double s) {
    const Vec3 q = absVec(p);
    const double m = q.x + q.y + q.z - s;
    Vec3 r;
    if (3.0 * q.x < m) {
        r = q;
    } else if (3.0 * q.y < m) {
        r = {q.y, q.z, q.x};
    } else if (3.0 * q.z < m) {
        r = {q.z, q.x, q.y};
    } else {
        return m * 0.57735027;
    }
    const double k = clamp(0.5 * (r.z - r.y + s), 0.0, s);
    return Vec3{r.x, r.y - s + k, r.z - k}.length();
}

inline double boxFrame(const Vec3& p, const Vec3& b, double e) {
    const Vec3 pa = absVec(p) - b;
    const Vec3 q = absVec(pa + Vec3{e}) - Vec3{e};
    const double d1 = maxVec({pa.x, q.y, q.z}, Vec3{0.0}).length() +
                      std::min(std::max(pa.x, std::max(q.y, q.z)), 0.0);
    const double d2 = maxVec({q.x, pa.y, q.z}, Vec3{0.0}).length() +
                      std::min(std::max(q.x, std::max(pa.y, q.z)), 0.0);
    const double d3 = maxVec({q.x, q.y, pa.z}, Vec3{0.0}).length() +
                      std::min(std::max(q.x, std::max(q.y, pa.z)), 0.0);
    return std::min(d1, std::min(d2, d3));
}

// --- CSG Boolean Operations ---

inline double opUnion(double d1, double d2) {
    return std::min(d1, d2);
}

inline double opSubtract(double d1, double d2) {
    return std::max(d1, -d2);
}

inline double opIntersect(double d1, double d2) {
    return std::max(d1, d2);
}

inline double opSmoothUnion(double d1, double d2, double k) {
    const double h = clamp(0.5 + 0.5 * (d2 - d1) / k, 0.0, 1.0);
    return mix(d2, d1, h) - k * h * (1.0 - h);
}

inline double opSmoothSubtract(double d1, double d2, double k) {
    const double h = clamp(0.5 - 0.5 * (d1 + d2) / k, 0.0, 1.0);
    return mix(d1, -d2, h) + k * h * (1.0 - h);
}

inline double opSmoothIntersect(double d1, double d2, double k) {
    const double h = clamp(0.5 - 0.5 * (d2 - d1) / k, 0.0, 1.0);
    return mix(d2, d1, h) + k * h * (1.0 - h);
}

inline Hit opSmoothUnionHit(const Hit& a, const Hit& b, double k) {
    const double d = opSmoothUnion(a.dist, b.dist, k);
    return {d, (a.dist <= b.dist) ? a.materialId : b.materialId};
}

// --- Domain Operations ---

inline Vec3 opRepeatXZ(const Vec3& p, double period) {
    const double hx = period * 0.5;
    return {
        std::fmod(p.x + hx + 1000.0 * period, period) - hx,
        p.y,
        std::fmod(p.z + hx + 1000.0 * period, period) - hx,
    };
}

inline Vec3 opRepeatLimitedXZ(const Vec3& p, double period, const Vec2& limit) {
    const double rx = clamp(std::round(p.x / period), -limit.x, limit.x);
    const double rz = clamp(std::round(p.z / period), -limit.y, limit.y);
    return {p.x - period * rx, p.y, p.z - period * rz};
}

inline Vec3 opTwistY(const Vec3& p, double amount) {
    const Vec2 xz = rotate2D({p.x, p.z}, amount * p.y);
    return {xz.x, p.y, xz.y};
}

inline Vec3 opElongate(const Vec3& p, const Vec3& h) {
    return p - clampVec(p, -h.x, h.x);
}

}  // namespace gm::sdf
