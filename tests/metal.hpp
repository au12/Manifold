// SPDX-License-Identifier: MIT
// Just enough of Metal's language, and of GLSL's, to compile the shaders as C++ and run them on a computer that has neither: see shaders.mjs.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
using uint = unsigned;
struct float2 { union { struct { float x, y; }; struct { float r, g; }; }; float2() {} explicit float2(float v) : x(v), y(v) {} float2(float a, float b) : x(a), y(b) {} float &operator[](int i) { return (&x)[i]; } };
struct float3 { union { struct { float x, y, z; }; struct { float r, g, b; }; }; float3() {} explicit float3(float v) : x(v), y(v), z(v) {} float3(float a, float b, float c) : x(a), y(b), z(c) {} float3(float a, float2 b) : x(a), y(b.x), z(b.y) {} float &operator[](int i) { return (&x)[i]; }
    float2 xy_() const { return {x, y}; } float2 xz_() const { return {x, z}; } float2 yz_() const { return {y, z}; } float2 zy_() const { return {z, y}; } float3 yzx_() const { return {y, z, x}; } };
struct float4 { union { struct { float x, y, z, w; }; struct { float r, g, b, a; }; }; float4() {} explicit float4(float v) : x(v), y(v), z(v), w(v) {} float4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {} float4(float3 v, float d) : x(v.x), y(v.y), z(v.z), w(d) {} float &operator[](int i) { return (&x)[i]; }
    float2 xy_() const { return {x, y}; } float2 zw_() const { return {z, w}; } float3 xyz_() const { return {x, y, z}; } float3 rgb_() const { return {x, y, z}; } };
template <class T> constexpr int size() { return sizeof(T) / sizeof(float); }
template <class T, class F> T each(T a, F f) { for (int i = 0; i < size<T>(); ++i) a[i] = f(a[i], i); return a; }
#define VECTOR(T) \
    inline T operator+(T a, T b) { return each(a, [&](float v, int i) { return v + b[i]; }); } inline T operator-(T a, T b) { return each(a, [&](float v, int i) { return v - b[i]; }); } inline T operator*(T a, T b) { return each(a, [&](float v, int i) { return v * b[i]; }); } inline T operator/(T a, T b) { return each(a, [&](float v, int i) { return v / b[i]; }); } \
    inline T operator+(T a, float b) { return a + T(b); } inline T operator-(T a, float b) { return a - T(b); } inline T operator*(T a, float b) { return a * T(b); } inline T operator/(T a, float b) { return a / T(b); } inline T operator+(float a, T b) { return T(a) + b; } inline T operator-(float a, T b) { return T(a) - b; } inline T operator*(float a, T b) { return T(a) * b; } inline T operator/(float a, T b) { return T(a) / b; } \
    inline T operator-(T a) { return T(0.f) - a; } template <class Q> T &operator+=(T &a, Q b) { return a = a + b; } template <class Q> T &operator-=(T &a, Q b) { return a = a - b; } template <class Q> T &operator*=(T &a, Q b) { return a = a * b; } template <class Q> T &operator/=(T &a, Q b) { return a = a / b; } \
    inline T sin(T a) { return each(a, [](float v, int) { return std::sin(v); }); } inline T abs(T a) { return each(a, [](float v, int) { return std::fabs(v); }); } inline T sqrt(T a) { return each(a, [](float v, int) { return std::sqrt(v); }); } inline T min(T a, T b) { return each(a, [&](float v, int i) { return std::min(v, b[i]); }); } inline T max(T a, T b) { return each(a, [&](float v, int i) { return std::max(v, b[i]); }); } inline T min(T a, float b) { return min(a, T(b)); } inline T max(T a, float b) { return max(a, T(b)); } inline T mix(T a, T b, float t) { return a + (b - a) * t; } \
    inline float dot(T a, T b) { float s = 0; for (int i = 0; i < size<T>(); ++i) s += a[i] * b[i]; return s; } inline float length(T a) { return std::sqrt(dot(a, a)); } inline T normalize(T a) { return a / length(a); }
VECTOR(float2) VECTOR(float3) VECTOR(float4)
using std::abs; using std::atan2; using std::cos; using std::exp; using std::floor; using std::pow; using std::sin; using std::sqrt;
inline float min(float a, float b) { return a < b ? a : b; } inline float max(float a, float b) { return a > b ? a : b; } inline float clamp(float v, float a, float b) { return min(max(v, a), b); } inline int clamp(int v, int a, int b) { return std::min(std::max(v, a), b); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; } inline float fract(float a) { return a - std::floor(a); } inline float sign(float a) { return a > 0 ? 1.f : a < 0 ? -1.f : 0.f; } inline float step(float e, float v) { return v < e ? 0.f : 1.f; }
inline float smoothstep(float a, float b, float v) { if (!(a < b)) { std::puts("smoothstep(a, b) needs a < b: the other way around each graphics card does what it likes"); std::exit(1); } const float t = clamp((v - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
inline float3 cross(float3 a, float3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; } inline float3 reflect(float3 i, float3 n) { return i - n * (2 * dot(n, i)); }
struct float4x4 { float4 c[4]; const float4 &operator[](int i) const { return c[i]; } float4 &operator[](int i) { return c[i]; } };

// A picture made up of squares, each of one colour. In some there is nothing, and where one starts the next part does.
struct Picture {
    int seed = 0; float bright = 1, depth = -1;                                     // depth: how far away everything is, for the one point that reads it
    float4 at(float2 p) const { const int x = static_cast<int>(std::floor(p.x * 24)), y = static_cast<int>(std::floor(p.y * 24)); const auto u = [&](int k) { const float v = std::sin(static_cast<float>(x * 127 + y * 311 + seed * 74 + k * 269) * 0.37f) * 437.58f; return fract(v); }; const float part = std::floor(u(3) * 6); return {(part > 0 ? 0.9f + 0.1f * u(0) : 1.f) * bright, u(1) * bright, u(2) * bright, part * 7 / 255}; }
    template <class S> float4 sample(S, float2 p, int = 0) const { return at(p); }
    float read(int) const { return depth; }
};
struct Depths : Picture { template <class S> float sample(S, float2 p, int = 0) const { return at(p).x; } };
inline int level(float) { return 0; }
