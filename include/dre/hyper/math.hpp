#pragma once
#include <array>
#include <cmath>
#include <concepts>
#include <optional>
#include <cstddef>

namespace dre::hyper {
template<std::size_t N, std::floating_point Real = double>
using Vector = std::array<Real,N>;
template<std::size_t N, std::floating_point Real = double>
using Matrix = std::array<Vector<N,Real>,N>;

template<std::size_t N, std::floating_point R>
constexpr R dot(const Vector<N,R>& a, const Vector<N,R>& b) {
    R sum{};
    for (std::size_t i=0;i<N;++i) sum += a[i]*b[i];
    return sum;
}
template<std::size_t N, std::floating_point R>
R magnitude(const Vector<N,R>& a) { return std::sqrt(dot(a,a)); }
template<std::size_t N, std::floating_point R>
std::optional<Vector<N,R>> normalize(Vector<N,R> a) {
    const auto n = magnitude(a);
    if (!(n > 0) || !std::isfinite(n)) return {};
    for (auto& x : a) x /= n;
    return a;
}
template<std::size_t N, std::floating_point R>
R distance(Vector<N,R> a, const Vector<N,R>& b) {
    for (std::size_t i=0;i<N;++i) a[i] -= b[i];
    return magnitude(a);
}
template<std::size_t N, std::floating_point R>
constexpr Vector<N,R> transform(const Matrix<N,R>& m, const Vector<N,R>& v) {
    Vector<N,R> result{};
    for (std::size_t i=0;i<N;++i) result[i] = dot(m[i],v);
    return result;
}
template<std::size_t N, std::floating_point R>
void rotate(Vector<N,R>& v, std::size_t a, std::size_t b, R cosine, R sine) {
    if (a >= N || b >= N || a == b) return;
    const R first = cosine*v[a]-sine*v[b];
    v[b] = sine*v[a]+cosine*v[b];
    v[a] = first;
}
template<std::size_t N, std::floating_point R>
Vector<N-1,R> orthographic(const Vector<N,R>& v) {
    Vector<N-1,R> result{};
    for (std::size_t i=0;i<N-1;++i) result[i] = v[i];
    return result;
}
template<std::size_t N, std::floating_point R>
std::optional<Vector<N-1,R>> perspective(const Vector<N,R>& v, R eye, R near) {
    const auto depth = eye-v.back();
    if (!(near > 0 && eye > 0 && depth >= near) || !std::isfinite(depth)) return {};
    auto result = orthographic(v);
    for (auto& x : result) x *= eye/depth;
    return result;
}
template<std::size_t N, std::floating_point R>
std::optional<Vector<N,R>> intersect(const Vector<N,R>& a, const Vector<N,R>& b,
                                     const Vector<N,R>& normal, R plane) {
    const auto da = dot(a,normal)-plane;
    const auto db = dot(b,normal)-plane;
    if ((da<0 && db<0) || (da>0 && db>0) || da == db) return {};
    Vector<N,R> point;
    for (std::size_t i=0;i<N;++i) point[i] = std::lerp(a[i],b[i],da/(da-db));
    return point;
}
} // namespace dre::hyper
