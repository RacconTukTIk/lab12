#pragma once
#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>
#include <stdexcept>
#include <string>

// В Windows opengl32.lib экспортирует только функции OpenGL 1.1.
constexpr GLenum GL_ARRAY_BUFFER = 0x8892, GL_STATIC_DRAW = 0x88E4;
constexpr GLenum GL_VERTEX_SHADER = 0x8B31, GL_FRAGMENT_SHADER = 0x8B30;
constexpr GLenum GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82;
constexpr GLenum GL_TEXTURE0 = 0x84C0, GL_TEXTURE1 = GL_TEXTURE0 + 1;

template<class T> T loadGL(const char* name) {
    PROC p = wglGetProcAddress(name);
    if (!p || reinterpret_cast<uintptr_t>(p) <= 3 || reinterpret_cast<intptr_t>(p) == -1)
        throw std::runtime_error(std::string("OpenGL 3.0 required. Missing ") + name);
    return reinterpret_cast<T>(p);
}

// Инициализировать только после wglMakeCurrent.
#define ENTRY(result, name, ...) result (APIENTRY *name)(__VA_ARGS__) = loadGL<decltype(name)>(#name)
struct GL {
    ENTRY(void, glGenBuffers, GLsizei, GLuint*);
    ENTRY(void, glBindBuffer, GLenum, GLuint);
    ENTRY(void, glBufferData, GLenum, ptrdiff_t, const void*, GLenum);
    ENTRY(void, glDeleteBuffers, GLsizei, const GLuint*);
    ENTRY(void, glVertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
    ENTRY(void, glEnableVertexAttribArray, GLuint);
    ENTRY(GLuint, glCreateShader, GLenum);
    ENTRY(void, glShaderSource, GLuint, GLsizei, const char* const*, const GLint*);
    ENTRY(void, glCompileShader, GLuint);
    ENTRY(void, glGetShaderiv, GLuint, GLenum, GLint*);
    ENTRY(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei*, char*);
    ENTRY(void, glDeleteShader, GLuint);
    ENTRY(GLuint, glCreateProgram);
    ENTRY(void, glAttachShader, GLuint, GLuint);
    ENTRY(void, glBindAttribLocation, GLuint, GLuint, const char*);
    ENTRY(void, glLinkProgram, GLuint);
    ENTRY(void, glGetProgramiv, GLuint, GLenum, GLint*);
    ENTRY(void, glGetProgramInfoLog, GLuint, GLsizei, GLsizei*, char*);
    ENTRY(void, glUseProgram, GLuint);
    ENTRY(void, glDeleteProgram, GLuint);
    ENTRY(GLint, glGetUniformLocation, GLuint, const char*);
    ENTRY(void, glUniform1i, GLint, GLint);
    ENTRY(void, glUniform1f, GLint, GLfloat);
    ENTRY(void, glUniform2f, GLint, GLfloat, GLfloat);
    ENTRY(void, glUniform3f, GLint, GLfloat, GLfloat, GLfloat);
    ENTRY(void, glActiveTexture, GLenum);
    ENTRY(void, glGenerateMipmap, GLenum);
};
#undef ENTRY
