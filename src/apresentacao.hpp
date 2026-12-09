#pragma once

#include "partida.hpp"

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
