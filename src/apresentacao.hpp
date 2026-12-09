#pragma once

#include "partida.hpp"

#include <algorithm>
#include <vector>

namespace falta::tela {

struct Retangulo {
    double x = 0, y = 0, largura = 0, altura = 0;
    bool contem(double px, double py) const {
        return px >= x && px <= x + largura && py >= y && py <= y + altura;
    }
};

// Uma mesma geometria para desenhar e testar cliques, em coordenadas logicas.
// O viewport OpenGL usa pixels e origem inferior; os controles usam origem superior.
// A escala toma 1280 x 720 como referencia: a area logica nunca e menor que isso.
double escalaInterface(int larguraPixels, int alturaPixels);

// Chips da barra superior: menuFuncao abre o seletor de funcao; 0..4 sao os campos
// (0 lateral, 1 frequencia, 2 altura A, 3 altura B, 4 mira).
inline constexpr int semMenu = -2, menuFuncao = -1;
std::vector<int> chipsVisiveis(TipoCurva curva, bool alturaAjustavel);
struct FaixaCampo { double inferior, superior, passo; };
FaixaCampo faixaCampo(int campo, TipoCurva curva);

struct DisposicaoInterface {
    double escala, largura, altura;
    int baseViewport = 0, alturaViewport;
    DisposicaoInterface(int larguraPixels, int alturaPixels);
    Retangulo areaCampo() const { return {0, 0, largura, altura}; }
    // Canto superior esquerdo: marca, fase, nome e tentativas; logo abaixo, previa/dica.
    Retangulo placar() const { return {18, 16, 384, 56}; }
    Retangulo marcaPlacar() const { return {18, 16, 156, 56}; }
    Retangulo informacoes() const { return {18, 80, 384, 50}; }
    Retangulo diagnostico() const { return {18, 138, 384, 84}; }
    // Canto superior direito: vista e rastro; ultima tentativa na segunda linha.
    Retangulo rastro() const { return {largura - 118, 16, 100, 44}; }
    Retangulo camera() const { return {largura - 300, 16, 172, 44}; }
    Retangulo historico() const { return {largura - 190, 68, 172, 38}; }
    Retangulo cartaoHistorico() const { return {largura - 338, 114, 320, 232}; }
    Retangulo rastroHistorico() const { auto r = cartaoHistorico(); return {r.x + 14, r.y + 182, r.largura - 28, 34}; }
    // Barra de chips centralizada entre o placar e os botoes da direita.
    Retangulo barraChips(int quantidade) const;
    Retangulo chip(int posicao, int quantidade) const;
    // Painel aberto por um chip (cerca de 330 px), logo abaixo dele.
    Retangulo menu(int posicao, int quantidade, bool funcao) const;
    Retangulo valorMenu(Retangulo m) const { return {m.x + m.largura - 136, m.y + 12, 120, 40}; }
    Retangulo menosMenu(Retangulo m) const { return {m.x + 16, m.y + 62, 44, 42}; }
    Retangulo maisMenu(Retangulo m) const { return {m.x + m.largura - 60, m.y + 62, 44, 42}; }
    Retangulo trilhoMenu(Retangulo m) const { return {m.x + 72, m.y + 71, m.largura - 144, 24}; }
    Retangulo funcaoMenu(Retangulo m, int indice) const {
        double w = (m.largura - 48) / 3; return {m.x + 16 + indice * (w + 8), m.y + 44, w, 38};
    }
    // Rodape: resumo da funcao, barra de teclas e o trecho clicavel "ESPACO Chutar".
    Retangulo barraTeclas() const { return {largura / 2 - 265, altura - 40, 530, 28}; }
    // Indicador de som no canto inferior direito (clicar ou M alterna o mudo).
    Retangulo som() const { return {largura - 168, altura - 42, 150, 30}; }
    Retangulo botaoCobrar() const { auto b = barraTeclas(); return {b.x + b.largura - 132, b.y, 132, b.altura}; }
    Retangulo cartaoTentativa() const { return {largura / 2 - 200, altura - 158, 400, 104}; }
    Retangulo botaoContinuar() const { auto c = cartaoTentativa(); return {c.x + 16, c.y + 56, c.largura - 32, 36}; }
    Retangulo cartaoResultado() const {
        double w = std::min(540.0, largura - 48); return {(largura - w) / 2, altura / 2 - 108, w, 216};
    }
    Retangulo botaoResultado() const { auto c = cartaoResultado(); return {c.x + 24, c.y + 153, c.largura - 48, 39}; }
};

// Tela inicial: mesma escala logica da partida; o painel do titulo fica preso ao topo
// e o restante se distribui quando a janela tem mais altura que a referencia de 720.
struct DisposicaoTelaInicial {
    double escala, largura, altura;
    DisposicaoTelaInicial(int larguraPixels, int alturaPixels);
    double centro() const { return largura / 2; }
    double folga() const { return altura > 720 ? (altura - 720) / 2 : 0; }
    Retangulo painelTitulo() const { return {centro() - 300, 0, 600, 178}; }
    Retangulo placarFases() const { return {centro() - 212, 205 + folga(), 176, 52}; }
    Retangulo numeroFases() const { return {centro() - 102, 205 + folga(), 66, 52}; }
    Retangulo placarTentativas() const { return {centro() - 16, 205 + folga(), 232, 52}; }
    Retangulo numeroTentativas() const { return {centro() - 16, 205 + folga(), 64, 52}; }
    Retangulo campo() const { return {centro() - 305, 312 + folga(), 610, 116}; }
    Retangulo jogar() const { return {centro() - 170, 468 + folga(), 340, 57}; }
    Retangulo comoJogar() const { return {centro() - 170, 539 + folga(), 340, 48}; }
    Retangulo sair() const { return {centro() - 170, 601 + folga(), 340, 48}; }
    Retangulo som() const { return {largura - 168, altura - 42, 150, 30}; }
    Retangulo teclaEnter() const { return {centro() - 166, 669 + 2 * folga(), 72, 29}; }
    Retangulo teclaEsc() const { return {centro() + 42, 669 + 2 * folga(), 52, 29}; }
    Retangulo cartaoComoJogar() const { return {centro() - 340, std::max(24.0, (altura - 600) / 2), 680, 600}; }
    Retangulo voltarComoJogar() const { auto c = cartaoComoJogar(); return {c.x + c.largura / 2 - 120, c.y + c.altura - 64, 240, 44}; }
};

// Apresentacao: nao altera tentativas, resultado, fisica ou recuperacao do goleiro.
// O evento e uma transicao real do voo para gol; uma previa nunca aciona a faixa.
// A duracao padrao e 2 s; com a comemoracao animada, a faixa dura o tempo dela
// (`duracaoComemoracao`, nunca menos que o padrao), definido no gol.
class FaixaGol {
public:
    static constexpr double duracaoPadrao = 2.0;
    void atualizar(double segundos, EstadoPartida anterior, const Partida& partida,
                   double duracaoComemoracao = duracaoPadrao);
    bool ativa() const { return tempoDecorrido_ < duracao_; }
    double progresso() const;
    double duracao() const { return duracao_; }
    bool podeContinuar(const Partida& partida) const { return !ativa() && partida.podeContinuar(); }
    void reiniciar() { tempoDecorrido_ = duracao_; }
private:
    double duracao_ = duracaoPadrao, tempoDecorrido_ = duracaoPadrao;
};

} // namespace falta::tela
