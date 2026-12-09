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
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

namespace falta::tela {
namespace {
constexpr Cor textoTecla{.788f, .820f, .839f}, trilho{.227f, .267f, .294f};

std::string formatarNumero(double valor, int precisao = 2) {
    std::ostringstream saida; saida << std::fixed << std::setprecision(precisao) << valor;
    auto resultado = saida.str(); std::replace(resultado.begin(), resultado.end(), '.', ','); return resultado;
}
// Duas casas sem o zero final: 2,80 -> 2,8; 0,75 -> 0,75; -6,00 -> -6,0.
std::string formatarCompacto(double valor) {
    auto texto = formatarNumero(valor, 2);
    if (texto.back() == '0') texto.pop_back();
    return texto;
}
std::string formatarMira(double graus) {
    auto texto = formatarNumero(graus, 1);
    if (texto == "-0,0") texto = "0,0";
    return (graus >= .05 ? "+" : "") + texto + "°";
}
std::string nomeCurva(TipoCurva curva) {
    return curva == TipoCurva::Reta ? "Reta" : curva == TipoCurva::Quadratica ? "Quadrática" : "Seno";
}
std::string nomeResultado(ResultadoCobranca tipoResultado) {
    switch (tipoResultado) {
    case ResultadoCobranca::Gol: return "Gol";
    case ResultadoCobranca::Adversario: return "Na barreira";
    case ResultadoCobranca::Trave: return "Na trave";
    case ResultadoCobranca::Chao: return "No chão";
    case ResultadoCobranca::Fora: return "Para fora";
    case ResultadoCobranca::Defesa: return "Defesa do goleiro";
    default: return "Em voo";
    }
}
std::string nomeFase(const DefinicaoFase& fase) {
    if (fase.id == "frontal") return "Cobrança frontal";
    if (fase.id == "cobranca-angulo") return "Cobrança ao ângulo";
    return fase.titulo;
}
std::string rotuloProximaAcao(EstadoPartida estado) {
    if (estado == EstadoPartida::Derrota) return "Reiniciar campanha [R]";
    if (estado == EstadoPartida::Vitoria) return "Jogar novamente [R]";
    if (estado == EstadoPartida::FaseConcluida) return "Próxima fase [R]";
    return "Próxima tentativa [R]";
}
std::string rotuloChip(int campo, TipoCurva curva) {
    switch (campo) {
    case menuFuncao: return "FUNÇÃO";
    case 0: return curva == TipoCurva::Quadratica ? "CURVA a" : "AMPLITUDE";
    case 1: return "FREQUÊNCIA";
    case 2: return "ALTURA A";
    case 3: return "ALTURA B";
    default: return "MIRA";
    }
}
std::string tituloMenu(int campo, TipoCurva curva) {
    switch (campo) {
    case 0: return curva == TipoCurva::Quadratica ? "CURVA LATERAL a" : "AMPLITUDE A";
    case 1: return "FREQUÊNCIA f";
    case 2: return "CURVA VERTICAL A";
    case 3: return "SUBIDA INICIAL B";
    default: return "MIRA HORIZONTAL";
    }
}
std::string dicaMenu(int campo, TipoCurva curva) {
    switch (campo) {
    case 0: return curva == TipoCurva::Quadratica ? "O sinal muda o lado da curva." : "Tamanho dos desvios para os lados.";
    case 1: return "Quantidade de movimentos de ida e volta.";
    case 2: return "Mais negativo acentua a curva para baixo.";
    case 3: return "Maior valor aumenta a inclinação inicial.";
    default: return "Negativo: esquerda. Positivo: direita.";
    }
}
double valorCampo(int campo, const ParametrosCobranca& p) {
    const std::array<double, 5> valores{p.parametroLateral, p.frequencia, p.alturaA, p.alturaB, p.miraGraus};
    return valores[static_cast<std::size_t>(std::clamp(campo, 0, 4))];
}
std::string textoValor(int campo, const ParametrosCobranca& p) {
    return campo == 4 ? formatarMira(p.miraGraus) : formatarCompacto(valorCampo(campo, p));
}
std::string maiusculas(std::string texto) {
    for (auto& c : texto) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return texto;
}
const std::string& entradaCampo(const EstadoPainel& s, int campo) {
    return s.entrada[static_cast<std::size_t>(std::clamp(campo, 0, 4))];
}
bool campoComErro(int campo, const EstadoPainel& s) {
    return campo >= 0 && !s.entradaValida && (s.campoInvalido == campo || s.campoInvalido < 0);
}

// Painel grafite translucido com borda, usado por placar, chips, botoes e cartoes.
void desenharCaixa(Retangulo r, double raio = 8, double opacidade = .94, Cor cor = grafite) {
    desenharPainelArredondado(r, cor, raio, true, true, opacidade);
    contornarPainelArredondado(r, bordaGrafite, raio, true, true, 1.2f);
}
// Texto com um trecho final destacado em lima, como "Vista do cobrador [V]".
void textoComTecla(Retangulo r, const std::string& rotulo, const std::string& tecla, double tamanho) {
    double w1 = larguraTexto(rotulo + " ", tamanho), w2 = larguraTexto(tecla, tamanho);
    double x = r.x + (r.largura - w1 - w2) / 2, y = r.y + r.altura / 2 + tamanho * .34;
    definirCor(texto); escreverTexto(x, y, rotulo + " ", tamanho, true);
    definirCor(lima); escreverTexto(x + w1, y, tecla, tamanho, true);
}
void desenharBotaoTopo(Retangulo r, const std::string& rotulo, const std::string& tecla, bool habilitado = true) {
    desenharCaixa(r);
    if (!habilitado) { definirCor(textoSecundario); textoCentralizado(r, rotulo, 14, true); return; }
    if (tecla.empty()) { definirCor(texto); textoCentralizado(r, rotulo, 14, true); return; }
    textoComTecla(r, rotulo, tecla, 14);
}

void desenharFaixaGol(const DisposicaoInterface& l, const FaixaGol& faixaGol) {
    auto a = l.areaCampo();
    // Faixa no terco superior e fundo pouco escurecido: a comemoracao aparece no centro.
    preencher(a, fundo, .12);
    double p = faixaGol.progresso(), entradaFaixa = std::clamp(p / .10, 0.0, 1.0);
    double saidaFaixa = std::clamp((p - .86) / .14, 0.0, 1.0);
    double deslocamento = -l.largura * std::pow(1 - entradaFaixa, 3) + l.largura * saidaFaixa * saidaFaixa * saidaFaixa;
    double w = std::min(920.0, l.largura - 48);
    Retangulo faixa{(l.largura - w) / 2 + deslocamento, a.y + std::max(70.0, a.altura * .24 - 76), w, 152};
    desenharSuperficie(faixa, fundo, 5);
    preencher({faixa.x, faixa.y, faixa.largura, 3}, verdeLima);
    preencher({faixa.x, faixa.y + faixa.altura - 3, faixa.largura, 3}, verdeLima);
    const std::string gol = "GOOOOOOOL!!!";
    // Letras vetoriais grandes: mantem nitidez no impacto e em redimensionamentos.
    double tamanho = 64 * (1 + .09 * std::sin(std::min(p / .16, 1.0) * pi));
    double extensaoTexto = glutStrokeLength(GLUT_STROKE_ROMAN, reinterpret_cast<const unsigned char*>(gol.c_str())) * tamanho / 100;
    definirCor(verdeLima); glLineWidth(static_cast<float>(5.0 * l.escala));
    glPushMatrix(); glTranslated(faixa.x + (faixa.largura - extensaoTexto) / 2, faixa.y + 96, 0);
    glScaled(tamanho / 100, -tamanho / 100, 1);
    for (unsigned char c : gol) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix(); glLineWidth(1);
    definirCor(texto); textoCentralizado({faixa.x, faixa.y + 112, faixa.largura, 26}, "BOA COBRANÇA!", 15, true);
}

void desenharHistorico(const DisposicaoInterface& l, const Partida& partida, const EstadoPainel& s) {
    const auto& f = partida.cobranca(); const auto& ultimo = partida.ultimaCobranca();
    const bool emAndamento = f.emVoo(), registrado = emAndamento || ultimo.has_value();
    if (s.historicoAberto) desenharBotaoTopo(l.historico(), "Fechar ficha", "[Esc]");
    else desenharBotaoTopo(l.historico(), "Última tentativa", "", registrado);
    if (!s.historicoAberto) return;
    auto r = l.cartaoHistorico(); desenharCaixa(r, 10, .97);
    definirCor(texto); escreverTexto(r.x + 16, r.y + 28, emAndamento ? "Cobrança em andamento" : "Última tentativa", 19, true);
    if (!registrado) { definirCor(textoSecundario); escreverTexto(r.x + 16, r.y + 63, "Nenhuma cobrança nesta fase.", 14); return; }
    const auto& p = emAndamento ? f.parametros() : ultimo->parametros;
    int tentativa = emAndamento ? partida.tentativasUsadas() : ultimo->tentativa;
    double tempo = emAndamento ? f.instanteLancamento() : ultimo->instanteLancamento;
    definirCor(azul); escreverTexto(r.x + 16, r.y + 53, "Tentativa " + std::to_string(tentativa) + " · " + nomeResultado(emAndamento ? ResultadoCobranca::Nenhum : ultimo->resultado.tipoResultado), 14);
    std::vector<std::pair<std::string, std::string>> celulas{{"Função", nomeCurva(p.curva)}, {"Mira", formatarNumero(p.miraGraus, 1) + " graus"}};
    if (p.curva != TipoCurva::Reta) celulas.push_back({p.curva == TipoCurva::Seno ? "Amplitude" : "Curvatura lateral", formatarNumero(p.parametroLateral)});
    if (p.curva == TipoCurva::Seno) celulas.push_back({"Frequência", formatarNumero(p.frequencia)});
    if (partida.fase().cenario.mundo.alturaAjustavel) {
        celulas.push_back({"Curva vertical · A", formatarNumero(p.alturaA)});
        celulas.push_back({"Subida inicial · B", formatarNumero(p.alturaB)});
    }
    if (!partida.fase().cenario.adversariosMoveis.empty()) celulas.push_back({"Instante no ciclo", formatarNumero(std::fmod(tempo, 4.0)) + " s"});
    for (std::size_t i = 0; i < celulas.size(); ++i) {
        double x = r.x + 16 + (i % 2) * 148, y = r.y + 79 + (i / 2) * 34;
        definirCor(textoSecundario); escreverTexto(x, y, celulas[i].first, 12);
        definirCor(texto); escreverTexto(x, y + 17, celulas[i].second, 15, true);
    }
    desenharControle(l.rastroHistorico(), s.mostrarRastro ? "Ocultar trajetória passada [H]" : "Mostrar trajetória passada [H]", false);
}

// Mini-placar: marca, numero e nome da fase e um tracinho por tentativa restante.
void desenharPlacar(const DisposicaoInterface& l, const Partida& partida) {
    const auto& fase = partida.fase();
    auto r = l.placar(), m = l.marcaPlacar();
    desenharPainelArredondado(r, grafite, 8, true, true, .94);
    desenharPainelArredondado(m, grafiteEscuro, 8);
    preencher({m.x + m.largura - 8, m.y, 8, m.altura}, grafiteEscuro);
    contornarPainelArredondado(r, bordaGrafite, 8, true, true, 1.2f);
    double wKick = larguraEspacada("KICK", 17, .6), wFunction = larguraEspacada("FUNCTION", 17, .6);
    double x = m.x + (m.largura - wKick - 6 - wFunction) / 2, base = m.y + m.altura / 2 + 6;
    definirCor(texto); escreverEspacado(x, base, "KICK", 17, true, .6);
    definirCor(lima); escreverEspacado(x + wKick + 6, base, "FUNCTION", 17, true, .6);
    std::string indice = (partida.indiceFase() + 1 < 10 ? "0" : "") + std::to_string(partida.indiceFase() + 1);
    double xInfo = m.x + m.largura + 14;
    definirCor(cinzaRotulo); escreverEspacado(xInfo, r.y + 20, "FASE " + indice + " / " + std::to_string(partida.quantidadeFases()), 11, true, 1.4);
    const double larguraTracos = fase.tentativas * 23.0;
    const std::string nome = nomeFase(fase);
    double disponivel = r.x + r.largura - 14 - larguraTracos - 10 - xInfo;
    double tamanho = std::min(17.0, disponivel / std::max(1.0, larguraTexto(nome, 1)));
    definirCor(texto); escreverTexto(xInfo, r.y + 43, nome, tamanho, true);
    for (int i = 0; i < fase.tentativas; ++i)
        desenharSuperficie({r.x + r.largura - 14 - (fase.tentativas - i) * 23.0 + 5, r.y + 30, 18, 5},
                           i < partida.tentativasUsadas() ? bordaGrafite : lima, 2.5);
}

void desenharInformacoes(const DisposicaoInterface& l, const Partida& partida, const EstadoPainel& s) {
    const auto& fase = partida.fase(); const auto& f = partida.cobranca();
    auto r = l.informacoes();
    desenharPainelArredondado(r, grafiteEscuro, 8, true, true, .78);
    std::string previa = fase.previa.fim == fase.previa.inicioDesvanecimento ? "Prévia completa" : "Prévia parcial";
    preencher({r.x + 12, r.y + 14, 14, 2.5}, amarelo); // traco amarelo da previa, como na cena
    definirCor(amarelo); escreverTexto(r.x + 32, r.y + 20, previa, 13, true);
    if (!fase.cenario.adversariosMoveis.empty()) {
        definirCor({.98f, .65f, .28f});
        escreverTexto(r.x + 40 + larguraTexto(previa, 13), r.y + 20,
                      "· Patrulhas: ciclo " + formatarNumero(std::fmod(f.tempoCenario(), 4.0), 1) + " / 4 s", 13, true);
    }
    definirCor(textoSecundario); escreverTexto(r.x + 12, r.y + 40, "Dica: " + fase.dica, 13);
    if (s.diagnostico) {
        auto d = l.diagnostico();
        desenharPainelArredondado(d, grafiteEscuro, 8, true, true, .85);
        definirCor(azul); escreverTexto(d.x + 12, d.y + 24, std::string("IA: ") + textoEstadoGoleiro(f.goleiro().estado()), 15);
        definirCor(textoSecundario); escreverTexto(d.x + 12, d.y + 47, "X " + formatarNumero(f.goleiro().x()) + " · alvo " + formatarNumero(f.goleiro().alvo()), 14);
        escreverTexto(d.x + 12, d.y + 70, "Salto " + formatarNumero(f.goleiro().elevacao()) + " m · D: ocultar", 14);
    }
}

bool editavel(const Partida& partida, const EstadoPainel& s) { return partida.podeEditar() && !s.corridaChute; }

void desenharChips(const DisposicaoInterface& l, const Partida& partida, const ParametrosCobranca& p, const EstadoPainel& s) {
    const auto chips = chipsVisiveis(p.curva, partida.fase().cenario.mundo.alturaAjustavel);
    const int n = static_cast<int>(chips.size());
    auto barra = l.barraChips(n);
    desenharPainelArredondado(barra, grafiteEscuro, 10, true, true, .88);
    contornarPainelArredondado(barra, bordaGrafite, 10, true, true, 1.2f);
    for (int k = 0; k < n; ++k) {
        const int campo = chips[k]; auto c = l.chip(k, n);
        const bool aberto = s.menuAberto == campo && editavel(partida, s), erro = campoComErro(campo, s);
        desenharPainelArredondado(c, aberto ? lima : grafiteClaro, 7);
        contornarPainelArredondado(c, erro ? vermelho : aberto ? lima : bordaGrafite, 7, true, true, erro ? 1.6f : 1.0f);
        Cor corRotulo = aberto ? Cor{.18f, .25f, .08f} : cinzaRotulo, corValor = aberto ? textoSobreLima : texto;
        definirCor(corRotulo); escreverEspacado(c.x + 12, c.y + 18, rotuloChip(campo, p.curva), 10, true, 1.2);
        std::string valor = campo == menuFuncao ? nomeCurva(p.curva) :
            (s.foco == campo || erro) ? entradaCampo(s, campo) : textoValor(campo, p);
        double tamanho = std::min(17.0, (c.largura - 36) / std::max(1.0, larguraTexto(valor, 1)));
        definirCor(erro && !aberto ? vermelho : corValor); escreverTexto(c.x + 12, c.y + 40, valor, tamanho, true);
        desenharSetaBaixo(c.x + 12 + larguraTexto(valor, tamanho) + 11, c.y + 35, 4, corValor, aberto);
    }
    if (!editavel(partida, s)) desenharPainelArredondado(barra, grafiteEscuro, 10, true, true, .45);
}

void desenharDeslizante(Retangulo t, double proporcao) {
    proporcao = std::clamp(proporcao, 0.0, 1.0);
    desenharSuperficie({t.x, t.y + 10, t.largura, 4}, trilho, 2);
    if (proporcao > 0) desenharSuperficie({t.x, t.y + 10, t.largura * proporcao, 4}, lima, 2);
    desenharSuperficie({t.x + t.largura * proporcao - 8, t.y + 4, 16, 16}, {.97f, .98f, .97f}, 8);
}

void desenharMenu(const DisposicaoInterface& l, const Partida& partida, const ParametrosCobranca& p, const EstadoPainel& s) {
    if (s.menuAberto == semMenu || !editavel(partida, s)) return;
    const auto chips = chipsVisiveis(p.curva, partida.fase().cenario.mundo.alturaAjustavel);
    auto encontrado = std::find(chips.begin(), chips.end(), s.menuAberto);
    if (encontrado == chips.end()) return;
    const int campo = s.menuAberto, n = static_cast<int>(chips.size());
    auto m = l.menu(static_cast<int>(encontrado - chips.begin()), n, campo == menuFuncao);
    desenharCaixa(m, 10, .97);
    if (campo == menuFuncao) {
        definirCor(cinzaRotulo); escreverEspacado(m.x + 16, m.y + 28, "FUNÇÃO LATERAL", 11, true, 1.4);
        definirCor(textoSecundario); escreverTexto(m.x + m.largura - 16 - larguraTexto("teclas 1 / 2 / 3", 12), m.y + 28, "teclas 1 / 2 / 3", 12);
        for (int i = 0; i < 3; ++i) {
            auto b = l.funcaoMenu(m, i); bool escolhida = p.curva == static_cast<TipoCurva>(i);
            desenharPainelArredondado(b, escolhida ? lima : grafiteClaro, 7);
            contornarPainelArredondado(b, escolhida ? lima : bordaGrafite, 7);
            definirCor(escolhida ? textoSobreLima : texto); textoCentralizado(b, nomeCurva(static_cast<TipoCurva>(i)), 15, true);
        }
        definirCor(textoSecundario); escreverTexto(m.x + 16, m.y + 110, "X(u) = x0 + D·u·tg(mira) + L(u)", 13);
        const std::string formula = p.curva == TipoCurva::Reta ? "L(u) = 0" :
            p.curva == TipoCurva::Quadratica ? "L(u) = a·u²" : "L(u) = A·sen(2·pi·f·u)";
        definirCor(lima); escreverTexto(m.x + 16, m.y + 134, formula, 16, true);
        definirCor(textoSecundario); escreverTexto(m.x + 16, m.y + 154, "u vai de 0 (bola) a 1 (linha do gol).", 12);
        return;
    }
    const auto faixa = faixaCampo(campo, p.curva);
    definirCor(cinzaRotulo); escreverEspacado(m.x + 16, m.y + 38, tituloMenu(campo, p.curva), 11, true, 1.4);
    auto v = l.valorMenu(m);
    const bool focado = s.foco == campo, erro = campoComErro(campo, s);
    const std::string& digitado = entradaCampo(s, campo);
    if (focado) {
        desenharPainelArredondado(v, fundo, 6);
        contornarPainelArredondado(v, erro ? vermelho : lima, 6, true, true, 1.5f);
        if (s.selecionarTudo) preencher({v.x + 6, v.y + 8, v.largura - 12, v.altura - 16}, superficieElevada);
        double tamanho = std::min(24.0, (v.largura - 20) / std::max(1.0, larguraTexto(digitado, 1)));
        double x = v.x + v.largura - 10 - larguraTexto(digitado, tamanho);
        definirCor(erro ? vermelho : lima); escreverTexto(x, v.y + 29, digitado, tamanho, true);
        if (!s.selecionarTudo) preencher({v.x + v.largura - 8, v.y + 9, 1.4, 22}, lima);
    } else {
        std::string valor = erro ? digitado : textoValor(campo, p);
        double tamanho = std::min(26.0, (v.largura - 10) / std::max(1.0, larguraTexto(valor, 1)));
        definirCor(erro ? vermelho : lima); escreverTexto(v.x + v.largura - larguraTexto(valor, tamanho), v.y + 31, valor, tamanho, true);
    }
    for (auto [b, sinal] : {std::pair<Retangulo, const char*>{l.menosMenu(m), "-"}, {l.maisMenu(m), "+"}}) {
        desenharPainelArredondado(b, grafiteClaro, 7);
        contornarPainelArredondado(b, bordaGrafite, 7);
        definirCor(texto); textoCentralizado(b, sinal, 22, true);
    }
    desenharDeslizante(l.trilhoMenu(m), (valorCampo(campo, p) - faixa.inferior) / (faixa.superior - faixa.inferior));
    definirCor(textoSecundario); escreverTexto(m.x + 16, m.y + 128, dicaMenu(campo, p.curva), 13);
}

// Circulo de mira em volta da bola: anel branco, arco lima que gira com a mira e o angulo.
void desenharAnelMira(const ParametrosCobranca& p, const EstadoPainel& s) {
    if (!s.bolaVisivel) return;
    const double raio = std::clamp(s.raioBola * 2.3, 26.0, 46.0), cx = s.bolaX, cy = s.bolaY;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glEnable(GL_LINE_SMOOTH);
    glColor4f(.97f, .98f, .97f, .95f); glLineWidth(2.6f * static_cast<float>(raio > 30 ? 1.0 : .8));
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 64; ++i) glVertex2d(cx + raio * std::cos(2 * pi * i / 64), cy + raio * std::sin(2 * pi * i / 64));
    glEnd();
    definirCor(lima); glLineWidth(4.5f);
    const double inicio = 95 - 3 * p.miraGraus, fim = 165 - 3 * p.miraGraus, r = raio - 6;
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 24; ++i) {
        double a = (inicio + (fim - inicio) * i / 24) * pi / 180;
        glVertex2d(cx + r * std::cos(a), cy - r * std::sin(a));
    }
    glEnd();
    glDisable(GL_LINE_SMOOTH); glDisable(GL_BLEND); glLineWidth(1);
    const std::string angulo = formatarMira(p.miraGraus);
    double w = larguraTexto(angulo, 16) + 16;
    Retangulo rotulo{cx + raio * .62, cy - raio * 1.12 - 14, w, 28};
    desenharPainelArredondado(rotulo, grafiteEscuro, 6, true, true, .92);
    definirCor(texto); textoCentralizado(rotulo, angulo, 16, true);
}

std::string resumoFuncao(const ParametrosCobranca& p) {
    if (p.curva == TipoCurva::Reta) return "RETA";
    if (p.curva == TipoCurva::Quadratica) return "QUADRÁTICA · a " + formatarCompacto(p.parametroLateral);
    return "SENO · A " + formatarCompacto(p.parametroLateral);
}

void desenharBarraTeclas(const DisposicaoInterface& l, bool chuteLiberado) {
    auto b = l.barraTeclas();
    desenharPainelArredondado(b, grafiteEscuro, 8, true, true, .9);
    contornarPainelArredondado(b, bordaGrafite, 8, true, true, 1.0f);
    const std::array<std::pair<const char*, const char*>, 4> itens{{{"<>", "Mira"}, {"F", "Funções"}, {"V", "Câmera"}, {"R", "Reiniciar"}}};
    double x = b.x + 12;
    for (auto [tecla, acao] : itens) {
        double w = std::string(tecla) == "<>" ? 44 : 22;
        desenharTecla({x, b.y + 3, w, 22}, tecla);
        definirCor(textoTecla); escreverTexto(x + w + 6, b.y + 19, acao, 13);
        x += w + 6 + larguraTexto(acao, 13) + 14;
    }
    auto c = l.botaoCobrar();
    Retangulo tecla{c.x + 4, b.y + 3, 70, 22};
    if (chuteLiberado) desenharTecla(tecla, "ESPAÇO", true);
    else { desenharTecla(tecla, "ESPAÇO"); }
    definirCor(chuteLiberado ? lima : textoSecundario); escreverTexto(tecla.x + tecla.largura + 7, b.y + 19, "Chutar", 13, true);
}

void desenharCartaoTentativa(const DisposicaoInterface& l, const Partida& partida, const FaixaGol& comemoracao) {
    if (partida.estado() != EstadoPartida::TentativaEncerrada) return;
    auto c = l.cartaoTentativa();
    desenharCaixa(c, 10, .96);
    definirCor(vermelho); escreverTexto(c.x + 16, c.y + 28, maiusculas(nomeResultado(partida.cobranca().resultado().tipoResultado)), 18, true);
    const std::string restantes = std::to_string(partida.tentativasRestantes()) +
        (partida.tentativasRestantes() == 1 ? " tentativa restante" : " tentativas restantes");
    definirCor(textoSecundario); escreverTexto(c.x + c.largura - 16 - larguraTexto(restantes, 13), c.y + 28, restantes, 13);
    escreverTexto(c.x + 16, c.y + 47, "Ajuste a função e tente de novo; o rastro azul mostra o chute.", 13);
    const bool liberado = comemoracao.podeContinuar(partida);
    desenharControle(l.botaoContinuar(), liberado ? "Próxima tentativa [R]" : "Aguarde o goleiro voltar à posição", true, liberado);
}

void desenharAviso(const DisposicaoInterface& l, const Partida& partida, const ParametrosCobranca& p, const EstadoPainel& s) {
    std::string mensagem; Cor cor = amarelo;
    if (!s.entradaValida) { mensagem = "Entrada incompleta ou fora da faixa. Última prévia mantida; chute bloqueado."; cor = vermelho; }
    else if (editavel(partida, s) && !partida.cobranca().goleiro().pronto()) mensagem = "Aguarde o goleiro voltar à posição.";
    if (mensagem.empty()) return;
    double y = 92;
    if (s.menuAberto != semMenu && editavel(partida, s)) {
        const auto chips = chipsVisiveis(p.curva, partida.fase().cenario.mundo.alturaAjustavel);
        auto encontrado = std::find(chips.begin(), chips.end(), s.menuAberto);
        if (encontrado != chips.end())
            y = l.menu(static_cast<int>(encontrado - chips.begin()), static_cast<int>(chips.size()), s.menuAberto == menuFuncao).y +
                (s.menuAberto == menuFuncao ? 166 : 144) + 10;
    }
    double w = larguraTexto(mensagem, 14) + 28;
    Retangulo r{l.largura / 2 - w / 2, y, w, 30};
    desenharPainelArredondado(r, grafiteEscuro, 7, true, true, .92);
    contornarPainelArredondado(r, cor, 7);
    definirCor(cor); textoCentralizado(r, mensagem, 14, true);
}
}

void desenharPainel(const DisposicaoInterface& l, const Partida& partida, const ParametrosCobranca& p, const EstadoPainel& s, const FaixaGol& comemoracao) {
    const auto& fase = partida.fase();
    desenharPlacar(l, partida);
    desenharInformacoes(l, partida, s);
    desenharChips(l, partida, p, s);
    const char* vista = s.camera == 0 ? "Vista 3D" : s.camera == 1 ? "Vista de cima" : s.camera == 2 ? "Vista de lado" : "Vista do cobrador";
    desenharBotaoTopo(l.camera(), vista, "[V]");
    desenharBotaoTopo(l.rastro(), "Rastro", "[H]");
    if (!s.mostrarRastro) { definirCor(textoSecundario); preencher({l.rastro().x + 18, l.rastro().y + l.rastro().altura / 2, l.rastro().largura - 36, 1.5}, textoSecundario); }
    else preencher({l.rastro().x + 8, l.rastro().y + 12, 3, l.rastro().altura - 24}, azul);

    if (editavel(partida, s)) {
        desenharAnelMira(p, s);
        definirCor(texto);
        const std::string resumo = resumoFuncao(p);
        escreverEspacado(l.largura / 2 - larguraEspacada(resumo, 12, 1.5) / 2, l.altura - 52, resumo, 12, true, 1.5);
    }
    desenharBarraTeclas(l, editavel(partida, s) ? s.entradaValida && partida.podeCobrar() : comemoracao.podeContinuar(partida));
    desenharIndicadorSom(l.som(), s.somDisponivel, s.somMudo);
    desenharCartaoTentativa(l, partida, comemoracao);
    desenharAviso(l, partida, p, s);
    desenharMenu(l, partida, p, s);
    desenharHistorico(l, partida, s);
    if (comemoracao.ativa()) { desenharFaixaGol(l, comemoracao); return; }
    if (partida.estado() == EstadoPartida::Vitoria || partida.estado() == EstadoPartida::Derrota || partida.estado() == EstadoPartida::FaseConcluida) {
        auto cartao = l.cartaoResultado(); preencher(l.areaCampo(), fundo, .23); desenharCaixa(cartao, 10, 1.0, fundo);
        bool perdeu = partida.estado() == EstadoPartida::Derrota;
        definirCor(perdeu ? vermelho : verdeLima);
        escreverTexto(cartao.x + 24, cartao.y + 41, perdeu ? "FIM DAS TENTATIVAS" : partida.estado() == EstadoPartida::Vitoria ? "CAMPANHA CONCLUÍDA!" : "FASE CONCLUÍDA!", 25, true);
        definirCor(texto); escreverTexto(cartao.x + 24, cartao.y + 78, perdeu ? "Você usou as três tentativas." : "Gol na tentativa " + std::to_string(partida.tentativasUsadas()) + " de " + std::to_string(fase.tentativas) + ".", 18);
        definirCor(textoSecundario); escreverTexto(cartao.x + 24, cartao.y + 108, partida.estado() == EstadoPartida::FaseConcluida ? "Seu próximo desafio está pronto." : "Jogar novamente começa pela primeira fase.", 15);
        escreverTexto(cartao.x + 24, cartao.y + 132, comemoracao.podeContinuar(partida) ? "Continue pelo botão ou pela tecla R." : "Aguarde o goleiro retornar à posição.", 14);
        desenharControle(l.botaoResultado(), rotuloProximaAcao(partida.estado()), true, comemoracao.podeContinuar(partida));
    }
}
} // namespace falta::tela
