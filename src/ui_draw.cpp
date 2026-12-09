// Bibliotecas graficas conforme o sistema operacional.
// O jogo usa funcoes exclusivas do FreeGLUT (glutLeaveMainLoop, glutSetOption),
// entao o FreeGLUT e necessario nos tres sistemas.
#if defined(_WIN32)
    // Windows: MSYS2 UCRT64 (g++ ... -lfreeglut -lopengl32 -lglu32)
    #define NOMINMAX   // evita que min/max do windows.h quebrem std::min/std::max
    #include <GL/freeglut.h>
    #include <GL/glu.h>
#elif defined(__APPLE__)
    // macOS: freeglut via Homebrew + XQuartz
    #define GL_SILENCE_DEPRECATION   // a Apple marca o OpenGL como obsoleto
    #include <GL/freeglut.h>
    #include <OpenGL/glu.h>
#else
    // Linux: pacotes freeglut, glu e mesa (g++ ... -lglut -lGLU -lGL)
    #include <GL/freeglut.h>
    #include <GL/glu.h>
#endif

#include "ui_draw.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace falta::ui {
namespace {
GLuint font = 0;
std::array<int, 256> advances{};
std::vector<unsigned> latin1(const std::string& text) {
    std::vector<unsigned> codes;
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned c = static_cast<unsigned char>(text[i]);
        if ((c == 0xc2 || c == 0xc3) && i + 1 < text.size()) {
            unsigned next = static_cast<unsigned char>(text[i + 1]);
            if ((next & 0xc0) == 0x80) { codes.push_back(((c & 0x1f) << 6) | (next & 0x3f)); ++i; continue; }
        }
        codes.push_back(c < 128 ? c : '?');
    }
    return codes;
}
}

void setupFont() {
    constexpr int side = 512, cell = 32;
    glViewport(0, 0, side, side);
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D); glDisable(GL_BLEND);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, side, 0, side, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(1, 1, 1);
    for (int c = 0; c < 256; ++c) {
        advances[c] = glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, c);
        glRasterPos2i((c % 16) * cell + 1, (c / 16) * cell + 8);
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
    std::vector<unsigned char> pixels(side * side * 3), alpha(side * side);
    glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadBuffer(GL_BACK);
    glReadPixels(0, 0, side, side, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    for (int i = 0; i < side * side; ++i) alpha[i] = pixels[i * 3];
    glGenTextures(1, &font); glBindTexture(GL_TEXTURE_2D, font);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, side, side, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha.data());
}

void releaseFont() { if (font) { glDeleteTextures(1, &font); font = 0; } }

double textWidth(const std::string& value, double size) {
    double total = 0;
    for (unsigned c : latin1(value)) total += advances[c];
    return total * size / 18.0;
}

void label(double x, double baseline, const std::string& value, double size, bool bold) {
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, font);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const double scale = size / 18.0;
    const auto codes = latin1(value);
    for (int pass = 0; pass < (bold ? 2 : 1); ++pass) {
        double pen = x + pass * scale * .55;
        glBegin(GL_QUADS);
        for (unsigned c : codes) {
            double u = (c % 16) / 16.0, v = (c / 16) / 16.0;
            double left = pen - scale, top = baseline - 24 * scale;
            glTexCoord2d(u, v + 1.0 / 16); glVertex2d(left, top);
            glTexCoord2d(u + 1.0 / 16, v + 1.0 / 16); glVertex2d(left + 32 * scale, top);
            glTexCoord2d(u + 1.0 / 16, v); glVertex2d(left + 32 * scale, top + 32 * scale);
            glTexCoord2d(u, v); glVertex2d(left, top + 32 * scale);
            pen += advances[c] * scale;
        }
        glEnd();
    }
    glDisable(GL_TEXTURE_2D); glDisable(GL_BLEND);
}

void tint(Color c) { glColor3f(c.r, c.g, c.b); }
void fill(Rect r, Color c, double alpha) {
    if (alpha < 1) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
    glColor4f(c.r, c.g, c.b, static_cast<float>(alpha));
    glBegin(GL_QUADS);
    glVertex2d(r.x, r.y); glVertex2d(r.x + r.w, r.y);
    glVertex2d(r.x + r.w, r.y + r.h); glVertex2d(r.x, r.y + r.h);
    glEnd(); if (alpha < 1) glDisable(GL_BLEND);
}
void surface(Rect r, Color c, double radius) {
    radius = std::min({radius, r.w / 2, r.h / 2}); tint(c);
    glBegin(GL_TRIANGLE_FAN); glVertex2d(r.x + r.w / 2, r.y + r.h / 2);
    for (int corner = 0; corner <= 4; ++corner) {
        int k = corner % 4;
        double cx = r.x + (k == 0 || k == 1 ? r.w - radius : radius);
        double cy = r.y + (k == 0 || k == 3 ? radius : r.h - radius);
        for (int j = 0; j <= 8; ++j) {
            double angle = (-90 + k * 90 + j * 90.0 / 8) * pi / 180;
            glVertex2d(cx + radius * std::cos(angle), cy + radius * std::sin(angle));
        }
    }
    glEnd();
}
void outline(Rect r, Color c, float thickness) {
    tint(c); glLineWidth(thickness); glBegin(GL_LINE_LOOP);
    glVertex2d(r.x, r.y); glVertex2d(r.x + r.w, r.y);
    glVertex2d(r.x + r.w, r.y + r.h); glVertex2d(r.x, r.y + r.h); glEnd();
}
void centered(Rect r, const std::string& value, double size, bool bold) {
    label(r.x + (r.w - textWidth(value, size)) / 2, r.y + r.h / 2 + size * .34, value, size, bold);
}
void control(Rect r, const std::string& value, bool selected, bool enabled) {
    surface(r, selected && enabled ? lime : raised);
    tint(enabled ? (selected ? onLime : ink) : muted);
    double size = std::min(16.0, (r.w - (r.w < 42 ? 4 : 18)) / std::max(1.0, textWidth(value, 1)));
    centered(r, value, size, selected);
}

} // namespace falta::ui
