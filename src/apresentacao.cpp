#include "apresentacao.hpp"

#include <algorithm>
#include <cmath>

namespace falta::tela {

DisposicaoInterface::DisposicaoInterface(int larguraPixels, int alturaPixels, bool recolhido) {
    larguraPixels = std::max(1, larguraPixels); alturaPixels = std::max(1, alturaPixels);
    escala = std::min(larguraPixels / 1050.0, alturaPixels / 820.0);
    largura = larguraPixels / escala; altura = alturaPixels / escala;
    painelInferior = recolhido ? 48 : 220;
    baseViewport = static_cast<int>(std::lround((rodape + painelInferior) * escala));
    alturaViewport = std::max(1, alturaPixels - baseViewport - static_cast<int>(std::lround(cabecalho * escala)));
}

DisposicaoTelaInicial::DisposicaoTelaInicial(int larguraPixels, int alturaPixels) {
    DisposicaoInterface base(larguraPixels, alturaPixels, true);
    escala = base.escala; largura = base.largura; altura = base.altura;
}

Retangulo DisposicaoInterface::aba(int indice) const { return {24.0 + indice * 164, topoPainel() + 8, 150, 40}; }
Retangulo DisposicaoInterface::funcao(int indice) const { return {154.0 + indice * 136, topoPainel() + 61, 126, 34}; }
Retangulo DisposicaoInterface::parametro(int posicaoCampo, int quantidade) const {
    double coluna = (largura - 48 - 28 * (quantidade - 1)) / quantidade;
    return {24 + posicaoCampo * (coluna + 28), topoPainel() + 112, coluna, 92};
}
Retangulo DisposicaoInterface::valor(int posicaoCampo, int quantidade) const {
    auto r = parametro(posicaoCampo, quantidade); return {r.x + r.largura - 110, r.y - 4, 110, 34};
}
Retangulo DisposicaoInterface::deslizante(int posicaoCampo, int quantidade) const {
    auto r = parametro(posicaoCampo, quantidade); return {r.x, r.y + 38, r.largura, 24};
}

// A faixa reage a um gol ja confirmado; nao interfere na contagem nem nas colisoes.
void FaixaGol::atualizar(double segundos, EstadoPartida anterior, const Partida& partida) {
    if (std::isfinite(segundos) && segundos > 0) tempoDecorrido_ = std::min(duracao, tempoDecorrido_ + segundos);
    if (anterior == EstadoPartida::BolaEmVoo &&
        (partida.estado() == EstadoPartida::FaseConcluida || partida.estado() == EstadoPartida::Vitoria) &&
        partida.cobranca().resultado().tipoResultado == ResultadoCobranca::Gol)
        tempoDecorrido_ = 0;
}

double FaixaGol::progresso() const { return std::clamp(tempoDecorrido_ / duracao, 0.0, 1.0); }

} // namespace falta::tela
