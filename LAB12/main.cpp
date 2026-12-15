#include "gl_api.h"
#include "scene.h"
#include <algorithm>
#include <cstddef>
#include <string_view>

struct Controls {
    int mode = 1;
    Vec3 offset{};
    int color = 40, blend = 50, sx = 100, sy = 100;

    bool key(WPARAM k) {
        if (k >= '1' && k <= '4') mode = int(k - '0');
        else if (k == 'R') {
            Controls reset;
            reset.mode = mode;
            *this = reset;
        } else if (mode == 1) {
            switch (k) {
                case 'A': offset.x -= .05f; break;
                case 'D': offset.x += .05f; break;
                case 'W': offset.y += .05f; break;
                case 'S': offset.y -= .05f; break;
                case 'Q': offset.z -= .1f; break;
                case 'E': offset.z += .1f; break;
                default: return false;
            }
            offset.z = std::clamp(offset.z, -5.f, 2.f);
        } else if (mode == 2 || mode == 3) {
            if (k != VK_LEFT && k != VK_RIGHT) return false;
            int& value = mode == 2 ? color : blend;
            value = std::clamp(value + (k == VK_LEFT ? -5 : 5), 0, 100);
        } else {
            switch (k) {
                case 'A': sx -= 5; break;
                case 'D': sx += 5; break;
                case 'S': sy -= 5; break;
                case 'W': sy += 5; break;
                default: return false;
            }
            sx = std::clamp(sx, 5, 300);
            sy = std::clamp(sy, 5, 300);
        }
        return true;
    }

    void title(HWND window) const {
        std::wstring t = L"Лаб. 12   |   1–4 выбор   |   ";
        if (mode == 1) t += L"1. Тетраэдр    X A/D    Y S/W    Z Q/E";
        if (mode == 2) t += L"2. Куб    ← цвет →   " + std::to_wstring(color) + L"%";
        if (mode == 3) t += L"3. Куб    ← вторая текстура →   " + std::to_wstring(blend) + L"%";
        if (mode == 4) t += L"4. Круг    X A/D " + std::to_wstring(sx) +
                          L"%    Y S/W " + std::to_wstring(sy) + L"%";
        SetWindowTextW(window, (t + L"   |   R сброс").c_str());
    }
};

struct Renderer : GL {
    GLuint program, buffers[3], textures[2];
    GLsizei count[3];

    void attach(GLenum type, const char* source) {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint ok;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[2048]{};
            glGetShaderInfoLog(shader, sizeof log, nullptr, log);
            throw std::runtime_error(log);
        }
        glAttachShader(program, shader);
        glDeleteShader(shader);
    }

    GLint uniform(const char* name) { return glGetUniformLocation(program, name); }

    Renderer() {
        program = glCreateProgram();
        attach(GL_VERTEX_SHADER, vertexSource);
        attach(GL_FRAGMENT_SHADER, fragmentSource);
        glBindAttribLocation(program, 0, "position");
        glBindAttribLocation(program, 1, "color");
        glBindAttribLocation(program, 2, "uv");
        glLinkProgram(program);
        GLint ok;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[2048]{};
            glGetProgramInfoLog(program, sizeof log, nullptr, log);
            throw std::runtime_error(log);
        }
        glUseProgram(program);
        glUniform1i(uniform("firstTex"), 0);
        glUniform1i(uniform("secondTex"), 1);

        Mesh meshes[] = {tetrahedron(), cube(), circle()};
        glGenBuffers(3, buffers);
        for (int i = 0; i < 3; ++i) {
            count[i] = GLsizei(meshes[i].size());
            glBindBuffer(GL_ARRAY_BUFFER, buffers[i]);
            glBufferData(GL_ARRAY_BUFFER, meshes[i].size()*sizeof(Vertex),
                         meshes[i].data(), GL_STATIC_DRAW);
            glEnableVertexAttribArray(i);
        }
        glGenTextures(2, textures);
        for (int i = 0; i < 2; ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, textures[i]);
            auto pixels = texturePixels(i);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, sizeTex, sizeTex, 0,
                         GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
        glEnable(GL_DEPTH_TEST);
        glClearColor(.055f, .075f, .125f, 1);
    }

    void draw(const Controls& s, int w, int h) {
        if (!w || !h) return;
        glViewport(0,0,w,h);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        float side = float(std::min(w,h));
        glUniform2f(uniform("aspect"), side/w, side/h);
        glUniform1i(uniform("mode"), s.mode);
        glUniform3f(uniform("offset"), s.offset.x, s.offset.y, s.offset.z);
        glUniform1f(uniform("weight"), (s.mode == 2 ? s.color : s.blend)/100.f);
        glUniform2f(uniform("scaleXY"), s.sx/100.f, s.sy/100.f);

        int i = s.mode == 1 ? 0 : s.mode == 4 ? 2 : 1;
        glBindBuffer(GL_ARRAY_BUFFER, buffers[i]);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,color));
        glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,u));
        glDrawArrays(i == 2 ? GL_TRIANGLE_FAN : GL_TRIANGLES, 0, count[i]);
    }

    ~Renderer() {
        glDeleteBuffers(3, buffers);
        glDeleteTextures(2, textures);
        glUseProgram(0);
        glDeleteProgram(program);
    }
};

Controls state;
Renderer* renderer = nullptr;
HDC dc;

LRESULT CALLBACK windowProc(HWND window, UINT msg, WPARAM key, LPARAM data) {
    switch (msg) {
        case WM_KEYDOWN:
            if (key == VK_ESCAPE) PostQuitMessage(0);
            else if (state.key(key)) {
                state.title(window);
                InvalidateRect(window, nullptr, FALSE);
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT paint;
            BeginPaint(window, &paint);
            RECT r;
            GetClientRect(window, &r);
            if (renderer) {
                renderer->draw(state, r.right, r.bottom);
                SwapBuffers(dc);
            }
            EndPaint(window, &paint);
            return 0;
        }
        case WM_CLOSE: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(window, msg, key, data);
}

#include "test.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int show) {
    bool test = std::wstring_view(args) == L"--test";
    WNDCLASSW wc{};
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = L"Lab12GL";
    RegisterClassW(&wc);
    HWND window = CreateWindowW(wc.lpszClassName, L"Lab12", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 960, 740, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    dc = GetDC(window);
    HGLRC context = nullptr;
    int status = 0;
    try {
        PIXELFORMATDESCRIPTOR fmt{};
        fmt.nSize = sizeof fmt;
        fmt.nVersion = 1;
        fmt.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        fmt.iPixelType = PFD_TYPE_RGBA;
        fmt.cColorBits = 32;
        fmt.cDepthBits = 24;
        int format = ChoosePixelFormat(dc, &fmt);
        if (!format || !SetPixelFormat(dc, format, &fmt))
            throw std::runtime_error("Cannot set OpenGL pixel format");
        context = wglCreateContext(dc);
        if (!context || !wglMakeCurrent(dc, context))
            throw std::runtime_error("Cannot create OpenGL context");
        Renderer app;
        if (test) runTests(app);
        else {
            renderer = &app;
            state.title(window);
            ShowWindow(window, show);
            MSG msg;
            while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            renderer = nullptr;
        }
    } catch (const std::exception& e) {
        if (test) std::ofstream("test.log") << e.what();
        else MessageBoxA(window, e.what(), "Lab12", MB_ICONERROR);
        status = 1;
    }
    wglMakeCurrent(nullptr, nullptr);
    if (context) wglDeleteContext(context);
    ReleaseDC(window, dc);
    DestroyWindow(window);
    return status;
}
