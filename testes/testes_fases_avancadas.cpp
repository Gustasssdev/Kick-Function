#include "../src/partida.hpp"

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
ParametrosCobranca solucao(std::size_t indice) {
    ParametrosCobranca p;
    if (indice == 1 || indice == 2) {
        p.curva = TipoCurva::Quadratica;
        p.parametroLateral = 8;
        p.miraGraus = indice == 2 ? -12.5 : -11.5;
        if (indice == 2) { p.alturaA = -6; p.alturaB = 8; }
    } else if (indice >= 3) {
        p.parametroLateral = 4;
        p.frequencia = indice == 3 ? 1.75 : 2.25;
        p.miraGraus = indice == 3 ? 2 : -2;
    }
    return p;
}
void aguardarAte(Partida& partida, double tempo, int taxaQuadros) {
    for (int quadros = 0; partida.cobranca().tempoCenario() + 1e-9 < tempo; ++quadros) {
        if (quadros > taxaQuadros * 10) throw std::runtime_error("tempo de espera excedido");
        partida.avancar(1.0 / taxaQuadros);
    }
}
void cobrar(Partida& partida, const ParametrosCobranca& p, int taxaQuadros) {
    verificar(partida.iniciarCobranca(p), "disparo permitido");
    int quadros = 0;
    while (partida.estado() == EstadoPartida::BolaEmVoo && quadros++ < taxaQuadros * 8) partida.avancar(1.0 / taxaQuadros);
    verificar(partida.estado() != EstadoPartida::BolaEmVoo, "tentativa termina");
}
void avancarFase(Partida& partida) {
    partida.avancar(4);
    verificar(partida.proximaFase() && partida.tentativasRestantes() == 3 && partida.cobranca().tempoCenario() == 0,
          "nova fase reinicia contador e ciclo");
}
}

int main() {
    try {
        auto fases = criarCampanhaInicial();
        verificar(fases.size() == 5 && fases[2].id == "cobranca-angulo" && fases[3].id == "zigue-zague" &&
              fases[4].id == "percurso-combinado", "catalogo real de cinco fases na ordem aprovada");
        AdversarioMovel patrulha{{1, 12}, 2, 4, 0};
        verificar(std::abs(posicaoAdversarioMovel(patrulha, 0).x - 1) < 1e-10 &&
              std::abs(posicaoAdversarioMovel(patrulha, 1).x - 3) < 1e-10 &&
              std::abs(posicaoAdversarioMovel(patrulha, 3).x + 1) < 1e-10 &&
              std::abs(posicaoAdversarioMovel(patrulha, 4).x - 1) < 1e-10,
              "patrulha periodica limitada e reproduzivel");

        Cenario cruzamento; cruzamento.adversarios.clear(); cruzamento.goleiro.habilitado = false;
        cruzamento.adversariosMoveis = {{{2, 12}, 2, .3, pi / 2}};
        ParametrosCobranca reta; reta.curva = TipoCurva::Reta;
        auto contatoDetectado = primeiroEventoAdversarioMovel(reta, cruzamento, .45, .55, 0);
        verificar(contatoDetectado.tipoResultado == ResultadoCobranca::Adversario && contatoDetectado.progresso > .45 && contatoDetectado.progresso < .55,
              "detecta travessia completa entre extremos livres de um ciclo rapido");
        double denso = 1;
        for (double u = .45; u <= .55; u += 1e-5) {
            auto caixa = caixaAdversario(posicaoAdversarioMovel(cruzamento.adversariosMoveis[0], (u - .45) * 3));
            if (distanciaQuadradaAteCaixa(calcularPosicao(reta, cruzamento.mundo, u), caixa) <= .14 * .14) { denso = u; break; }
        }
        verificar(denso < .55 && std::abs(contatoDetectado.progresso - denso) < .001,
              "colisao continua concorda com referencia densa independente");
        cruzamento.adversariosMoveis = {{{0, 8}, 0, 4, 0}, {{0, 18}, 0, 4, 0}};
        contatoDetectado = primeiroEventoAdversarioMovel(reta, cruzamento, 0, 1, 0);
        verificar(contatoDetectado.tipoResultado == ResultadoCobranca::Adversario && contatoDetectado.adversario == 1 && contatoDetectado.progresso < .3,
              "primeiro contato independe da ordem de cadastro");
        cruzamento.adversariosMoveis = {{{0, -2}, 0, 4, 0}};
        Cobranca antes; antes.iniciarCobranca(reta); antes.avancar(4, cruzamento);
        verificar(antes.resultado().tipoResultado == ResultadoCobranca::Gol, "gol anterior ao obstaculo atras da linha tem prioridade");

        for (std::size_t i = 3; i < 5; ++i) {
            const auto& cenario = fases[i].cenario;
            verificar(cenario.adversariosMoveis.size() == (i == 3 ? 1u : 3u) && cenario.goleiro.velocidadeMaxima > 2.6,
                  "toda fase avancada ja tem patrulha e goleiro mais rapido");
            Evento fim; gerarPrevia(solucao(i), cenario, fim);
            verificar(fim.tipoResultado == ResultadoCobranca::Chao, "solucao libera corredores fixos; previa nao preve patrulhas");
            verificar(primeiroEvento(fases[i].parametrosIniciais, cenario, 0, 1.2).tipoResultado == ResultadoCobranca::Adversario,
                  "configuracao inicial nao resolve o desafio matematico");
            for (int taxaQuadros : {30, 60, 144}) {
                Partida instanteErrado({fases[i]});
                cobrar(instanteErrado, solucao(i), taxaQuadros);
                verificar(instanteErrado.cobranca().resultado().tipoResultado == ResultadoCobranca::Adversario &&
                      instanteErrado.cobranca().resultado().adversario >= static_cast<int>(cenario.adversarios.size()),
                      "curva correta em t=0 encontra adversario movel");
                double tempoAnterior = instanteErrado.cobranca().tempoCenario();
                verificar(instanteErrado.proximaTentativa() && instanteErrado.cobranca().tempoCenario() == tempoAnterior,
                      "nova tentativa preserva ciclo dos adversarios");
                Partida instanteCorreto({fases[i]});
                aguardarAte(instanteCorreto, 1, taxaQuadros);
                verificar(instanteCorreto.tentativasUsadas() == 0 && instanteCorreto.podeEditar(), "esperar nao gasta tentativa nem bloqueia edicao");
                cobrar(instanteCorreto, solucao(i), taxaQuadros);
                verificar(instanteCorreto.estado() == EstadoPartida::Vitoria && instanteCorreto.cobranca().resultado().tipoResultado == ResultadoCobranca::Gol,
                      "mesma curva em t=1 marca com goleiro ativo");
            }
        }

        for (int taxaQuadros : {30, 60, 144}) {
            Partida campanha;
            for (std::size_t i = 0; i < 5; ++i) {
                if (i >= 3) aguardarAte(campanha, 1, taxaQuadros);
                cobrar(campanha, solucao(i), taxaQuadros);
                verificar(campanha.cobranca().resultado().tipoResultado == ResultadoCobranca::Gol && campanha.tentativasUsadas() == 1 &&
                      campanha.estado() == (i == 4 ? EstadoPartida::Vitoria : EstadoPartida::FaseConcluida),
                      "campanha real avanca e so termina na quinta");
                if (i != 4) avancarFase(campanha);
            }
            verificar(!campanha.proximaFase() && !campanha.iniciarCobranca(solucao(4)), "vitoria nao libera fase nem chute extra");
            campanha.avancar(4);
            verificar(campanha.reiniciarCampanha() && campanha.fase().id == "frontal" && campanha.cobranca().tempoCenario() == 0,
                  "vitoria final permite reinicio completo");
        }

        for (std::size_t progressoFalha = 2; progressoFalha < 5; ++progressoFalha) {
            Partida falhou;
            for (std::size_t i = 0; i < progressoFalha; ++i) {
                if (i >= 3) aguardarAte(falhou, 1, 60);
                cobrar(falhou, solucao(i), 60);
                avancarFase(falhou);
            }
            for (int tentativa = 0; tentativa < 3; ++tentativa) {
                cobrar(falhou, falhou.fase().parametrosIniciais, 60);
                falhou.avancar(4);
                if (tentativa < 2) verificar(falhou.proximaTentativa(), "preparar proxima tentativa sem renovar contador");
            }
            verificar(falhou.estado() == EstadoPartida::Derrota && falhou.tentativasRestantes() == 0 &&
                  !falhou.iniciarCobranca(solucao(progressoFalha)) && !falhou.proximaTentativa() && !falhou.proximaFase(),
                  "terceiro erro em fase avancada bloqueia quarta tentativa");
            verificar(falhou.reiniciarCampanha() && falhou.fase().id == "frontal" && falhou.tentativasRestantes() == 3,
                  "derrota avancada preserva regra de reinicio pela primeira");
        }
        auto invalido = fases; invalido[3].cenario.adversariosMoveis[0].periodo = 0;
        bool rejeitado = false;
        try { Partida invalidoTeste(invalido); } catch (const std::invalid_argument&) { rejeitado = true; }
        verificar(rejeitado, "periodo invalido rejeitado antes da simulacao");
        std::cout << "PASS: " << verificacoes << " verificacoes de movimento, momento da cobranca e cinco fases.\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FAIL: " << erro.what() << '\n';
        return 1;
    }
}
