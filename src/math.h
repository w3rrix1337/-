#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

constexpr float RC_PI = 3.14159265358979323846f;

struct Vec2 {
    float x = 0, y = 0;
    Vec2() = default;
    Vec2(float x, float y) : x(x), y(y) {}
};

struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }
    float lenSq() const { return x * x + y * y + z * z; }
    float len() const { return std::sqrt(lenSq()); }
    Vec3 normalized() const {
        float l = len();
        return l > 1e-6f ? (*this) * (1.0f / l) : Vec3(0, 0, 0);
    }
};

struct Mat4 {
    float m[16] = {0};

    static Mat4 identity() {
        Mat4 r;
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }

    Mat4 operator*(const Mat4& b) const {
        Mat4 r;
        for (int c = 0; c < 4; ++c) {
            for (int row = 0; row < 4; ++row) {
                r.m[c * 4 + row] =
                    m[0 * 4 + row] * b.m[c * 4 + 0] +
                    m[1 * 4 + row] * b.m[c * 4 + 1] +
                    m[2 * 4 + row] * b.m[c * 4 + 2] +
                    m[3 * 4 + row] * b.m[c * 4 + 3];
            }
        }
        return r;
    }

    static Mat4 perspective(float fovDeg, float aspect, float nearZ, float farZ) {
        Mat4 r;
        float t = std::tan((fovDeg * RC_PI / 180.0f) * 0.5f);
        r.m[0] = 1.0f / (aspect * t);
        r.m[5] = 1.0f / t;
        r.m[10] = -(farZ + nearZ) / (farZ - nearZ);
        r.m[11] = -1.0f;
        r.m[14] = -(2.0f * farZ * nearZ) / (farZ - nearZ);
        return r;
    }

    static Mat4 ortho(float l, float r, float b, float t, float n, float f) {
        Mat4 res = identity();
        res.m[0] = 2.0f / (r - l);
        res.m[5] = 2.0f / (t - b);
        res.m[10] = -2.0f / (f - n);
        res.m[12] = -(r + l) / (r - l);
        res.m[13] = -(t + b) / (t - b);
        res.m[14] = -(f + n) / (f - n);
        return res;
    }

    static Mat4 translate(const Vec3& v) {
        Mat4 r = identity();
        r.m[12] = v.x; r.m[13] = v.y; r.m[14] = v.z;
        return r;
    }

    static Mat4 scale(const Vec3& v) {
        Mat4 r;
        r.m[0] = v.x; r.m[5] = v.y; r.m[10] = v.z; r.m[15] = 1.0f;
        return r;
    }

    static Mat4 rotateY(float rad) {
        Mat4 r = identity();
        float c = std::cos(rad), s = std::sin(rad);
        r.m[0] = c; r.m[8] = s;
        r.m[2] = -s; r.m[10] = c;
        return r;
    }

    static Mat4 rotateX(float rad) {
        Mat4 r = identity();
        float c = std::cos(rad), s = std::sin(rad);
        r.m[5] = c; r.m[9] = -s;
        r.m[6] = s; r.m[10] = c;
        return r;
    }

    static Mat4 rotateZ(float rad) {
        Mat4 r = identity();
        float c = std::cos(rad), s = std::sin(rad);
        r.m[0] = c; r.m[4] = -s;
        r.m[1] = s; r.m[5] = c;
        return r;
    }

    static Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
        Vec3 f = (center - eye).normalized();
        Vec3 s = f.cross(up).normalized();
        Vec3 u = s.cross(f);
        Mat4 r = identity();
        r.m[0] = s.x; r.m[4] = s.y; r.m[8]  = s.z;
        r.m[1] = u.x; r.m[5] = u.y; r.m[9]  = u.z;
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
        r.m[12] = -s.dot(eye);
        r.m[13] = -u.dot(eye);
        r.m[14] = f.dot(eye);
        return r;
    }
};

struct Frustum {
    float p[6][4];
    void extract(const Mat4& vp) {
        const float* m = vp.m;
        auto set = [&](int i, float a, float b, float c, float d) {
            float l = std::sqrt(a*a + b*b + c*c);
            p[i][0] = a/l; p[i][1] = b/l; p[i][2] = c/l; p[i][3] = d/l;
        };
        set(0, m[3]+m[0], m[7]+m[4], m[11]+m[8],  m[15]+m[12]);
        set(1, m[3]-m[0], m[7]-m[4], m[11]-m[8],  m[15]-m[12]);
        set(2, m[3]+m[1], m[7]+m[5], m[11]+m[9],  m[15]+m[13]);
        set(3, m[3]-m[1], m[7]-m[5], m[11]-m[9],  m[15]-m[13]);
        set(4, m[3]+m[2], m[7]+m[6], m[11]+m[10], m[15]+m[14]);
        set(5, m[3]-m[2], m[7]-m[6], m[11]-m[10], m[15]-m[14]);
    }
    bool boxVisible(float x0, float y0, float z0, float x1, float y1, float z1) const {
        for (int i = 0; i < 6; ++i) {
            float px = p[i][0] > 0 ? x1 : x0;
            float py = p[i][1] > 0 ? y1 : y0;
            float pz = p[i][2] > 0 ? z1 : z0;
            if (p[i][0]*px + p[i][1]*py + p[i][2]*pz + p[i][3] < 0) return false;
        }
        return true;
    }
};

class FastNoise {
public:
    uint32_t seed = 1337;
    explicit FastNoise(uint32_t s = 1337) : seed(s) {}

    inline float hash2(int x, int z) const {
        uint32_t h = (uint32_t)x * 374761393u + (uint32_t)z * 668265263u + seed * 1442695041u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
    }

    inline float hash3(int x, int y, int z) const {
        uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 1274126177u + (uint32_t)z * 668265263u + seed;
        h = (h ^ (h >> 13)) * 1103515245u;
        return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
    }

    float noise2(float x, float z) const {
        int xi = (int)std::floor(x), zi = (int)std::floor(z);
        float xf = x - xi, zf = z - zi;
        float u = xf * xf * (3.0f - 2.0f * xf);
        float v = zf * zf * (3.0f - 2.0f * zf);
        float a = hash2(xi, zi), b = hash2(xi + 1, zi);
        float c = hash2(xi, zi + 1), d = hash2(xi + 1, zi + 1);
        return (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + d * u) * v;
    }

    float fbm2(float x, float z, int octaves = 4) const {
        float sum = 0, amp = 0.5f, freq = 1.0f, norm = 0;
        for (int i = 0; i < octaves; ++i) {
            sum += noise2(x * freq, z * freq) * amp;
            norm += amp;
            amp *= 0.5f;
            freq *= 2.03f;
        }
        return sum / norm;
    }
};
