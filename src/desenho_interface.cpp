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

#include "desenho_interface.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace falta::tela {
namespace {
GLuint fonte = 0;
std::array<int, 256> avancos{};
std::vector<unsigned> converterParaLatin1(const std::string& texto) {
    std::vector<unsigned> codigos;
    for (std::size_t i = 0; i < texto.size(); ++i) {
        unsigned c = static_cast<unsigned char>(texto[i]);
        if ((c == 0xc2 || c == 0xc3) && i + 1 < texto.size()) {
            unsigned proximo = static_cast<unsigned char>(texto[i + 1]);
            if ((proximo & 0xc0) == 0x80) { codigos.push_back(((c & 0x1f) << 6) | (proximo & 0x3f)); ++i; continue; }
        }
        codigos.push_back(c < 128 ? c : '?');
    }
    return codigos;
}
}

void prepararFonte() {
    constexpr int lado = 512, celula = 32;
    glViewport(0, 0, lado, lado);
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D); glDisable(GL_BLEND);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, lado, 0, lado, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(1, 1, 1);
    for (int c = 0; c < 256; ++c) {
        avancos[c] = glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, c);
        glRasterPos2i((c % 16) * celula + 1, (c / 16) * celula + 8);
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
    std::vector<unsigned char> pixels(lado * lado * 3), opacidade(lado * lado);
    glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadBuffer(GL_BACK);
    glReadPixels(0, 0, lado, lado, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    for (int i = 0; i < lado * lado; ++i) opacidade[i] = pixels[i * 3];
    glGenTextures(1, &fonte); glBindTexture(GL_TEXTURE_2D, fonte);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, lado, lado, 0, GL_ALPHA, GL_UNSIGNED_BYTE, opacidade.data());
}

void liberarFonte() { if (fonte) { glDeleteTextures(1, &fonte); fonte = 0; } }

double larguraTexto(const std::string& valor, double tamanho) {
    double total = 0;
    for (unsigned c : converterParaLatin1(valor)) total += avancos[c];
    return total * tamanho / 18.0;
}

void escreverTexto(double x, double linhaBase, const std::string& valor, double tamanho, bool negrito) {
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fonte);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const double escala = tamanho / 18.0;
    const auto codigos = converterParaLatin1(valor);
    for (int passagem = 0; passagem < (negrito ? 2 : 1); ++passagem) {
        double cursorTexto = x + passagem * escala * .55;
        glBegin(GL_QUADS);
        for (unsigned c : codigos) {
            double u = (c % 16) / 16.0, v = (c / 16) / 16.0;
            double esquerda = cursorTexto - escala, topo = linhaBase - 24 * escala;
            glTexCoord2d(u, v + 1.0 / 16); glVertex2d(esquerda, topo);
            glTexCoord2d(u + 1.0 / 16, v + 1.0 / 16); glVertex2d(esquerda + 32 * escala, topo);
            glTexCoord2d(u + 1.0 / 16, v); glVertex2d(esquerda + 32 * escala, topo + 32 * escala);
            glTexCoord2d(u, v); glVertex2d(esquerda, topo + 32 * escala);
            cursorTexto += avancos[c] * escala;
        }
        glEnd();
    }
    glDisable(GL_TEXTURE_2D); glDisable(GL_BLEND);
}

void definirCor(Cor c) { glColor3f(c.r, c.g, c.b); }
void preencher(Retangulo r, Cor c, double opacidade) {
    if (opacidade < 1) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
    glColor4f(c.r, c.g, c.b, static_cast<float>(opacidade));
    glBegin(GL_QUADS);
    glVertex2d(r.x, r.y); glVertex2d(r.x + r.largura, r.y);
    glVertex2d(r.x + r.largura, r.y + r.altura); glVertex2d(r.x, r.y + r.altura);
    glEnd(); if (opacidade < 1) glDisable(GL_BLEND);
}
void desenharSuperficie(Retangulo r, Cor c, double raio) {
    raio = std::min({raio, r.largura / 2, r.altura / 2}); definirCor(c);
    glBegin(GL_TRIANGLE_FAN); glVertex2d(r.x + r.largura / 2, r.y + r.altura / 2);
    for (int canto = 0; canto <= 4; ++canto) {
        int k = canto % 4;
        double cx = r.x + (k == 0 || k == 1 ? r.largura - raio : raio);
        double cy = r.y + (k == 0 || k == 3 ? raio : r.altura - raio);
        for (int j = 0; j <= 8; ++j) {
            double angulo = (-90 + k * 90 + j * 90.0 / 8) * pi / 180;
            glVertex2d(cx + raio * std::cos(angulo), cy + raio * std::sin(angulo));
        }
    }
    glEnd();
}
void desenharContorno(Retangulo r, Cor c, float espessura) {
    definirCor(c); glLineWidth(espessura); glBegin(GL_LINE_LOOP);
    glVertex2d(r.x, r.y); glVertex2d(r.x + r.largura, r.y);
    glVertex2d(r.x + r.largura, r.y + r.altura); glVertex2d(r.x, r.y + r.altura); glEnd();
}
void textoCentralizado(Retangulo r, const std::string& valor, double tamanho, bool negrito) {
    escreverTexto(r.x + (r.largura - larguraTexto(valor, tamanho)) / 2, r.y + r.altura / 2 + tamanho * .34, valor, tamanho, negrito);
}
void desenharControle(Retangulo r, const std::string& valor, bool selecionado, bool habilitado) {
    desenharSuperficie(r, selecionado && habilitado ? verdeLima : superficieElevada);
    definirCor(habilitado ? (selecionado ? textoSobreLima : texto) : textoSecundario);
    double tamanho = std::min(16.0, (r.largura - (r.largura < 42 ? 4 : 18)) / std::max(1.0, larguraTexto(valor, 1)));
    textoCentralizado(r, valor, tamanho, selecionado);
}

} // namespace falta::tela
