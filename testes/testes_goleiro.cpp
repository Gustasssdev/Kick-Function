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
bool proximoDe(double a, double b, double toleranciaComparacao = 1e-7) { return std::abs(a - b) <= toleranciaComparacao; }
Cobranca simular(const ParametrosCobranca& p, const Cenario& cenario, int taxaQuadros = 60) {
    Cobranca cobranca;
    verificar(cobranca.iniciarCobranca(p), "lancar cobranca com goleiro pronto");
    for (int quadro = 0; cobranca.emVoo() && quadro < 10 * taxaQuadros; ++quadro)
        cobranca.avancar(1.0 / taxaQuadros, cenario);
    verificar(cobranca.encerrada(), "tentativa deve terminar");
    return cobranca;
}
}

int main() {
    try {
        Cenario cenario;
        const double passoTempo = 1.0 / 120.0;
        Goleiro goleiro;
        ObservacaoBola bola{{2, 1.2, 6}, {0, 0, -8}};
        goleiro.avancar(1, bola, cenario.goleiro, cenario.mundo);
        verificar(goleiro.pronto() && proximoDe(goleiro.x(), 0), "nao reage antes do chute");
        goleiro.iniciarCobranca();
        verificar(goleiro.estado() == EstadoGoleiro::Observando, "estado observando apos chute");
        auto longe = bola; longe.posicao.z = 18;
        goleiro.avancar(.5, longe, cenario.goleiro, cenario.mundo);
        verificar(goleiro.estado() == EstadoGoleiro::Observando && proximoDe(goleiro.x(), 0), "fora da percepcao");
        for (int i = 0; i < 33; ++i) goleiro.avancar(passoTempo, bola, cenario.goleiro, cenario.mundo);
        verificar(goleiro.estado() == EstadoGoleiro::Reagindo && proximoDe(goleiro.x(), 0), "respeitar atraso de 0.28 s");
        goleiro.avancar(passoTempo, bola, cenario.goleiro, cenario.mundo);
        verificar(goleiro.estado() == EstadoGoleiro::Defendendo && proximoDe(goleiro.x(), 0), "transicao sem antecipar movimento");
        goleiro.avancar(passoTempo, bola, cenario.goleiro, cenario.mundo);
        verificar(goleiro.x() > 0 && goleiro.x() <= cenario.goleiro.velocidadeMaxima * passoTempo + 1e-10, "velocidade limitada");
        verificar(proximoDe(goleiro.alvo(), 2), "alvo observado");
        bola.velocidade.x = -20;
        goleiro.avancar(passoTempo, bola, cenario.goleiro, cenario.mundo);
        verificar(proximoDe(goleiro.alvo(), -.8) && goleiro.velocidade() < 0, "corrigir direcao pela velocidade observada");
        bola.posicao.x = 100;
        bola.velocidade.x = 0;
        bool dentroVelocidade = true;
        for (int i = 0; i < 300; ++i) {
            double anterior = goleiro.x();
            goleiro.avancar(passoTempo, bola, cenario.goleiro, cenario.mundo);
            dentroVelocidade &= std::abs(goleiro.x() - anterior) <= cenario.goleiro.velocidadeMaxima * passoTempo + 1e-10;
        }
        const double limiteFace = cenario.mundo.larguraGol / 2 - cenario.goleiro.meiaLargura;
        verificar(dentroVelocidade, "nenhum passo teletransporta");
        verificar(proximoDe(goleiro.x(), limiteFace) && proximoDe(goleiro.alvo(), limiteFace), "limite do gol considera largura do corpo");
        goleiro.encerrarCobranca();
        verificar(goleiro.estado() == EstadoGoleiro::Recuperando && proximoDe(goleiro.x(), limiteFace), "recuperacao nao teletransporta");
        bool velocidadeRetorno = true;
        for (int i = 0; i < 400; ++i) {
            double anterior = goleiro.x();
            goleiro.avancar(passoTempo, std::nullopt, cenario.goleiro, cenario.mundo);
            velocidadeRetorno &= std::abs(goleiro.x() - anterior) <= cenario.goleiro.velocidadeRetorno * passoTempo + 1e-10;
        }
        verificar(velocidadeRetorno && goleiro.pronto() && proximoDe(goleiro.x(), 0), "volta ao centro e fica pronto");

        ParametrosCobranca p; p.curva = TipoCurva::Reta;
        Evento movel = primeiroEventoGoleiro(p, cenario, .96, .98, -2, 2);
        verificar(movel.tipoResultado == ResultadoCobranca::Defesa, "colisao com goleiro cruzando entre extremos");
        verificar(primeiroEventoGoleiro(p, cenario, .96, .98, 2, 3).tipoResultado == ResultadoCobranca::Nenhum,
              "sem defesa quando a bola nao toca o goleiro");

        Cenario vazio = cenario; vazio.adversarios.clear();
        Cobranca central = simular(p, vazio);
        verificar(central.resultado().tipoResultado == ResultadoCobranca::Defesa, "cobranca central defendida por contato");
        const auto noPlanoGol = central.resultado().posicao;
        verificar(noPlanoGol.z > 0 && noPlanoGol.y >= cenario.mundo.raio, "defesa antes do gol");
        p = {};
        Cobranca canto = simular(p, cenario);
        verificar(canto.resultado().tipoResultado == ResultadoCobranca::Gol, "solucao com seno ainda faz gol");
        p.curva = TipoCurva::Reta;
        Cobranca bloqueada = simular(p, cenario);
        verificar(bloqueada.resultado().tipoResultado == ResultadoCobranca::Adversario, "adversario anterior tem prioridade");
        auto desabilitado = vazio; desabilitado.goleiro.habilitado = false;
        Cobranca semGoleiro = simular(p, desabilitado);
        verificar(semGoleiro.resultado().tipoResultado == ResultadoCobranca::Gol, "modo sem goleiro apenas para diagnostico");
        verificar(primeiroEventoGoleiro(p, desabilitado, .96, .98, -2, 2).tipoResultado == ResultadoCobranca::Nenhum,
              "colisao desativada no diagnostico");
        Evento fimCom, fimSem;
        auto comGoleiro = gerarPrevia(p, vazio, fimCom);
        auto semGoleiroNaPrevia = gerarPrevia(p, desabilitado, fimSem);
        verificar(comGoleiro.size() == semGoleiroNaPrevia.size() && proximoDe(fimCom.progresso, fimSem.progresso),
              "previa nao simula nem antecipa goleiro");

        p = {};
        double contato = -1, instantaneo = 0;
        for (int taxaQuadros : {30, 60, 144}) {
            Cobranca cobranca;
            verificar(cobranca.iniciarCobranca(p), "lancar teste de FPS");
            for (int i = 0; i < taxaQuadros * 5 / 2; ++i) cobranca.avancar(1.0 / taxaQuadros, cenario);
            if (contato < 0) instantaneo = cobranca.goleiro().x();
            verificar(proximoDe(cobranca.goleiro().x(), instantaneo), "mesma posicao do goleiro aos 2.5 s");
            while (cobranca.emVoo()) cobranca.avancar(1.0 / taxaQuadros, cenario);
            if (contato < 0) contato = cobranca.progresso();
            verificar(cobranca.resultado().tipoResultado == ResultadoCobranca::Gol && proximoDe(cobranca.progresso(), contato), "resultado independente de FPS");
            verificar(!cobranca.goleiro().pronto(), "goleiro em recuperacao apos resultado");
            double anterior = cobranca.goleiro().x();
            cobranca.reiniciar();
            verificar(proximoDe(cobranca.goleiro().x(), anterior), "nova tentativa nao reposiciona instantaneamente");
            verificar(!cobranca.iniciarCobranca(p), "aguarda recuperacao antes de lancar de novo");
            cobranca.avancar(4, cenario);
            verificar(cobranca.goleiro().pronto() && cobranca.iniciarCobranca(p), "libera cobranca apos recuperacao");
        }

        // Editar parametros/reiniciar a bola nao pode atrasar o relogio de recuperacao.
        p = {};
        Cobranca emEdicao = simular(p, cenario, 120);
        Cobranca semInterrupcao = emEdicao;
        for (int i = 0; i < 120; ++i) {
            emEdicao.reiniciar();
            emEdicao.avancar(passoTempo / 2, cenario);
            semInterrupcao.avancar(passoTempo / 2, cenario);
        }
        verificar(proximoDe(emEdicao.goleiro().x(), semInterrupcao.goleiro().x()),
              "edicao nao descarta tempo de recuperacao");

        // Procura amostras reais na cena com adversarios, sem alterar suas posicoes.
        bool encontrouDefesa = false, encontrouGol = false;
        for (double frequencia : {.5, .75, 1.25, 1.5, 1.75, 2.25}) {
            ParametrosCobranca amostra; amostra.frequencia = frequencia;
            auto cobranca = simular(amostra, cenario);
            if (cobranca.resultado().tipoResultado == ResultadoCobranca::Defesa) {
                encontrouDefesa = true;
                std::cout << "SAVE_SAMPLE amplitude=" << amostra.parametroLateral << " frequency=" << frequencia << '\n';
            }
            encontrouGol |= cobranca.resultado().tipoResultado == ResultadoCobranca::Gol;
        }
        verificar(encontrouDefesa && encontrouGol, "cena oferece defesa e gol possiveis");
        std::cout << "PASS: " << verificacoes << " verificacoes de IA, colisao movel e equilibrio.\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FAIL: " << erro.what() << '\n';
        return 1;
    }
}
