#include "../src/mecanica.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace falta;
namespace {
int verificacoes = 0;
void verificar(bool condicao, const std::string& mensagem) {
    ++verificacoes;
    if (!condicao) throw std::runtime_error(mensagem);
}
bool proximoDe(double a, double b, double tolerancia = 1e-7) {
    return std::abs(a - b) <= tolerancia;
}
}

int main() {
    try {
        verificar(interpretarNumero("2,75") && proximoDe(*interpretarNumero("2,75"), 2.75), "virgula decimal");
        verificar(interpretarNumero("-.5") && proximoDe(*interpretarNumero("-.5"), -0.5), "decimal negativo");
        verificar(interpretarNumero("+3.2") && proximoDe(*interpretarNumero("+3.2"), 3.2), "sinal positivo");
        for (const auto& invalidoTeste : {"", "-", "+", "1.", "1,", "NaN", "inf", "1,2.3", "2e3", "3x"})
            verificar(!interpretarNumero(invalidoTeste), std::string("rejeitar entrada: ") + invalidoTeste);
        verificar(!interpretarNumero(std::string(500, '9')), "overflow");

        Cenario cenario;
        ParametrosCobranca p;
        verificar(parametrosValidos(p), "parametros iniciais");
        p.frequencia = 3;
        verificar(!parametrosValidos(p), "frequencia fora da faixa");
        p.frequencia = .75;
        p.parametroLateral = 6;
        verificar(!parametrosValidos(p), "amplitude fora da faixa");
        p.parametroLateral = 1;
        p.frequencia = 1;
        for (double u : {0.0, .25, .5, .75, 1.0}) {
            Vetor3 ponto = calcularPosicao(p, cenario.mundo, u);
            verificar(proximoDe(ponto.x, std::sin(2 * pi * u)), "seno lateral");
            verificar(proximoDe(ponto.y, cenario.mundo.raio + 4 * u * (1.2 - u)), "altura independente");
            verificar(proximoDe(ponto.z, 24 * (1 - u)), "avanco em Z");
        }
        Vetor3 inicio = calcularPosicao(p, cenario.mundo, 0);
        verificar(proximoDe(inicio.x, 0) && proximoDe(inicio.y, cenario.mundo.raio) && proximoDe(inicio.z, 24), "ancoragem");
        verificar(proximoDe(calcularPosicao(p, cenario.mundo, .6).y, 1.58), "pico do arco automatico");
        verificar(proximoDe(calcularPosicao(p, cenario.mundo, 1.2).y, cenario.mundo.raio), "chao apos o gol");
        p.curva = TipoCurva::Quadratica; p.parametroLateral = -4;
        verificar(proximoDe(calcularPosicao(p, cenario.mundo, .5).x, -1), "quadratica lateral");

        CaixaAlinhada unidade{{0, 0, 0}, {1, 1, 1}};
        auto contatoDetectado = contatoEsferaCaixa({-1, .5, .5}, {2, .5, .5}, .1, unidade);
        verificar(contatoDetectado && proximoDe(*contatoDetectado, .3), "primeiro contato varrido");
        verificar(!contatoEsferaCaixa({-1, 1.2, 1.2}, {2, 1.2, 1.2}, .25, unidade),
              "quina nao deve virar caixa expandida");
        verificar(contatoEsferaCaixa({-1, 1.1, .5}, {2, 1.1, .5}, .1, unidade).has_value(), "tangencia");
        auto sobreposicao = contatoEsferaCaixa({.5, .5, .5}, {.6, .5, .5}, .1, unidade);
        verificar(sobreposicao && proximoDe(*sobreposicao, 0), "inicio dentro da caixa");

        p = {};
        Evento gol = primeiroEvento(p, cenario, 0, 1.3);
        verificar(gol.tipoResultado == ResultadoCobranca::Gol, "solucao inicial deve passar pelos adversarios");
        verificar(proximoDe(gol.progresso, 1 + cenario.mundo.raio / cenario.mundo.distancia), "esfera inteira cruza");
        Cenario vazio = cenario; vazio.adversarios.clear();
        verificar(primeiroEvento(p, vazio, 0, 1.0).tipoResultado == ResultadoCobranca::Nenhum,
              "centro na linha ainda nao e gol");
        p.curva = TipoCurva::Reta;
        verificar(primeiroEvento(p, cenario, 0, 1.3).tipoResultado == ResultadoCobranca::Adversario, "reta bloqueada");
        p.miraGraus = 20;
        verificar(primeiroEvento(p, vazio, 0, 1.3).tipoResultado == ResultadoCobranca::Fora, "bola fora da abertura");
        p.miraGraus = std::atan(3.6 / 24.0) * 180.0 / pi;
        verificar(primeiroEvento(p, vazio, 0, 1.3).tipoResultado == ResultadoCobranca::Trave, "trave antes do gol");
        p = {};
        verificar(primeiroEvento(p, vazio, 0, 1.3, false).tipoResultado == ResultadoCobranca::Chao,
              "previa livre continua apos o gol ate o chao");

        Cenario oscilacao = vazio;
        oscilacao.adversarios = {{3, 18}};
        p.parametroLateral = 3; p.frequencia = 1;
        Evento contatoOscilante = primeiroEvento(p, oscilacao, 0, 1);
        verificar(contatoOscilante.tipoResultado == ResultadoCobranca::Adversario && contatoOscilante.progresso < .25,
              "detectar obstaculo entre extremos de um ciclo inteiro");
        Evento fim;
        auto pontos = gerarPrevia(p, oscilacao, fim);
        verificar(fim.tipoResultado == ResultadoCobranca::Adversario && proximoDe(pontos.back().x, fim.posicao.x),
              "previa termina no contato");
        double passo = passoSeguroProgresso(p, oscilacao.mundo);
        double maximoObservado = 0;
        for (double u = 0; u + passo <= 1.2; u += passo) {
            Vetor3 corda = (calcularPosicao(p, oscilacao.mundo, u) + calcularPosicao(p, oscilacao.mundo, u + passo)) * .5;
            Vetor3 erro = calcularPosicao(p, oscilacao.mundo, u + passo / 2) - corda;
            maximoObservado = std::max(maximoObservado, std::sqrt(erro.x * erro.x + erro.y * erro.y));
        }
        verificar(maximoObservado <= oscilacao.mundo.toleranciaColisao, "limite de erro da corda");

        double progressoResultado = -1;
        for (int taxaQuadros : {30, 60, 144}) {
            Cobranca cobranca;
            ParametrosCobranca origemTeste;
            cobranca.iniciarCobranca(origemTeste);
            origemTeste.parametroLateral = -5;
            verificar(proximoDe(cobranca.parametros().parametroLateral, 2.8), "parametros congelados no disparo");
            int quadros = 0;
            while (cobranca.emVoo() && ++quadros < taxaQuadros * 10) cobranca.avancar(1.0 / taxaQuadros, cenario);
            verificar(cobranca.resultado().tipoResultado == ResultadoCobranca::Gol, "gol independente do FPS");
            if (progressoResultado < 0) progressoResultado = cobranca.progresso();
            verificar(proximoDe(cobranca.progresso(), progressoResultado), "mesmo evento em diferentes FPS");
            double parada = cobranca.progresso();
            cobranca.avancar(10, cenario);
            verificar(proximoDe(cobranca.progresso(), parada), "evento encerra voo uma vez");
            cobranca.reiniciar();
            verificar(!cobranca.emVoo() && !cobranca.encerrada() && proximoDe(cobranca.progresso(), 0), "reinicio");
        }
        std::cout << "PASS: " << verificacoes << " verificacoes de matematica, entrada, colisoes e fluxo.\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FAIL: " << erro.what() << '\n';
        return 1;
    }
}
