#include "Renderer.h"
#ifdef MC_MACOS9
#include <GL/gl.h>
#else
#include "glad/gl.h"
#endif
#include <GLFW/glfw3.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

struct RBuffer {
    GLuint vbo;
    int vertCount;
    int drawMode;
    RFlags flags;
#ifdef MC_MACOS9
    GLuint list;
    unsigned char *owned;
#endif
};

#ifdef MC_MACOS9
int mac9_gl_lists = 1;
int mac9_gl_fog = 1;
int mac9_gl_alpha = 1;

static float bits_to_float(int bits) {
    float f;
    memcpy(&f, &bits, 4);
    return f;
}
#endif

static void bind_attribs(const void *base, RFlags flags) {
    uintptr_t b = (uintptr_t)base;
    glVertexPointer(3, GL_FLOAT, 32, (const void *)b);
    glEnableClientState(GL_VERTEX_ARRAY);
    if (flags & R_HAS_TEXTURE) {
        glTexCoordPointer(2, GL_FLOAT, 32, (const void *)(b + 12));
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    }
    if (flags & R_HAS_COLOR) {
        glColorPointer(4, GL_UNSIGNED_BYTE, 32, (const void *)(b + 20));
        glEnableClientState(GL_COLOR_ARRAY);
    }
    if (flags & R_HAS_NORMALS) {
        glNormalPointer(GL_BYTE, 32, (const void *)(b + 24));
        glEnableClientState(GL_NORMAL_ARRAY);
    }
}

static void unbind_attribs(RFlags flags) {
    glDisableClientState(GL_VERTEX_ARRAY);
    if (flags & R_HAS_TEXTURE)
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    if (flags & R_HAS_COLOR)
        glDisableClientState(GL_COLOR_ARRAY);
    if (flags & R_HAS_NORMALS)
        glDisableClientState(GL_NORMAL_ARRAY);
}

static GLFWwindow *s_gl_window = NULL;

static void gl_init(void *nativeWindowHandle) {
    s_gl_window = (GLFWwindow *)nativeWindowHandle;
    glfwMakeContextCurrent(s_gl_window);
    glfwSwapInterval(1);
#ifdef MC_MACOS9
    glDisable(GL_DITHER);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST);
    glHint(GL_FOG_HINT, GL_FASTEST);
#else
    if (!gladLoadGL(glfwGetProcAddress)) {
        fprintf(stderr, "[RendererGL] gladLoadGL failed\n");
    }
#endif
}
static void gl_shutdown(void) {}
static void gl_beginFrame(void) {}
static void gl_endFrame(void) {
    if (s_gl_window)
        glfwSwapBuffers(s_gl_window);
}

static RBuffer *gl_bufferCreate(void) {
    RBuffer *buf = (RBuffer *)calloc(1, sizeof(RBuffer));
#ifndef MC_MACOS9
    glGenBuffers(1, &buf->vbo);
#endif
    return buf;
}

static void gl_bufferDestroy(RBuffer *buf) {
    if (!buf)
        return;
#ifndef MC_MACOS9
    if (buf->vbo)
        glDeleteBuffers(1, &buf->vbo);
#else
    if (buf->list)
        glDeleteLists(buf->list, 1);
    free(buf->owned);
#endif
    free(buf);
}

static void gl_bufferUpload(RBuffer *buf, const void *data, int vertCount, int drawMode,
                            RFlags flags) {
    buf->vertCount = vertCount;
    buf->drawMode = drawMode;
    buf->flags = flags;
#ifdef MC_MACOS9
    if (buf->list) {
        glDeleteLists(buf->list, 1);
        buf->list = 0;
    }
    free(buf->owned);
    buf->owned = NULL;
    if (data && vertCount > 0) {
        if (mac9_gl_lists)
            buf->list = glGenLists(1);
        if (buf->list) {
            const int *p = (const int *)data;
            glNewList(buf->list, GL_COMPILE);
            glBegin((GLenum)drawMode);
            for (int i = 0; i < vertCount; i++, p += 8) {
                if (flags & R_HAS_TEXTURE)
                    glTexCoord2f(bits_to_float(p[3]), bits_to_float(p[4]));
                if (flags & R_HAS_COLOR) {
                    unsigned int c = (unsigned int)p[5];
                    glColor4ub((GLubyte)(c >> 24), (GLubyte)(c >> 16), (GLubyte)(c >> 8),
                               (GLubyte)c);
                }
                if (flags & R_HAS_NORMALS) {
                    unsigned int n = (unsigned int)p[6];
                    glNormal3b((GLbyte)(n >> 24), (GLbyte)(n >> 16), (GLbyte)(n >> 8));
                }
                glVertex3f(bits_to_float(p[0]), bits_to_float(p[1]), bits_to_float(p[2]));
            }
            glEnd();
            glEndList();
        } else {
            size_t bytes = (size_t)vertCount * 32;
            buf->owned = (unsigned char *)malloc(bytes);
            if (buf->owned)
                memcpy(buf->owned, data, bytes);
            else
                buf->vertCount = 0;
        }
    }
#else
    glBindBuffer(GL_ARRAY_BUFFER, buf->vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(vertCount * 32), data, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
#endif
}

static void gl_bufferDraw(RBuffer *buf, float tx, float ty, float tz) {
    if (!buf || buf->vertCount == 0)
        return;
#ifdef MC_MACOS9
    if (!buf->list && !buf->owned)
        return;
    glPushMatrix();
    glTranslatef(tx, ty, tz);
    if (buf->list) {
        glCallList(buf->list);
    } else {
        bind_attribs(buf->owned, buf->flags);
        glDrawArrays(buf->drawMode, 0, buf->vertCount);
        unbind_attribs(buf->flags);
    }
    glPopMatrix();
#else
    glPushMatrix();
    glTranslatef(tx, ty, tz);
    glBindBuffer(GL_ARRAY_BUFFER, buf->vbo);
    bind_attribs(NULL, buf->flags);
    glDrawArrays(buf->drawMode, 0, buf->vertCount);
    unbind_attribs(buf->flags);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glPopMatrix();
#endif
}

static void gl_drawImmediate(const void *data, int vertCount, int drawMode, RFlags flags) {
    if (vertCount == 0)
        return;
#ifndef MC_MACOS9
    glBindBuffer(GL_ARRAY_BUFFER, 0);
#endif
    bind_attribs(data, flags);
    glDrawArrays(drawMode, 0, vertCount);
    unbind_attribs(flags);
}

static void gl_matrixMode(int mode) { glMatrixMode(mode); }
static void gl_pushMatrix(void) { glPushMatrix(); }
static void gl_popMatrix(void) { glPopMatrix(); }
static void gl_loadIdentity(void) { glLoadIdentity(); }
static void gl_translatef(float x, float y, float z) { glTranslatef(x, y, z); }
static void gl_rotatef(float a, float x, float y, float z) { glRotatef(a, x, y, z); }
static void gl_scalef(float x, float y, float z) { glScalef(x, y, z); }
static void gl_multMatrixf(const float m[16]) { glMultMatrixf(m); }
static void gl_ortho(double l, double r, double b, double t, double n, double f) {
    glOrtho(l, r, b, t, n, f);
}
static void gl_perspective(float fovY, float aspect, float znear, float zfar) {
    float f = 1.0f / tanf(fovY * (3.14159265f / 180.0f) * 0.5f);
    float m[16] = {f / aspect,
                   0,
                   0,
                   0,
                   0,
                   f,
                   0,
                   0,
                   0,
                   0,
                   (zfar + znear) / (znear - zfar),
                   -1,
                   0,
                   0,
                   (2.0f * zfar * znear) / (znear - zfar),
                   0};
    glMultMatrixf(m);
}

static unsigned int gl_genTexture(void) {
    GLuint id = 0;
    glGenTextures(1, &id);
    return (unsigned int)id;
}
static void gl_deleteTexture(unsigned int texId) {
    GLuint id = (GLuint)texId;
    if (id)
        glDeleteTextures(1, &id);
}
static void gl_texImage2D(int level, unsigned int internalFmt, int w, int h, unsigned int fmt,
                          unsigned int type, const void *data) {
    glTexImage2D(GL_TEXTURE_2D, level, (GLint)internalFmt, w, h, 0, fmt, type, data);
}
static void gl_texSubImage2D(int level, int xoff, int yoff, int w, int h, unsigned int fmt,
                             unsigned int type, const void *data) {
    glTexSubImage2D(GL_TEXTURE_2D, level, xoff, yoff, w, h, fmt, type, data);
}
static void gl_texParameteri(unsigned int pname, int param) {
    glTexParameteri(GL_TEXTURE_2D, pname, param);
}
static void gl_bindTexture(unsigned int texId) { glBindTexture(GL_TEXTURE_2D, texId); }

static void gl_color4f(float r, float g, float b, float a) { glColor4f(r, g, b, a); }
static void gl_color3f(float r, float g, float b) { glColor3f(r, g, b); }
static void gl_normal3f(float x, float y, float z) { glNormal3f(x, y, z); }

static void gl_enable(unsigned int cap) {
#ifdef MC_MACOS9
    if (!mac9_gl_fog && cap == R_FOG)
        return;
    if (!mac9_gl_alpha && cap == R_ALPHA_TEST)
        return;
#endif
    glEnable(cap);
}
static void gl_disable(unsigned int cap) { glDisable(cap); }
static void gl_blendFunc(unsigned int sfactor, unsigned int dfactor) {
    glBlendFunc(sfactor, dfactor);
}
static void gl_alphaFunc(unsigned int func, float ref) { glAlphaFunc(func, ref); }
static void gl_depthFunc(unsigned int func) { glDepthFunc(func); }
static void gl_depthMask(int flag) { glDepthMask((GLboolean)flag); }
static void gl_colorMask(int r, int g, int b, int a) {
    glColorMask((GLboolean)r, (GLboolean)g, (GLboolean)b, (GLboolean)a);
}
static void gl_cullFace(unsigned int mode) { glCullFace(mode); }
static void gl_shadeModel(unsigned int mode) { glShadeModel(mode); }
static void gl_polygonOffset(float factor, float units) { glPolygonOffset(factor, units); }
static void gl_lineWidth(float width) { glLineWidth(width); }

static void gl_fogf(unsigned int pname, float param) { glFogf(pname, param); }
static void gl_fogi(unsigned int pname, int param) { glFogi(pname, param); }
static void gl_fogfv(unsigned int pname, const float *params) { glFogfv(pname, params); }

static void gl_lightfv(unsigned int light, unsigned int pname, const float *params) {
    glLightfv(light, pname, params);
}
static void gl_lightModelfv(unsigned int pname, const float *params) {
    glLightModelfv(pname, params);
}
static void gl_colorMaterial(unsigned int face, unsigned int mode) { glColorMaterial(face, mode); }

static void gl_viewport(int x, int y, int w, int h) { glViewport(x, y, w, h); }
static void gl_clearColor(float r, float g, float b, float a) { glClearColor(r, g, b, a); }
static void gl_clearDepth(double d) { glClearDepth(d); }
static void gl_clear(unsigned int mask) { glClear(mask); }
static void gl_pixelStorei(unsigned int pname, int param) { glPixelStorei(pname, param); }
static void gl_readPixels(int x, int y, int w, int h, unsigned int fmt, unsigned int type,
                          void *pixels) {
    glReadPixels(x, y, w, h, fmt, type, pixels);
}

static void gl_getFloatv(unsigned int pname, float *params) { glGetFloatv(pname, params); }

#ifdef MC_MACOS9
static int gl_occlusionQueriesSupported(void) { return 0; }
static void gl_genOcclusionQueries(int n, unsigned int *ids) {
    (void)n;
    if (ids)
        memset(ids, 0, (size_t)n * sizeof(unsigned int));
}
static void gl_beginOcclusionQuery(unsigned int id) { (void)id; }
static void gl_endOcclusionQuery(void) {}
static int gl_occlusionQueryAvailable(unsigned int id) {
    (void)id;
    return 0;
}
static unsigned int gl_occlusionQueryResult(unsigned int id) {
    (void)id;
    return 0;
}
#else
static int gl_occlusionQueriesSupported(void) { return GLAD_GL_ARB_occlusion_query ? 1 : 0; }
static void gl_genOcclusionQueries(int n, unsigned int *ids) { glGenQueriesARB(n, (GLuint *)ids); }
static void gl_beginOcclusionQuery(unsigned int id) {
    glBeginQueryARB(GL_SAMPLES_PASSED, (GLuint)id);
}
static void gl_endOcclusionQuery(void) { glEndQueryARB(GL_SAMPLES_PASSED); }
static int gl_occlusionQueryAvailable(unsigned int id) {
    GLuint result = 0;
    glGetQueryObjectuivARB((GLuint)id, GL_QUERY_RESULT_AVAILABLE_ARB, &result);
    return (int)result;
}
static unsigned int gl_occlusionQueryResult(unsigned int id) {
    GLuint result = 0;
    glGetQueryObjectuivARB((GLuint)id, GL_QUERY_RESULT, &result);
    return (unsigned int)result;
}
#endif

void RendererGL_install(void) {
    R_init = gl_init;
    R_shutdown = gl_shutdown;
    R_beginFrame = gl_beginFrame;
    R_endFrame = gl_endFrame;
    R_bufferCreate = gl_bufferCreate;
    R_bufferDestroy = gl_bufferDestroy;
    R_bufferUpload = gl_bufferUpload;
    R_bufferDraw = gl_bufferDraw;
    R_drawImmediate = gl_drawImmediate;
    R_matrixMode = gl_matrixMode;
    R_pushMatrix = gl_pushMatrix;
    R_popMatrix = gl_popMatrix;
    R_loadIdentity = gl_loadIdentity;
    R_translatef = gl_translatef;
    R_rotatef = gl_rotatef;
    R_scalef = gl_scalef;
    R_multMatrixf = gl_multMatrixf;
    R_ortho = gl_ortho;
    R_perspective = gl_perspective;
    R_genTexture = gl_genTexture;
    R_deleteTexture = gl_deleteTexture;
    R_texImage2D = gl_texImage2D;
    R_texSubImage2D = gl_texSubImage2D;
    R_texParameteri = gl_texParameteri;
    R_bindTexture = gl_bindTexture;
    R_color4f = gl_color4f;
    R_color3f = gl_color3f;
    R_normal3f = gl_normal3f;
    R_enable = gl_enable;
    R_disable = gl_disable;
    R_blendFunc = gl_blendFunc;
    R_alphaFunc = gl_alphaFunc;
    R_depthFunc = gl_depthFunc;
    R_depthMask = gl_depthMask;
    R_colorMask = gl_colorMask;
    R_cullFace = gl_cullFace;
    R_shadeModel = gl_shadeModel;
    R_polygonOffset = gl_polygonOffset;
    R_lineWidth = gl_lineWidth;
    R_fogf = gl_fogf;
    R_fogi = gl_fogi;
    R_fogfv = gl_fogfv;
    R_lightfv = gl_lightfv;
    R_lightModelfv = gl_lightModelfv;
    R_colorMaterial = gl_colorMaterial;
    R_viewport = gl_viewport;
    R_clearColor = gl_clearColor;
    R_clearDepth = gl_clearDepth;
    R_clear = gl_clear;
    R_pixelStorei = gl_pixelStorei;
    R_readPixels = gl_readPixels;
    R_getFloatv = gl_getFloatv;
    R_occlusionQueriesSupported = gl_occlusionQueriesSupported;
    R_genOcclusionQueries = gl_genOcclusionQueries;
    R_beginOcclusionQuery = gl_beginOcclusionQuery;
    R_endOcclusionQuery = gl_endOcclusionQuery;
    R_occlusionQueryAvailable = gl_occlusionQueryAvailable;
    R_occlusionQueryResult = gl_occlusionQueryResult;
    g_renderer_is_bgfx = 0;
}
