#define SDL_MAIN_HANDLED 1

#include <GLFW/glfw3.h>
#include <SDL.h>
#include <stdlib.h>
#include <string.h>

#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
#include <Events.h>
#include <GL/gl.h>
#endif

#ifndef GL_DOUBLEBUFFER
#define GL_DOUBLEBUFFER 0x0C32
#endif

struct GLFWmonitor {
    int unused;
};

struct GLFWwindow {
    SDL_Window *sdl;
    SDL_GLContext gl;
    int shouldClose;
    int cursorMode;
    int clientApi;
    int focused;
    int width;
    int height;
    int fbWidth;
    int fbHeight;
    double cursorX;
    double cursorY;
    unsigned char keys[GLFW_KEY_LAST + 1];
    unsigned char mouse[GLFW_MOUSE_BUTTON_LAST + 1];
    GLFWcursorposfun cursorPosCb;
    GLFWmousebuttonfun mouseButtonCb;
    GLFWscrollfun scrollCb;
    GLFWframebuffersizefun framebufferSizeCb;
    GLFWkeyfun keyCb;
    GLFWcharfun charCb;
};

static struct GLFWmonitor s_monitor;
static GLFWwindow *s_window;
static GLFWvidmode s_videoMode;
static char *s_clipboard;
static int s_initialized;
static int s_hintClientApi = GLFW_OPENGL_API;
static int s_hintResizable = GLFW_TRUE;
static int s_hintDoublebuffer = GLFW_TRUE;
static int s_hintDepthBits = 24;
static int s_hintContextMajor = 1;
static int s_hintContextMinor = 2;

static int glfw_mods(void) {
    SDL_Keymod m = SDL_GetModState();
    int mods = 0;
    if (m & KMOD_SHIFT)
        mods |= GLFW_MOD_SHIFT;
    if (m & KMOD_CTRL)
        mods |= GLFW_MOD_CONTROL;
    if (m & KMOD_ALT)
        mods |= GLFW_MOD_ALT;
    if (m & KMOD_GUI)
        mods |= GLFW_MOD_SUPER;
    if (m & KMOD_CAPS)
        mods |= GLFW_MOD_CAPS_LOCK;
    if (m & KMOD_NUM)
        mods |= GLFW_MOD_NUM_LOCK;
    return mods;
}

static int glfw_key_from_sdl(SDL_KeyboardEvent *key) {
    switch (key->keysym.scancode) {
    case SDL_SCANCODE_ESCAPE:
        return GLFW_KEY_ESCAPE;
    case SDL_SCANCODE_RETURN:
        return GLFW_KEY_ENTER;
    case SDL_SCANCODE_TAB:
        return GLFW_KEY_TAB;
    case SDL_SCANCODE_BACKSPACE:
        return GLFW_KEY_BACKSPACE;
    case SDL_SCANCODE_INSERT:
        return GLFW_KEY_INSERT;
    case SDL_SCANCODE_DELETE:
        return GLFW_KEY_DELETE;
    case SDL_SCANCODE_RIGHT:
        return GLFW_KEY_RIGHT;
    case SDL_SCANCODE_LEFT:
        return GLFW_KEY_LEFT;
    case SDL_SCANCODE_DOWN:
        return GLFW_KEY_DOWN;
    case SDL_SCANCODE_UP:
        return GLFW_KEY_UP;
    case SDL_SCANCODE_PAGEUP:
        return GLFW_KEY_PAGE_UP;
    case SDL_SCANCODE_PAGEDOWN:
        return GLFW_KEY_PAGE_DOWN;
    case SDL_SCANCODE_HOME:
        return GLFW_KEY_HOME;
    case SDL_SCANCODE_END:
        return GLFW_KEY_END;
    case SDL_SCANCODE_CAPSLOCK:
        return GLFW_KEY_CAPS_LOCK;
    case SDL_SCANCODE_SCROLLLOCK:
        return GLFW_KEY_SCROLL_LOCK;
    case SDL_SCANCODE_NUMLOCKCLEAR:
        return GLFW_KEY_NUM_LOCK;
    case SDL_SCANCODE_PRINTSCREEN:
        return GLFW_KEY_PRINT_SCREEN;
    case SDL_SCANCODE_PAUSE:
        return GLFW_KEY_PAUSE;
    case SDL_SCANCODE_LSHIFT:
        return GLFW_KEY_LEFT_SHIFT;
    case SDL_SCANCODE_LCTRL:
        return GLFW_KEY_LEFT_CONTROL;
    case SDL_SCANCODE_LALT:
        return GLFW_KEY_LEFT_ALT;
    case SDL_SCANCODE_LGUI:
        return GLFW_KEY_LEFT_SUPER;
    case SDL_SCANCODE_RSHIFT:
        return GLFW_KEY_RIGHT_SHIFT;
    case SDL_SCANCODE_RCTRL:
        return GLFW_KEY_RIGHT_CONTROL;
    case SDL_SCANCODE_RALT:
        return GLFW_KEY_RIGHT_ALT;
    case SDL_SCANCODE_RGUI:
        return GLFW_KEY_RIGHT_SUPER;
    case SDL_SCANCODE_KP_0:
        return GLFW_KEY_KP_0;
    case SDL_SCANCODE_KP_1:
        return GLFW_KEY_KP_1;
    case SDL_SCANCODE_KP_2:
        return GLFW_KEY_KP_2;
    case SDL_SCANCODE_KP_3:
        return GLFW_KEY_KP_3;
    case SDL_SCANCODE_KP_4:
        return GLFW_KEY_KP_4;
    case SDL_SCANCODE_KP_5:
        return GLFW_KEY_KP_5;
    case SDL_SCANCODE_KP_6:
        return GLFW_KEY_KP_6;
    case SDL_SCANCODE_KP_7:
        return GLFW_KEY_KP_7;
    case SDL_SCANCODE_KP_8:
        return GLFW_KEY_KP_8;
    case SDL_SCANCODE_KP_9:
        return GLFW_KEY_KP_9;
    case SDL_SCANCODE_KP_PERIOD:
        return GLFW_KEY_KP_DECIMAL;
    case SDL_SCANCODE_KP_DIVIDE:
        return GLFW_KEY_KP_DIVIDE;
    case SDL_SCANCODE_KP_MULTIPLY:
        return GLFW_KEY_KP_MULTIPLY;
    case SDL_SCANCODE_KP_MINUS:
        return GLFW_KEY_KP_SUBTRACT;
    case SDL_SCANCODE_KP_PLUS:
        return GLFW_KEY_KP_ADD;
    case SDL_SCANCODE_KP_ENTER:
        return GLFW_KEY_KP_ENTER;
    case SDL_SCANCODE_KP_EQUALS:
        return GLFW_KEY_KP_EQUAL;
    default:
        break;
    }
    if (key->keysym.scancode >= SDL_SCANCODE_A && key->keysym.scancode <= SDL_SCANCODE_Z)
        return GLFW_KEY_A + (key->keysym.scancode - SDL_SCANCODE_A);
    if (key->keysym.sym >= 'a' && key->keysym.sym <= 'z')
        return (int)key->keysym.sym - 'a' + 'A';
    if (key->keysym.sym >= 32 && key->keysym.sym < 128)
        return (int)key->keysym.sym;
    return GLFW_KEY_UNKNOWN;
}

static int glfw_button_from_sdl(int button) {
    switch (button) {
    case SDL_BUTTON_LEFT:
        return GLFW_MOUSE_BUTTON_LEFT;
    case SDL_BUTTON_RIGHT:
        return GLFW_MOUSE_BUTTON_RIGHT;
    case SDL_BUTTON_MIDDLE:
        return GLFW_MOUSE_BUTTON_MIDDLE;
    case SDL_BUTTON_X1:
        return GLFW_MOUSE_BUTTON_4;
    case SDL_BUTTON_X2:
        return GLFW_MOUSE_BUTTON_5;
    default:
        return -1;
    }
}

static void glfw_update_sizes(GLFWwindow *window) {
    int width = 0;
    int height = 0;
    int fbWidth = 0;
    int fbHeight = 0;
    SDL_GetWindowSize(window->sdl, &width, &height);
    SDL_GL_GetDrawableSize(window->sdl, &fbWidth, &fbHeight);
    if (fbWidth <= 0)
        fbWidth = width;
    if (fbHeight <= 0)
        fbHeight = height;
    window->width = width;
    window->height = height;
    if (window->fbWidth != fbWidth || window->fbHeight != fbHeight) {
        window->fbWidth = fbWidth;
        window->fbHeight = fbHeight;
        if (window->framebufferSizeCb)
            window->framebufferSizeCb(window, fbWidth, fbHeight);
    }
}

#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
static int glfw_mac_key_down(const Uint8 *bits, int code) {
    return (bits[code >> 3] & (1u << (code & 7))) != 0;
}

static void glfw_poll_mac_keys(GLFWwindow *window) {
    static const int codes[12] = {0x7A, 0x78, 0x63, 0x76, 0x60, 0x61,
                                  0x62, 0x64, 0x65, 0x6D, 0x67, 0x6F};
    static unsigned char down[12];
    KeyMap raw;
    Uint8 *bits = (Uint8 *)raw;
    int i;
    GetKeys(raw);
    for (i = 0; i < 12; i++) {
        int pressed = glfw_mac_key_down(bits, codes[i]);
        int key = GLFW_KEY_F1 + i;
        if (pressed != down[i]) {
            down[i] = (unsigned char)pressed;
            window->keys[key] = (unsigned char)pressed;
            if (window->keyCb)
                window->keyCb(window, key, 0, pressed ? GLFW_PRESS : GLFW_RELEASE, glfw_mods());
        }
    }
}
#endif

int glfwInit(void) {
    if (s_initialized)
        return GLFW_TRUE;
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0)
        return GLFW_FALSE;
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
    s_initialized = 1;
    return GLFW_TRUE;
}

void glfwTerminate(void) {
    if (s_clipboard) {
        free(s_clipboard);
        s_clipboard = NULL;
    }
    if (s_initialized) {
        SDL_Quit();
        s_initialized = 0;
    }
}

void glfwWindowHint(int hint, int value) {
    switch (hint) {
    case GLFW_CLIENT_API:
        s_hintClientApi = value;
        break;
    case GLFW_RESIZABLE:
        s_hintResizable = value;
        break;
    case GLFW_DOUBLEBUFFER:
        s_hintDoublebuffer = value;
        break;
    case GLFW_DEPTH_BITS:
        s_hintDepthBits = value;
        break;
    case GLFW_CONTEXT_VERSION_MAJOR:
        s_hintContextMajor = value;
        break;
    case GLFW_CONTEXT_VERSION_MINOR:
        s_hintContextMinor = value;
        break;
    default:
        break;
    }
}

GLFWwindow *glfwCreateWindow(int width, int height, const char *title, GLFWmonitor *monitor,
                             GLFWwindow *share) {
    Uint32 flags = SDL_WINDOW_SHOWN;
    GLFWwindow *window;
    (void)share;
    if (!s_initialized && !glfwInit())
        return NULL;
    if (s_hintResizable)
        flags |= SDL_WINDOW_RESIZABLE;
    if (s_hintClientApi != GLFW_NO_API)
        flags |= SDL_WINDOW_OPENGL;
    if (monitor)
        flags |= SDL_WINDOW_FULLSCREEN;
    window = (GLFWwindow *)calloc(1, sizeof(*window));
    if (!window)
        return NULL;
    window->clientApi = s_hintClientApi;
    window->cursorMode = GLFW_CURSOR_NORMAL;
    window->focused = 1;
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, s_hintDepthBits);
    if (s_hintClientApi != GLFW_NO_API) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, s_hintContextMajor);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, s_hintContextMinor);
    }
    window->sdl = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width,
                                   height, flags);
    if (!window->sdl) {
        free(window);
        return NULL;
    }
    if (s_hintClientApi != GLFW_NO_API) {
        static const int attempts[4][2] = {
            {1, 1},
            {1, 0},
            {0, 1},
            {0, 0},
        };
        int chosenAccel = 0;
        int chosenDbuf = 0;
        int chosenActual = 0;
        for (int i = 0; i < 4; i++) {
            int accel = attempts[i][0];
            int dbuf = attempts[i][1];
            if (!s_hintDoublebuffer && dbuf)
                continue;
            SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, accel);
            SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, dbuf ? 1 : 0);
            SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, s_hintDepthBits);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, s_hintContextMajor);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, s_hintContextMinor);
            window->gl = SDL_GL_CreateContext(window->sdl);
            if (!window->gl)
                continue;
#ifdef MC_MACOS9
            {
                GLint actual = 0;
                glGetIntegerv(GL_DOUBLEBUFFER, &actual);
                if (dbuf && !actual) {
                    SDL_GL_DeleteContext(window->gl);
                    window->gl = NULL;
                    continue;
                }
                chosenActual = actual ? 1 : 0;
            }
#else
            chosenActual = dbuf;
#endif
            chosenAccel = accel;
            chosenDbuf = dbuf;
            break;
        }
        if (!window->gl) {
            SDL_DestroyWindow(window->sdl);
            free(window);
            return NULL;
        }
        SDL_GL_MakeCurrent(window->sdl, window->gl);
        fprintf(stderr, "[glfw] context accel=%d double_req=%d double_actual=%d\n", chosenAccel,
                chosenDbuf, chosenActual);
#ifdef MC_MACOS9
        {
            const GLubyte *version = glGetString(GL_VERSION);
            const GLubyte *renderer = glGetString(GL_RENDERER);
            fprintf(stderr, "[glfw] gl=%s renderer=%s\n", version ? (const char *)version : "?",
                    renderer ? (const char *)renderer : "?");
            fflush(stderr);
        }
#endif
    }
    glfw_update_sizes(window);
    window->cursorX = (double)window->width / 2.0;
    s_window = window;
    window->cursorY = (double)window->height / 2.0;
    SDL_StartTextInput();
    return window;
}

void glfwDestroyWindow(GLFWwindow *window) {
    if (!window)
        return;
    if (window->gl)
        SDL_GL_DeleteContext(window->gl);
    if (window->sdl)
        SDL_DestroyWindow(window->sdl);
    if (s_window == window)
        s_window = NULL;
    free(window);
}

GLFWmonitor *glfwGetPrimaryMonitor(void) { return &s_monitor; }

const GLFWvidmode *glfwGetVideoMode(GLFWmonitor *monitor) {
    SDL_DisplayMode mode;
    (void)monitor;
    if (SDL_GetDesktopDisplayMode(0, &mode) == 0) {
        s_videoMode.width = mode.w;
        s_videoMode.height = mode.h;
        s_videoMode.refreshRate = mode.refresh_rate;
    } else {
        s_videoMode.width = 640;
        s_videoMode.height = 480;
        s_videoMode.refreshRate = 60;
    }
    s_videoMode.redBits = 8;
    s_videoMode.greenBits = 8;
    s_videoMode.blueBits = 8;
    return &s_videoMode;
}

void glfwGetWindowSize(GLFWwindow *window, int *width, int *height) {
    if (!window) {
        if (width)
            *width = 0;
        if (height)
            *height = 0;
        return;
    }
    SDL_GetWindowSize(window->sdl, &window->width, &window->height);
    if (width)
        *width = window->width;
    if (height)
        *height = window->height;
}

void glfwGetFramebufferSize(GLFWwindow *window, int *width, int *height) {
    int w = 0;
    int h = 0;
    if (window) {
        SDL_GL_GetDrawableSize(window->sdl, &w, &h);
        if (w <= 0 || h <= 0)
            SDL_GetWindowSize(window->sdl, &w, &h);
        window->fbWidth = w;
        window->fbHeight = h;
    }
    if (width)
        *width = w;
    if (height)
        *height = h;
}

void glfwGetWindowPos(GLFWwindow *window, int *xpos, int *ypos) {
    int x = 0;
    int y = 0;
    if (window)
        SDL_GetWindowPosition(window->sdl, &x, &y);
    if (xpos)
        *xpos = x;
    if (ypos)
        *ypos = y;
}

void glfwGetCursorPos(GLFWwindow *window, double *xpos, double *ypos) {
    if (window) {
        if (window->cursorMode == GLFW_CURSOR_NORMAL) {
            int x = 0;
            int y = 0;
            SDL_GetMouseState(&x, &y);
            window->cursorX = x;
            window->cursorY = y;
        }
    }
    if (xpos)
        *xpos = window ? window->cursorX : 0.0;
    if (ypos)
        *ypos = window ? window->cursorY : 0.0;
}

void glfwSetCursorPos(GLFWwindow *window, double xpos, double ypos) {
    if (!window)
        return;
    window->cursorX = xpos;
    window->cursorY = ypos;
    SDL_WarpMouseInWindow(window->sdl, (int)xpos, (int)ypos);
}

int glfwGetKey(GLFWwindow *window, int key) {
    if (!window || key < 0 || key > GLFW_KEY_LAST)
        return GLFW_RELEASE;
    return window->keys[key] ? GLFW_PRESS : GLFW_RELEASE;
}

int glfwGetMouseButton(GLFWwindow *window, int button) {
    if (!window || button < 0 || button > GLFW_MOUSE_BUTTON_LAST)
        return GLFW_RELEASE;
    return window->mouse[button] ? GLFW_PRESS : GLFW_RELEASE;
}

int glfwGetWindowAttrib(GLFWwindow *window, int attrib) {
    if (!window)
        return 0;
    switch (attrib) {
    case GLFW_FOCUSED:
        return window->focused;
    case GLFW_RESIZABLE:
        return s_hintResizable;
    case GLFW_VISIBLE:
    case GLFW_DECORATED:
        return 1;
    default:
        return 0;
    }
}

void glfwSetInputMode(GLFWwindow *window, int mode, int value) {
    if (!window || mode != GLFW_CURSOR)
        return;
    window->cursorMode = value;
    if (value == GLFW_CURSOR_DISABLED) {
        SDL_SetRelativeMouseMode(SDL_TRUE);
        SDL_ShowCursor(SDL_DISABLE);
    } else {
        SDL_SetRelativeMouseMode(SDL_FALSE);
        SDL_ShowCursor(SDL_ENABLE);
    }
}

void glfwSetCursorPosCallback(GLFWwindow *window, GLFWcursorposfun callback) {
    if (window)
        window->cursorPosCb = callback;
}

void glfwSetMouseButtonCallback(GLFWwindow *window, GLFWmousebuttonfun callback) {
    if (window)
        window->mouseButtonCb = callback;
}

void glfwSetScrollCallback(GLFWwindow *window, GLFWscrollfun callback) {
    if (window)
        window->scrollCb = callback;
}

void glfwSetFramebufferSizeCallback(GLFWwindow *window, GLFWframebuffersizefun callback) {
    if (window)
        window->framebufferSizeCb = callback;
}

void glfwSetKeyCallback(GLFWwindow *window, GLFWkeyfun callback) {
    if (window)
        window->keyCb = callback;
}

void glfwSetCharCallback(GLFWwindow *window, GLFWcharfun callback) {
    if (window)
        window->charCb = callback;
}

int glfwWindowShouldClose(GLFWwindow *window) { return window ? window->shouldClose : 1; }

static void glfw_handle_event(GLFWwindow *window, SDL_Event *event) {
    if (!window)
        return;
    switch (event->type) {
    case SDL_QUIT:
        window->shouldClose = 1;
        break;
    case SDL_WINDOWEVENT:
        switch (event->window.event) {
        case SDL_WINDOWEVENT_CLOSE:
            window->shouldClose = 1;
            break;
        case SDL_WINDOWEVENT_FOCUS_GAINED:
            window->focused = 1;
            break;
        case SDL_WINDOWEVENT_FOCUS_LOST:
            window->focused = 0;
            break;
        case SDL_WINDOWEVENT_SIZE_CHANGED:
        case SDL_WINDOWEVENT_RESIZED:
            glfw_update_sizes(window);
            break;
        default:
            break;
        }
        break;
    case SDL_MOUSEMOTION:
        if (window->cursorMode == GLFW_CURSOR_DISABLED) {
            window->cursorX += event->motion.xrel;
            window->cursorY += event->motion.yrel;
        } else {
            window->cursorX = event->motion.x;
            window->cursorY = event->motion.y;
        }
        if (window->cursorPosCb)
            window->cursorPosCb(window, window->cursorX, window->cursorY);
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP: {
        int button = glfw_button_from_sdl(event->button.button);
        int action = event->button.state == SDL_PRESSED ? GLFW_PRESS : GLFW_RELEASE;
        if (button < 0)
            break;
        window->mouse[button] = (unsigned char)(action == GLFW_PRESS);
        if (window->mouseButtonCb)
            window->mouseButtonCb(window, button, action, glfw_mods());
        break;
    }
    case SDL_MOUSEWHEEL:
        if (window->scrollCb)
            window->scrollCb(window, event->wheel.x, event->wheel.y);
        break;
    case SDL_KEYDOWN:
    case SDL_KEYUP: {
        int key = glfw_key_from_sdl(&event->key);
        int action = event->type == SDL_KEYDOWN
                         ? (event->key.repeat ? GLFW_REPEAT : GLFW_PRESS)
                         : GLFW_RELEASE;
        if (key == GLFW_KEY_UNKNOWN || key < 0 || key > GLFW_KEY_LAST)
            break;
        window->keys[key] = (unsigned char)(action != GLFW_RELEASE);
        if (window->keyCb)
            window->keyCb(window, key, 0, action, glfw_mods());
        break;
    }
    case SDL_TEXTINPUT:
        if (window->charCb) {
            const unsigned char *text = (const unsigned char *)event->text.text;
            while (*text) {
                if (*text < 128)
                    window->charCb(window, *text);
                text++;
            }
        }
        break;
    default:
        break;
    }
}

void glfwPollEvents(void) {
    SDL_Event event;
    SDL_PumpEvents();
    while (SDL_PollEvent(&event))
        glfw_handle_event(s_window, &event);
#if defined(MC_MACOS9) && !defined(MAC9_CLANGD)
    if (s_window && s_window->focused)
        glfw_poll_mac_keys(s_window);
#endif
}

void glfwSwapBuffers(GLFWwindow *window) {
    if (window && window->gl)
        SDL_GL_SwapWindow(window->sdl);
}

void glfwSwapInterval(int interval) {
    if (s_initialized)
        SDL_GL_SetSwapInterval(interval);
}

void glfwMakeContextCurrent(GLFWwindow *window) {
    if (window && window->gl)
        SDL_GL_MakeCurrent(window->sdl, window->gl);
}

void *glfwGetProcAddress(const char *procname) {
    return SDL_GL_GetProcAddress(procname);
}

int glfwExtensionSupported(const char *extension) {
    (void)extension;
    return 0;
}

double glfwGetTime(void) { return (double)SDL_GetTicks64() / 1000.0; }

void glfwSetWindowTitle(GLFWwindow *window, const char *title) {
    if (window)
        SDL_SetWindowTitle(window->sdl, title);
}

void glfwSetWindowSizeLimits(GLFWwindow *window, int minwidth, int minheight, int maxwidth,
                             int maxheight) {
    if (!window)
        return;
    SDL_SetWindowMinimumSize(window->sdl, minwidth > 0 ? minwidth : 0,
                             minheight > 0 ? minheight : 0);
    if (maxwidth == GLFW_DONT_CARE && maxheight == GLFW_DONT_CARE)
        SDL_SetWindowMaximumSize(window->sdl, 0, 0);
    else
        SDL_SetWindowMaximumSize(window->sdl, maxwidth > 0 ? maxwidth : 0,
                                 maxheight > 0 ? maxheight : 0);
}

void glfwSetWindowMonitor(GLFWwindow *window, GLFWmonitor *monitor, int xpos, int ypos, int width,
                          int height, int refreshRate) {
    (void)refreshRate;
    if (!window)
        return;
    if (monitor) {
        const GLFWvidmode *mode = glfwGetVideoMode(monitor);
        SDL_SetWindowFullscreen(window->sdl, SDL_WINDOW_FULLSCREEN);
        SDL_SetWindowSize(window->sdl, mode->width, mode->height);
    } else {
        SDL_SetWindowFullscreen(window->sdl, 0);
        SDL_SetWindowPosition(window->sdl, xpos, ypos);
        SDL_SetWindowSize(window->sdl, width, height);
    }
    glfw_update_sizes(window);
}

const char *glfwGetKeyName(int key, int scancode) {
    static char name[2];
    (void)scancode;
    if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z) {
        name[0] = (char)('a' + key - GLFW_KEY_A);
        name[1] = 0;
        return name;
    }
    if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9) {
        name[0] = (char)('0' + key - GLFW_KEY_0);
        name[1] = 0;
        return name;
    }
    switch (key) {
    case GLFW_KEY_SPACE:
        return "space";
    case GLFW_KEY_APOSTROPHE:
        return "'";
    case GLFW_KEY_COMMA:
        return ",";
    case GLFW_KEY_MINUS:
        return "-";
    case GLFW_KEY_PERIOD:
        return ".";
    case GLFW_KEY_SLASH:
        return "/";
    case GLFW_KEY_SEMICOLON:
        return ";";
    case GLFW_KEY_EQUAL:
        return "=";
    case GLFW_KEY_LEFT_BRACKET:
        return "[";
    case GLFW_KEY_BACKSLASH:
        return "\\";
    case GLFW_KEY_RIGHT_BRACKET:
        return "]";
    case GLFW_KEY_GRAVE_ACCENT:
        return "`";
    default:
        return NULL;
    }
}

const char *glfwGetClipboardString(GLFWwindow *window) {
    char *text;
    (void)window;
    if (s_clipboard) {
        free(s_clipboard);
        s_clipboard = NULL;
    }
    text = SDL_GetClipboardText();
    if (!text)
        return NULL;
    s_clipboard = (char *)malloc(strlen(text) + 1);
    if (s_clipboard)
        strcpy(s_clipboard, text);
    SDL_free(text);
    return s_clipboard;
}

int glfwGetPlatform(void) { return GLFW_PLATFORM_COCOA; }

void *glfwGetCocoaWindow(GLFWwindow *window) { return window ? window->sdl : NULL; }
