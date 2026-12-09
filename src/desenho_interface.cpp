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

double larguraEspacada(const std::string& valor, double tamanho, double espacamento) {
    double total = 0;
    const auto codigos = converterParaLatin1(valor);
    for (unsigned c : codigos) total += avancos[c] * tamanho / 18.0 + espacamento;
    return codigos.empty() ? 0 : total - espacamento;
}
double larguraTexto(const std::string& valor, double tamanho) { return larguraEspacada(valor, tamanho, 0); }

void escreverEspacado(double x, double linhaBase, const std::string& valor, double tamanho, bool negrito, double espacamento) {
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
            cursorTexto += avancos[c] * escala + espacamento;
        }
        glEnd();
    }
    glDisable(GL_TEXTURE_2D); glDisable(GL_BLEND);
}
void escreverTexto(double x, double linhaBase, const std::string& valor, double tamanho, bool negrito) {
    escreverEspacado(x, linhaBase, valor, tamanho, negrito, 0);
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

namespace {
double escalaTela = 1.0;
std::vector<Ponto2D> contornoArredondado(Retangulo r, double raio, bool superiores, bool inferiores) {
    raio = std::max(0.0, std::min({raio, r.largura / 2, r.altura / 2}));
    std::vector<Ponto2D> pontos;
    // Cantos em sentido horario (y para baixo): sup. esquerdo, sup. direito, inf. direito, inf. esquerdo.
    const std::array<Ponto2D, 4> centros{{{r.x + raio, r.y + raio}, {r.x + r.largura - raio, r.y + raio},
                                          {r.x + r.largura - raio, r.y + r.altura - raio}, {r.x + raio, r.y + r.altura - raio}}};
    const std::array<Ponto2D, 4> quinas{{{r.x, r.y}, {r.x + r.largura, r.y},
                                         {r.x + r.largura, r.y + r.altura}, {r.x, r.y + r.altura}}};
    for (int k = 0; k < 4; ++k) {
        bool arredondado = k < 2 ? superiores : inferiores;
        if (!arredondado || raio <= 0) { pontos.push_back(quinas[k]); continue; }
        for (int j = 0; j <= 8; ++j) {
            double angulo = (180 + k * 90 + j * 90.0 / 8) * pi / 180;
            pontos.push_back({centros[k].x + raio * std::cos(angulo), centros[k].y + raio * std::sin(angulo)});
        }
    }
    return pontos;
}
void ativarTransparencia(double opacidade) {
    if (opacidade < 1) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
}
}

void definirEscalaTela(double escala) { escalaTela = escala > 0 ? escala : 1.0; }

double larguraTraco(const std::string& valor, double alturaMaiuscula, double condensacao, double espacamento) {
    double escala = alturaMaiuscula / 100.0, total = 0;
    for (unsigned char c : valor) total += glutStrokeWidth(GLUT_STROKE_ROMAN, c) * escala * condensacao + espacamento;
    return valor.empty() ? 0 : total - espacamento;
}

void escreverTraco(double x, double linhaBase, const std::string& valor, double alturaMaiuscula,
                   double condensacao, double espessura, double espacamento) {
    const double escala = alturaMaiuscula / 100.0;
    // Linha base fina e passagens deslocadas em circulo: preenchem as juncoes sem o serrilhado
    // que GL_LINE_SMOOTH produz em linhas largas.
    const double nucleo = std::max(1.0, espessura * .8);
    glLineWidth(static_cast<float>(std::max(1.0, nucleo * escalaTela)));
    std::vector<Ponto2D> deslocamentos{{0, 0}};
    const double raio = espessura * .32;
    if (raio > .05) for (int i = 0; i < 12; ++i)
        deslocamentos.push_back({raio * std::cos(i * pi / 6), raio * std::sin(i * pi / 6)});
    for (std::size_t passagem = 0; passagem < deslocamentos.size(); ++passagem) {
        double cursor = x + deslocamentos[passagem].x;
        for (unsigned char c : valor) {
            glPushMatrix();
            glTranslated(cursor, linhaBase + deslocamentos[passagem].y, 0);
            glScaled(escala * condensacao, -escala, 1);
            glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
            glPopMatrix();
            cursor += glutStrokeWidth(GLUT_STROKE_ROMAN, c) * escala * condensacao + espacamento;
        }
    }
    glLineWidth(1);
}

void tracoCentralizado(Retangulo r, const std::string& valor, double alturaMaiuscula,
                       double condensacao, double espessura, double espacamento) {
    double w = larguraTraco(valor, alturaMaiuscula, condensacao, espacamento);
    escreverTraco(r.x + (r.largura - w) / 2, r.y + (r.altura + alturaMaiuscula) / 2, valor, alturaMaiuscula,
                  condensacao, espessura, espacamento);
}

void desenharPainelArredondado(Retangulo r, Cor c, double raio, bool superiores, bool inferiores, double opacidade) {
    const auto pontos = contornoArredondado(r, raio, superiores, inferiores);
    ativarTransparencia(opacidade);
    glColor4f(c.r, c.g, c.b, static_cast<float>(opacidade));
    glBegin(GL_TRIANGLE_FAN); glVertex2d(r.x + r.largura / 2, r.y + r.altura / 2);
    for (auto p : pontos) glVertex2d(p.x, p.y);
    glVertex2d(pontos.front().x, pontos.front().y);
    glEnd();
    if (opacidade < 1) glDisable(GL_BLEND);
}

void contornarPainelArredondado(Retangulo r, Cor c, double raio, bool superiores, bool inferiores,
                                float espessura, bool bordaSuperior) {
    auto pontos = contornoArredondado(r, raio, superiores, inferiores);
    definirCor(c); glLineWidth(static_cast<float>(std::max(1.0, espessura * escalaTela)));
    if (bordaSuperior) {
        glBegin(GL_LINE_LOOP); for (auto p : pontos) glVertex2d(p.x, p.y); glEnd();
    } else {
        // Comeca no canto superior direito e termina no superior esquerdo, sem a aresta de cima.
        std::size_t inicio = superiores && raio > 0 ? 9 : 1;
        glBegin(GL_LINE_STRIP);
        for (std::size_t i = 0; i < pontos.size(); ++i) { auto p = pontos[(inicio + i) % pontos.size()]; glVertex2d(p.x, p.y); }
        glEnd();
    }
    glLineWidth(1);
}

void preencherPoligono(const std::vector<Ponto2D>& pontos, Cor c, double opacidade) {
    ativarTransparencia(opacidade);
    glColor4f(c.r, c.g, c.b, static_cast<float>(opacidade));
    glBegin(GL_POLYGON); for (auto p : pontos) glVertex2d(p.x, p.y); glEnd();
    if (opacidade < 1) glDisable(GL_BLEND);
}

void contornarPoligono(const std::vector<Ponto2D>& pontos, Cor c, float espessura) {
    definirCor(c); glLineWidth(static_cast<float>(std::max(1.0, espessura * escalaTela)));
    glBegin(GL_LINE_LOOP); for (auto p : pontos) glVertex2d(p.x, p.y); glEnd();
    glLineWidth(1);
}

void desenharSetaBaixo(double cx, double cy, double t, Cor c, bool paraCima) {
    double s = paraCima ? -1 : 1;
    preencherPoligono({{cx - t, cy - s * t * .5}, {cx + t, cy - s * t * .5}, {cx, cy + s * t * .5}}, c);
}

void desenharIndicadorSom(Retangulo r, bool disponivel, bool mudo) {
    desenharPainelArredondado(r, grafiteEscuro, 7, true, true, .88);
    contornarPainelArredondado(r, bordaGrafite, 7);
    const bool ligado = disponivel && !mudo;
    const Cor cor = ligado ? lima : cinzaRotulo;
    const double cx = r.x + 20, cy = r.y + r.altura / 2;
    preencher({cx - 7, cy - 3.5, 5, 7}, cor);
    preencherPoligono({{cx - 2.5, cy - 3.5}, {cx + 4, cy - 8}, {cx + 4, cy + 8}, {cx - 2.5, cy + 3.5}}, cor);
    glLineWidth(1.6f);
    definirCor(cor);
    glBegin(GL_LINES);
    if (ligado) { // duas ondas
        for (double raio : {4.0, 8.0})
            for (int i = 0; i < 6; ++i) {
                double a0 = -0.9 + 1.8 * i / 6, a1 = -0.9 + 1.8 * (i + 1) / 6;
                glVertex2d(cx + 6 + raio * std::cos(a0), cy + raio * std::sin(a0));
                glVertex2d(cx + 6 + raio * std::cos(a1), cy + raio * std::sin(a1));
            }
    } else { // X
        glVertex2d(cx + 8, cy - 4); glVertex2d(cx + 15, cy + 4);
        glVertex2d(cx + 15, cy - 4); glVertex2d(cx + 8, cy + 4);
    }
    glEnd(); glLineWidth(1);
    const std::string rotulo = !disponivel ? "SEM SOM" : mudo ? "MUDO" : "SOM";
    definirCor(ligado ? texto : textoSecundario); escreverTexto(r.x + 42, cy + 5, rotulo, 13, true);
    definirCor(cinzaRotulo); escreverTexto(r.x + r.largura - 12 - larguraTexto("[M]", 12), cy + 5, "[M]", 12, true);
}

void desenharTecla(Retangulo r, const std::string& rotulo, bool destaque) {
    desenharPainelArredondado(r, destaque ? lima : grafiteClaro, 5);
    contornarPainelArredondado(r, destaque ? lima : Cor{.267f, .310f, .341f}, 5);
    Cor corTexto = destaque ? textoSobreLima : texto;
    if (rotulo == "<>") {
        double cx = r.x + r.largura / 2, cy = r.y + r.altura / 2;
        for (double lado : {-1.0, 1.0}) {
            double ponta = cx + lado * 13, base = cx + lado * 3;
            definirCor(corTexto); glLineWidth(static_cast<float>(std::max(1.0, 1.6 * escalaTela)));
            glBegin(GL_LINES); glVertex2d(base, cy); glVertex2d(ponta - lado * 4, cy); glEnd();
            preencherPoligono({{ponta, cy}, {ponta - lado * 5, cy - 4}, {ponta - lado * 5, cy + 4}}, corTexto);
        }
        glLineWidth(1);
        return;
    }
    definirCor(corTexto); textoCentralizado(r, rotulo, 13, true);
}

} // namespace falta::tela
