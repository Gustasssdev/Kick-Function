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

#include "audio.hpp"
#include "encenacao.hpp"
#include "game_models.hpp"
#include "partida.hpp"
#include "apresentacao.hpp"
#include "desenho_interface.hpp"
#include "tela_inicial.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {
using namespace falta;
using Retangulo = tela::Retangulo;
Partida partida;
ParametrosCobranca parametros = partida.fase().parametrosIniciais;
const Cobranca& cobranca = partida.cobranca();
const Cenario& cenarioAtual() { return partida.fase().cenario; }
bool alturaAjustavel() { return cenarioAtual().mundo.alturaAjustavel; }
std::array<std::string, 5> entrada{"2.8", "0.75", "-4", "4.8", "0.0"};
bool entradaValida = true, selecionarTudo = false, mostrarVolumes = false;
bool mostrarRastro = true;
bool historicoAberto = false;
// Painel aberto por um chip da barra superior: tela::semMenu, tela::menuFuncao ou indice do campo.
int menuAberto = tela::semMenu;
int campoArrastado = -1, campoInvalido = -1;
tela::FaixaGol faixaGol;
// O jogo abre na tela inicial; a campanha comeca por ENTER ou pelo botao JOGAR.
enum class TelaJogo { Inicial, Jogo };
TelaJogo telaAtual = TelaJogo::Inicial;
bool comoJogarAberto = false;
int etapaTelaInicialTeste = 0;
bool testeGraficoConcluido = false;
// Os modelos carregam depois do primeiro quadro, com "Carregando..." no lugar do JOGAR.
bool modelosProntos = false, telaCarregandoExibida = false;
int foco = -1, camera = 0, largura = 1280, altura = 820;
double escalaInterface = 1.0;
GLuint grama = 0;
Evento fimPrevia;
std::vector<Vetor3> pontosPrevia;
bool testeGrafico = false;
int quadroTesteGrafico = 0, codigoSaidaTesteGrafico = 0;
int etapaTesteGrafico = 0;
bool goleiroCapturadoNoTeste = false;
// Corrida do chute no teste: verificacoes que dependem da bola ter saido rodam
// no contato (quadro 31), sem mudar suas condicoes.
std::function<void()> verificacaoNoContato;
bool corridaVerificadaNoTeste = false;
int corridasVerificadasNoTeste = 0;
bool goleiroLateralNoTeste = false, goleiroEspelhadoNoTeste = false;
bool cameraVoltouNoTeste = false, deitadoNoTeste = false;
bool saltoCapturadoNoTeste = false;
int faseFaixaCapturada = -1, quantidadeFaixasCapturadas = 0;
auto instanteAnterior = std::chrono::steady_clock::now();
// Relogio dos modelos do Blender (respiracao, corrida das patrulhas, torcida).
double relogioAnimacao = 0.0;
// Animacao do chute: a corrida comeca no Espaco e a bola so sai no quadro 31.
cena::CorridaChute corrida;
// Animacao do goleiro: so le noAr()/velocidade() da IA, nada decide.
cena::AnimadorGoleiro animadorGoleiro;
// Comemoracao do gol (e derrota): animacao do cobrador depois do chute, com
// camera automatica que segue o quadril; a camera escolhida volta no fim.
cena::Encenacao encenacao;
constexpr int cameraEncenacao = 4;
Vetor3 olhoEncenacao{}, alvoEncenacao{};
bool cameraEncenacaoPronta = false;
int cameraDesenhada = 0;
std::mt19937 sorteador{std::random_device{}()};
int sorteiosComemoracao = 0, sorteiosDerrota = 0;
// Sons: hino, torcida de fundo, chute, vinheta do gol e vaia (assets/sons).
std::string somHino, somTorcida, somChute, somVinheta, somVaia;
// Vista do cobrador (camera 3): atras do jogador parado, acompanha a corrida
// ate o contato e depois segue a bola em voo, com suavizacao.
constexpr int quantidadeCameras = 4;
Vetor3 olhoPerseguicao{}, alvoPerseguicao{};
bool perseguicaoPronta = false;

// Origem do cobrador parado (o modelo gira 180 graus para olhar o gol).
Vetor3 posicaoCobrador() {
    const auto p = cena::posicaoCobradorParado(cenarioAtual().mundo.xInicial, cenarioAtual().mundo.distancia);
    return {p.x, 0.0, p.z};
}

// Sorteio em [0; 1). No teste grafico a sequencia e fixa e cobre as cinco
// comemoracoes, uma por gol da campanha.
double sortearComemoracaoU() {
    if (testeGrafico) return std::array<double, 5>{0.20, 0.47, 0.62, 0.77, 0.92}[sorteiosComemoracao++ % 5];
    return std::uniform_real_distribution<double>(0.0, 1.0)(sorteador);
}

// Quadril do ultimo quadro do chute, no chao: dali parte a comemoracao.
Vetor3 fimDoChute() {
    const Vetor3 s = posicaoCobrador();
    const auto q = cena::paraMundo(s.x, s.z, 180, models::shooterHip(cena::Animacao::Chute, cena::duracao(cena::Animacao::Chute)));
    return {q.x, 0.0, q.z};
}

void iniciarComemoracao() {
    const Vetor3 p = fimDoChute();
    encenacao.iniciar(cena::sortearComemoracao(sortearComemoracaoU()), p.x, p.z, cena::guinadaComemoracao(p.x));
    cameraEncenacaoPronta = false;
}

// Erro sem gol: agachado/cabisbaixo onde o chute terminou, olhando o gol;
// derrota da campanha: deitado. No teste, alterna agachado e cabisbaixo.
void iniciarDerrota(bool derrotaCampanha) {
    const double u = testeGrafico ? (derrotaCampanha ? 0.0 : (sorteiosDerrota++ % 2 == 0 ? 0.25 : 0.75))
                                  : std::uniform_real_distribution<double>(0.0, 1.0)(sorteador);
    const Vetor3 p = fimDoChute();
    encenacao.iniciar(cena::sortearDerrota(u, derrotaCampanha), p.x, p.z, 180);
    cameraEncenacaoPronta = false;
}

// A camera automatica vale enquanto dura a faixa do gol (o tempo da comemoracao)
// ou enquanto a animacao de derrota toca; depois volta a vista escolhida.
bool cameraEncenacaoAtiva() {
    return encenacao.ativa() && (encenacao.comemoracao() ? faixaGol.ativa() : encenacao.tocando());
}

void atualizarCameraEncenacao(double passo) {
    if (!encenacao.ativa()) { cameraEncenacaoPronta = false; return; }
    if (!encenacao.comemoracao()) { // derrota: camera fixa
        const bool deitado = encenacao.animacao() == cena::Animacao::DerrotaDeitado;
        const auto olho = cena::olhoDerrota(encenacao.origemX(), encenacao.origemZ(), deitado);
        // Queda do quadril no trajeto do deitado: 0,88 m em pe ate 0,13 m no chao.
        const double queda = (0.88 - models::shooterHip(encenacao.animacao(), encenacao.tempo()).y) / 0.75;
        const auto alvo = cena::alvoDerrota(encenacao.origemX(), encenacao.origemZ(), deitado, queda);
        olhoEncenacao = {std::clamp(olho.x, -14.2, 14.2), olho.y, std::clamp(olho.z, -7.0, 31.0)};
        alvoEncenacao = {alvo.x, alvo.y, alvo.z};
        cameraEncenacaoPronta = true;
        return;
    }
    const auto quadril = cena::paraMundo(encenacao.origemX(), encenacao.origemZ(), encenacao.guinada(),
                                         models::shooterHip(encenacao.animacao(), encenacao.tempo()));
    // Suaviza so o quadril; o olho fica a distancia fixa dele, sem ficar para tras.
    const Vetor3 alvoDesejado{quadril.x, quadril.y, quadril.z};
    if (!cameraEncenacaoPronta) alvoEncenacao = alvoDesejado;
    else alvoEncenacao = alvoEncenacao + (alvoDesejado - alvoEncenacao) * std::min(1.0, passo * 8.0);
    cameraEncenacaoPronta = true;
    auto olho = cena::olhoComemoracao({alvoEncenacao.x, alvoEncenacao.y, alvoEncenacao.z}, encenacao.guinada(),
                                      cena::cameraAtrasNaComemoracao(encenacao.animacao()));
    // Nao entra nas arquibancadas laterais (x = +-15) nem atras do gol.
    olhoEncenacao = {std::clamp(olho.x, -14.2, 14.2), olho.y, std::clamp(olho.z, -7.0, 31.0)};
}

// Na camera automatica, adversarios entre o olho e o quadril nao sao desenhados
// (so o desenho; colisoes e regras nao mudam), para nao taparem a encenacao.
bool tapaEncenacao(int cameraAtiva, double x, double z) {
    if (cameraAtiva != cameraEncenacao) return false;
    const double dx = alvoEncenacao.x - olhoEncenacao.x, dz = alvoEncenacao.z - olhoEncenacao.z;
    const double comprimento2 = dx * dx + dz * dz;
    if (comprimento2 < 1e-9) return false;
    if (std::hypot(x - olhoEncenacao.x, z - olhoEncenacao.z) < 2.0) return true; // colado na lente
    const double t = ((x - olhoEncenacao.x) * dx + (z - olhoEncenacao.z) * dz) / comprimento2;
    if (t < -0.15 || t > 0.85) return false;
    const double px = olhoEncenacao.x + dx * t - x, pz = olhoEncenacao.z + dz * t - z;
    return px * px + pz * pz < 0.9 * 0.9;
}

// Animacao e tempo do cobrador no momento.
cena::Animacao animacaoCobrador() { return corrida.ativa() ? cena::Animacao::Chute : cena::Animacao::Parado; }
double tempoCobrador() { return corrida.ativa() ? corrida.tempo() : relogioAnimacao; }

// Quadril do cobrador no chao (trajeto.txt levado ao mundo): a camera o acompanha na corrida.
Vetor3 quadrilCobrador() {
    const Vetor3 s = posicaoCobrador();
    const auto q = cena::paraMundo(s.x, s.z, 180, models::shooterHip(animacaoCobrador(), tempoCobrador()));
    return {q.x, 0.0, q.z};
}

// Direcao horizontal do cobrador para o gol, girada por metade da mira para a
// camera acompanhar o ajuste sem perder o gol de vista.
Vetor3 direcaoChute() {
    Vetor3 s = posicaoCobrador();
    double dx = -s.x, dz = -s.z, comprimento = std::hypot(dx, dz);
    dx /= comprimento; dz /= comprimento;
    double a = parametros.miraGraus * 0.5 * std::acos(-1.0) / 180.0;
    return {dx * std::cos(a) - dz * std::sin(a), 0.0, dx * std::sin(a) + dz * std::cos(a)};
}

void calcularPerseguicaoDesejada(Vetor3& olho, Vetor3& alvo) {
    Vetor3 d = direcaoChute(), esquerda{d.z, 0.0, -d.x};
    // Ate o contato a camera segue o cobrador; depois que a bola sai, segue a bola.
    bool seguindo = cobranca.emVoo() || cobranca.encerrada();
    if (seguindo) {
        Vetor3 bola = calcularPosicao(cobranca.parametros(), cenarioAtual().mundo, cobranca.progresso());
        olho = bola - d * 4.2 + esquerda * 0.3 + Vetor3{0, 1.6 + bola.y * 0.5, 0};
        // Para antes do gol e assiste ao final da jogada.
        olho.z = std::max(olho.z, 5.5);
        alvo = bola + d * 2.5 + Vetor3{0, 0.4, 0};
    } else {
        // Camera atras do cobrador (parado ou correndo para a bola).
        Vetor3 s = quadrilCobrador();
        olho = s - d * 3.4 - esquerda * 0.15 + Vetor3{0, 2.1, 0};
        alvo = s + d * 10.0 + Vetor3{0, 0.8, 0};
    }
}

void atualizarPerseguicao(double passo) {
    Vetor3 olho, alvo;
    calcularPerseguicaoDesejada(olho, alvo);
    if (!perseguicaoPronta || (!corrida.ativa() && !cobranca.emVoo() && !cobranca.encerrada())) {
        olhoPerseguicao = olho; alvoPerseguicao = alvo; perseguicaoPronta = true;
        return;
    }
    double k = std::min(1.0, passo * 4.0);
    olhoPerseguicao = olhoPerseguicao + (olho - olhoPerseguicao) * k;
    alvoPerseguicao = alvoPerseguicao + (alvo - alvoPerseguicao) * k;
}
void tratarTeclado(unsigned char tecla, int, int);
void tratarMouse(int botaoMouse, int estado, int px, int py);
void tratarArraste(int px, int py);
void tratarTeclaEspecial(int tecla, int, int);

tela::DisposicaoInterface disposicao() { return {largura, altura}; }
// Durante a corrida do chute a bola ainda nao saiu, mas nada pode ser editado.
bool edicaoLiberada() { return partida.podeEditar() && !corrida.emCorrida(); }
bool podeContinuar() { return faixaGol.podeContinuar(partida); }

std::string formatarNumero(double valor, int precisao = 2) {
    std::ostringstream saida;
    saida << std::fixed << std::setprecision(precisao) << valor;
    return saida.str();
}

Retangulo botaoCamera() { return disposicao().camera(); }
Retangulo botaoRastro() { return disposicao().rastro(); }
Retangulo botaoCobrar() { return disposicao().botaoCobrar(); }
Retangulo botaoContinuar() { return disposicao().botaoContinuar(); }
Retangulo botaoResultado() { return disposicao().botaoResultado(); }
const Retangulo foraDaTela{-2000, -2000, 0, 0};

std::vector<int> chipsVisiveis() { return tela::chipsVisiveis(parametros.curva, alturaAjustavel()); }
// Campos editaveis na ordem dos chips (Tab percorre nessa ordem).
std::vector<int> camposVisiveis() {
    auto campos = chipsVisiveis();
    campos.erase(std::remove(campos.begin(), campos.end(), tela::menuFuncao), campos.end());
    return campos;
}
int posicaoChip(int menu) {
    const auto chips = chipsVisiveis();
    auto encontrado = std::find(chips.begin(), chips.end(), menu);
    return encontrado == chips.end() ? -1 : static_cast<int>(encontrado - chips.begin());
}
Retangulo chip(int menu) {
    int posicao = posicaoChip(menu);
    return posicao < 0 ? foraDaTela : disposicao().chip(posicao, static_cast<int>(chipsVisiveis().size()));
}
// Painel do menu aberto; os controles de um campo so existem enquanto o seu painel esta aberto.
Retangulo painelMenu() {
    int posicao = posicaoChip(menuAberto);
    if (menuAberto == tela::semMenu || posicao < 0) return foraDaTela;
    return disposicao().menu(posicao, static_cast<int>(chipsVisiveis().size()), menuAberto == tela::menuFuncao);
}
Retangulo campo(int i) { return menuAberto == i ? disposicao().valorMenu(painelMenu()) : foraDaTela; }
Retangulo botaoIncrementar(int i) { return menuAberto == i ? disposicao().maisMenu(painelMenu()) : foraDaTela; }
Retangulo botaoDecrementar(int i) { return menuAberto == i ? disposicao().menosMenu(painelMenu()) : foraDaTela; }
Retangulo deslizante(int i) { return menuAberto == i ? disposicao().trilhoMenu(painelMenu()) : foraDaTela; }
Retangulo botaoFuncao(int i) { return menuAberto == tela::menuFuncao ? disposicao().funcaoMenu(painelMenu(), i) : foraDaTela; }

void fecharMenu() { menuAberto = tela::semMenu; foco = -1; campoArrastado = -1; }
void abrirMenu(int menu) {
    if (!edicaoLiberada() || posicaoChip(menu) < 0) return;
    menuAberto = menu; foco = -1;
}
void alternarMenu(int menu) { if (menuAberto == menu) fecharMenu(); else abrirMenu(menu); }

bool campoHabilitado(int i) {
    if (i == 4) return true;
    if (i >= 2) return alturaAjustavel();
    return parametros.curva != TipoCurva::Reta && (i == 0 || parametros.curva == TipoCurva::Seno);
}

int proximoCampo(int atual) {
    const auto campos = camposVisiveis();
    auto encontrado = std::find(campos.begin(), campos.end(), atual);
    return encontrado == campos.end() || ++encontrado == campos.end() ? campos.front() : *encontrado;
}

void atualizarPrevia() {
    pontosPrevia = gerarPrevia(parametros, cenarioAtual(), fimPrevia, partida.fase().previa.fim);
}

void validarEntrada() {
    campoInvalido = -1;
    ParametrosCobranca candidato = parametros;
    auto parametroLateral = interpretarNumero(entrada[0]), frequencia = interpretarNumero(entrada[1]);
    if (campoHabilitado(0)) {
        if (!parametroLateral) { entradaValida = false; campoInvalido = 0; return; }
        candidato.parametroLateral = *parametroLateral;
    }
    if (campoHabilitado(1)) {
        if (!frequencia) { entradaValida = false; campoInvalido = 1; return; }
        candidato.frequencia = *frequencia;
    }
    if (alturaAjustavel()) {
        auto a = interpretarNumero(entrada[2]), b = interpretarNumero(entrada[3]);
        if (!a || !b) { entradaValida = false; campoInvalido = !a ? 2 : 3; return; }
        candidato.alturaA = *a;
        candidato.alturaB = *b;
    }
    auto mira = interpretarNumero(entrada[4]);
    if (!mira) { entradaValida = false; campoInvalido = 4; return; }
    candidato.miraGraus = *mira;
    entradaValida = parametrosValidos(candidato);
    if (entradaValida) {
        parametros = candidato;
        atualizarPrevia();
    }
}

void escolherFuncao(TipoCurva curva) {
    if (!edicaoLiberada()) return;
    parametros.curva = curva;
    parametros.parametroLateral = curva == TipoCurva::Quadratica ? -3.0 : 2.8;
    parametros.frequencia = 0.75;
    entrada[0] = formatarNumero(parametros.parametroLateral); entrada[1] = formatarNumero(parametros.frequencia);
    foco = -1;
    if (menuAberto != tela::semMenu && posicaoChip(menuAberto) < 0) fecharMenu();
    validarEntrada();
}

void alterarParametro(int i, double direcao) {
    if (!edicaoLiberada() || !campoHabilitado(i)) return;
    auto numeroInterpretado = interpretarNumero(entrada[i]);
    const std::array<double, 5> valores{parametros.parametroLateral, parametros.frequencia, parametros.alturaA, parametros.alturaB, parametros.miraGraus};
    double atual = numeroInterpretado.value_or(valores[i]);
    const auto faixa = tela::faixaCampo(i, parametros.curva);
    double proximo = std::clamp(atual + direcao * faixa.passo, faixa.inferior, faixa.superior);
    entrada[i] = formatarNumero(proximo);
    validarEntrada();
}

void alterarMira(double delta) {
    if (!edicaoLiberada()) return;
    parametros.miraGraus = std::clamp(parametros.miraGraus + delta, -20.0, 20.0);
    entrada[4] = formatarNumero(parametros.miraGraus);
    validarEntrada();
}

// Espaco/botao: comeca a corrida do cobrador; a bola sai no contato (atualizarTempo).
void cobrar() {
    if (!entradaValida || !partida.podeCobrar() || corrida.emCorrida()) return;
    fecharMenu(); historicoAberto = false;
    corrida.encerrar(); // o chute anterior pode ainda segurar o ultimo quadro
    if (corrida.iniciar()) instanteAnterior = std::chrono::steady_clock::now();
}

void executarProximaAcao() {
    if (faixaGol.ativa()) return;
    if (partida.estado() == EstadoPartida::TentativaEncerrada) {
        if (partida.proximaTentativa()) {
            audio::stopEffect(somVaia, 1000);
            foco = -1; corrida.encerrar(); encenacao.encerrar(); validarEntrada();
        }
        return;
    }
    bool mudou = partida.estado() == EstadoPartida::FaseConcluida ? partida.proximaFase() : partida.reiniciarCampanha();
    if (mudou) {
        audio::stopEffect(somVinheta, 1500);
        audio::stopEffect(somVaia, 1000);
        parametros = partida.fase().parametrosIniciais;
        entrada = {formatarNumero(parametros.parametroLateral), formatarNumero(parametros.frequencia), formatarNumero(parametros.alturaA), formatarNumero(parametros.alturaB), formatarNumero(parametros.miraGraus)};
        fecharMenu(); historicoAberto = false;
        faixaGol.reiniciar(); corrida.encerrar(); encenacao.encerrar();
        validarEntrada();
    }
}

bool telaResultado() {
    return partida.estado() == EstadoPartida::Vitoria || partida.estado() == EstadoPartida::Derrota ||
           partida.estado() == EstadoPartida::FaseConcluida;
}

void definirCor3D(float r, float g, float b) { glColor3f(r, g, b); }

void desenharCaixa(Vetor3 centro, Vetor3 tamanho, float vermelho, float verde, float azul) {
    definirCor3D(vermelho, verde, azul);
    glPushMatrix();
    glTranslated(centro.x, centro.y, centro.z);
    glScaled(tamanho.x, tamanho.y, tamanho.z);
    glutSolidCube(1.0);
    glPopMatrix();
}

void desenharEsfera(Vetor3 centro, double raio, float vermelho, float verde, float azul) {
    definirCor3D(vermelho, verde, azul);
    glPushMatrix();
    glTranslated(centro.x, centro.y, centro.z);
    glutSolidSphere(raio, 24, 18);
    glPopMatrix();
}

void desenharJogador(double x, double z, bool cobrador = false, bool goleiro = false, bool movel = false, double elevacao = 0.0) {
    glPushMatrix(); glTranslated(0, elevacao, 0);
    float vermelho = goleiro ? 0.97f : cobrador ? 0.15f : 0.85f;
    float verde = goleiro ? 0.73f : movel ? 0.48f : cobrador ? 0.55f : 0.22f;
    desenharCaixa({x - 0.16, 0.42, z}, {0.20, 0.64, 0.24}, 0.14f, 0.18f, 0.24f);
    desenharCaixa({x + 0.16, 0.42, z}, {0.20, 0.64, 0.24}, 0.14f, 0.18f, 0.24f);
    desenharCaixa({x - 0.16, 0.10, z - 0.07}, {0.24, 0.18, 0.36}, 0.07f, 0.09f, 0.12f);
    desenharCaixa({x + 0.16, 0.10, z - 0.07}, {0.24, 0.18, 0.36}, 0.07f, 0.09f, 0.12f);
    desenharCaixa({x, 1.10, z}, {0.61, 0.72, 0.39}, vermelho, verde, 0.32f);
    double alturaBracos = goleiro && elevacao > 0.02 ? 1.5 : 1.07;
    desenharCaixa({x - 0.39, alturaBracos, z}, {0.16, 0.64, 0.23}, vermelho, verde, 0.32f);
    desenharCaixa({x + 0.39, alturaBracos, z}, {0.16, 0.64, 0.23}, vermelho, verde, 0.32f);
    desenharEsfera({x, 1.65, z}, 0.22, 0.85f, 0.64f, 0.45f);
    if (goleiro) {
        double alturaMao = elevacao > 0.02 ? 1.8 : 1.07;
        desenharEsfera({x - 0.47, alturaMao, z - 0.05}, 0.08, 0.95f, 0.95f, 0.86f);
        desenharEsfera({x + 0.47, alturaMao, z - 0.05}, 0.08, 0.95f, 0.95f, 0.86f);
    }
    glPopMatrix();
}

void desenharCaixaAramada(const CaixaAlinhada& b) {
    Vetor3 centro = (b.minimo + b.maximo) * 0.5, tamanho = b.maximo - b.minimo;
    glPushMatrix();
    glTranslated(centro.x, centro.y, centro.z);
    glScaled(tamanho.x, tamanho.y, tamanho.z);
    glutWireCube(1.0);
    glPopMatrix();
}

void prepararTextura() {
    std::array<unsigned char, 64 * 64 * 3> pixels{};
    unsigned semente = 2026;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
        semente = semente * 1664525u + 1013904223u;
        int ruido = static_cast<int>((semente >> 24) % 17);
        std::size_t i = static_cast<std::size_t>((y * 64 + x) * 3);
        pixels[i] = static_cast<unsigned char>(35 + ruido);
        pixels[i + 1] = static_cast<unsigned char>(95 + ruido + ((y / 16) % 2) * 16);
        pixels[i + 2] = static_cast<unsigned char>(55 + ruido);
    }
    glGenTextures(1, &grama);
    glBindTexture(GL_TEXTURE_2D, grama);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
}

void desenharCampo() {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, grama);
    definirCor3D(0.95f, 0.95f, 0.95f);
    glNormal3d(0, 1, 0);
    glBegin(GL_QUADS);
    glTexCoord2d(0, 0); glVertex3d(-13, 0, -5);
    glTexCoord2d(0, 8); glVertex3d(-13, 0, 29);
    glTexCoord2d(6, 8); glVertex3d(13, 0, 29);
    glTexCoord2d(6, 0); glVertex3d(13, 0, -5);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    definirCor3D(0.77f, 0.91f, 0.81f);
    glLineWidth(1.5f);
    auto retangulo3D = [](double esquerda, double direita, double fundos, double frente) {
        glBegin(GL_LINE_LOOP);
        glVertex3d(esquerda, 0.015, fundos); glVertex3d(direita, 0.015, fundos);
        glVertex3d(direita, 0.015, frente); glVertex3d(esquerda, 0.015, frente);
        glEnd();
    };
    retangulo3D(-11, 11, 0, 27);
    retangulo3D(-8, 8, 0, 8);
    retangulo3D(-4.5, 4.5, 0, 3);
    glEnable(GL_LIGHTING);
}

void desenharGol() {
    for (auto b : travesDoGol(cenarioAtual().mundo))
        desenharCaixa((b.minimo + b.maximo) * 0.5, b.maximo - b.minimo, 0.91f, 0.94f, 0.94f);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    definirCor3D(0.45f, 0.62f, 0.61f);
    const double metade = cenarioAtual().mundo.larguraGol / 2.0;
    glBegin(GL_LINES);
    for (double x = -metade; x <= metade + 0.01; x += 0.3) {
        glVertex3d(x, 0, -1.8); glVertex3d(x, cenarioAtual().mundo.alturaGol, -1.8);
    }
    for (double y = 0; y <= cenarioAtual().mundo.alturaGol + 0.01; y += 0.3) {
        glVertex3d(-metade, y, -1.8); glVertex3d(metade, y, -1.8);
    }
    for (double x : {-metade, metade}) {
        glVertex3d(x, cenarioAtual().mundo.alturaGol, 0);
        glVertex3d(x, cenarioAtual().mundo.alturaGol, -1.8);
        glVertex3d(x, 0, -1.8); glVertex3d(x, cenarioAtual().mundo.alturaGol, -1.8);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void desenharTrajetoria() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    const auto& politica = partida.fase().previa;
    const double distancia = cenarioAtual().mundo.distancia;
    const auto progressoDoPonto = [distancia](Vetor3 p) { return 1.0 - p.z / distancia; };
    for (bool noChao : {true, false}) {
        glLineWidth(noChao ? 1.0f : 3.0f);
        glBegin(GL_LINES);
        for (std::size_t i = 1; i < pontosPrevia.size(); ++i) {
            double u = (progressoDoPonto(pontosPrevia[i - 1]) + progressoDoPonto(pontosPrevia[i])) * .5;
            if (!trechoPreviaVisivel(politica, u)) continue;
            for (auto p : {pontosPrevia[i - 1], pontosPrevia[i]}) {
                float opacidade = static_cast<float>(opacidadePrevia(politica, progressoDoPonto(p)));
                if (noChao) glColor4f(.24f, .50f, .46f, opacidade * .7f);
                else glColor4f(entradaValida ? .98f : .80f, entradaValida ? .80f : .42f, .25f, opacidade);
                glVertex3d(p.x, noChao ? .025 : p.y, p.z);
            }
        }
        glEnd();
    }
    for (std::size_t i = 0; i < pontosPrevia.size(); i += 14) {
        auto p = pontosPrevia[i];
        double u = progressoDoPonto(p);
        if (u > politica.inicioDesvanecimento || opacidadePrevia(politica, u) <= 0) continue;
        glColor4f(1.0f, .88f, .46f, static_cast<float>(opacidadePrevia(politica, u)));
        glPushMatrix(); glTranslated(p.x, p.y, p.z);
        glutSolidSphere(0.045, 8, 6); glPopMatrix();
    }
    double opacidadeMarcador = opacidadePrevia(politica, fimPrevia.progresso);
    if ((fimPrevia.tipoResultado == ResultadoCobranca::Adversario || fimPrevia.tipoResultado == ResultadoCobranca::Trave) && opacidadeMarcador > 0) {
        glColor4f(.95f, .30f, .25f, static_cast<float>(opacidadeMarcador));
        auto p = fimPrevia.posicao;
        glPushMatrix(); glTranslated(p.x, p.y, p.z); glutSolidSphere(.12, 12, 8); glPopMatrix();
    }
    const std::vector<Vetor3>* percurso = cobranca.emVoo() ? &cobranca.percurso() :
        partida.ultimaCobranca() ? &partida.ultimaCobranca()->pontos : nullptr;
    if (mostrarRastro && percurso && !percurso->empty()) {
        glColor4f(.24f, .68f, 1.0f, .76f); glLineWidth(1.8f);
        glBegin(GL_LINE_STRIP);
        for (auto p : *percurso) glVertex3d(p.x, p.y, p.z);
        glEnd();
        if (!cobranca.emVoo()) {
            auto p = percurso->back();
            glPushMatrix(); glTranslated(p.x, p.y, p.z); glutSolidSphere(.10, 12, 8); glPopMatrix();
        }
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void desenharBola() {
    const auto& p = cobranca.emVoo() || cobranca.encerrada() ? cobranca.parametros() : parametros;
    Vetor3 centro = calcularPosicao(p, cenarioAtual().mundo, cobranca.progresso());
    desenharEsfera(centro, cenarioAtual().mundo.raio, 0.98f, 0.98f, 0.90f);
    glDisable(GL_LIGHTING);
    definirCor3D(0.12f, 0.18f, 0.21f);
    glPushMatrix(); glTranslated(centro.x, centro.y, centro.z);
    glutWireSphere(cenarioAtual().mundo.raio * 1.008, 8, 4);
    glPopMatrix();
    glEnable(GL_LIGHTING);
}

// Desenha a cena no trecho de janela indicado; a tela inicial usa a janela toda e a camera 0.
void desenharMundo(int baseViewport, int alturaViewport, int cameraAtiva) {
    glViewport(0, baseViewport, largura, alturaViewport);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    double proporcaoTela = static_cast<double>(largura) / alturaViewport;
    if (cameraAtiva == 0) gluPerspective(47, proporcaoTela, 0.1, 120);
    else if (cameraAtiva == 3 || cameraAtiva == cameraEncenacao) gluPerspective(55, proporcaoTela, 0.05, 120);
    else {
        double meiaAltura = cameraAtiva == 1 ? 17.5 : std::max(5.0, 17.0 / proporcaoTela);
        glOrtho(-meiaAltura * proporcaoTela, meiaAltura * proporcaoTela, -meiaAltura, meiaAltura, 0.1, 120);
    }
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    if (cameraAtiva == 0) gluLookAt(cenarioAtual().mundo.xInicial * 0.65, 16, 40,
                              cenarioAtual().mundo.xInicial * 0.18, 0.8, 11, 0, 1, 0);
    else if (cameraAtiva == 3) {
        if (!perseguicaoPronta) atualizarPerseguicao(0.0);
        gluLookAt(olhoPerseguicao.x, olhoPerseguicao.y, olhoPerseguicao.z,
                  alvoPerseguicao.x, alvoPerseguicao.y, alvoPerseguicao.z, 0, 1, 0);
    }
    else if (cameraAtiva == cameraEncenacao) {
        if (!cameraEncenacaoPronta) atualizarCameraEncenacao(0.0);
        gluLookAt(olhoEncenacao.x, olhoEncenacao.y, olhoEncenacao.z, alvoEncenacao.x, alvoEncenacao.y, alvoEncenacao.z, 0, 1, 0);
    }
    else if (cameraAtiva == 1) gluLookAt(0, 45, 12, 0, 0, 12, 0, 0, -1);
    else gluLookAt(42, 4, 12, 0, 4, 12, 0, 1, 0);
    GLfloat luzSolar[] = {-8, 18, 16, 0};
    glLightfv(GL_LIGHT0, GL_POSITION, luzSolar);
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    desenharCampo(); desenharGol();
    // Nas vistas ortograficas (cima e lado) a arquibancada lateral cobriria o campo.
    if (cameraAtiva == 0 || cameraAtiva == 3 || cameraAtiva == cameraEncenacao) models::drawStands(faixaGol.ativa() ? 1.0 : 0.0, relogioAnimacao);
    for (auto adversario : cenarioAtual().adversarios)
        if (!tapaEncenacao(cameraAtiva, adversario.x, adversario.z) && !models::drawOpponent(adversario.x, adversario.z, relogioAnimacao)) desenharJogador(adversario.x, adversario.z);
    for (const auto& patrulha : cenarioAtual().adversariosMoveis) {
        auto adversario = posicaoAdversarioMovel(patrulha, cobranca.tempoCenario());
        double sentido = posicaoAdversarioMovel(patrulha, cobranca.tempoCenario() + 0.02).x - adversario.x;
        if (tapaEncenacao(cameraAtiva, adversario.x, adversario.z)) continue;
        if (!models::drawPatrol(adversario.x, adversario.z, sentido, relogioAnimacao))
            desenharJogador(adversario.x, adversario.z, false, false, true);
        glDisable(GL_LIGHTING); definirCor3D(0.98f, 0.65f, 0.28f); glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex3d(patrulha.centro.x - patrulha.amplitude, 0.035, patrulha.centro.z);
        glVertex3d(patrulha.centro.x + patrulha.amplitude, 0.035, patrulha.centro.z);
        glEnd(); glEnable(GL_LIGHTING);
    }
    if (cenarioAtual().goleiro.habilitado &&
        !models::drawKeeper(cobranca.goleiro().x(), cenarioAtual().goleiro.z, cobranca.goleiro().elevacao(),
                            animadorGoleiro.animacao(), animadorGoleiro.tempo(relogioAnimacao), animadorGoleiro.espelhado()))
        desenharJogador(cobranca.goleiro().x(), cenarioAtual().goleiro.z, false, true, false, cobranca.goleiro().elevacao());
    const Vetor3 cobrador = posicaoCobrador();
    const bool desenhado = encenacao.ativa()
        ? models::drawShooter(encenacao.origemX(), encenacao.origemZ(), encenacao.guinada(), encenacao.animacao(), encenacao.tempo())
        : models::drawShooter(cobrador.x, cobrador.z, 180, animacaoCobrador(), tempoCobrador());
    if (!desenhado)
        desenharJogador(cenarioAtual().mundo.xInicial - 0.7, cenarioAtual().mundo.distancia + 1.0, true);
    desenharTrajetoria(); desenharBola();
    if (mostrarVolumes) {
        glDisable(GL_LIGHTING); definirCor3D(0.95f, 0.36f, 0.40f); glLineWidth(1.4f);
        for (auto o : cenarioAtual().adversarios) desenharCaixaAramada(caixaAdversario(o));
        for (const auto& o : cenarioAtual().adversariosMoveis)
            desenharCaixaAramada(caixaAdversario(posicaoAdversarioMovel(o, cobranca.tempoCenario())));
        for (auto b : travesDoGol(cenarioAtual().mundo)) desenharCaixaAramada(b);
        if (cenarioAtual().goleiro.habilitado) {
            definirCor3D(0.4f, 0.94f, 0.88f);
            desenharCaixaAramada(caixaGoleiro(cobranca.goleiro().x(), cenarioAtual().goleiro, cobranca.goleiro().elevacao()));
            double alvo = cobranca.goleiro().alvo(), z = cenarioAtual().goleiro.z;
            glBegin(GL_LINES);
            glVertex3d(alvo - 0.25, 0.04, z); glVertex3d(alvo + 0.25, 0.04, z);
            glVertex3d(alvo, 0.04, z - 0.25); glVertex3d(alvo, 0.04, z + 0.25);
            glVertex3d(-cenarioAtual().mundo.larguraGol / 2, 0.04, z + cenarioAtual().goleiro.distanciaPercepcao);
            glVertex3d(cenarioAtual().mundo.larguraGol / 2, 0.04, z + cenarioAtual().goleiro.distanciaPercepcao);
            glEnd();
        }
    }
}

void prepararDesenho2D() {
    glViewport(0, 0, largura, altura);
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, largura / escalaInterface, altura / escalaInterface, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    tela::definirEscalaTela(escalaInterface);
}

tela::DisposicaoTelaInicial disposicaoTelaInicial() { return {largura, altura}; }

// Posicao da bola na tela, lida das matrizes da cena logo apos desenha-la (circulo de mira).
bool bolaVisivel = false;
double bolaTelaX = 0, bolaTelaY = 0, raioBolaTela = 0;
void projetarBola() {
    GLdouble modelo[16], projecao[16]; GLint janela[4];
    glGetDoublev(GL_MODELVIEW_MATRIX, modelo); glGetDoublev(GL_PROJECTION_MATRIX, projecao); glGetIntegerv(GL_VIEWPORT, janela);
    Vetor3 centro = calcularPosicao(parametros, cenarioAtual().mundo, cobranca.progresso());
    GLdouble x, y, z, xb, yb, zb;
    bolaVisivel = gluProject(centro.x, centro.y, centro.z, modelo, projecao, janela, &x, &y, &z) == GL_TRUE &&
                  gluProject(centro.x, centro.y + cenarioAtual().mundo.raio, centro.z, modelo, projecao, janela, &xb, &yb, &zb) == GL_TRUE &&
                  z > 0 && z < 1;
    bolaTelaX = x / escalaInterface; bolaTelaY = (altura - y) / escalaInterface;
    raioBolaTela = std::hypot(xb - x, yb - y) / escalaInterface;
}

void desenharInterface() {
    prepararDesenho2D();
    const tela::EstadoPainel estado{entrada, menuAberto, historicoAberto, mostrarRastro,
                             entradaValida, selecionarTudo, mostrarVolumes, foco, campoInvalido, camera,
                             bolaVisivel, bolaTelaX, bolaTelaY, raioBolaTela, corrida.emCorrida(),
                             audio::available(), audio::muted()};
    tela::desenharPainel(disposicao(), partida, parametros, estado, faixaGol);
}

bool capturarTela(const std::string& percurso) {
    std::vector<unsigned char> dados(static_cast<std::size_t>(largura * altura * 3));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, largura, altura, GL_RGB, GL_UNSIGNED_BYTE, dados.data());
    std::ofstream saida(percurso, std::ios::binary);
    if (!saida) return false;
    saida << "P6\n" << largura << ' ' << altura << "\n255\n";
    for (int y = altura - 1; y >= 0; --y)
        saida.write(reinterpret_cast<const char*>(dados.data() + y * largura * 3), largura * 3);
    return static_cast<bool>(saida);
}

void verificarTesteGrafico(bool condicao, const char* mensagem) {
    if (!condicao) { std::cerr << "SMOKE_FAIL=" << mensagem << '\n'; codigoSaidaTesteGrafico = 1; }
}

void clicarNoTeste(Retangulo retanguloEntrada) {
    tratarMouse(GLUT_LEFT_BUTTON, GLUT_DOWN,
          static_cast<int>((retanguloEntrada.x + retanguloEntrada.largura / 2) * escalaInterface),
          static_cast<int>((retanguloEntrada.y + retanguloEntrada.altura / 2) * escalaInterface));
    tratarMouse(GLUT_LEFT_BUTTON, GLUT_UP, 0, 0);
}

// Abre o painel do chip do campo (se preciso), clica no valor e digita.
void editarCampoNoTeste(int indice, const std::string& valor) {
    if (menuAberto != indice) clicarNoTeste(chip(indice));
    clicarNoTeste(campo(indice));
    for (unsigned char c : valor) tratarTeclado(c, 0, 0);
}

// Chamado logo apos Espaco/cobrar(): a corrida comeca, a bola fica parada e nenhuma
// tentativa e consumida; `verificacao` roda quando a bola sai.
void aguardarContatoNoTeste(std::function<void()> verificacao) {
    verificarTesteGrafico(corrida.emCorrida() && corrida.tempo() == 0 && partida.estado() == EstadoPartida::Preparacao &&
                   !cobranca.emVoo(), "chute inicia a corrida sem lancar a bola");
    verificacaoNoContato = std::move(verificacao);
}

// Uma vez por corrida: edicao, Tab, funcao e novo chute ficam bloqueados ate o contato.
void verificarCorridaNoTeste() {
    if (corridaVerificadaNoTeste || corrida.tempo() < 0.5) return;
    corridaVerificadaNoTeste = true; ++corridasVerificadasNoTeste;
    const auto curva = parametros.curva; const auto mira = parametros.miraGraus;
    const auto usadas = partida.tentativasUsadas(); const double tempo = corrida.tempo();
    tratarTeclado(curva == TipoCurva::Reta ? '1' : '3', 0, 0); tratarTeclado('\t', 0, 0); tratarTeclado('f', 0, 0);
    tratarTeclaEspecial(GLUT_KEY_LEFT, 0, 0); clicarNoTeste(chip(1)); cobrar(); tratarTeclado(' ', 0, 0);
    verificarTesteGrafico(parametros.curva == curva && parametros.miraGraus == mira && foco == -1 &&
                   menuAberto == tela::semMenu && partida.tentativasUsadas() == usadas && corrida.emCorrida() &&
                   corrida.tempo() == tempo && partida.estado() == EstadoPartida::Preparacao,
                   "corrida bloqueia edicao e novo chute ate o contato");
}

void alternarSom() { audio::setMuted(!audio::muted()); glutPostRedisplay(); }

void iniciarCampanha() {
    if (telaAtual != TelaJogo::Inicial || !modelosProntos) return;
    audio::stopMusic(1000);
    audio::playAmbience(somTorcida, 0.35f, 1500);
    telaAtual = TelaJogo::Jogo; comoJogarAberto = false;
    camera = 3; perseguicaoPronta = false; // a cobranca comeca na vista do cobrador
    instanteAnterior = std::chrono::steady_clock::now();
}

// Etapas da tela inicial: capturas, janela Como jogar, teclas ignoradas e inicio por ENTER.
void executarEtapaTelaInicialTeste() {
    const auto l = disposicaoTelaInicial();
    if (!modelosProntos) {
        verificarTesteGrafico(capturarTela("build/smoke-title-loading.ppm"), "captura carregando");
        tratarTeclado('\r', 0, 0);
        verificarTesteGrafico(telaAtual == TelaJogo::Inicial, "ENTER aguarda o fim do carregamento");
        return;
    }
    if (etapaTelaInicialTeste == 0) {
        verificarTesteGrafico(capturarTela("build/smoke-title.ppm"), "captura tela inicial");
        tratarTeclado(' ', 0, 0); tratarTeclado('1', 0, 0); tratarTeclado('r', 0, 0);
        verificarTesteGrafico(telaAtual == TelaJogo::Inicial && partida.estado() == EstadoPartida::Preparacao &&
                   partida.indiceFase() == 0 && partida.tentativasRestantes() == 3 && !cobranca.emVoo() &&
                   parametros.curva == TipoCurva::Seno, "tela inicial nao chuta, nao edita e nao consome tentativa");
        verificarTesteGrafico(!audio::available() && !audio::musicPlaying(), "smoke-test nao abre o dispositivo de audio");
        tratarTeclado('m', 0, 0);
        verificarTesteGrafico(audio::muted() && telaAtual == TelaJogo::Inicial, "M liga o mudo na tela inicial");
        clicarNoTeste(l.som());
        verificarTesteGrafico(!audio::muted(), "clicar no indicador desliga o mudo");
        clicarNoTeste(l.comoJogar());
        verificarTesteGrafico(comoJogarAberto && telaAtual == TelaJogo::Inicial, "COMO JOGAR abre painel de controles");
        etapaTelaInicialTeste = 1;
    } else if (etapaTelaInicialTeste == 1) {
        verificarTesteGrafico(capturarTela("build/smoke-title-help.ppm"), "captura painel como jogar");
        clicarNoTeste(l.jogar());
        verificarTesteGrafico(comoJogarAberto && telaAtual == TelaJogo::Inicial, "painel aberto bloqueia botoes de baixo");
        tratarTeclado(27, 0, 0);
        verificarTesteGrafico(!comoJogarAberto && telaAtual == TelaJogo::Inicial, "Esc fecha como jogar sem fechar o jogo");
        tratarTeclado('\r', 0, 0);
        verificarTesteGrafico(telaAtual == TelaJogo::Jogo && partida.estado() == EstadoPartida::Preparacao &&
                   partida.tentativasRestantes() == 3, "ENTER inicia a campanha na primeira fase");
        std::cout << "SMOKE_TITLE_SCREEN=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
    }
}

void executarEtapaTesteGrafico() {
    verificarTesteGrafico(glGetError() == GL_NO_ERROR, "erro OpenGL");
    if (telaAtual == TelaJogo::Inicial) { executarEtapaTelaInicialTeste(); return; }
    if (faixaGol.ativa() && faixaGol.progresso() > .2 && faixaGol.progresso() < .7 &&
        faseFaixaCapturada != static_cast<int>(partida.indiceFase())) {
        faseFaixaCapturada = static_cast<int>(partida.indiceFase()); ++quantidadeFaixasCapturadas;
        verificarTesteGrafico(capturarTela("build/smoke-goal-banner-phase" + std::to_string(partida.indiceFase() + 1) + ".ppm"), "captura faixa de gol");
        const std::array<cena::Animacao, 5> esperadas{cena::Animacao::ComemoracaoPele, cena::Animacao::ComemoracaoMortal,
            cena::Animacao::ComemoracaoSiu, cena::Animacao::ComemoracaoJoelhos, cena::Animacao::ComemoracaoBracos};
        verificarTesteGrafico(encenacao.tocando() && encenacao.animacao() == esperadas[static_cast<std::size_t>((quantidadeFaixasCapturadas - 1) % 5)] &&
                       cameraDesenhada == cameraEncenacao && std::abs(faixaGol.duracao() - cena::duracao(encenacao.animacao())) < 1e-12 &&
                       std::abs(encenacao.guinada()) == 135.0 && (encenacao.guinada() < 0) == (encenacao.origemX() < 0),
                       "gol toca a comemoracao sorteada rumo a lateral, com camera automatica e faixa do mesmo tempo");
        auto fase = partida.indiceFase(); auto tentativas = partida.tentativasUsadas();
        tratarTeclado('r', 0, 0); clicarNoTeste(botaoResultado()); clicarNoTeste(botaoCobrar());
        verificarTesteGrafico(partida.indiceFase() == fase && partida.tentativasUsadas() == tentativas,
                   "comemoracao bloqueia avanco/reinicio sem alterar tentativas");
    }
    if (encenacao.ativa() && encenacao.comemoracao() && !faixaGol.ativa()) {
        verificarTesteGrafico(!encenacao.tocando() && cameraDesenhada == camera, "fim da comemoracao devolve a camera escolhida");
        cameraVoltouNoTeste = true;
    } else if (encenacao.tocando() && encenacao.comemoracao()) {
        verificarTesteGrafico(faixaGol.ativa() && !podeContinuar(), "faixa e bloqueio de avanco duram toda a comemoracao");
    }
    if (partida.estado() == EstadoPartida::TentativaEncerrada || partida.estado() == EstadoPartida::Derrota) {
        const bool campanha = partida.estado() == EstadoPartida::Derrota;
        const auto a = encenacao.animacao();
        verificarTesteGrafico(encenacao.ativa() && !encenacao.comemoracao() && encenacao.guinada() == 180 &&
                       (campanha ? a == cena::Animacao::DerrotaDeitado
                                 : a == cena::Animacao::DerrotaAgachado || a == cena::Animacao::DerrotaCabisbaixo) &&
                       std::abs(encenacao.origemX() - fimDoChute().x) < 1e-12 && std::abs(encenacao.origemZ() - fimDoChute().z) < 1e-12 &&
                       cameraDesenhada == (encenacao.tocando() ? cameraEncenacao : camera),
                       "erro toca a derrota onde o chute terminou, com camera fixa enquanto toca");
        if (campanha) deitadoNoTeste = true;
    }
    if (animadorGoleiro.animacao() == cena::AnimacaoGoleiro::Lateral) {
        verificarTesteGrafico(std::abs(cobranca.goleiro().velocidade()) > cena::velocidadeMinimaLateral &&
                       !cobranca.goleiro().noAr(), "lateral somente com |velocidade| > 0,3 m/s no chao");
        goleiroLateralNoTeste = true;
        if (animadorGoleiro.espelhado()) goleiroEspelhadoNoTeste = true;
    }
    if (corrida.emCorrida()) {
        verificarCorridaNoTeste();
    } else if (verificacaoNoContato) {
        corridaVerificadaNoTeste = false;
        verificarTesteGrafico(corrida.lancada() && cobranca.emVoo() &&
                       corrida.tempo() >= cena::instanteContatoChute && corrida.tempo() <= cena::instanteContatoChute + 1.0 / 60 + 1e-9,
                       "bola sai no quadro 31 do chute (1,25 s)");
        auto verificacao = std::move(verificacaoNoContato); verificacaoNoContato = nullptr;
        verificacao();
    } else if (quadroTesteGrafico < 4) {
        if (quadroTesteGrafico == 0)
            verificarTesteGrafico(camera == 3 && disposicao().alturaViewport == altura && menuAberto == tela::semMenu,
                       "cobranca comeca na vista do cobrador, com a cena na janela inteira");
        const std::array<std::string, 4> nomes{"cobrador", "3d", "xz", "yz"};
        verificarTesteGrafico(capturarTela("build/smoke-" + nomes[quadroTesteGrafico] + ".ppm"), "captura inicial");
        camera = std::array<int, 4>{0, 1, 2, 0}[quadroTesteGrafico];
        if (quadroTesteGrafico == 3) {
            clicarNoTeste(chip(1));
            verificarTesteGrafico(menuAberto == 1, "chip FREQUENCIA abre seu painel");
            auto trilho = deslizante(1);
            tratarMouse(GLUT_LEFT_BUTTON, GLUT_DOWN, static_cast<int>(trilho.x * escalaInterface), static_cast<int>((trilho.y + 12) * escalaInterface));
            tratarArraste(static_cast<int>((trilho.x + trilho.largura) * escalaInterface), 0);
            tratarMouse(GLUT_LEFT_BUTTON, GLUT_UP, 0, 0);
            verificarTesteGrafico(parametros.frequencia == 2.5 && campoArrastado == -1, "arrastar deslizante usa faixa e soltar encerra arraste");
            editarCampoNoTeste(1, "0.75"); tratarTeclado('\r', 0, 0);
            editarCampoNoTeste(4, "-1,5"); tratarTeclado('\r', 0, 0);
            verificarTesteGrafico(entradaValida && parametros.miraGraus == -1.5, "mira editavel aceita virgula e atualiza previa");
            verificarTesteGrafico(menuAberto == 4, "um painel por vez: editar a mira troca o painel aberto");
            for (int i = 0; i < 3; ++i) tratarTeclaEspecial(GLUT_KEY_RIGHT, 0, 0);
            clicarNoTeste(chip(4));
            verificarTesteGrafico(menuAberto == tela::semMenu && foco == -1, "clicar de novo no chip fecha o painel");
            tratarTeclado('f', 0, 0);
            verificarTesteGrafico(menuAberto == tela::menuFuncao, "F abre o menu de funcao");
            clicarNoTeste(botaoFuncao(1));
            verificarTesteGrafico(parametros.curva == TipoCurva::Quadratica && menuAberto == tela::menuFuncao, "botao de funcao no painel");
            clicarNoTeste(botaoFuncao(2));
            tratarTeclado(27, 0, 0);
            verificarTesteGrafico(menuAberto == tela::semMenu && telaAtual == TelaJogo::Jogo, "Esc fecha o painel sem fechar o jogo");
            tratarTeclado('\t', 0, 0);
            verificarTesteGrafico(foco == 0 && menuAberto == 0, "Tab abre o painel do primeiro valor visivel");
            tratarTeclado('\r', 0, 0);
            tratarTeclaEspecial(GLUT_KEY_UP, 0, 0); tratarTeclaEspecial(GLUT_KEY_DOWN, 0, 0);
            verificarTesteGrafico(foco == -1 && menuAberto == 0 && parametros.curva == TipoCurva::Seno &&
                       parametros.miraGraus == 0 && parametros.frequencia == .75 && std::abs(parametros.parametroLateral - 2.8) < 1e-9,
                       "abrir e fechar paineis preserva calibracao e atalhos");
            std::cout << "SMOKE_CHIP_MENUS=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        }
    } else if (quadroTesteGrafico == 4) {
        tratarTeclado('r', 0, 0);
        verificarTesteGrafico(partida.tentativasRestantes() == 3, "R durante preparacao");
        cobrar(); cobrar();
        verificarTesteGrafico(menuAberto == tela::semMenu, "chutar fecha o painel aberto");
        aguardarContatoNoTeste([] { verificarTesteGrafico(partida.tentativasUsadas() == 1, "disparo contado uma vez"); });
    } else if (etapaTesteGrafico == 0 && partida.estado() == EstadoPartida::FaseConcluida) {
        verificarTesteGrafico(capturarTela("build/smoke-phase-win.ppm"), "captura conclusao da primeira fase");
        verificarTesteGrafico(partida.tentativasRestantes() == 2, "gol na primeira tentativa");
        tratarTeclado('1', 0, 0); tratarTeclado(' ', 0, 0);
        verificarTesteGrafico(parametros.curva == TipoCurva::Seno && partida.tentativasUsadas() == 1 && !cobranca.emVoo() &&
                   !corrida.emCorrida(), "conclusao bloqueia edicao e novo chute");
        if (!cobranca.goleiro().pronto()) {
            tratarTeclado('r', 0, 0);
            verificarTesteGrafico(partida.estado() == EstadoPartida::FaseConcluida, "aguarda retorno antes de avancar");
        }
        std::cout << "SMOKE_PHASE1_COMPLETE=PASS\n";
        etapaTesteGrafico = 20;
    } else if (etapaTesteGrafico == 20 && podeContinuar()) {
        clicarNoTeste(botaoResultado());
        verificarTesteGrafico(partida.indiceFase() == 1 && partida.tentativasRestantes() == 3 &&
                   cenarioAtual().mundo.xInicial == -6.0 && parametros.curva == TipoCurva::Reta,
                   "segunda fase carrega origem e parametros proprios");
        etapaTesteGrafico = 21;
    } else if (etapaTesteGrafico == 21) {
        verificarTesteGrafico(capturarTela("build/smoke-phase2-wall.ppm"), "captura barreira e rota direta");
        cobrar(); aguardarContatoNoTeste([] {});
        etapaTesteGrafico = 22;
    } else if (etapaTesteGrafico == 22 && partida.estado() == EstadoPartida::TentativaEncerrada) {
        verificarTesteGrafico(cobranca.resultado().tipoResultado == ResultadoCobranca::Adversario && partida.tentativasRestantes() == 2,
                   "barreira bloqueia chute direto");
        clicarNoTeste(botaoContinuar()); tratarTeclado('2', 0, 0);
        editarCampoNoTeste(0, "8"); tratarTeclado('\r', 0, 0);
        for (int i = 0; i < 51; ++i) tratarTeclaEspecial(GLUT_KEY_LEFT, 0, 0);
        verificarTesteGrafico(std::abs(parametros.miraGraus + 11.5) < 1e-9 && entradaValida,
                   "quadratica externa configurada pelos controles");
        etapaTesteGrafico = 23;
    } else if (etapaTesteGrafico == 23 && partida.podeCobrar()) {
        camera = 1;
        etapaTesteGrafico = 24;
    } else if (etapaTesteGrafico == 24) {
        verificarTesteGrafico(capturarTela("build/smoke-phase2-top.ppm"), "captura vista de cima da barreira");
        camera = 0;
        etapaTesteGrafico = 25;
    } else if (etapaTesteGrafico == 25) {
        verificarTesteGrafico(capturarTela("build/smoke-phase2-curve.ppm"), "captura curva externa");
        cobrar(); aguardarContatoNoTeste([] {});
        etapaTesteGrafico = 26;
    } else if (etapaTesteGrafico == 26 && partida.estado() == EstadoPartida::FaseConcluida) {
        verificarTesteGrafico(cobranca.resultado().tipoResultado == ResultadoCobranca::Gol && partida.indiceFase() == 1 &&
                   partida.tentativasRestantes() == 1, "quadratica contorna barreira e faz gol");
        verificarTesteGrafico(capturarTela("build/smoke-phase2-goal.ppm"), "captura gol da segunda fase");
        std::cout << "SMOKE_PHASE2_WALL=PASS\nSMOKE_PHASE2_QUADRATIC_GOAL=PASS\n";
        etapaTesteGrafico = 30;
    } else if (etapaTesteGrafico == 30 && podeContinuar()) {
        clicarNoTeste(botaoResultado());
        verificarTesteGrafico(partida.indiceFase() == 2 && partida.quantidadeFases() == 5 && partida.tentativasRestantes() == 3 &&
                   alturaAjustavel() && cenarioAtual().goleiro.saltoHabilitado && parametros.curva == TipoCurva::Reta,
                   "terceira fase carrega altura e salto");
        etapaTesteGrafico = 31;
    } else if (etapaTesteGrafico == 31) {
        verificarTesteGrafico(capturarTela("build/smoke-corner-wall.ppm"), "captura arco baixo bloqueado");
        cobrar(); aguardarContatoNoTeste([] {});
        etapaTesteGrafico = 32;
    } else if (etapaTesteGrafico == 32 && partida.estado() == EstadoPartida::TentativaEncerrada) {
        verificarTesteGrafico(cobranca.resultado().tipoResultado == ResultadoCobranca::Adversario && partida.tentativasRestantes() == 2,
                   "arco baixo encontra barreira");
        clicarNoTeste(botaoContinuar());
        double yAnterior = pontosPrevia.back().y;
        editarCampoNoTeste(2, "-"); cobrar();
        verificarTesteGrafico(!entradaValida && !cobranca.emVoo() && !corrida.emCorrida() && partida.tentativasRestantes() == 2 &&
                   pontosPrevia.back().y == yAnterior, "A incompleto conserva previa e bloqueia chute");
        tratarTeclado('\t', 0, 0);
        verificarTesteGrafico(foco == 3, "Tab percorre campos verticais com reta selecionada");
        tratarTeclado('8', 0, 0); tratarTeclado('\r', 0, 0);
        editarCampoNoTeste(2, "-6");
        verificarTesteGrafico(entradaValida && parametros.alturaA == -6 && parametros.alturaB == 8,
                   "altura atualiza antes do Enter");
        tratarTeclado('\r', 0, 0);
        clicarNoTeste(botaoIncrementar(2)); clicarNoTeste(botaoDecrementar(2));
        verificarTesteGrafico(parametros.alturaA == -6, "botoes de altura usam mesmo parametro");
        camera = 2;
        etapaTesteGrafico = 33;
    } else if (etapaTesteGrafico == 33) {
        verificarTesteGrafico(partida.ultimaCobranca() && partida.ultimaCobranca()->tentativa == 1 &&
                   partida.ultimaCobranca()->parametros.alturaA == -4 && partida.ultimaCobranca()->parametros.alturaB == 4.8 &&
                   parametros.alturaA == -6 && parametros.alturaB == 8,
                   "rastro mantem parametros anteriores durante novo ajuste");
        verificarTesteGrafico(1.0 - pontosPrevia.back().z / cenarioAtual().mundo.distancia <= partida.fase().previa.fim + 1e-10 &&
                   fimPrevia.tipoResultado == ResultadoCobranca::Nenhum, "previa parcial nao revela chegada ou marcador oculto");
        verificarTesteGrafico(capturarTela("build/smoke-corner-side.ppm"), "captura arco acima do travessao e descida");
        tratarTeclado('h', 0, 0);
        verificarTesteGrafico(!mostrarRastro && partida.ultimaCobranca()->tentativa == 1 && partida.tentativasRestantes() == 2,
                   "H oculta somente desenho, sem apagar registro ou consumir tentativa");
        etapaTesteGrafico = 133;
    } else if (etapaTesteGrafico == 133) {
        verificarTesteGrafico(capturarTela("build/smoke-history-hidden.ppm"), "captura rastro oculto");
        clicarNoTeste(botaoRastro());
        verificarTesteGrafico(mostrarRastro && partida.ultimaCobranca()->tentativa == 1, "botao restaura rastro");
        camera = 1;
        etapaTesteGrafico = 134;
    } else if (etapaTesteGrafico == 134) {
        verificarTesteGrafico(capturarTela("build/smoke-history-top.ppm"), "captura mesma previa limitada em XZ");
        clicarNoTeste(disposicao().historico());
        verificarTesteGrafico(historicoAberto, "historico abre sob consulta");
        etapaTesteGrafico = 135;
    } else if (etapaTesteGrafico == 135) {
        verificarTesteGrafico(capturarTela("build/smoke-history-panel.ppm"), "captura ficha de historico");
        clicarNoTeste(disposicao().rastroHistorico());
        verificarTesteGrafico(!mostrarRastro && partida.ultimaCobranca() && partida.ultimaCobranca()->tentativa == 1,
                   "ficha oculta rastro sem apagar cobranca");
        clicarNoTeste(disposicao().rastroHistorico());
        tratarTeclado(27, 0, 0);
        verificarTesteGrafico(!historicoAberto && mostrarRastro, "Esc fecha ficha sem sair do jogo");
        camera = 2;
        glutReshapeWindow(1050, 650);
        etapaTesteGrafico = 34;
    } else if (etapaTesteGrafico == 34 && partida.podeCobrar()) {
        verificarTesteGrafico(largura == 1050 && altura == 650, "painel de quatro campos redimensionado");
        verificarTesteGrafico(capturarTela("build/smoke-corner-resize.ppm"), "captura controles verticais reduzidos");
        camera = 0;
        cobrar(); aguardarContatoNoTeste([] {});
        etapaTesteGrafico = 35;
    } else if (etapaTesteGrafico == 35) {
        if (cobranca.emVoo()) {
            verificarTesteGrafico(!partida.ultimaCobranca() && !cobranca.percurso().empty() &&
                       1.0 - cobranca.percurso().back().z / cenarioAtual().mundo.distancia <= cobranca.progresso() + 1e-10,
                       "rastro em voo substitui anterior e acompanha somente bola percorrida");
        }
        if (!saltoCapturadoNoTeste && cobranca.emVoo() && cobranca.goleiro().elevacao() > .25) {
            saltoCapturadoNoTeste = true;
            verificarTesteGrafico(capturarTela("build/smoke-corner-jump.ppm"), "captura salto observado");
            verificarTesteGrafico(animadorGoleiro.animacao() == cena::AnimacaoGoleiro::Salto && !animadorGoleiro.espelhado() &&
                           animadorGoleiro.tempo(relogioAnimacao) > 0 &&
                           animadorGoleiro.tempo(relogioAnimacao) < cenarioAtual().goleiro.duracaoSalto,
                           "salto do goleiro toca a animacao de salto desde o quadro 1");
        }
        if (partida.estado() == EstadoPartida::TentativaEncerrada) {
            verificarTesteGrafico(cobranca.resultado().tipoResultado == ResultadoCobranca::Defesa && cobranca.goleiro().saltou() &&
                       partida.tentativasRestantes() == 1, "salto defende bola central alta");
            tratarTeclado('r', 0, 0); tratarTeclado('2', 0, 0);
            editarCampoNoTeste(0, "8"); tratarTeclado('\r', 0, 0);
            for (int i = 0; i < 53; ++i) tratarTeclaEspecial(GLUT_KEY_LEFT, 0, 0);
            verificarTesteGrafico(parametros.alturaA == -6 && parametros.alturaB == 8 &&
                       std::abs(parametros.miraGraus + 12.5) < 1e-9, "trocar funcao lateral preserva altura");
            glutReshapeWindow(1280, 820);
            etapaTesteGrafico = 36;
        }
    } else if (etapaTesteGrafico == 36 && partida.podeCobrar()) {
        camera = 1;
        etapaTesteGrafico = 37;
    } else if (etapaTesteGrafico == 37) {
        verificarTesteGrafico(capturarTela("build/smoke-corner-top.ppm"), "captura contorno XZ");
        camera = 0;
        etapaTesteGrafico = 38;
    } else if (etapaTesteGrafico == 38) {
        verificarTesteGrafico(partida.ultimaCobranca() && partida.ultimaCobranca()->tentativa == 2 &&
                   partida.ultimaCobranca()->resultado.tipoResultado == ResultadoCobranca::Defesa, "defesa registrada antes da ultima tentativa");
        verificarTesteGrafico(capturarTela("build/smoke-corner-curve.ppm"), "captura curva e altura ajustadas");
        cobrar(); aguardarContatoNoTeste([] {}); etapaTesteGrafico = 39;
    } else if (etapaTesteGrafico == 39 && partida.estado() == EstadoPartida::FaseConcluida) {
        verificarTesteGrafico(cobranca.resultado().tipoResultado == ResultadoCobranca::Gol && partida.tentativasRestantes() == 0 && saltoCapturadoNoTeste,
                   "gol no angulo na terceira tentativa avanca para zigue-zague");
        verificarTesteGrafico(capturarTela("build/smoke-corner-goal.ppm"), "captura gol no canto superior");
        std::cout << "SMOKE_HEIGHT_INPUT=PASS\nSMOKE_KEEPER_JUMP=PASS\nSMOKE_CORNER_GOAL=PASS\n";
        etapaTesteGrafico = 40;
    } else if (etapaTesteGrafico == 40 && podeContinuar()) {
        clicarNoTeste(botaoResultado());
        auto indice = partida.indiceFase();
        verificarTesteGrafico(indice >= 3 && indice <= 4 && partida.tentativasRestantes() == 3 &&
                   !cenarioAtual().adversariosMoveis.empty() && !partida.ultimaCobranca(),
                   "fase avancada carrega patrulhas e limpa historico anterior");
        tratarTeclado('3', 0, 0);
        editarCampoNoTeste(0, "4"); tratarTeclado('\r', 0, 0);
        editarCampoNoTeste(1, indice == 3 ? "1.75" : "2.25"); tratarTeclado('\r', 0, 0);
        for (int i = 0; i < 4; ++i) tratarTeclaEspecial(indice == 3 ? GLUT_KEY_RIGHT : GLUT_KEY_LEFT, 0, 0);
        verificarTesteGrafico(entradaValida, "parametros avancados configurados pelos controles");
        camera = 1;
        etapaTesteGrafico = 41;
    } else if (etapaTesteGrafico == 41) {
        verificarTesteGrafico(1 - pontosPrevia.back().z / cenarioAtual().mundo.distancia <= partida.fase().previa.fim + 1e-10,
                   "limite visual diminui nas fases finais");
        if (partida.indiceFase() == 4)
            verificarTesteGrafico(cenarioAtual().adversarios.size() == 24, "quinta carrega adversarios dispersos");
        verificarTesteGrafico(capturarTela("build/smoke-phase" + std::to_string(partida.indiceFase() + 1) + "-top.ppm"),
                   "captura corredores e patrulhas XZ");
        camera = 0;
        etapaTesteGrafico = 42;
    } else if (etapaTesteGrafico == 42) {
        // O Espaco vem 1,25 s antes para a bola sair no mesmo ponto do ciclo (1,0 s) das patrulhas.
        const double ciclo = std::fmod(cobranca.tempoCenario(), 4.0), cicloEspaco = 1.0 - cena::instanteContatoChute + 4.0;
        if (ciclo >= cicloEspaco - 1e-9 && ciclo < cicloEspaco + 0.025 && partida.podeCobrar()) {
            verificarTesteGrafico(capturarTela("build/smoke-phase" + std::to_string(partida.indiceFase() + 1) + "-curve.ppm"),
                       "captura momento de cobranca avancada");
            tratarTeclado(' ', 0, 0);
            aguardarContatoNoTeste([] {
                const double cicloSaida = std::fmod(cobranca.tempoCenario(), 4.0);
                verificarTesteGrafico(cicloSaida >= 1.0 - 1e-9 && cicloSaida < 1.025 + 1.0 / 60, "bola sai no ciclo previsto das patrulhas");
                verificarTesteGrafico(partida.tentativasUsadas() == 1, "esperar ciclo nao consome tentativa");
            });
            etapaTesteGrafico = 43;
        }
    } else if (etapaTesteGrafico == 43 && telaResultado()) {
        auto indice = partida.indiceFase();
        verificarTesteGrafico(cobranca.resultado().tipoResultado == ResultadoCobranca::Gol &&
                   partida.estado() == (indice == 4 ? EstadoPartida::Vitoria : EstadoPartida::FaseConcluida),
                   "gol avancado e vitoria somente na quinta");
        verificarTesteGrafico(capturarTela("build/smoke-phase" + std::to_string(indice + 1) + "-goal.ppm"), "captura gol avancado");
        std::cout << "SMOKE_PHASE" << indice + 1 << "_TIMED_GOAL=PASS\n";
        if (indice == 4) std::cout << "SMOKE_PHASE5_IRREGULAR=PASS\n";
        etapaTesteGrafico = indice == 4 ? 1 : 40;
    } else if (etapaTesteGrafico == 1 && podeContinuar()) {
        clicarNoTeste(botaoResultado());
        verificarTesteGrafico(partida.podeEditar() && partida.tentativasRestantes() == 3, "reiniciar vitoria");
        editarCampoNoTeste(0, "-");
        cobrar();
        verificarTesteGrafico(!entradaValida && !cobranca.emVoo() && !corrida.emCorrida() && partida.tentativasRestantes() == 3,
                   "entrada invalida nao consome tentativa");
        etapaTesteGrafico = 2;
    } else if (etapaTesteGrafico == 2) {
        verificarTesteGrafico(capturarTela("build/smoke-invalid.ppm"), "captura entrada invalida");
        tratarTeclado('2', 0, 0);
        verificarTesteGrafico(entradaValida && std::abs(parametros.parametroLateral + 2) < 1e-9, "atualizacao sem Enter");
        tratarTeclado('\r', 0, 0); tratarTeclado('2', 0, 0);
        verificarTesteGrafico(parametros.curva == TipoCurva::Quadratica, "seletor quadratica");
        tratarTeclado('1', 0, 0);
        glutReshapeWindow(1050, 650);
        etapaTesteGrafico = 3;
    } else if (etapaTesteGrafico == 3 && partida.podeCobrar()) {
        verificarTesteGrafico(largura == 1050 && altura == 650, "redimensionamento");
        verificarTesteGrafico(capturarTela("build/smoke-resize.ppm"), "captura redimensionamento");
        tratarTeclado(' ', 0, 0);
        aguardarContatoNoTeste([] { verificarTesteGrafico(partida.tentativasRestantes() == 2, "primeiro chute da nova campanha"); });
        etapaTesteGrafico = 4;
    } else if (etapaTesteGrafico == 4 && partida.estado() == EstadoPartida::TentativaEncerrada) {
        verificarTesteGrafico(cobranca.resultado().tipoResultado == ResultadoCobranca::Adversario && partida.tentativasRestantes() == 2,
                   "bloqueio consome uma tentativa");
        verificarTesteGrafico(capturarTela("build/smoke-blocked.ppm"), "captura bloqueio");
        tratarTeclado('3', 0, 0); tratarTeclado(' ', 0, 0);
        verificarTesteGrafico(parametros.curva == TipoCurva::Reta && partida.tentativasRestantes() == 2,
                   "resultado requer continuar antes de editar");
        clicarNoTeste(botaoContinuar()); tratarTeclado('3', 0, 0);
        editarCampoNoTeste(1, "1.5"); tratarTeclado('\r', 0, 0);
        if (!cobranca.goleiro().pronto()) {
            cobrar();
            verificarTesteGrafico(!cobranca.emVoo() && !corrida.emCorrida() && partida.tentativasRestantes() == 2, "retorno bloqueia chute sem consumir");
        }
        etapaTesteGrafico = 5;
    } else if (etapaTesteGrafico == 5 && partida.podeCobrar()) {
        tratarTeclado(' ', 0, 0);
        aguardarContatoNoTeste([] { verificarTesteGrafico(partida.tentativasRestantes() == 1, "segundo chute consome tentativa"); });
        etapaTesteGrafico = 6;
    } else if (etapaTesteGrafico == 6) {
        if (!goleiroCapturadoNoTeste && cobranca.emVoo() && cobranca.progresso() > .90 &&
            cobranca.goleiro().estado() == EstadoGoleiro::Defendendo) {
            mostrarVolumes = true;
            goleiroCapturadoNoTeste = true;
        } else if (mostrarVolumes && cobranca.emVoo()) {
            verificarTesteGrafico(capturarTela("build/smoke-keeper-tracking.ppm"), "captura IA");
            mostrarVolumes = false;
        }
        if (partida.estado() == EstadoPartida::TentativaEncerrada) {
            verificarTesteGrafico(cobranca.resultado().tipoResultado == ResultadoCobranca::Defesa && partida.tentativasRestantes() == 1,
                       "defesa deixa uma tentativa");
            verificarTesteGrafico(capturarTela("build/smoke-keeper-save.ppm"), "captura defesa");
            tratarTeclado('r', 0, 0); tratarTeclado('1', 0, 0);
            etapaTesteGrafico = 7;
        }
    } else if (etapaTesteGrafico == 7 && partida.podeCobrar()) {
        tratarTeclado(' ', 0, 0);
        aguardarContatoNoTeste([] { verificarTesteGrafico(partida.tentativasRestantes() == 0, "ultima tentativa em andamento"); });
        etapaTesteGrafico = 8;
    } else if (etapaTesteGrafico == 8 && partida.estado() == EstadoPartida::Derrota) {
        verificarTesteGrafico(capturarTela("build/smoke-phase-defeat.ppm"), "captura derrota");
        tratarTeclado('3', 0, 0); tratarTeclado(' ', 0, 0);
        verificarTesteGrafico(parametros.curva == TipoCurva::Reta && !cobranca.emVoo() && !corrida.emCorrida() &&
                   partida.tentativasUsadas() == 3, "nao existe quarta tentativa");
        if (!cobranca.goleiro().pronto()) {
            tratarTeclado('r', 0, 0);
            verificarTesteGrafico(partida.estado() == EstadoPartida::Derrota, "reinicio aguarda retorno");
        }
        std::cout << "SMOKE_PHASE_DEFEAT=PASS\nSMOKE_NO_FOURTH_SHOT=PASS\n";
        etapaTesteGrafico = 9;
    } else if (etapaTesteGrafico == 9 && partida.podeContinuar()) {
        tratarTeclado('r', 0, 0);
        verificarTesteGrafico(partida.estado() == EstadoPartida::Preparacao && partida.indiceFase() == 0 &&
                   partida.tentativasRestantes() == 3 && parametros.curva == TipoCurva::Seno && entradaValida,
                   "reinicio restaura fase, tentativas e parametros iniciais");
        etapaTesteGrafico = 10;
    } else if (etapaTesteGrafico == 10) {
        verificarTesteGrafico(!partida.ultimaCobranca() && cobranca.percurso().empty(), "reinicio limpa historico");
        verificarTesteGrafico(capturarTela("build/smoke-phase-restart.ppm"), "captura reinicio");
        verificarTesteGrafico(goleiroCapturadoNoTeste, "goleiro defendeu durante teste");
        verificarTesteGrafico(quantidadeFaixasCapturadas == 5 && !faixaGol.ativa(), "cinco gols celebrados uma vez; reinicio limpa faixa");
        verificarTesteGrafico(corridasVerificadasNoTeste == 11 && !corrida.ativa(), "onze chutes com corrida e bola no contato");
        verificarTesteGrafico(goleiroLateralNoTeste && goleiroEspelhadoNoTeste, "goleiro usou lateral para +X e espelhada para -X");
        std::cout << "SMOKE_KEEPER_ANIMATION=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        verificarTesteGrafico(sorteiosComemoracao == 5 && cameraVoltouNoTeste && !encenacao.ativa(), "cinco comemoracoes diferentes e camera restaurada");
        std::cout << "SMOKE_GOAL_ANIMATION=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        verificarTesteGrafico(sorteiosDerrota == 5 && deitadoNoTeste, "cinco erros com agachado/cabisbaixo e derrota da campanha deitado");
        std::cout << "SMOKE_DEFEAT_ANIMATION=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_KICK_RUNUP=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_GOAL_CELEBRATION=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_SPORTS_PANEL=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_CAMPAIGN_RESTART=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_INPUT_AND_RESIZE=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_PREVIEW_AND_HISTORY=" << (codigoSaidaTesteGrafico == 0 ? "PASS" : "FAIL") << '\n';
        testeGraficoConcluido = true;
        glutLeaveMainLoop();
    }
    if (++quadroTesteGrafico > 4000) {
        std::cerr << "SMOKE_TIMEOUT_STAGE=" << etapaTesteGrafico << '\n';
        codigoSaidaTesteGrafico = 1;
        glutLeaveMainLoop();
    }
}

void exibir() {
    glClearColor(0.063f, 0.106f, 0.125f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (telaAtual == TelaJogo::Inicial) {
        desenharMundo(0, altura, 0);
        prepararDesenho2D();
        tela::desenharTelaInicial(disposicaoTelaInicial(), comoJogarAberto, !modelosProntos, audio::available(), audio::muted());
        if (!modelosProntos) telaCarregandoExibida = true;
    } else {
        const auto painel = disposicao();
        cameraDesenhada = cameraEncenacaoAtiva() ? cameraEncenacao : camera;
        desenharMundo(painel.baseViewport, painel.alturaViewport, cameraDesenhada);
        projetarBola();
        desenharInterface();
    }
    if (testeGrafico) executarEtapaTesteGrafico();
    glutSwapBuffers();
}

void redimensionar(int w, int h) {
    largura = std::max(w, 1); altura = std::max(h, 1);
    escalaInterface = disposicao().escala;
}

void tratarTecladoTelaInicial(unsigned char tecla) {
    if (tecla == 'm' || tecla == 'M') { alternarSom(); return; }
    if (tecla == 27) {
        if (comoJogarAberto) comoJogarAberto = false;
        else glutLeaveMainLoop();
    } else if (tecla == '\r' || tecla == '\n') iniciarCampanha();
    glutPostRedisplay();
}

void tratarMouseTelaInicial(double x, double y) {
    const auto l = disposicaoTelaInicial();
    if (!comoJogarAberto && l.som().contem(x, y)) { alternarSom(); return; }
    if (comoJogarAberto) {
        if (l.voltarComoJogar().contem(x, y) || !l.cartaoComoJogar().contem(x, y)) comoJogarAberto = false;
    } else if (l.jogar().contem(x, y)) iniciarCampanha();
    else if (l.comoJogar().contem(x, y)) comoJogarAberto = true;
    else if (l.sair().contem(x, y)) glutLeaveMainLoop();
    glutPostRedisplay();
}

void tratarTeclado(unsigned char tecla, int, int) {
    if (telaAtual == TelaJogo::Inicial) { tratarTecladoTelaInicial(tecla); return; }
    if (tecla == 'm' || tecla == 'M') { alternarSom(); return; }
    if (tecla == 27) {
        // Esc: fecha a ficha, depois o painel do chip (saindo da edicao); so entao encerra.
        if (historicoAberto) historicoAberto = false;
        else if (menuAberto != tela::semMenu || foco >= 0) fecharMenu();
        else glutLeaveMainLoop();
        glutPostRedisplay(); return;
    }
    if (foco >= 0 && edicaoLiberada()) {
        if (tecla == '\t' || tecla == '\r') {
            foco = tecla == '\r' ? -1 : proximoCampo(foco);
            if (foco >= 0) menuAberto = foco;
            selecionarTudo = true;
        } else if (tecla == 8 || tecla == 127) {
            if (selecionarTudo) entrada[foco].clear();
            else if (!entrada[foco].empty()) entrada[foco].pop_back();
            selecionarTudo = false; validarEntrada();
        } else if ((tecla >= '0' && tecla <= '9') || tecla == '.' || tecla == ',' || tecla == '-' || tecla == '+') {
            if (selecionarTudo) entrada[foco].clear();
            selecionarTudo = false;
            if (entrada[foco].size() < 16) entrada[foco].push_back(static_cast<char>(tecla));
            validarEntrada();
        }
        glutPostRedisplay(); return;
    }
    if (tecla == '1') escolherFuncao(TipoCurva::Reta);
    if (tecla == '2') escolherFuncao(TipoCurva::Quadratica);
    if (tecla == '3') escolherFuncao(TipoCurva::Seno);
    if (tecla == ' ') cobrar();
    if (tecla == 'r' || tecla == 'R') executarProximaAcao();
    if (tecla == 'v' || tecla == 'V') camera = (camera + 1) % quantidadeCameras;
    if (tecla == 'd' || tecla == 'D') mostrarVolumes = !mostrarVolumes;
    if (tecla == 'h' || tecla == 'H') mostrarRastro = !mostrarRastro;
    if (tecla == 'f' || tecla == 'F') alternarMenu(tela::menuFuncao);
    // T: na terceira fase abre (ou fecha) os paineis de altura, no lugar da antiga aba Altura.
    if ((tecla == 't' || tecla == 'T') && edicaoLiberada() && alturaAjustavel()) {
        if (menuAberto == 2 || menuAberto == 3) fecharMenu(); else abrirMenu(2);
    }
    if (tecla == '\t' && edicaoLiberada()) {
        foco = proximoCampo(menuAberto >= 0 ? menuAberto : -1);
        menuAberto = foco; selecionarTudo = true;
    }
    glutPostRedisplay();
}

void tratarTeclaEspecial(int tecla, int, int) {
    if (telaAtual == TelaJogo::Inicial) return;
    // Cima/baixo ajustam o campo em edicao ou, sem foco, o campo do painel aberto.
    int campoAjustado = foco >= 0 ? foco : menuAberto;
    if (campoAjustado >= 0 && (tecla == GLUT_KEY_UP || tecla == GLUT_KEY_DOWN)) {
        alterarParametro(campoAjustado, tecla == GLUT_KEY_UP ? 1 : -1);
        glutPostRedisplay(); return;
    }
    if (foco >= 0) { glutPostRedisplay(); return; }
    if (tecla == GLUT_KEY_LEFT) alterarMira(-0.5);
    if (tecla == GLUT_KEY_RIGHT) alterarMira(0.5);
    glutPostRedisplay();
}

void arrastarParametro(int indice, double x) {
    if (!edicaoLiberada() || !campoHabilitado(indice)) return;
    auto r = deslizante(indice);
    const auto faixa = tela::faixaCampo(indice, parametros.curva);
    double valor = faixa.inferior + std::clamp((x - r.x) / r.largura, 0.0, 1.0) * (faixa.superior - faixa.inferior);
    valor = std::clamp(faixa.inferior + std::round((valor - faixa.inferior) / faixa.passo) * faixa.passo, faixa.inferior, faixa.superior);
    entrada[indice] = formatarNumero(valor); validarEntrada();
}

void tratarArraste(int px, int) {
    if (campoArrastado >= 0) { arrastarParametro(campoArrastado, px / escalaInterface); glutPostRedisplay(); }
}

void tratarMouse(int botaoMouse, int estado, int px, int py) {
    if (botaoMouse != GLUT_LEFT_BUTTON) return;
    if (estado == GLUT_UP) { campoArrastado = -1; return; }
    double x = px / escalaInterface, y = py / escalaInterface;
    if (telaAtual == TelaJogo::Inicial) { tratarMouseTelaInicial(x, y); return; }
    const auto painel = disposicao();
    if (historicoAberto && painel.cartaoHistorico().contem(x, y)) {
        if (painel.rastroHistorico().contem(x, y)) mostrarRastro = !mostrarRastro;
        glutPostRedisplay(); return;
    }
    // Painel aberto por um chip: funcao, -/+, valor editavel e deslizante.
    if (edicaoLiberada() && menuAberto != tela::semMenu && painelMenu().contem(x, y)) {
        if (menuAberto == tela::menuFuncao) {
            for (int i = 0; i < 3; ++i) if (botaoFuncao(i).contem(x, y)) escolherFuncao(static_cast<TipoCurva>(i));
        } else {
            const int i = menuAberto;
            if (botaoIncrementar(i).contem(x, y)) alterarParametro(i, 1);
            else if (botaoDecrementar(i).contem(x, y)) alterarParametro(i, -1);
            else if (campo(i).contem(x, y)) { foco = i; selecionarTudo = true; }
            else if (deslizante(i).contem(x, y)) { campoArrastado = i; foco = -1; arrastarParametro(i, x); }
            else foco = -1;
        }
        glutPostRedisplay(); return;
    }
    if (painel.som().contem(x, y)) alternarSom();
    else if (painel.historico().contem(x, y) && (cobranca.emVoo() || partida.ultimaCobranca())) {
        historicoAberto = !historicoAberto; foco = -1;
    } else if (botaoRastro().contem(x, y)) { mostrarRastro = !mostrarRastro; foco = -1; }
    else if (botaoCamera().contem(x, y)) { camera = (camera + 1) % quantidadeCameras; foco = -1; }
    else if (telaResultado() && !faixaGol.ativa() && botaoResultado().contem(x, y)) executarProximaAcao();
    else if (partida.estado() == EstadoPartida::TentativaEncerrada && botaoContinuar().contem(x, y)) executarProximaAcao();
    else if (botaoCobrar().contem(x, y)) {
        if (edicaoLiberada()) cobrar(); else executarProximaAcao();
    } else if (edicaoLiberada()) {
        // Clicar no chip abre seu painel (ou fecha, se ja aberto); clicar fora dos controles fecha.
        bool chipClicado = false;
        for (int m : chipsVisiveis()) if (chip(m).contem(x, y)) { alternarMenu(m); chipClicado = true; break; }
        if (!chipClicado) fecharMenu();
    }
    glutPostRedisplay();
}

// Callback GLUT: mede o tempo, atualiza a partida e solicita o desenho do novo estado.
void atualizarTempo(int) {
    auto agora = std::chrono::steady_clock::now();
    double tempoDecorrido = std::chrono::duration<double>(agora - instanteAnterior).count();
    instanteAnterior = agora;
    // Pausas longas nao fazem a bola saltar: descarta-se tempo acima de 50 ms.
    double passo = testeGrafico ? 1.0 / 60.0 : std::min(tempoDecorrido, 0.05);
    if (!modelosProntos && telaCarregandoExibida) {
        models::loadGameModels(); modelosProntos = true;
        instanteAnterior = std::chrono::steady_clock::now(); passo = 0;
    }
    auto antes = partida.estado();
    double resto = passo;
    // O passo e dividido no contato: a bola sai exatamente no quadro 31 do chute.
    if (corrida.emCorrida() && corrida.ateContato() <= resto + 1e-9) {
        const double ateContato = std::max(0.0, corrida.ateContato());
        partida.avancar(ateContato); corrida.avancar(ateContato);
        if (entradaValida && partida.iniciarCobranca(parametros)) { corrida.lancar(); audio::playEffect(somChute); }
        else corrida.encerrar();
        resto -= ateContato;
    }
    partida.avancar(resto); corrida.avancar(resto);
    // Bola de volta a preparacao (proxima tentativa, fase ou reinicio): cobrador parado.
    if (corrida.lancada() && !cobranca.emVoo() && !cobranca.encerrada()) corrida.encerrar();
    if (encenacao.ativa() && !cobranca.emVoo() && !cobranca.encerrada()) encenacao.encerrar();
    relogioAnimacao += passo;
    animadorGoleiro.atualizar(passo, cobranca.goleiro().noAr(), cobranca.goleiro().velocidade());
    atualizarPerseguicao(passo);
    const double passoFaixa = testeGrafico ? passo : tempoDecorrido;
    encenacao.avancar(passoFaixa);
    const bool golAgora = antes == EstadoPartida::BolaEmVoo &&
        (partida.estado() == EstadoPartida::FaseConcluida || partida.estado() == EstadoPartida::Vitoria) &&
        cobranca.resultado().tipoResultado == ResultadoCobranca::Gol;
    const bool erroAgora = antes == EstadoPartida::BolaEmVoo &&
        (partida.estado() == EstadoPartida::TentativaEncerrada || partida.estado() == EstadoPartida::Derrota);
    if (golAgora) {
        iniciarComemoracao();
        audio::playEffect(somVinheta);
    } else if (erroAgora) {
        iniciarDerrota(partida.estado() == EstadoPartida::Derrota);
        audio::playEffect(somVaia);
    }
    faixaGol.atualizar(passoFaixa, antes, partida,
                       models::gameModelsLoaded() && encenacao.comemoracao() ? cena::duracao(encenacao.animacao())
                                                                             : tela::FaixaGol::duracaoPadrao);
    atualizarCameraEncenacao(passo);
    // A verificacao tambem pode usar uma janela oculta, sem depender de eventos
    // de exposicao do Windows para renderizar/ler o framebuffer real.
    if (testeGrafico) exibir(); else glutPostRedisplay();
    glutTimerFunc(16, atualizarTempo, 0);
}
} // namespace

int main(int quantidadeArgumentos, char** argumentos) {
    for (int i = 1; i < quantidadeArgumentos; ++i) if (std::string(argumentos[i]) == "--smoke-test") testeGrafico = true;
    int quantidadeArgumentosGlut = 1;
    glutInit(&quantidadeArgumentosGlut, argumentos);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(largura, altura);
    glutCreateWindow("Kick Function");
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);
    GLfloat ambiente[]{0.28f, 0.30f, 0.32f, 1};
    GLfloat difusa[]{0.85f, 0.86f, 0.78f, 1};
    GLfloat especular[]{0.25f, 0.25f, 0.25f, 1};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambiente);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, difusa);
    glLightfv(GL_LIGHT0, GL_SPECULAR, especular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, especular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 24);
    std::cout << "GL_VENDOR=" << glGetString(GL_VENDOR) << '\n'
              << "GL_RENDERER=" << glGetString(GL_RENDERER) << '\n'
              << "GL_VERSION=" << glGetString(GL_VERSION) << std::endl;
    prepararTextura(); tela::prepararFonte(); atualizarPrevia();
    glutDisplayFunc(testeGrafico ? +[] {} : exibir); glutReshapeFunc(redimensionar);
    // Na verificacao grafica as entradas sao simuladas: teclas e cliques reais na janela sao ignorados.
    if (!testeGrafico) {
        glutKeyboardFunc(tratarTeclado); glutSpecialFunc(tratarTeclaEspecial); glutMouseFunc(tratarMouse); glutMotionFunc(tratarArraste);
    }
    // Som: desligado no --smoke-test (o dispositivo nem e aberto). Falhas so avisam.
    if (testeGrafico) std::cout << "Audio: desligado no --smoke-test\n";
    else if (audio::init()) {
        somHino = audio::findSound("hino_inicio.mp3");
        somVinheta = audio::findSound("vinheta_gol.mp3");
        somTorcida = audio::findSound("torcida_ambiente.mp3");
        somChute = audio::findSound("chute.mp3");
        somVaia = audio::findSound("vaia.mp3");
        audio::playMusic(somHino, true);
    }
    glutTimerFunc(16, atualizarTempo, 0);
    glutMainLoop();
    audio::shutdown();
    if (testeGrafico && !testeGraficoConcluido && codigoSaidaTesteGrafico == 0) {
        std::cerr << "SMOKE_FAIL=janela fechada antes do fim (etapa " << etapaTesteGrafico << ")\n";
        return 1;
    }
    return codigoSaidaTesteGrafico;
}
