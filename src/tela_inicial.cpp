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

#include "tela_inicial.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace falta::tela {
namespace {
constexpr Cor bordaBotao{.239f, .278f, .306f}, textoSubtitulo{.780f, .800f, .800f};

// Faixa de placar com ponta em chevron do lado externo.
void desenharPlacar(Retangulo faixa, Retangulo numero, bool pontaEsquerda, const std::string& rotulo, const std::string& valor) {
    const double ponta = 14, x0 = faixa.x, x1 = faixa.x + faixa.largura, y0 = faixa.y, y1 = faixa.y + faixa.altura;
    std::vector<Ponto2D> contorno = pontaEsquerda ?
        std::vector<Ponto2D>{{x0, (y0 + y1) / 2}, {x0 + ponta, y0}, {x1, y0}, {x1, y1}, {x0 + ponta, y1}} :
        std::vector<Ponto2D>{{x0, y0}, {x1 - ponta, y0}, {x1, (y0 + y1) / 2}, {x1 - ponta, y1}, {x0, y1}};
    preencherPoligono(contorno, grafite, .96);
    preencher(numero, grafiteClaro);
    contornarPoligono(contorno, bordaGrafite, 1.2f);
    definirCor(lima); tracoCentralizado(numero, valor, 25, .85, 3.4);
    Retangulo areaRotulo = pontaEsquerda ? Retangulo{x0 + ponta, y0, numero.x - x0 - ponta, faixa.altura} :
                                           Retangulo{numero.x + numero.largura, y0, x1 - ponta - numero.x - numero.largura, faixa.altura};
    definirCor({.910f, .925f, .925f});
    double w = larguraEspacada(rotulo, 17, 2.2);
    escreverEspacado(areaRotulo.x + (areaRotulo.largura - w) / 2, y0 + faixa.altura / 2 + 6, rotulo, 17, true, 2.2);
}

// Campo em perspectiva simples: trapezio com faixas de grama e linhas brancas.
void desenharCampoMiniatura(Retangulo r) {
    const double recuo = 55;
    auto ponto = [&](double u, double v) {
        double esquerda = r.x + recuo * (1 - v), direita = r.x + r.largura - recuo * (1 - v);
        return Ponto2D{esquerda + u * (direita - esquerda), r.y + v * r.altura};
    };
    preencherPoligono({{r.x, r.y + r.altura}, {r.x + r.largura, r.y + r.altura},
                       {r.x + r.largura, r.y + r.altura + 17}, {r.x, r.y + r.altura + 17}}, {.204f, .510f, .224f});
    for (int faixa = 0; faixa < 10; ++faixa) {
        double u0 = faixa / 10.0, u1 = (faixa + 1) / 10.0;
        preencherPoligono({ponto(u0, 0), ponto(u1, 0), ponto(u1, 1), ponto(u0, 1)},
                          faixa % 2 ? Cor{.247f, .600f, .247f} : Cor{.310f, .686f, .314f});
    }
    definirCor({.96f, .98f, .96f}); glLineWidth(2.0f);
    auto retanguloCampo = [&](double u0, double v0, double u1, double v1) {
        glBegin(GL_LINE_LOOP);
        for (auto p : {ponto(u0, v0), ponto(u1, v0), ponto(u1, v1), ponto(u0, v1)}) glVertex2d(p.x, p.y);
        glEnd();
    };
    retanguloCampo(0, 0, 1, 1);
    retanguloCampo(0, .22, .17, .78); retanguloCampo(.83, .22, 1, .78);
    retanguloCampo(0, .37, .07, .63); retanguloCampo(.93, .37, 1, .63);
    glBegin(GL_LINES);
    for (auto p : {ponto(.5, 0), ponto(.5, 1)}) glVertex2d(p.x, p.y);
    glEnd();
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 48; ++i) {
        double a = 2 * pi * i / 48;
        auto p = ponto(.5 + .066 * std::cos(a), .5 + .215 * std::sin(a));
        glVertex2d(p.x, p.y);
    }
    glEnd();
    glLineWidth(1);
}

void desenharBotaoTitulo(Retangulo r, const std::string& rotulo, bool principal) {
    if (principal) {
        desenharPainelArredondado(r, lima, 8);
        definirCor(textoSobreLima); tracoCentralizado(r, rotulo, 23, .82, 3.6, 4);
    } else {
        desenharPainelArredondado(r, grafite, 8, true, true, .96);
        contornarPainelArredondado(r, bordaBotao, 8, true, true, 1.5f);
        definirCor(texto); tracoCentralizado(r, rotulo, 19, .82, 2.7, 2.6);
    }
}

void desenharComoJogar(const DisposicaoTelaInicial& l) {
    preencher({0, 0, l.largura, l.altura}, {0, 0, 0}, .45);
    auto c = l.cartaoComoJogar();
    desenharPainelArredondado(c, grafite, 14);
    contornarPainelArredondado(c, bordaGrafite, 14, true, true, 1.5f);
    double wComo = larguraTraco("COMO", 26, .82, 2) + 14, wJogar = larguraTraco("JOGAR", 26, .82, 2);
    double x = c.x + (c.largura - wComo - wJogar) / 2;
    definirCor(texto); escreverTraco(x, c.y + 52, "COMO", 26, .82, 3.4, 2);
    definirCor(lima); escreverTraco(x + wComo, c.y + 52, "JOGAR", 26, .82, 3.4, 2);
    preencher({c.x + 28, c.y + 72, c.largura - 56, 1}, bordaGrafite);
    const auto& linhas = linhasComoJogar();
    for (std::size_t i = 0; i < linhas.size(); ++i) {
        double y = c.y + 104 + i * 34.0;
        definirCor(lima); escreverTexto(c.x + 32, y, linhas[i].first, 15, true);
        definirCor(texto); escreverTexto(c.x + 214, y, linhas[i].second, 15);
    }
    definirCor(cinzaRotulo);
    textoCentralizado({c.x, c.y + c.altura - 96, c.largura, 20},
                      "Três tentativas por fase; um gol avança. O terceiro erro reinicia a campanha.", 14);
    desenharBotaoTitulo(l.voltarComoJogar(), "VOLTAR", false);
    definirCor(cinzaRotulo);
    escreverTexto(l.voltarComoJogar().x + l.voltarComoJogar().largura + 12, l.voltarComoJogar().y + 28, "Esc", 13, true);
}
}

const std::vector<std::pair<std::string, std::string>>& linhasComoJogar() {
    static const std::vector<std::pair<std::string, std::string>> linhas{
        {"Clique no chip", "Abrir o painel do valor: -, + e deslizante"},
        {"Clique no valor", "Digitar o número (ponto ou vírgula)"},
        {"F  ou  1 / 2 / 3", "Menu de funções / reta, quadrática ou seno"},
        {"Tab / Enter", "Percorrer os valores / sair da edição"},
        {"T", "Painéis de altura A e B (terceira fase)"},
        {"Setas", "Esquerda/direita: mira; cima/baixo: valor aberto"},
        {"Espaço", "Chutar (fecha o painel aberto)"},
        {"R", "Próxima tentativa, próxima fase ou reinício"},
        {"V", "Vista: cobrador, 3D, de cima e de lado"},
        {"H / D", "Rastro real (azul) / volumes e diagnóstico"},
        {"M", "Liga e desliga o som (também na tela inicial)"},
        {"Esc", "Fechar ficha ou painel; sem nada aberto, sair"},
    };
    return linhas;
}

void desenharTelaInicial(const DisposicaoTelaInicial& l, bool comoJogarAberto, bool carregando, bool somDisponivel, bool somMudo) {
    preencher({0, 0, l.largura, l.altura}, {0, 0, 0}, .55);

    auto p = l.painelTitulo();
    desenharPainelArredondado(p, grafite, 26, false, true);
    contornarPainelArredondado(p, bordaGrafite, 26, false, true, 1.5f, false);
    const double altura = 64;
    const double intervalo = 26;
    double largura1 = larguraTraco("KICK", altura, 1.0, 3) + larguraTraco("FUNCTION", altura, 1.0, 3);
    double condensacao = std::min(.9, (500 - intervalo) / largura1);
    double wKick = larguraTraco("KICK", altura, condensacao, 3), wFunction = larguraTraco("FUNCTION", altura, condensacao, 3);
    double x = l.centro() - (wKick + intervalo + wFunction) / 2;
    definirCor({.965f, .973f, .961f}); escreverTraco(x, 102, "KICK", altura, condensacao, 8, 3);
    definirCor(lima); escreverTraco(x + wKick + intervalo, 102, "FUNCTION", altura, condensacao, 8, 3);
    const std::string subtitulo = "f(x) · COBRANÇA DE FALTAS";
    definirCor(textoSubtitulo);
    escreverEspacado(l.centro() - larguraEspacada(subtitulo, 21, 2.6) / 2, 140, subtitulo, 21, true, 2.6);

    desenharPlacar(l.placarFases(), l.numeroFases(), true, "FASES", "5");
    desenharPlacar(l.placarTentativas(), l.numeroTentativas(), false, "TENTATIVAS", "3");
    desenharCampoMiniatura(l.campo());

    if (carregando) {
        desenharPainelArredondado(l.jogar(), grafiteClaro, 8);
        contornarPainelArredondado(l.jogar(), bordaBotao, 8, true, true, 1.5f);
        definirCor(cinzaRotulo); textoCentralizado(l.jogar(), "Carregando...", 20, true);
    } else desenharBotaoTitulo(l.jogar(), "JOGAR", true);
    desenharBotaoTitulo(l.comoJogar(), "COMO JOGAR", false);
    desenharBotaoTitulo(l.sair(), "SAIR", false);

    auto enter = l.teclaEnter(), esc = l.teclaEsc();
    desenharTecla(enter, "ENTER"); desenharTecla(esc, "ESC");
    definirCor(cinzaRotulo);
    escreverTexto(enter.x + enter.largura + 10, enter.y + 20, "para começar", 15);
    escreverTexto(esc.x + esc.largura + 10, esc.y + 20, "para sair", 15);
    desenharIndicadorSom(l.som(), somDisponivel, somMudo);

    if (comoJogarAberto) desenharComoJogar(l);
}

} // namespace falta::tela
