#pragma once
#include <cmath>
#include <vector>
#include <cstdint>

struct Vec3 { float x, y, z; };
struct Vertex {
    Vec3 position, color;
    float u = 0, v = 0;
};
using Mesh = std::vector<Vertex>;

inline Mesh tetrahedron() {
    Vertex a{{0, 1, 0}, {1, .85f, .12f}};
    Vertex b{{-.8165f, -.3333f, -.4714f}, {.15f, 1, .75f}};
    Vertex c{{.8165f, -.3333f, -.4714f}, {.4f, .22f, 1}};
    Vertex d{{0, -.3333f, .9428f}, {1, .07f, .32f}};
    return {a,b,d, a,d,c, a,c,b, b,c,d};
}

inline Mesh cube() {
    Mesh mesh;
    auto face = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
        Vertex p{a, {1,.14f,.32f}, 0,0}, q{b, {1,.85f,.1f}, 1,0};
        Vertex r{c, {.1f,1,.68f}, 1,1}, s{d, {.32f,.2f,1}, 0,1};
        mesh.insert(mesh.end(), {p,q,r, p,r,s});
    };
    constexpr float h = .65f;
    face({-h,-h,h},{h,-h,h},{h,h,h},{-h,h,h});
    face({h,-h,-h},{-h,-h,-h},{-h,h,-h},{h,h,-h});
    face({h,-h,h},{h,-h,-h},{h,h,-h},{h,h,h});
    face({-h,-h,-h},{-h,-h,h},{-h,h,h},{-h,h,-h});
    face({-h,h,h},{h,h,h},{h,h,-h},{-h,h,-h});
    face({-h,-h,-h},{h,-h,-h},{h,-h,h},{-h,-h,h});
    return mesh;
}

inline Mesh circle() {
    Mesh mesh = {{{0,0,0}, {1,1,1}}};
    // При S = V = 1 тон проходит шесть линейных участков RGB.
    const Vec3 hues[] = {{1,0,0},{1,1,0},{0,1,0},{0,1,1},{0,0,1},{1,0,1},{1,0,0}};
    for (int i = 0; i < 360; ++i) {
        float angle = i * 3.14159265f / 180;
        int k = i / 60;
        float t = (i % 60) / 60.f;
        Vec3 a = hues[k], b = hues[k+1];
        mesh.push_back({{std::cos(angle),std::sin(angle),0},
                        {a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, a.z+(b.z-a.z)*t}});
    }
    mesh.push_back(mesh[1]);
    return mesh;
}

struct RGB { uint8_t r, g, b; };
constexpr int sizeTex = 512;
inline std::vector<RGB> texturePixels(int index) {
    std::vector<RGB> pixels;
    for (int y = 0; y < sizeTex; ++y) {
        for (int x = 0; x < sizeTex; ++x) {
            if (index == 0) {
                // Шахматная плитка с тонкими светлыми швами.
                bool odd = (x/64 + y/64) % 2;
                RGB tile = odd ? RGB{34,100,155} : RGB{150,225,236};
                pixels.push_back(x%64 < 3 || y%64 < 3 ? RGB{239,251,255} : tile);
            } else {
                float wave = std::sin(x * .049087385f);
                int stripe = (y + 64 + int(18 * wave)) % 64;
                pixels.push_back(stripe < 9 ? RGB{255,241,183} :
                                 stripe < 34 ? RGB{255,157,51} : RGB{193,43,75});
            }
        }
    }
    return pixels;
}

constexpr char vertexSource[] = R"(#version 130
in vec3 position;
in vec3 color;
in vec2 uv;
out vec3 vertexColor;
out vec2 texCoord;
uniform int mode;
uniform vec2 aspect;
uniform vec3 offset;
uniform vec2 scaleXY;

void main() {
    vertexColor = color;
    texCoord = uv;
    if (mode == 4) {
        gl_Position = vec4(position.xy * scaleXY * aspect * 0.72, 0, 1);
        return;
    }
    vec3 p = position;
    float yaw = mode == 1 ? 0.24 : -0.62;
    float pitch = mode == 1 ? 0.32 : 0.43;
    p.xz = mat2(cos(yaw), -sin(yaw), sin(yaw), cos(yaw)) * p.xz;
    p.yz = mat2(cos(pitch), sin(pitch), -sin(pitch), cos(pitch)) * p.yz;
    if (mode == 1) p += offset;
    // Камера в (0,0,4), перспективная проекция с near = 1 и far = 11.
    float depth = 4.0 - p.z;
    gl_Position = vec4(p.xy * aspect * 3.0, 1.2 * depth - 2.2, depth);
}
)";

constexpr char fragmentSource[] = R"(#version 130
in vec3 vertexColor;
in vec2 texCoord;
out vec4 result;
uniform int mode;
uniform float weight;
uniform sampler2D firstTex;
uniform sampler2D secondTex;

void main() {
    vec3 rgb = vertexColor;
    if (mode == 2)
        rgb = mix(texture(firstTex, texCoord).rgb, vertexColor, weight);
    if (mode == 3)
        rgb = mix(texture(firstTex, texCoord).rgb, texture(secondTex, texCoord).rgb, weight);
    result = vec4(rgb, 1.0);
}
)";
