/***************************************************************************
 * Draws the chart overlay on Android.
 *
 * Android has OpenGL ES 2 only. The desktop calls glBegin(), glVertex2d(),
 * glColor4ub() and so on do not exist there, and a plugin using them cannot
 * be loaded. This header replaces the few that tactics_pi.cpp uses.
 *
 * Include it after all OpenGL headers, in one .cpp file, on Android only.
 ***************************************************************************/
#ifndef __GLES_OVERLAY_H__
#define __GLES_OVERLAY_H__

#ifdef __OCPN__ANDROID__

#include <math.h>
#include <vector>

#include "pi_shaders.h"

namespace gles_overlay {

static std::vector<GLfloat> s_vertices;   // x, y, x, y ...
static GLfloat s_color[4] = {0, 0, 0, 1};
static GLenum s_mode = GL_LINES;
static bool s_inBegin = false;
static bool s_stipple = false;
static float s_dash = 4;                  // pixels drawn, then pixels skipped
static float s_scale = 1;                 // screen pixels for one of the desktop
static float s_width = 0, s_height = 0;   // of the chart canvas

/* Cut a line to the canvas. Laylines can end far outside of it, and dashes
   are made one by one. Returns false if nothing is visible. */
static bool ClipLine(float &x1, float &y1, float &x2, float &y2)
{
    const float dx = x2 - x1, dy = y2 - y1;
    const float p[4] = {-dx, dx, -dy, dy};
    const float q[4] = {x1, s_width - x1, y1, s_height - y1};
    float t0 = 0, t1 = 1;
    for (int i = 0; i < 4; i++) {
        if (p[i] == 0) {
            if (q[i] < 0) return false;
            continue;
        }
        const float t = q[i] / p[i];
        if (p[i] < 0) {
            if (t > t0) t0 = t;
        }
        else if (t < t1) t1 = t;
    }
    if (!(t0 < t1)) return false;
    const float x = x1, y = y1;
    x1 = x + t0 * dx;
    y1 = y + t0 * dy;
    x2 = x + t1 * dx;
    y2 = y + t1 * dy;
    return true;
}

static void MakeDashes()
{
    std::vector<GLfloat> out;
    for (size_t i = 0; i + 3 < s_vertices.size(); i += 4) {
        float x1 = s_vertices[i], y1 = s_vertices[i + 1];
        float x2 = s_vertices[i + 2], y2 = s_vertices[i + 3];
        if (!ClipLine(x1, y1, x2, y2)) continue;
        const float len = hypotf(x2 - x1, y2 - y1);
        if (!(len > 0)) continue;
        const float ux = (x2 - x1) / len, uy = (y2 - y1) / len;
        for (float a = 0; a < len; a += 2 * s_dash) {
            const float b = a + s_dash < len ? a + s_dash : len;
            out.push_back(x1 + a * ux);
            out.push_back(y1 + a * uy);
            out.push_back(x1 + b * ux);
            out.push_back(y1 + b * uy);
        }
    }
    s_vertices.swap(out);
}

static void Flush()
{
    if (s_stipple && s_mode == GL_LINES) MakeDashes();
    if (!s_vertices.empty()) {
        const GLint program = pi_color_tri_shader_program;
        glUseProgram(program);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        glUniform4fv(glGetUniformLocation(program, "color"), 1, s_color);
        const GLint pos = glGetAttribLocation(program, "position");
        glVertexAttribPointer(pos, 2, GL_FLOAT, GL_FALSE, 0, &s_vertices[0]);
        glEnableVertexAttribArray(pos);
        glDrawArrays(s_mode, 0, s_vertices.size() / 2);
        glDisableVertexAttribArray(pos);
        glUseProgram(0);
    }
    s_vertices.clear();
}

static void Begin(GLenum mode)
{
    s_mode = mode;
    s_inBegin = true;
    s_vertices.clear();
}

static void End()
{
    Flush();
    s_inBegin = false;
}

static void Vertex(float x, float y)
{
    s_vertices.push_back(x);
    s_vertices.push_back(y);
}

static void Color(int r, int g, int b, int a)
{
    if (s_inBegin) Flush();   // what came before keeps its own color
    s_color[0] = r / 255.0f;
    s_color[1] = g / 255.0f;
    s_color[2] = b / 255.0f;
    s_color[3] = a / 255.0f;
}

/* Call before drawing an overlay */
static void Start(int width, int height, double scale)
{
    s_scale = scale;
    s_dash = 4 * scale;
    s_width = width;
    s_height = height;
    s_stipple = false;
    pi_loadShaders();
    configureShaders(width, height);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static void LineWidth(float width) { glLineWidth(width * s_scale); }

/* Call after drawing an overlay */
static void Finish()
{
    glLineWidth(1);
    glDisable(GL_BLEND);
}

}  // namespace gles_overlay

#undef GL_POLYGON
#define GL_POLYGON GL_TRIANGLE_FAN

#define glBegin(mode) gles_overlay::Begin(mode)
#define glEnd() gles_overlay::End()
#define glVertex2d(x, y) gles_overlay::Vertex(x, y)
#define glLineWidth(width) gles_overlay::LineWidth(width)
#define glColor4ub(r, g, b, a) gles_overlay::Color(r, g, b, a)

#endif  // __OCPN__ANDROID__
#endif  // __GLES_OVERLAY_H__
