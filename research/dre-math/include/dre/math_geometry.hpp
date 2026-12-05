#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <span>
namespace dre::math_geometry {
struct Vec {
    double x, y, z;
};
inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec operator*(Vec a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double squared_distance(Vec a, Vec b) { return dot(a - b, a - b); }
struct Ray {
    Vec origin, direction;
}; // finite, nonzero direction; bounded scene coordinates
struct Hit {
    double t = std::numeric_limits<double>::infinity();
    Vec normal{};
    bool found = false;
};
// DRE-P: radial form derived from a positive base and integer ratio.
struct Radial {
    Vec center;
    double base;
    unsigned numerator, denominator;
};
inline Hit intersect(Ray ray, Radial s) {
    if (!(s.base > 0) || !s.numerator || !s.denominator)
        return {};
    double r = s.base * double(s.numerator) / s.denominator;
    Vec q = ray.origin - s.center;
    double a = dot(ray.direction, ray.direction), b = dot(q, ray.direction), c = dot(q, q) - r * r;
    double disc = b * b - a * c;
    if (!(a > 0) || !(disc >= 0))
        return {};
    double root = std::sqrt(disc), k = -b - std::copysign(root, b);
    double t0 = k / a, t1 = k == 0 ? 0 : c / k;
    if (t0 > t1)
        std::swap(t0, t1);
    double t = t0 >= 0 ? t0 : t1;
    if (!(t >= 0) || !std::isfinite(t))
        return {};
    return {t, (q + ray.direction * t) * (1 / r), true};
}
// DRE-E: convex solid is the intersection of oriented half-spaces n dot p <= offset.
struct Plane {
    Vec normal;
    double offset;
}; // unit outward normal
inline Hit intersect(Ray ray, std::span<const Plane> planes) {
    if (planes.empty() || !(dot(ray.direction, ray.direction) > 0))
        return {};
    double lo = -std::numeric_limits<double>::infinity(), hi = -lo;
    Vec ln{}, hn{};
    for (auto p : planes) {
        double d = dot(p.normal, ray.direction), n = p.offset - dot(p.normal, ray.origin);
        if (d == 0) {
            if (n < 0)
                return {};
            continue;
        }
        double t = n / d;
        if (d < 0) {
            if (t > lo) {
                lo = t;
                ln = p.normal;
            }
        } else if (t < hi) {
            hi = t;
            hn = p.normal;
        }
        if (lo > hi)
            return {};
    }
    if (lo >= 0 && std::isfinite(lo))
        return {lo, ln, true};
    if (hi >= 0 && std::isfinite(hi))
        return {hi, hn, true};
    return {};
}
} // namespace dre::math_geometry
