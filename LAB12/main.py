from array import array
from ctypes import c_void_p
from dataclasses import dataclass
import sys

import glfw
from OpenGL import GL as gl
from OpenGL.GL.shaders import compileProgram, compileShader

import scene


def clamp(value, low, high):
    return max(low, min(high, value))


@dataclass
class Controls:
    mode: int = 1
    x: int = 0
    y: int = 0
    z: int = 0
    color: int = 40
    blend: int = 50
    sx: int = 100
    sy: int = 100

    def key(self, key):
        dx = (key == glfw.KEY_D) - (key == glfw.KEY_A)
        dy = (key == glfw.KEY_W) - (key == glfw.KEY_S)
        dz = (key == glfw.KEY_E) - (key == glfw.KEY_Q)
        step = 5 * ((key == glfw.KEY_RIGHT) - (key == glfw.KEY_LEFT))
        if glfw.KEY_1 <= key <= glfw.KEY_4:
            self.mode = key - glfw.KEY_0
        elif key == glfw.KEY_R:
            self.__init__(mode=self.mode)
        elif self.mode == 1:
            self.x += dx
            self.y += dy
            self.z = clamp(self.z + dz, -50, 20)
        elif self.mode == 2:
            self.color = clamp(self.color + step, 0, 100)
        elif self.mode == 3:
            self.blend = clamp(self.blend + step, 0, 100)
        else:
            self.sx = clamp(self.sx + 5 * dx, 5, 300)
            self.sy = clamp(self.sy + 5 * dy, 5, 300)

    def title(self):
        hints = [
            "Тетраэдр   X A/D   Y S/W   Z Q/E",
            f"Куб   ← цвет →   {self.color}%",
            f"Куб   ← вторая текстура →   {self.blend}%",
            f"Круг   X A/D {self.sx}%   Y S/W {self.sy}%",
        ]
        return f"Лаб. 12   |   1–4 выбор   |   {self.mode}. {hints[self.mode-1]}   |   R сброс"


class Renderer:
    def __init__(self):
        program = compileProgram(
            compileShader(scene.VERTEX, gl.GL_VERTEX_SHADER),
            compileShader(scene.FRAGMENT, gl.GL_FRAGMENT_SHADER),
        )
        gl.glUseProgram(program)
        names = "mode offset aspect weight scaleXY firstTex secondTex"
        self.uniform = {name: gl.glGetUniformLocation(program, name) for name in names.split()}
        self.attributes = []
        # Одна вершина содержит координаты XYZ, цвет RGB и координаты текстуры UV.
        for name, size, offset in [("position", 3, 0), ("color", 3, 12), ("uv", 2, 24)]:
            location = gl.glGetAttribLocation(program, name)
            gl.glEnableVertexAttribArray(location)
            self.attributes.append((location, size, offset))

        self.meshes = []
        for mesh in (scene.tetrahedron(), scene.cube(), scene.circle()):
            data = array("f", (v for vertex in mesh for v in vertex)).tobytes()
            buffer = gl.glGenBuffers(1)
            gl.glBindBuffer(gl.GL_ARRAY_BUFFER, buffer)
            gl.glBufferData(gl.GL_ARRAY_BUFFER, len(data), data, gl.GL_STATIC_DRAW)
            self.meshes.append((buffer, len(mesh)))

        for unit, pixels in enumerate(scene.textures()):
            gl.glUniform1i(self.uniform[("firstTex", "secondTex")[unit]], unit)
            gl.glActiveTexture(gl.GL_TEXTURE0 + unit)
            gl.glBindTexture(gl.GL_TEXTURE_2D, gl.glGenTextures(1))
            gl.glTexImage2D(gl.GL_TEXTURE_2D, 0, gl.GL_RGB, scene.SIZE, scene.SIZE,
                            0, gl.GL_RGB, gl.GL_UNSIGNED_BYTE, pixels)
            gl.glGenerateMipmap(gl.GL_TEXTURE_2D)
            gl.glTexParameteri(gl.GL_TEXTURE_2D, gl.GL_TEXTURE_MIN_FILTER, gl.GL_LINEAR_MIPMAP_LINEAR)
        gl.glEnable(gl.GL_DEPTH_TEST)
        gl.glClearColor(.055, .075, .125, 1)

    def draw(self, state, width, height):
        if not width or not height:
            return
        gl.glViewport(0, 0, width, height)
        gl.glClear(gl.GL_COLOR_BUFFER_BIT | gl.GL_DEPTH_BUFFER_BIT)
        side = min(width, height)
        u = self.uniform
        gl.glUniform2f(u["aspect"], side / width, side / height)
        gl.glUniform1i(u["mode"], state.mode)
        gl.glUniform3f(u["offset"], state.x / 20, state.y / 20, state.z / 10)
        weight = state.color if state.mode == 2 else state.blend
        gl.glUniform1f(u["weight"], weight / 100)
        gl.glUniform2f(u["scaleXY"], state.sx / 100, state.sy / 100)

        index = (0, 1, 1, 2)[state.mode - 1]
        buffer, count = self.meshes[index]
        gl.glBindBuffer(gl.GL_ARRAY_BUFFER, buffer)
        for location, size, offset in self.attributes:
            gl.glVertexAttribPointer(location, size, gl.GL_FLOAT, False, 32, c_void_p(offset))
        primitive = gl.GL_TRIANGLE_FAN if state.mode == 4 else gl.GL_TRIANGLES
        gl.glDrawArrays(primitive, 0, count)


def run_tests(renderer):
    state = Controls()
    n = 256

    def frame():
        renderer.draw(state, n, n)
        return bytes(gl.glReadPixels(0, 0, n, n, gl.GL_RGB, gl.GL_UNSIGNED_BYTE))

    def check(key):
        before = frame()
        state.key(key)
        if before == frame():
            raise AssertionError(f"Кадр не изменился после клавиши {key}")

    for key in (glfw.KEY_D, glfw.KEY_W, glfw.KEY_E):
        check(key)
    state.key(glfw.KEY_2)
    check(glfw.KEY_RIGHT)
    state.color = 0
    first = frame()
    state.key(glfw.KEY_3)
    check(glfw.KEY_LEFT)
    state.blend = 0
    if first != frame():
        raise AssertionError("Первые текстуры не совпадают")
    state.blend = 100
    if first == frame():
        raise AssertionError("Нет второй текстуры")
    state.key(glfw.KEY_4)
    center = 3 * (n * n // 2 + n // 2)
    if min(frame()[center:center+3]) < 250:
        raise AssertionError("Центр круга должен быть белым")
    check(glfw.KEY_A)
    check(glfw.KEY_S)
    state.key(glfw.KEY_R)
    if state != Controls(mode=4):
        raise AssertionError("Ошибка сброса")
    print("PASS OpenGL", gl.glGetString(gl.GL_VERSION).decode())


def main():
    test = "--test" in sys.argv
    if not glfw.init():
        raise RuntimeError("Не удалось запустить GLFW")
    try:
        glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 3)
        glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 0)
        glfw.window_hint(glfw.VISIBLE, not test)
        state = Controls()
        window = glfw.create_window(960, 740, state.title(), None, None)
        if not window:
            raise RuntimeError("Не удалось создать окно OpenGL 3.0")
        glfw.make_context_current(window)
        renderer = Renderer()
        if test:
            run_tests(renderer)
            return

        def on_key(window, key, scancode, action, mods):
            if action == glfw.RELEASE:
                return
            if key == glfw.KEY_ESCAPE:
                glfw.set_window_should_close(window, True)
            else:
                state.key(key)
                glfw.set_window_title(window, state.title())

        glfw.set_key_callback(window, on_key)
        while not glfw.window_should_close(window):
            renderer.draw(state, *glfw.get_framebuffer_size(window))
            glfw.swap_buffers(window)
            glfw.wait_events()
    finally:
        glfw.terminate()


if __name__ == "__main__":
    main()
