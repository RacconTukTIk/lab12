#pragma once
#include <fstream>

void runTests(Renderer& app) {
    Controls s;
    constexpr int n = 256;
    auto frame = [&]() {
        std::vector<unsigned char> data(n*n*3);
        app.draw(s,n,n);
        glReadPixels(0,0,n,n,GL_RGB,GL_UNSIGNED_BYTE,data.data());
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("GL error");
        return data;
    };
    auto check = [&](int key) {
        auto before = frame();
        s.key(key);
        if (before == frame()) throw std::runtime_error("No change after key " + std::to_string(key));
    };
    check('D'); check('W'); check('E');
    s.key('2');
    check(VK_RIGHT);
    s.color = 0;
    auto first = frame();
    s.key('3');
    check(VK_LEFT);
    s.blend = 0;
    if (first != frame()) throw std::runtime_error("Texture mismatch");
    s.blend = 100;
    if (first == frame()) throw std::runtime_error("Missing second texture");
    s.key('4');
    auto disk = frame();
    for (int i=0; i<3; ++i)
        if (disk[3*(n*n/2+n/2)+i] < 250) throw std::runtime_error("Center color");
    check('A'); check('S');
    std::ofstream("test.log") << "PASS OpenGL " << glGetString(GL_VERSION);
}
