"""Independent desktop OpenGL rasterization test using software Mesa in WSL."""
import os
from ctypes import CDLL, POINTER, byref, c_float, c_int, c_char_p, c_void_p, create_string_buffer
from readback import BACKGROUND, FOREGROUND, WIDTH, HEIGHT, PITCH, check

os.environ["EGL_PLATFORM"] = "surfaceless"
os.environ["LIBGL_ALWAYS_SOFTWARE"] = "1"
egl, gl = CDLL("libEGL.so.1"), CDLL("libGL.so.1")


def call(name, result, *types):
    fn = getattr(egl, name)
    fn.restype, fn.argtypes = result, types
    def checked(*args):
        value = fn(*args)
        if not value:
            raise RuntimeError(f"{name} failed with EGL error {egl.eglGetError():#x}")
        return value
    return checked


def attrs(*items):
    return (c_int * (len(items)+1))(*items, 0x3038)  # EGL_NONE


def draw():
    gl.glGetString.restype = c_char_p
    print(gl.glGetString(0x1F01).decode())  # GL_RENDERER
    gl.glViewport(0, 0, WIDTH, HEIGHT)
    gl.glDisable(0x0BD0)  # GL_DITHER
    gl.glClearColor(*(c_float(v / 255) for v in BACKGROUND))
    gl.glClear(0x4000)
    pixels = create_string_buffer(PITCH * HEIGHT)
    for case in ("clear", "triangle"):
        if case == "triangle":
            gl.glBegin(4)  # GL_TRIANGLES
            gl.glColor4ub(*FOREGROUND)
            for x, y in [(8, 8), (56, 8), (8, 40)]:
                gl.glVertex2f(c_float(2*x/WIDTH-1), c_float(1-2*y/HEIGHT))
            gl.glEnd()
        gl.glReadPixels(0, 0, WIDTH, HEIGHT, 0x1908, 0x1401, pixels)  # RGBA8
        error = gl.glGetError()
        if error:
            raise RuntimeError(f"OpenGL error {error:#x}")
        # OpenGL reads the bottom scanline first.
        raw = pixels.raw
        check(case, b"".join(raw[y*PITCH:(y+1)*PITCH] for y in reversed(range(HEIGHT))))
        print(case, "passed")


def main():
    p, i = c_void_p, c_int
    display = call("eglGetDisplay", p, p)(None)
    call("eglInitialize", i, p, p, p)(display, None, None)
    try:
        call("eglBindAPI", i, i)(0x30A2)  # EGL_OPENGL_API
        # Pbuffer, desktop OpenGL, RGBA8, no multisampling.
        config_attrs = attrs(0x3033, 1, 0x3040, 8, 0x3024, 8, 0x3023, 8,
                             0x3022, 8, 0x3021, 8, 0x3032, 0)
        config, count = p(), i()
        call("eglChooseConfig", i, p, p, POINTER(p), i, POINTER(i))(
            display, config_attrs, byref(config), 1, byref(count))
        if not count.value:
            raise RuntimeError("no compatible EGL config")
        surface = call("eglCreatePbufferSurface", p, p, p, p)(
            display, config, attrs(0x3057, WIDTH, 0x3056, HEIGHT))
        context = call("eglCreateContext", p, p, p, p, p)(display, config, None, None)
        bind = call("eglMakeCurrent", i, p, p, p, p)
        bind(display, surface, surface, context)
        try:
            draw()
        finally:
            bind(display, None, None, None)
    finally:
        call("eglTerminate", i, p)(display)


if __name__ == "__main__":
    main()
