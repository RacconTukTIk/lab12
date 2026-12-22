from colorsys import hsv_to_rgb
from math import cos, radians, sin, tau

SIZE = 512


def tetrahedron():
    a = (0, 1, 0, 1, .85, .12, 0, 0)
    b = (-.8165, -.3333, -.4714, .15, 1, .75, 0, 0)
    c = (.8165, -.3333, -.4714, .4, .22, 1, 0, 0)
    d = (0, -.3333, .9428, 1, .07, .32, 0, 0)
    return [a, b, d, a, d, c, a, c, b, b, c, d]


def cube():
    h = .65
    a, b, c, d = (-h,-h,h), (h,-h,h), (h,h,h), (-h,h,h)
    e, f, g, k = (-h,-h,-h), (h,-h,-h), (h,h,-h), (-h,h,-h)
    faces = [(a,b,c,d), (f,e,k,g), (b,f,g,c), (e,a,d,k), (d,c,g,k), (e,f,b,a)]
    mesh = []
    for v1, v2, v3, v4 in faces:
        p = (*v1, 1, .14, .32, 0, 0)
        q = (*v2, 1, .85, .1, 1, 0)
        r = (*v3, .1, 1, .68, 1, 1)
        s = (*v4, .32, .2, 1, 0, 1)
        mesh.extend([p, q, r, p, r, s])
    return mesh


def circle():
    mesh = [(0, 0, 0, 1, 1, 1, 0, 0)]
    for degree in range(360):
        angle = radians(degree)
        rgb = hsv_to_rgb(degree / 360, 1, 1)
        mesh.append((cos(angle), sin(angle), 0, *rgb, 0, 0))
    mesh.append(mesh[1])
    return mesh


def textures():
    tiles = bytearray()
    waves = bytearray()
    shifts = [int(18 * sin(x * tau / 128)) for x in range(SIZE)]
    for y in range(SIZE):
        for x, shift in enumerate(shifts):
            odd = (x // 64 + y // 64) % 2
            tile = (34, 100, 155) if odd else (150, 225, 236)
            tiles.extend((239, 251, 255) if x % 64 < 3 or y % 64 < 3 else tile)
            stripe = (y + shift) % 64
            waves.extend((255, 241, 183) if stripe < 9 else
                         (255, 157, 51) if stripe < 34 else (193, 43, 75))
    return bytes(tiles), bytes(waves)


VERTEX = """#version 130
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
"""


FRAGMENT = """#version 130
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
"""
