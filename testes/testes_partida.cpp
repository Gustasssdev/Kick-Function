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
void concluirCobranca(Partida& partida, const ParametrosCobranca& parametros, int taxaQuadros = 60) {
    partida.avancar(4); // Aguarda recuperacao; nao altera tentativas.
    verificar(partida.iniciarCobranca(parametros), "disparo valido");
    int quadros = 0;
    while (partida.estado() == EstadoPartida::BolaEmVoo && quadros++ < taxaQuadros * 10) partida.avancar(1.0 / taxaQuadros);
    verificar(partida.estado() != EstadoPartida::BolaEmVoo, "resultado encerra tentativa");
}
}

int main() {
    try {
        const std::vector<DefinicaoFase> somentePrimeira{criarCampanhaInicial().front()};
        Partida partida(somentePrimeira);
        ParametrosCobranca chuteErrado; chuteErrado.curva = TipoCurva::Reta;
        ParametrosCobranca gol;
        verificar(partida.quantidadeFases() == 1 && partida.indiceFase() == 0, "campanha isolada para regressao da primeira fase");
        verificar(partida.tentativasRestantes() == 3 && partida.podeEditar() && partida.podeCobrar(), "inicio pronto com tres tentativas");
        verificar(!partida.proximaTentativa() && !partida.proximaFase() && !partida.reiniciarCampanha(), "R nao renova tentativas durante preparacao");
        auto invalido = gol; invalido.frequencia = 10;
        verificar(!partida.iniciarCobranca(invalido) && partida.tentativasRestantes() == 3, "entrada invalida nao consome tentativa");
        verificar(partida.iniciarCobranca(chuteErrado) && partida.tentativasRestantes() == 2, "consome somente no disparo");
        verificar(!partida.podeEditar() && !partida.iniciarCobranca(gol) && partida.tentativasUsadas() == 1, "disparo duplicado bloqueado");
        verificar(!partida.proximaTentativa() && !partida.reiniciarCampanha(), "nao cancela voo para recuperar tentativa");
        partida.avancar(4);
        verificar(partida.estado() == EstadoPartida::TentativaEncerrada && partida.cobranca().resultado().tipoResultado == ResultadoCobranca::Adversario,
              "erro com tentativas restantes");
        partida.avancar(4);
        verificar(partida.tentativasRestantes() == 2 && !partida.podeEditar(), "resultado contado uma vez e requer continuar");
        verificar(partida.proximaTentativa() && partida.tentativasRestantes() == 2 && partida.podeEditar(), "continua sem renovar contador");
        concluirCobranca(partida, chuteErrado);
        verificar(partida.estado() == EstadoPartida::TentativaEncerrada && partida.tentativasRestantes() == 1, "segundo erro");
        verificar(partida.proximaTentativa(), "preparar ultima tentativa");
        concluirCobranca(partida, chuteErrado);
        verificar(partida.estado() == EstadoPartida::Derrota && partida.tentativasRestantes() == 0, "terceiro erro causa derrota");
        partida.avancar(4);
        verificar(!partida.iniciarCobranca(gol) && !partida.proximaTentativa() && !partida.podeEditar(), "derrota bloqueia quarta tentativa e edicao");
        verificar(partida.reiniciarCampanha() && partida.tentativasRestantes() == 3 && partida.indiceFase() == 0,
              "reinicio da derrota volta ao inicio");
        concluirCobranca(partida, gol);
        verificar(partida.estado() == EstadoPartida::Vitoria && partida.tentativasRestantes() == 2, "um gol conclui a fase disponivel");
        verificar(!partida.podeEditar() && !partida.iniciarCobranca(chuteErrado) && !partida.proximaTentativa(), "vitoria nao aceita cobranca extra");
        verificar(!partida.reiniciarCampanha(), "aguarda goleiro antes de reiniciar campanha");
        partida.avancar(4);
        verificar(partida.reiniciarCampanha() && partida.tentativasRestantes() == 3, "reinicio depois da vitoria");
        concluirCobranca(partida, chuteErrado); partida.proximaTentativa();
        concluirCobranca(partida, chuteErrado); partida.proximaTentativa();
        concluirCobranca(partida, gol);
        verificar(partida.estado() == EstadoPartida::Vitoria && partida.tentativasRestantes() == 0,
              "gol na ultima tentativa tem prioridade sobre derrota");

        Partida defendida(somentePrimeira);
        auto defendidaNoSalto = gol; defendidaNoSalto.frequencia = 1.5;
        concluirCobranca(defendida, defendidaNoSalto);
        verificar(defendida.cobranca().resultado().tipoResultado == ResultadoCobranca::Defesa && defendida.tentativasRestantes() == 2,
              "defesa consome uma tentativa");
        double xGoleiro = defendida.cobranca().goleiro().x();
        verificar(defendida.proximaTentativa() && std::abs(defendida.cobranca().goleiro().x() - xGoleiro) < 1e-10,
              "continuar nao teletransporta goleiro");
        verificar(defendida.podeEditar() && !defendida.podeCobrar() && !defendida.iniciarCobranca(gol) && defendida.tentativasRestantes() == 2,
              "pode preparar mas nao chutar durante retorno");

        Partida foraGol(somentePrimeira);
        auto fora = chuteErrado; fora.miraGraus = 20;
        concluirCobranca(foraGol, fora);
        verificar(foraGol.cobranca().resultado().tipoResultado == ResultadoCobranca::Fora && foraGol.tentativasRestantes() == 2,
              "bola fora consome uma tentativa");

        // Catalogo isolado apenas para testar regras, sem depender do desenho da segunda fase.
        auto fases = somentePrimeira;
        auto second = fases[0]; second.id = "teste-segunda"; fases.push_back(second);
        Partida sequencia(fases);
        concluirCobranca(sequencia, gol);
        verificar(sequencia.estado() == EstadoPartida::FaseConcluida && !sequencia.proximaFase(),
              "avanco espera recuperacao");
        sequencia.avancar(4);
        verificar(sequencia.proximaFase() && sequencia.indiceFase() == 1 && sequencia.tentativasRestantes() == 3,
              "nova fase tem suas tres tentativas");
        concluirCobranca(sequencia, chuteErrado); sequencia.proximaTentativa();
        concluirCobranca(sequencia, chuteErrado); sequencia.proximaTentativa();
        concluirCobranca(sequencia, chuteErrado); sequencia.avancar(4);
        verificar(sequencia.estado() == EstadoPartida::Derrota && sequencia.reiniciarCampanha() && sequencia.indiceFase() == 0,
              "derrota em fase posterior reinicia campanha inteira");
        concluirCobranca(sequencia, gol); sequencia.avancar(4); sequencia.proximaFase();
        concluirCobranca(sequencia, gol);
        verificar(sequencia.estado() == EstadoPartida::Vitoria, "vitoria somente ao concluir ultima fase do catalogo");

        for (int taxaQuadros : {30, 60, 144}) {
            Partida deterministico(somentePrimeira);
            concluirCobranca(deterministico, gol, taxaQuadros);
            verificar(deterministico.estado() == EstadoPartida::Vitoria && deterministico.tentativasUsadas() == 1,
                  "regras independentes da taxa de atualizacao");
        }
        bool rejeitouVazio = false, rejeitouTentativas = false;
        try { Partida vazio(std::vector<DefinicaoFase>{}); } catch (const std::invalid_argument&) { rejeitouVazio = true; }
        auto invalidoTeste = somentePrimeira; invalidoTeste[0].tentativas = 0;
        try { Partida faseInvalida(invalidoTeste); } catch (const std::invalid_argument&) { rejeitouTentativas = true; }
        verificar(rejeitouVazio && rejeitouTentativas, "catalogo e regras invalidas rejeitados");
        std::cout << "PASS: " << verificacoes << " verificacoes de fase, tentativas, vitoria e derrota.\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FAIL: " << erro.what() << '\n';
        return 1;
    }
}
