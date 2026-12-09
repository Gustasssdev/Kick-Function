#include "../src/apresentacao.hpp"
#include "../src/encenacao.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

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
        // Chips: FUNCAO sempre primeiro; campos conforme a funcao e a fase de altura.
        verificar(tela::chipsVisiveis(TipoCurva::Reta, false) == std::vector<int>{tela::menuFuncao, 4}, "reta mostra FUNCAO e MIRA");
        verificar(tela::chipsVisiveis(TipoCurva::Quadratica, false) == std::vector<int>{tela::menuFuncao, 0, 4}, "quadratica mostra CURVA a");
        verificar(tela::chipsVisiveis(TipoCurva::Seno, false) == std::vector<int>{tela::menuFuncao, 0, 1, 4}, "seno mostra AMPLITUDE e FREQUENCIA");
        verificar(tela::chipsVisiveis(TipoCurva::Seno, true) == std::vector<int>{tela::menuFuncao, 0, 1, 4, 2, 3} &&
              tela::chipsVisiveis(TipoCurva::Reta, true) == std::vector<int>{tela::menuFuncao, 4, 2, 3}, "terceira fase acrescenta ALTURA A e B");
        verificar(tela::faixaCampo(0, TipoCurva::Seno).superior == 5 && tela::faixaCampo(0, TipoCurva::Quadratica).superior == 8 &&
              tela::faixaCampo(2, TipoCurva::Reta).inferior == -12 && tela::faixaCampo(3, TipoCurva::Reta).superior == 12 &&
              tela::faixaCampo(4, TipoCurva::Reta).passo == .5 && tela::faixaCampo(1, TipoCurva::Seno).inferior == .25,
              "limites e passos dos campos preservados");
        for (auto tamanho : {std::pair<int, int>{1280, 820}, {1280, 720}, {1050, 650}, {800, 600}, {1920, 1080}, {2560, 1080}}) {
            tela::DisposicaoInterface l(tamanho.first, tamanho.second);
            tela::Retangulo janela{0, 0, l.largura, l.altura};
            verificar(l.baseViewport == 0 && l.alturaViewport == tamanho.second && l.largura >= 1280 - 1e-9 && l.altura >= 720 - 1e-9,
                  "cena ocupa a janela inteira e a area logica nunca e menor que 1280 x 720");
            verificar(dentro(l.placar(), janela) && dentro(l.marcaPlacar(), l.placar()) && dentro(l.informacoes(), janela) &&
                  separados(l.placar(), l.informacoes()), "mini-placar e informacoes no canto superior esquerdo");
            verificar(dentro(l.camera(), janela) && dentro(l.rastro(), janela) && dentro(l.historico(), janela) &&
                  separados(l.camera(), l.rastro()) && separados(l.camera(), l.historico()) && separados(l.rastro(), l.historico()),
                  "vista, rastro e ultima tentativa com alvos separados no canto direito");
            verificar(dentro(l.cartaoHistorico(), janela) && l.cartaoHistorico().y > l.historico().y + l.historico().altura &&
                  dentro(l.rastroHistorico(), l.cartaoHistorico()), "ficha da ultima tentativa abaixo do botao");
            bool chipsOk = true, menusOk = true;
            for (int n = 2; n <= 6; ++n) {
                auto barra = l.barraChips(n);
                chipsOk = chipsOk && dentro(barra, janela) && separados(barra, l.placar()) && separados(barra, l.camera()) &&
                    separados(barra, l.historico());
                for (int k = 0; k < n; ++k) {
                    auto c = l.chip(k, n);
                    chipsOk = chipsOk && dentro(c, barra) && c.largura >= 80 && (k == 0 || separados(l.chip(k - 1, n), c));
                    for (bool funcao : {false, true}) {
                        auto m = l.menu(k, n, funcao);
                        menusOk = menusOk && dentro(m, janela) && m.y >= barra.y + barra.altura && std::abs(m.largura - 330) < 1e-9;
                        if (funcao) {
                            for (int i = 0; i < 3; ++i) menusOk = menusOk && dentro(l.funcaoMenu(m, i), m) && (i == 0 || separados(l.funcaoMenu(m, i - 1), l.funcaoMenu(m, i)));
                        } else {
                            menusOk = menusOk && dentro(l.valorMenu(m), m) && dentro(l.menosMenu(m), m) && dentro(l.maisMenu(m), m) &&
                                dentro(l.trilhoMenu(m), m) && separados(l.menosMenu(m), l.trilhoMenu(m)) &&
                                separados(l.trilhoMenu(m), l.maisMenu(m)) && separados(l.valorMenu(m), l.trilhoMenu(m));
                        }
                    }
                }
            }
            verificar(chipsOk, "chips de 2 a 6 cabem na barra sem invadir placar ou botoes");
            verificar(menusOk, "paineis dos chips cabem na janela, abaixo da barra, com controles separados");
            verificar(dentro(l.barraTeclas(), janela) && dentro(l.botaoCobrar(), l.barraTeclas()) &&
                  l.barraTeclas().y + l.barraTeclas().altura <= l.altura, "barra de teclas e ESPACO no rodape");
            verificar(dentro(l.cartaoTentativa(), janela) && dentro(l.botaoContinuar(), l.cartaoTentativa()) &&
                  separados(l.cartaoTentativa(), l.barraTeclas()), "cartao da tentativa acima da barra de teclas");
            verificar(dentro(l.cartaoResultado(), janela) && dentro(l.botaoResultado(), l.cartaoResultado()),
                  "cartao de resultado e botao de continuidade na janela");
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
        // Animacoes exportadas: quantidade de quadros, lacos e duracoes a 24 quadros/s.
        verificar(cena::quadrosEsperados(cena::Animacao::Parado) == 49 && cena::quadrosEsperados(cena::Animacao::Corrida) == 17 &&
              cena::quadrosEsperados(cena::Animacao::Chute) == 50 && cena::quadrosEsperados(cena::AnimacaoGoleiro::Parado) == 25 &&
              cena::quadrosEsperados(cena::AnimacaoGoleiro::Lateral) == 13 && cena::quadrosEsperados(cena::AnimacaoGoleiro::Salto) == 21 &&
              cena::quadrosEsperados(cena::AnimacaoGoleiro::Defesa) == 36, "quadros das animacoes pedidas");
        verificar(cena::emLaco(cena::Animacao::Parado) && cena::emLaco(cena::Animacao::Corrida) && !cena::emLaco(cena::Animacao::Chute) &&
              cena::emLaco(cena::AnimacaoGoleiro::Parado) && cena::emLaco(cena::AnimacaoGoleiro::Lateral) &&
              !cena::emLaco(cena::AnimacaoGoleiro::Salto), "somente parado/corrida/goleiro parado e lateral em laco");
        verificar(std::abs(cena::duracao(cena::Animacao::Chute) - 49.0 / 24) < 1e-12 &&
              std::abs(cena::duracao(cena::AnimacaoGoleiro::Salto) - 20.0 / 24) < 1e-12, "duracao em segundos a 24 quadros/s");
        verificar(std::string(cena::nomePasta(cena::Animacao::ComemoracaoSiu)) == "comemoracao_siu" &&
              std::string(cena::nomePasta(cena::AnimacaoGoleiro::Lateral)) == "lateral", "pastas das animacoes");
        // Chute com corrida: cobrador parado atras/esquerda da bola e contato no quadro 31.
        {
            auto parado = cena::posicaoCobradorParado(-6.0, 20.0);
            verificar(std::abs(parado.x + 6.82) < 1e-12 && std::abs(parado.z - 22.8) < 1e-12, "cobrador parado em (bola.x-0,82; bola.z+2,80)");
            auto bola = cena::paraMundo(parado.x, parado.z, 180, {-0.82, 0.11, 2.80});
            verificar(std::abs(bola.x + 6.0) < 1e-12 && std::abs(bola.z - 20.0) < 1e-12 && bola.y == 0.11,
                  "giro de 180 graus leva a bola do Blender ao ponto de saida");
            auto lado = cena::paraMundo(1.0, 2.0, 90, {0.0, 0.0, 1.0});
            verificar(std::abs(lado.x - 2.0) < 1e-12 && std::abs(lado.z - 2.0) < 1e-12, "giro de 90 graus aponta +Z para +X, como glRotated");
            verificar(std::abs(cena::instanteContatoChute - 1.25) < 1e-12, "contato 30 quadros depois do inicio (1,25 s)");
            cena::CorridaChute corrida;
            verificar(!corrida.ativa() && corrida.tempo() < 0 && corrida.iniciar() && corrida.emCorrida() && !corrida.iniciar(),
                  "corrida inicia uma vez e bloqueia novo inicio");
            corrida.avancar(1.0);
            verificar(std::abs(corrida.ateContato() - 0.25) < 1e-12, "tempo ate o contato");
            corrida.avancar(0.9);
            verificar(corrida.emCorrida() && corrida.tempo() == cena::instanteContatoChute, "sem lancar, a corrida para no contato");
            corrida.lancar(); corrida.avancar(2.0);
            verificar(corrida.lancada() && !corrida.emCorrida() && std::abs(corrida.tempo() - 3.25) < 1e-12 &&
                  std::isinf(corrida.ateContato()), "depois do contato a animacao segue ate o fim");
            corrida.avancar(std::nan("")); corrida.avancar(-1.0);
            verificar(std::abs(corrida.tempo() - 3.25) < 1e-12, "passos invalidos sao ignorados");
            corrida.encerrar();
            verificar(!corrida.ativa() && corrida.iniciar(), "encerrar volta ao cobrador parado");
        }
        // Goleiro: salto > lateral > parado, espelho so na lateral para -X.
        {
            cena::AnimadorGoleiro g;
            verificar(g.animacao() == cena::AnimacaoGoleiro::Parado && !g.espelhado() && g.tempo(7.0) == 7.0, "goleiro comeca parado no relogio de laco");
            g.atualizar(0.1, false, 0.3);
            verificar(g.animacao() == cena::AnimacaoGoleiro::Parado, "0,3 m/s ainda e parado");
            g.atualizar(0.1, false, 0.31);
            verificar(g.animacao() == cena::AnimacaoGoleiro::Lateral && !g.espelhado(), "lateral para +X sem espelho");
            g.atualizar(0.1, false, -2.6);
            verificar(g.animacao() == cena::AnimacaoGoleiro::Lateral && g.espelhado(), "lateral para -X espelhada");
            g.atualizar(0.1, true, -2.6);
            verificar(g.animacao() == cena::AnimacaoGoleiro::Salto && !g.espelhado() && g.tempo(7.0) == 0.0, "salto comeca no quadro 1");
            g.atualizar(0.5, true, 0.0);
            verificar(std::abs(g.tempo(7.0) - 0.5) < 1e-12, "tempo do salto avanca");
            g.atualizar(0.1, false, 0.0);
            verificar(g.animacao() == cena::AnimacaoGoleiro::Parado && g.tempo(7.0) == 7.0, "pouso volta ao parado");
            g.atualizar(0.1, true, 0.0);
            verificar(g.tempo(7.0) == 0.0, "novo salto recomeca do quadro 1");
        }
        // Comemoracao: sorteio 40/15/15/15/15, lateral mais proxima e camera a 4 m.
        {
            using A = cena::Animacao;
            std::array<int, cena::quantidadeAnimacoes> contagem{};
            for (int i = 0; i < 10000; ++i) ++contagem[static_cast<std::size_t>(cena::sortearComemoracao((i + 0.5) / 10000))];
            verificar(contagem[static_cast<std::size_t>(A::ComemoracaoPele)] == 4000 && contagem[static_cast<std::size_t>(A::ComemoracaoMortal)] == 1500 &&
                  contagem[static_cast<std::size_t>(A::ComemoracaoSiu)] == 1500 && contagem[static_cast<std::size_t>(A::ComemoracaoJoelhos)] == 1500 &&
                  contagem[static_cast<std::size_t>(A::ComemoracaoBracos)] == 1500, "sorteio: pele 40%; mortal, siu, joelhos e bracos 15%");
            verificar(cena::sortearComemoracao(0) == A::ComemoracaoPele && cena::sortearComemoracao(0.9999) == A::ComemoracaoBracos &&
                  cena::sortearComemoracao(std::nan("")) == A::ComemoracaoPele, "extremos do sorteio");
            verificar(cena::guinadaComemoracao(-0.02) == -135 && cena::guinadaComemoracao(3) == 135, "corre na diagonal para a lateral mais proxima");
            auto frente = cena::paraMundo(0, 0, -135, {0, 0, 1});
            verificar(frente.x < 0 && frente.z < 0, "guinada -135 aponta o +Z do modelo para a lateral esquerda, rumo ao gol");
            cena::PontoCena quadril{-3.0, 0.9, 15.0};
            auto olho = cena::olhoComemoracao(quadril, -135, false), atras = cena::olhoComemoracao(quadril, -135, true);
            verificar(std::abs(std::hypot(olho.x - quadril.x, olho.z - quadril.z) - 4.0) < 1e-9 && olho.y == 1.5,
                  "camera de comemoracao a 4 m e 1,5 m de altura");
            const double frenteOlho = (olho.x - quadril.x) * frente.x + (olho.z - quadril.z) * frente.z;
            verificar(std::abs(frenteOlho - 4.0 * std::cos(std::acos(-1.0) / 4)) < 1e-9 && olho.x < quadril.x,
                  "camera na diagonal da frente, do lado da lateral");
            verificar(std::abs(atras.x + olho.x - 2 * quadril.x) < 1e-9 && std::abs(atras.z + olho.z - 2 * quadril.z) < 1e-9 &&
                  cena::cameraAtrasNaComemoracao(A::ComemoracaoSiu) && !cena::cameraAtrasNaComemoracao(A::ComemoracaoPele),
                  "siu: camera atras do jogador");
            cena::Encenacao e;
            verificar(!e.ativa() && !e.tocando(), "sem encenacao no inicio");
            e.iniciar(A::ComemoracaoMortal, -1, 20, -135); e.avancar(1.0);
            verificar(e.ativa() && e.tocando() && e.comemoracao() && e.tempo() == 1.0 && e.origemX() == -1 && e.guinada() == -135,
                  "comemoracao guarda origem, guinada e tempo");
            e.avancar(cena::duracao(A::ComemoracaoMortal));
            verificar(e.ativa() && !e.tocando(), "fim da animacao segura a pose final");
            e.encerrar();
            verificar(!e.ativa(), "encerrar limpa a encenacao");
            tela::FaixaGol longa; Partida p;
            finalizar(p, ParametrosCobranca{}, longa);
            verificar(longa.ativa() && longa.duracao() == tela::FaixaGol::duracaoPadrao, "faixa padrao de dois segundos");
            Partida q; tela::FaixaGol faixa;
            q.iniciarCobranca(ParametrosCobranca{});
            while (q.estado() == EstadoPartida::BolaEmVoo) {
                auto antes = q.estado(); q.avancar(1.0 / 60); faixa.atualizar(1.0 / 60, antes, q, 2.5);
            }
            verificar(faixa.ativa() && faixa.duracao() == 2.5, "faixa dura o tempo da comemoracao");
            for (int i = 0; i < 149; ++i) faixa.atualizar(1.0 / 60, EstadoPartida::FaseConcluida, q, 2.5);
            verificar(faixa.ativa() && !faixa.podeContinuar(q), "faixa longa ainda bloqueia o avanco");
            faixa.atualizar(.02, EstadoPartida::FaseConcluida, q, 2.5);
            verificar(!faixa.ativa(), "faixa termina no fim da comemoracao");
        }
        // Derrota: agachado/cabisbaixo 50% cada; deitado na derrota da campanha; camera a 3,5 m.
        {
            using A = cena::Animacao;
            int agachado = 0, cabisbaixo = 0;
            for (int i = 0; i < 1000; ++i) {
                auto a = cena::sortearDerrota((i + 0.5) / 1000, false);
                agachado += a == A::DerrotaAgachado; cabisbaixo += a == A::DerrotaCabisbaixo;
            }
            verificar(agachado == 500 && cabisbaixo == 500, "erro sem gol: agachado e cabisbaixo 50% cada");
            verificar(cena::sortearDerrota(0.1, true) == A::DerrotaDeitado && cena::sortearDerrota(0.9, true) == A::DerrotaDeitado,
                  "terceiro erro da fase (derrota da campanha) e deitado");
            auto olho = cena::olhoDerrota(-6.0, 20.0);
            verificar(std::abs(std::hypot(olho.x + 6.0, olho.z - 20.0) - 3.5) < 1e-9 && olho.z < 20.0 && olho.x < -6.0 && olho.y == 1.3,
                  "camera da derrota a 3,5 m, de frente (rumo ao gol) e na diagonal");
            auto direita = cena::olhoDerrota(4.0, 20.0);
            verificar(direita.x > 4.0 && direita.z < 20.0, "diagonal do lado do proprio x");
            auto alvo = cena::alvoDerrota(-6.0, 20.0);
            verificar(alvo.x == -6.0 && alvo.z == 20.0 && alvo.y == 0.7, "camera mira o quadril");
            auto emPe = cena::alvoDerrota(-6.0, 20.0, true, 0.0), noChao = cena::alvoDerrota(-6.0, 20.0, true, 1.0);
            auto olhoDeitado = cena::olhoDerrota(-6.0, 20.0, true);
            verificar(emPe.x == -6.0 && emPe.y == 0.7 && noChao.y == 0.0 && olhoDeitado.y == 2.0 &&
                  std::abs(std::hypot(noChao.x + 6.0, noChao.z - 20.0) - 0.34 * 3.5) < 1e-9,
                  "deitado: mira desce com o quadril ate o chao a frente dele");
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
