#include "apresentacao.hpp"

#include <algorithm>
#include <cmath>

namespace falta::tela {

double escalaInterface(int larguraPixels, int alturaPixels) {
    return std::min(std::max(1, larguraPixels) / 1280.0, std::max(1, alturaPixels) / 720.0);
}

std::vector<int> chipsVisiveis(TipoCurva curva, bool alturaAjustavel) {
    std::vector<int> chips{menuFuncao};
    if (curva != TipoCurva::Reta) chips.push_back(0);
    if (curva == TipoCurva::Seno) chips.push_back(1);
    chips.push_back(4);
    if (alturaAjustavel) { chips.push_back(2); chips.push_back(3); }
    return chips;
}

FaixaCampo faixaCampo(int campo, TipoCurva curva) {
    const double limite = curva == TipoCurva::Seno ? 5.0 : 8.0;
    switch (campo) {
    case 0: return {-limite, limite, .25};
    case 1: return {.25, 2.5, .25};
    case 2: return {-12, -1, .25};
    case 3: return {1, 12, .25};
    default: return {-20, 20, .5};
    }
}

DisposicaoInterface::DisposicaoInterface(int larguraPixels, int alturaPixels) {
    larguraPixels = std::max(1, larguraPixels); alturaPixels = std::max(1, alturaPixels);
    escala = escalaInterface(larguraPixels, alturaPixels);
    largura = larguraPixels / escala; altura = alturaPixels / escala;
    alturaViewport = alturaPixels;
}

Retangulo DisposicaoInterface::barraChips(int quantidade) const {
    quantidade = std::max(1, quantidade);
    const double esquerda = placar().x + placar().largura + 12, direita = camera().x - 12;
    double larguraChip = std::min(112.0, (direita - esquerda - 12 - 6.0 * (quantidade - 1)) / quantidade);
    double w = quantidade * larguraChip + 6.0 * (quantidade - 1) + 12;
    double x = std::clamp(largura / 2 - w / 2, esquerda, direita - w);
    return {x, 17, w, 62};
}

Retangulo DisposicaoInterface::chip(int posicao, int quantidade) const {
    auto b = barraChips(quantidade);
    double w = (b.largura - 12 - 6.0 * (std::max(1, quantidade) - 1)) / std::max(1, quantidade);
    return {b.x + 6 + posicao * (w + 6), b.y + 6, w, 50};
}

Retangulo DisposicaoInterface::menu(int posicao, int quantidade, bool funcao) const {
    auto c = chip(posicao, quantidade);
    const double w = 330;
    return {std::clamp(c.x + c.largura / 2 - w / 2, 12.0, largura - 12 - w), 89, w, funcao ? 166.0 : 144.0};
}

DisposicaoTelaInicial::DisposicaoTelaInicial(int larguraPixels, int alturaPixels) {
    DisposicaoInterface base(larguraPixels, alturaPixels);
    escala = base.escala; largura = base.largura; altura = base.altura;
}

// A faixa reage a um gol ja confirmado; nao interfere na contagem nem nas colisoes.
void FaixaGol::atualizar(double segundos, EstadoPartida anterior, const Partida& partida, double duracaoComemoracao) {
    if (std::isfinite(segundos) && segundos > 0) tempoDecorrido_ = std::min(duracao_, tempoDecorrido_ + segundos);
    if (anterior == EstadoPartida::BolaEmVoo &&
        (partida.estado() == EstadoPartida::FaseConcluida || partida.estado() == EstadoPartida::Vitoria) &&
        partida.cobranca().resultado().tipoResultado == ResultadoCobranca::Gol) {
        duracao_ = std::isfinite(duracaoComemoracao) ? std::max(duracaoPadrao, duracaoComemoracao) : duracaoPadrao;
        tempoDecorrido_ = 0;
    }
}

double FaixaGol::progresso() const { return std::clamp(tempoDecorrido_ / duracao_, 0.0, 1.0); }

} // namespace falta::tela
