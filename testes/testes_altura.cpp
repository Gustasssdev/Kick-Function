#include "../src/partida.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

using namespace falta;
namespace {
int verificacoes = 0;
void verificar(bool condicao, const std::string& mensagem) {
    ++verificacoes;
    if (!condicao) throw std::runtime_error(mensagem);
}
bool proximoDe(double a, double b, double e = 1e-7) { return std::abs(a - b) < e; }
Cobranca simular(const ParametrosCobranca& p, const Cenario& cenario, int taxaQuadros = 60) {
    Cobranca cobranca;
    verificar(cobranca.iniciarCobranca(p), "parametros numericos validos podem ser disparados");
    for (int i = 0; cobranca.emVoo() && i < taxaQuadros * 8; ++i) cobranca.avancar(1.0 / taxaQuadros, cenario);
    verificar(cobranca.encerrada(), "tentativa encerra");
    return cobranca;
}
}

int main() {
    try {
        auto fases = criarCampanhaInicial();
        const auto& cenario = fases[2].cenario;
        verificar(fases.size() == 5 && cenario.mundo.alturaAjustavel && cenario.goleiro.saltoHabilitado &&
              cenario.adversariosMoveis.empty(), "terceira combina altura, barreira fixa e goleiro com salto");
        bool demaisFixos = true;
        for (std::size_t i : {0u, 1u, 3u, 4u})
            demaisFixos &= !fases[i].cenario.mundo.alturaAjustavel && !fases[i].cenario.goleiro.saltoHabilitado;
        verificar(demaisFixos, "altura e goleiro anteriores preservados nas demais fases");
        ParametrosCobranca canto;
        canto.curva = TipoCurva::Quadratica; canto.parametroLateral = 8; canto.miraGraus = -12.5;
        canto.alturaA = -6; canto.alturaB = 8;
        verificar(parametrosValidos(canto), "solucao dentro dos limites");
        for (double invalidoTeste : {0., 1., -12.1, -0.5, std::numeric_limits<double>::infinity()}) {
            auto p = canto; p.alturaA = invalidoTeste;
            verificar(!parametrosValidos(p), "A vertical invalido rejeitado");
        }
        for (double invalidoTeste : {0., -1., 12.1, std::numeric_limits<double>::quiet_NaN()}) {
            auto p = canto; p.alturaB = invalidoTeste;
            verificar(!parametrosValidos(p), "B vertical invalido rejeitado");
        }
        auto minimoValor = canto; minimoValor.alturaA = -12; minimoValor.alturaB = 1;
        auto maximoValor = canto; maximoValor.alturaA = -1; maximoValor.alturaB = 12;
        verificar(parametrosValidos(minimoValor) && parametrosValidos(maximoValor), "extremos numericos aceitos mesmo quando nao marcam");

        const auto& w = cenario.mundo;
        auto inicio = calcularPosicao(canto, w, 0);
        verificar(proximoDe(inicio.x, -6) && inicio.y == w.raio && inicio.z == 24, "C=r ancora bola no chao");
        double progressoPico = -canto.alturaB / (2 * canto.alturaA);
        auto pico = calcularPosicao(canto, w, progressoPico);
        verificar(proximoDe(progressoPico, 2.0 / 3) && pico.y > w.alturaGol, "pico acima do travessao antes da chegada");
        const double cruzamento = 1 + w.raio / w.distancia;
        auto gol = calcularPosicao(canto, w, cruzamento);
        verificar(gol.y + w.raio < w.alturaGol && gol.y > 1.9 && std::abs(gol.x) > 3 &&
              std::abs(gol.x) + w.raio < w.larguraGol / 2, "bola inteira entra perto do canto superior");
        bool fora = true;
        for (double u = .399; u <= .435; u += .003)
            fora &= calcularPosicao(canto, w, u).x + w.raio < caixaAdversario(cenario.adversarios.front()).minimo.x;
        verificar(fora && calcularPosicao(canto, w, 1.0 / 3).y - w.raio > 1.88,
              "solucao passa por fora da barreira e por cima da cobertura externa");
        auto mudou = canto; mudou.alturaA = -8;
        verificar(!proximoDe(calcularPosicao(mudou, w, .5).y, calcularPosicao(canto, w, .5).y) &&
              !proximoDe(progressoPouso(mudou, w), progressoPouso(canto, w)), "A altera arco e pouso");
        mudou = canto; mudou.alturaB = 9;
        verificar(!proximoDe(calcularPosicao(mudou, w, .5).y, calcularPosicao(canto, w, .5).y) &&
              !proximoDe(progressoPouso(mudou, w), progressoPouso(canto, w)), "B altera arco e pouso");
        verificar(proximoDe(calcularPosicao(canto, fases[1].cenario.mundo, .6).y, calcularPosicao(ParametrosCobranca{}, fases[1].cenario.mundo, .6).y),
              "altura personalizada nao vaza para fase automatica");

        Cenario vazio = cenario; vazio.adversarios.clear(); vazio.goleiro.habilitado = false;
        auto antecipado = canto; antecipado.alturaA = -12; antecipado.alturaB = 3;
        auto noChao = primeiroEvento(antecipado, vazio, 0, 1.2);
        verificar(noChao.tipoResultado == ResultadoCobranca::Chao && proximoDe(noChao.progresso, .25) && proximoDe(noChao.posicao.y, w.raio),
              "pouso usa raiz real da quadratica, sem depender do antigo u=1.2");
        Evento fim;
        auto pontos = gerarPrevia(antecipado, vazio, fim);
        verificar(fim.tipoResultado == ResultadoCobranca::Chao && proximoDe(pontos.back().z, 18) && proximoDe(pontos.back().y, w.raio),
              "previa termina no mesmo chao do voo");
        gerarPrevia(maximoValor, vazio, fim);
        verificar(fim.tipoResultado == ResultadoCobranca::Nenhum, "limite de desenho nao inventa contato em arco longo");

        ParametrosCobranca inferior = canto; inferior.alturaA = -4; inferior.alturaB = 4.8;
        verificar(primeiroEvento(inferior, cenario, 0, 1.2).tipoResultado == ResultadoCobranca::Adversario, "arco baixo encontra a barreira");
        auto superior = canto; superior.alturaB = 9;
        verificar(simular(superior, cenario).resultado().tipoResultado == ResultadoCobranca::Fora, "altura excessiva passa acima do gol");
        auto quadro = canto; quadro.alturaB = 8.3;
        verificar(simular(quadro, cenario).resultado().tipoResultado == ResultadoCobranca::Trave, "contato com travessao precede gol");
        verificar(simular(antecipado, cenario).resultado().tipoResultado == ResultadoCobranca::Chao, "arco curto toca chao antes da barreira");

        Goleiro goleiro;
        auto configuracao = cenario.goleiro;
        ObservacaoBola bola{{0, 2.4, 3}, {0, -.5, -8}};
        constexpr double passoTempo = 1.0 / 120;
        goleiro.avancar(1, bola, configuracao, w);
        verificar(goleiro.pronto() && goleiro.elevacao() == 0, "nao salta antes da cobranca");
        goleiro.iniciarCobranca();
        auto distante = bola; distante.posicao.z = 18;
        goleiro.avancar(.5, distante, configuracao, w);
        verificar(!goleiro.saltou() && goleiro.estado() == EstadoGoleiro::Observando, "nao antecipa percepcao");
        for (int i = 0; i < 33; ++i) goleiro.avancar(passoTempo, bola, configuracao, w);
        verificar(!goleiro.saltou() && goleiro.estado() == EstadoGoleiro::Reagindo, "atraso de reacao vale para salto");
        goleiro.avancar(passoTempo, bola, configuracao, w);
        verificar(!goleiro.saltou(), "transicao de reacao nao salta no mesmo passo");
        goleiro.avancar(passoTempo, bola, configuracao, w);
        verificar(goleiro.saltou() && goleiro.noAr(), "observacao alta proxima inicia salto");
        double elevacaoMaxima = 0;
        for (int i = 0; i < 140; ++i) {
            goleiro.avancar(passoTempo, bola, configuracao, w);
            elevacaoMaxima = std::max(elevacaoMaxima, goleiro.elevacao());
        }
        verificar(elevacaoMaxima > .6 && elevacaoMaxima <= configuracao.elevacaoSalto + 1e-10 && !goleiro.noAr() && goleiro.elevacao() == 0,
              "altura limitada, aterrissagem e um salto por tentativa");
        goleiro.encerrarCobranca();
        goleiro.avancar(2, std::nullopt, configuracao, w);
        verificar(goleiro.pronto(), "pousado e recuperado fica pronto");

        auto central = canto; central.curva = TipoCurva::Reta; central.miraGraus = 14;
        auto semSalto = cenario; semSalto.goleiro.saltoHabilitado = false;
        verificar(simular(central, semSalto).resultado().tipoResultado == ResultadoCobranca::Gol, "bola central alta supera goleiro sem salto");
        for (int taxaQuadros : {30, 60, 144}) {
            auto defendida = simular(central, cenario, taxaQuadros);
            verificar(defendida.resultado().tipoResultado == ResultadoCobranca::Defesa && defendida.goleiro().saltou() && defendida.goleiro().elevacao() > 0,
                  "mesma bola defendida por contato durante salto");
            verificar(!defendida.goleiro().pronto(), "defesa em voo exige pouso antes de reinicio");
            defendida.reiniciar();
            verificar(defendida.goleiro().noAr(), "preparar bola preserva salto em andamento");
            defendida.avancar(4, cenario);
            verificar(defendida.goleiro().pronto() && defendida.goleiro().elevacao() == 0, "retorna ao chao e ao centro");
            auto marcouGol = simular(canto, cenario, taxaQuadros);
            verificar(marcouGol.resultado().tipoResultado == ResultadoCobranca::Gol && marcouGol.goleiro().saltou(), "canto supera salto sem gol sorteado");
        }
        auto emPe = primeiroEventoGoleiro(central, cenario, .94, .995, 0, 0);
        auto subindo = primeiroEventoGoleiro(central, cenario, .94, .995, 0, 0, 0, .65);
        verificar(emPe.tipoResultado == ResultadoCobranca::Nenhum && subindo.tipoResultado == ResultadoCobranca::Defesa,
              "colisao relativa inclui movimento em Y");
        auto caixaElevada = caixaGoleiro(0, configuracao, .5);
        verificar(caixaElevada.minimo.y == .5 && proximoDe(caixaElevada.maximo.y, 2.4), "volume inteiro acompanha altura do corpo");

        auto invalidoTeste = fases; invalidoTeste[2].cenario.goleiro.duracaoSalto = 0;
        bool rejeitado = false;
        try { Partida invalido(invalidoTeste); } catch (const std::invalid_argument&) { rejeitado = true; }
        verificar(rejeitado, "salto com duracao invalida rejeitado");
        std::cout << "PASS: " << verificacoes << " verificacoes de altura, travessao, chao e salto reativo.\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FAIL: " << erro.what() << '\n';
        return 1;
    }
}
