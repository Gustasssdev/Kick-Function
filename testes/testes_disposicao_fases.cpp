#include "../src/partida.hpp"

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
void finalizar(Partida& partida, const ParametrosCobranca& parametros, int taxaQuadros = 60) {
    partida.avancar(4);
    verificar(partida.iniciarCobranca(parametros), "lancar tentativa da campanha");
    int quadros = 0;
    while (partida.estado() == EstadoPartida::BolaEmVoo && quadros++ < taxaQuadros * 10) partida.avancar(1.0 / taxaQuadros);
    verificar(partida.estado() != EstadoPartida::BolaEmVoo, "tentativa tem resultado");
}
}

int main() {
    try {
        auto fases = criarCampanhaInicial();
        verificar(fases.size() == 5 && fases[1].id == "lateral-esquerda" &&
              fases[2].id == "cobranca-angulo", "cinco fases sem lateral duplicada");
        const std::vector<DefinicaoFase> tutoriais(fases.begin(), fases.begin() + 2);
        const auto& esquerda = fases[1].cenario;
        verificar(esquerda.mundo.xInicial == -6 && esquerda.adversarios.size() == 4, "posicao lateral e barreira compacta");
        const auto& anteriorTeste = fases[0].cenario.goleiro;
        verificar(esquerda.goleiro.velocidadeMaxima == anteriorTeste.velocidadeMaxima && esquerda.goleiro.tempoReacao == anteriorTeste.tempoReacao &&
              esquerda.goleiro.distanciaPercepcao == anteriorTeste.distanciaPercepcao && esquerda.goleiro.antecipacao == anteriorTeste.antecipacao,
              "dificuldade do goleiro preservada");
        ParametrosCobranca curva; curva.curva = TipoCurva::Quadratica; curva.parametroLateral = 8; curva.miraGraus = -11.5;
        verificar(parametrosValidos(curva), "solucao usa limites de entrada existentes");
        auto inicio = calcularPosicao(curva, esquerda.mundo, 0);
        verificar(inicio.x == -6 && inicio.z == 24 && inicio.y == esquerda.mundo.raio, "bola ancorada na origem lateral");
        Mundo textoCentralizado = esquerda.mundo; textoCentralizado.xInicial = 0;
        bool translacao = true;
        for (double u : {0., .25, .5, .75, 1.}) {
            auto a = calcularPosicao(curva, esquerda.mundo, u), b = calcularPosicao(curva, textoCentralizado, u);
            translacao &= std::abs(a.x - b.x + 6) < 1e-10 && a.y == b.y && a.z == b.z;
        }
        verificar(translacao, "origem desloca a trajetoria sem alterar forma, altura ou dominio");
        auto final = calcularPosicao(curva, esquerda.mundo, 1);
        ParametrosCobranca direto; direto.curva = TipoCurva::Reta;
        direto.miraGraus = std::atan((final.x - esquerda.mundo.xInicial) / esquerda.mundo.distancia) * 180 / pi;
        verificar(primeiroEvento(direto, esquerda, 0, 1.2).tipoResultado == ResultadoCobranca::Adversario,
              "reta para o mesmo ponto de chegada bate na barreira");
        int bloqueada = 0;
        const double maisADireita = esquerda.mundo.xInicial + esquerda.mundo.distancia * std::tan(20 * pi / 180) - .01;
        for (int i = 0; i <= 200; ++i) {
            double alvo = -3.45 + (maisADireita + 3.45) * i / 200.;
            direto.miraGraus = std::atan((alvo - esquerda.mundo.xInicial) / esquerda.mundo.distancia) * 180 / pi;
            if (parametrosValidos(direto) && primeiroEvento(direto, esquerda, 0, 1.2).tipoResultado == ResultadoCobranca::Adversario) ++bloqueada;
        }
        verificar(bloqueada == 201, "amostragem de rotas retas encontra a barreira");
        std::cout << "WALL_STRAIGHT_SAMPLES=" << bloqueada << "/201\n";
        double bordaExterna = 100;
        for (auto adversario : esquerda.adversarios) bordaExterna = std::min(bordaExterna, caixaAdversario(adversario).minimo.x);
        bool fora = true;
        for (double u = .36; u <= .45; u += .005)
            fora &= calcularPosicao(curva, esquerda.mundo, u).x + esquerda.mundo.raio < bordaExterna;
        verificar(fora, "quadratica passa pela extremidade externa esquerda");
        Evento fim;
        auto pontos = gerarPrevia(curva, esquerda, fim);
        verificar(fim.tipoResultado == ResultadoCobranca::Chao && pontos.front().x == -6, "previa livre contorna barreira e permanece ancorada");
        verificar(primeiroEvento(fases[1].parametrosIniciais, esquerda, 0, 1.2).tipoResultado == ResultadoCobranca::Adversario,
              "preparacao inicial mostra o desafio da barreira");

        for (int taxaQuadros : {30, 60, 144}) {
            Partida campanha(tutoriais); // Regressao isolada das duas fases de introducao.
            finalizar(campanha, fases[0].parametrosIniciais, taxaQuadros);
            verificar(campanha.estado() == EstadoPartida::FaseConcluida, "gol na primeira libera segunda");
            campanha.avancar(4);
            verificar(campanha.proximaFase() && campanha.tentativasRestantes() == 3, "segunda inicia com tres tentativas");
            finalizar(campanha, fases[1].parametrosIniciais, taxaQuadros);
            verificar(campanha.cobranca().resultado().tipoResultado == ResultadoCobranca::Adversario && campanha.tentativasRestantes() == 2,
                  "chute direto perde uma tentativa");
            verificar(campanha.proximaTentativa(), "nova preparacao na fase lateral");
            finalizar(campanha, curva, taxaQuadros);
            verificar(campanha.estado() == EstadoPartida::Vitoria && campanha.cobranca().resultado().tipoResultado == ResultadoCobranca::Gol &&
                  campanha.tentativasRestantes() == 1, "quadratica conclui catalogo isolado de duas introdutorias");
            verificar(!campanha.proximaFase() && !campanha.iniciarCobranca(curva), "catalogo isolado encerrado nao aceita chute extra");
            campanha.avancar(4);
            verificar(campanha.reiniciarCampanha() && campanha.indiceFase() == 0 && campanha.tentativasRestantes() == 3,
                  "reinicio retorna a primeira fase");
        }
        Partida falhou(tutoriais);
        finalizar(falhou, fases[0].parametrosIniciais); falhou.avancar(4); falhou.proximaFase();
        for (int tentativa = 0; tentativa < 3; ++tentativa) {
            finalizar(falhou, fases[1].parametrosIniciais);
            if (tentativa < 2) falhou.proximaTentativa();
        }
        falhou.avancar(4);
        verificar(falhou.estado() == EstadoPartida::Derrota && !falhou.iniciarCobranca(curva) && falhou.reiniciarCampanha() &&
              falhou.indiceFase() == 0 && falhou.tentativasRestantes() == 3, "derrota lateral reinicia pela primeira");
        std::cout << "PASS: " << verificacoes << " verificacoes de barreira lateral e campanha introdutoria.\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FAIL: " << erro.what() << '\n';
        return 1;
    }
}
