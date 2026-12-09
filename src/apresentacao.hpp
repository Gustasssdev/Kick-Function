#pragma once

#include "partida.hpp"

#include <algorithm>

namespace falta::tela {

struct Retangulo {
    double x = 0, y = 0, largura = 0, altura = 0;
    bool contem(double px, double py) const {
        return px >= x && px <= x + largura && py >= y && py <= y + altura;
    }
};

// Uma mesma geometria para desenhar e testar cliques, em coordenadas logicas.
// O viewport OpenGL usa pixels e origem inferior; os controles usam origem superior.
struct DisposicaoInterface {
    double escala, largura, altura;
    double cabecalho = 80, rodape = 78, painelInferior;
    int baseViewport, alturaViewport;
    DisposicaoInterface(int larguraPixels, int alturaPixels, bool recolhido);
    double topoPainel() const { return altura - rodape - painelInferior; }
    Retangulo areaCampo() const { return {0, cabecalho, largura, topoPainel() - cabecalho}; }
    Retangulo aba(int indice) const;
    Retangulo funcao(int indice) const;
    Retangulo parametro(int posicaoCampo, int quantidade) const;
    Retangulo valor(int posicaoCampo, int quantidade) const;
    Retangulo deslizante(int posicaoCampo, int quantidade) const;
    Retangulo acaoPrincipal() const { return {largura - 264, altura - rodape + 14, 240, 50}; }
    Retangulo alternarPainel() const { return {largura - 158, topoPainel() + 10, 134, 34}; }
    Retangulo historico() const { return {largura - 224, cabecalho + 18, 200, 34}; }
    Retangulo camera() const { return {largura - 406, cabecalho + 18, 170, 34}; }
    Retangulo rastro() const { return {204, cabecalho + 18, 202, 34}; }
    Retangulo cartaoHistorico() const { return {largura - 344, cabecalho + 62, 320, 232}; }
    Retangulo rastroHistorico() const { auto r = cartaoHistorico(); return {r.x + 14, r.y + 182, r.largura - 28, 34}; }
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
    Retangulo teclaEnter() const { return {centro() - 166, 669 + 2 * folga(), 72, 29}; }
    Retangulo teclaEsc() const { return {centro() + 42, 669 + 2 * folga(), 52, 29}; }
    Retangulo cartaoComoJogar() const { return {centro() - 340, std::max(24.0, (altura - 600) / 2), 680, 600}; }
    Retangulo voltarComoJogar() const { auto c = cartaoComoJogar(); return {c.x + c.largura / 2 - 120, c.y + c.altura - 64, 240, 44}; }
};

// Apresentacao: nao altera tentativas, resultado, fisica ou recuperacao do goleiro.
// O evento e uma transicao real do voo para gol; uma previa nunca aciona a faixa.
class FaixaGol {
public:
    static constexpr double duracao = 2.0;
    void atualizar(double segundos, EstadoPartida anterior, const Partida& partida);
    bool ativa() const { return tempoDecorrido_ < duracao; }
    double progresso() const;
    bool podeContinuar(const Partida& partida) const { return !ativa() && partida.podeContinuar(); }
    void reiniciar() { tempoDecorrido_ = duracao; }
private:
    double tempoDecorrido_ = duracao;
};

} // namespace falta::tela
