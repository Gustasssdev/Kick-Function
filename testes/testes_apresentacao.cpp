#include "../src/apresentacao.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace falta;
namespace {
int verificacoes = 0;
void verificar(bool condicao, const char* mensagem) {
    ++verificacoes; if (!condicao) throw std::runtime_error(mensagem);
}
bool separados(tela::Retangulo a, tela::Retangulo b) {
    return a.x + a.largura <= b.x || b.x + b.largura <= a.x || a.y + a.altura <= b.y || b.y + b.altura <= a.y;
}
bool dentro(tela::Retangulo interno, tela::Retangulo externo) {
    return interno.largura > 0 && interno.altura > 0 && interno.x >= externo.x - 1e-8 && interno.y >= externo.y - 1e-8 &&
        interno.x + interno.largura <= externo.x + externo.largura + 1e-8 && interno.y + interno.altura <= externo.y + externo.altura + 1e-8;
}
void finalizar(Partida& partida, const ParametrosCobranca& p, tela::FaixaGol& faixaGol) {
    verificar(partida.iniciarCobranca(p), "disparo de teste valido");
    for (int i = 0; i < 600 && partida.estado() == EstadoPartida::BolaEmVoo; ++i) {
        auto antes = partida.estado(); partida.avancar(1.0 / 60); faixaGol.atualizar(1.0 / 60, antes, partida);
    }
}
}
int main() {
    try {
        for (auto tamanho : {std::pair<int, int>{1280, 820}, {1050, 650}, {800, 600}, {1920, 1080}, {2560, 1080}}) {
            tela::DisposicaoInterface aberto(tamanho.first, tamanho.second, false), fechado(tamanho.first, tamanho.second, true);
            tela::Retangulo janela{0, 0, aberto.largura, aberto.altura};
            verificar(dentro(aberto.areaCampo(), janela) && dentro(fechado.areaCampo(), janela), "campo cabe na janela com painel aberto/fechado");
            verificar(aberto.baseViewport > 0 && aberto.baseViewport + aberto.alturaViewport < tamanho.second,
                  "viewport nao invade HUD superior nem painel inferior");
            verificar(fechado.alturaViewport > aberto.alturaViewport && fechado.largura == aberto.largura,
                  "recolher libera area vertical e preserva toda a largura");
            verificar(dentro(aberto.acaoPrincipal(), janela) && dentro(aberto.cartaoHistorico(), aberto.areaCampo()), "acao e historico cabem na janela");
            verificar(aberto.rastro().x + aberto.rastro().largura < aberto.camera().x && aberto.camera().x + aberto.camera().largura < aberto.historico().x,
                  "legenda, vista e historico tem alvos separados");
            for (int quantidade : {1, 2, 3}) {
                bool cabe = true;
                for (int posicaoCampo = 0; posicaoCampo < quantidade; ++posicaoCampo) {
                    auto cartao = aberto.parametro(posicaoCampo, quantidade), trilho = aberto.deslizante(posicaoCampo, quantidade), valor = aberto.valor(posicaoCampo, quantidade);
                    cabe = cabe && dentro(trilho, {0, aberto.topoPainel(), aberto.largura, aberto.painelInferior}) &&
                        dentro(valor, {0, aberto.topoPainel(), aberto.largura, aberto.painelInferior}) && cartao.y + cartao.altura < aberto.acaoPrincipal().y;
                    if (posicaoCampo) cabe = cabe && aberto.parametro(posicaoCampo - 1, quantidade).x + aberto.parametro(posicaoCampo - 1, quantidade).largura < cartao.x;
                }
                verificar(cabe, "campos e deslizantes visiveis nao se sobrepoem nem invadem rodape");
            }
        }
        // Tela inicial: tudo dentro da janela, botoes empilhados sem sobreposicao.
        for (auto tamanho : {std::pair<int, int>{1280, 820}, {1280, 720}, {1050, 650}, {800, 600}, {1920, 1080}, {2560, 1080}, {900, 1200}}) {
            tela::DisposicaoTelaInicial t(tamanho.first, tamanho.second);
            tela::Retangulo janela{0, 0, t.largura, t.altura};
            verificar(dentro(t.painelTitulo(), janela) && t.painelTitulo().y == 0, "titulo preso ao topo e dentro da janela");
            verificar(dentro(t.placarFases(), janela) && dentro(t.placarTentativas(), janela) &&
                  separados(t.placarFases(), t.placarTentativas()) && t.placarFases().y >= t.painelTitulo().altura,
                  "faixas de placar abaixo do titulo e separadas");
            verificar(dentro(t.numeroFases(), t.placarFases()) && dentro(t.numeroTentativas(), t.placarTentativas()),
                  "numeros dentro das faixas de placar");
            verificar(t.campo().y >= t.placarFases().y + t.placarFases().altura && t.campo().y + t.campo().altura + 17 <= t.jogar().y,
                  "campo entre placar e botoes");
            verificar(dentro(t.jogar(), janela) && dentro(t.comoJogar(), janela) && dentro(t.sair(), janela) &&
                  t.jogar().y + t.jogar().altura < t.comoJogar().y && t.comoJogar().y + t.comoJogar().altura < t.sair().y,
                  "JOGAR, COMO JOGAR e SAIR empilhados dentro da janela");
            verificar(dentro(t.teclaEnter(), janela) && dentro(t.teclaEsc(), janela) && t.teclaEnter().y > t.sair().y + t.sair().altura &&
                  separados(t.teclaEnter(), t.teclaEsc()), "rodape abaixo dos botoes");
            verificar(dentro(t.cartaoComoJogar(), janela) && dentro(t.voltarComoJogar(), t.cartaoComoJogar()),
                  "painel como jogar e botao voltar cabem na janela");
        }
        tela::FaixaGol faixaGol;
        Partida tutorial;
        Evento fim; auto percurso = gerarPrevia(ParametrosCobranca{}, tutorial.fase().cenario, fim);
        auto previsto = primeiroEvento(ParametrosCobranca{}, tutorial.fase().cenario, 0, 1.1, true);
        verificar(previsto.tipoResultado == ResultadoCobranca::Gol && !percurso.empty() && !faixaGol.ativa(), "prever gol nao comemora");
        faixaGol.atualizar(.1, EstadoPartida::Preparacao, tutorial);
        verificar(!faixaGol.ativa() && faixaGol.progresso() == 1, "preparacao nao inicia faixa");
        ParametrosCobranca chuteErrado; chuteErrado.curva = TipoCurva::Reta;
        finalizar(tutorial, chuteErrado, faixaGol);
        verificar(tutorial.estado() == EstadoPartida::TentativaEncerrada && !faixaGol.ativa(), "bloqueio nao comemora");
        tutorial.avancar(4); tutorial.proximaTentativa();
        finalizar(tutorial, ParametrosCobranca{}, faixaGol);
        verificar(tutorial.estado() == EstadoPartida::FaseConcluida && faixaGol.ativa() && faixaGol.progresso() == 0,
              "gol confirmado inicia faixa na fase atual");
        tutorial.avancar(4);
        verificar(tutorial.podeContinuar() && !faixaGol.podeContinuar(tutorial), "apresentacao aguarda dois segundos mesmo com goleiro pronto");
        for (int i = 0; i < 119; ++i) faixaGol.atualizar(1.0 / 60, EstadoPartida::FaseConcluida, tutorial);
        verificar(faixaGol.ativa() && tutorial.tentativasUsadas() == 2 && tutorial.indiceFase() == 0,
              "animacao nao conta gol novamente nem muda fase ou tentativas");
        faixaGol.atualizar(.02, EstadoPartida::FaseConcluida, tutorial);
        verificar(!faixaGol.ativa() && faixaGol.podeContinuar(tutorial), "fim da faixa libera continuidade sem iniciar outra faixa");
        faixaGol.atualizar(1, EstadoPartida::FaseConcluida, tutorial);
        verificar(!faixaGol.ativa(), "gol antigo nao reinicia comemoracao a cada quadro");
        Partida somenteFinal({criarCampanhaInicial().front()});
        finalizar(somenteFinal, ParametrosCobranca{}, faixaGol);
        verificar(somenteFinal.estado() == EstadoPartida::Vitoria && faixaGol.ativa(), "ultimo gol comemora antes da vitoria");
        double progresso = faixaGol.progresso();
        faixaGol.atualizar(-1, EstadoPartida::Vitoria, somenteFinal);
        faixaGol.atualizar(std::numeric_limits<double>::quiet_NaN(), EstadoPartida::Vitoria, somenteFinal);
        verificar(faixaGol.progresso() == progresso, "tempo invalido nao corrompe animacao");
        faixaGol.atualizar(2, EstadoPartida::Vitoria, somenteFinal);
        verificar(!faixaGol.ativa() && !faixaGol.podeContinuar(somenteFinal), "fim visual ainda respeita recuperacao real do goleiro");
        somenteFinal.avancar(4);
        verificar(faixaGol.podeContinuar(somenteFinal) && somenteFinal.reiniciarCampanha(), "vitoria libera reinicio somente apos recuperacao");
        faixaGol.reiniciar();
        verificar(!faixaGol.ativa() && somenteFinal.tentativasRestantes() == 3, "reinicio sem faixa antiga e com contador correto");
        std::cout << "Presentation tests: " << verificacoes << " checks passed\n";
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
