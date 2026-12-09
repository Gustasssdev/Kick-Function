#include "mecanica.hpp"

#include <algorithm>
#include <cmath>

namespace falta {

void Goleiro::iniciarCobranca() {
    if (!pronto()) return;
    estado_ = EstadoGoleiro::Observando;
    alvo_ = x_;
    temporizador_ = velocidade_ = 0.0;
    saltoUsado_ = false;
}

void Goleiro::encerrarCobranca() {
    if (estado_ == EstadoGoleiro::Pronto || estado_ == EstadoGoleiro::Recuperando) return;
    estado_ = EstadoGoleiro::Recuperando;
    alvo_ = 0.0;
    temporizador_ = velocidade_ = 0.0;
}

void Goleiro::limitarMovimentoAoContato(double xAnterior, double elevacaoAnterior, double fracao) {
    x_ = xAnterior + (x_ - xAnterior) * std::clamp(fracao, 0.0, 1.0);
    elevacao_ = elevacaoAnterior + (elevacao_ - elevacaoAnterior) * std::clamp(fracao, 0.0, 1.0);
}

void Goleiro::avancarSalto(double segundos, const ConfiguracaoGoleiro& configuracao) {
    if (!saltando_) return;
    tempoSaltoDecorrido_ = std::min(configuracao.duracaoSalto, tempoSaltoDecorrido_ + segundos);
    double u = tempoSaltoDecorrido_ / configuracao.duracaoSalto;
    elevacao_ = 4.0 * configuracao.elevacaoSalto * u * (1.0 - u);
    if (tempoSaltoDecorrido_ >= configuracao.duracaoSalto - 1e-10) {
        saltando_ = false;
        elevacao_ = 0.0;
    }
}

void Goleiro::avancar(double segundos, const std::optional<ObservacaoBola>& bola,
                         const ConfiguracaoGoleiro& configuracao, const Mundo& mundo) {
    if (!configuracao.habilitado) {
        *this = Goleiro{};
        return;
    }
    if (segundos <= 0.0 || !std::isfinite(segundos)) return;
    velocidade_ = 0.0;
    avancarSalto(segundos, configuracao);
    if (estado_ == EstadoGoleiro::Pronto) return;
    if (estado_ == EstadoGoleiro::Recuperando) {
        double delta = std::clamp(-x_, -configuracao.velocidadeRetorno * segundos,
                                  configuracao.velocidadeRetorno * segundos);
        x_ += delta;
        velocidade_ = delta / segundos;
        if (std::abs(x_) < 1e-10 && !saltando_) {
            x_ = 0.0;
            temporizador_ += segundos;
            if (temporizador_ + 1e-12 >= configuracao.pausaRetorno) {
                estado_ = EstadoGoleiro::Pronto;
                temporizador_ = 0.0;
            }
        } else temporizador_ = 0.0;
        return;
    }
    if (!bola) return;
    if (estado_ == EstadoGoleiro::Observando) {
        double distancia = bola->posicao.z - configuracao.z;
        if (distancia > configuracao.distanciaPercepcao || distancia < -configuracao.meiaProfundidade)
            return;
        estado_ = EstadoGoleiro::Reagindo;
        temporizador_ = 0.0;
    }
    if (estado_ == EstadoGoleiro::Reagindo) {
        temporizador_ += segundos;
        if (temporizador_ + 1e-12 >= configuracao.tempoReacao) estado_ = EstadoGoleiro::Defendendo;
        // A transicao ocorre no limite do passo; movimento so no proximo passo.
        return;
    }
    // Extrapolacao local da observacao; nao utiliza os coeficientes do chute.
    const double limite = std::max(0.0, mundo.larguraGol / 2.0 - configuracao.meiaLargura);
    alvo_ = std::clamp(bola->posicao.x + bola->velocidade.x * configuracao.antecipacao,
                         -limite, limite);
    double delta = std::clamp(alvo_ - x_, -configuracao.velocidadeMaxima * segundos,
                              configuracao.velocidadeMaxima * segundos);
    x_ += delta;
    velocidade_ = delta / segundos;
    const double distancia = bola->posicao.z - configuracao.z;
    const double alturaObservada = bola->posicao.y + bola->velocidade.y * configuracao.antecipacao;
    if (configuracao.saltoHabilitado && !saltoUsado_ && distancia >= 0 && distancia <= configuracao.distanciaSalto &&
        alturaObservada + mundo.raio > configuracao.altura) {
        saltoUsado_ = saltando_ = true;
        tempoSaltoDecorrido_ = 0.0;
    }
}

CaixaAlinhada caixaGoleiro(double x, const ConfiguracaoGoleiro& configuracao, double elevacao) {
    return {{x - configuracao.meiaLargura, elevacao, configuracao.z - configuracao.meiaProfundidade},
            {x + configuracao.meiaLargura, elevacao + configuracao.altura, configuracao.z + configuracao.meiaProfundidade}};
}

const char* textoEstadoGoleiro(EstadoGoleiro estado) {
    switch (estado) {
    case EstadoGoleiro::Pronto: return "pronto";
    case EstadoGoleiro::Observando: return "observando";
    case EstadoGoleiro::Reagindo: return "reagindo";
    case EstadoGoleiro::Defendendo: return "defendendo";
    case EstadoGoleiro::Recuperando: return "voltando ao centro";
    }
    return "pronto";
}

// Teste de colisao, separado da decisao da IA: aqui a simulacao conhece a trajetoria.
Evento primeiroEventoGoleiro(const ParametrosCobranca& p, const Cenario& cenario,
                           double de, double ate, double xAnterior, double proximoX,
                           double elevacaoAnterior, double proximaElevacao) {
    if (!cenario.goleiro.habilitado || ate <= de) return {};
    const auto& w = cenario.mundo;
    CaixaAlinhada estacionaria = caixaGoleiro(0.0, cenario.goleiro);
    const double passo = passoSeguroProgresso(p, w);
    // Referencial relativo: a caixa fica fixa; subtrai-se o deslocamento do goleiro.
    for (double a = de; a < ate - 1e-12;) {
        double b = std::min(ate, a + passo);
        double xInicial = xAnterior + (proximoX - xAnterior) * (a - de) / (ate - de);
        double xFinal = xAnterior + (proximoX - xAnterior) * (b - de) / (ate - de);
        Vetor3 inicio = calcularPosicao(p, w, a), fimTrecho = calcularPosicao(p, w, b);
        inicio.x -= xInicial;
        fimTrecho.x -= xFinal;
        inicio.y -= elevacaoAnterior + (proximaElevacao - elevacaoAnterior) * (a - de) / (ate - de);
        fimTrecho.y -= elevacaoAnterior + (proximaElevacao - elevacaoAnterior) * (b - de) / (ate - de);
        if (auto contatoDetectado = contatoEsferaCaixa(inicio, fimTrecho, w.raio + w.toleranciaColisao, estacionaria)) {
            double u = a + *contatoDetectado * (b - a);
            return {ResultadoCobranca::Defesa, u, calcularPosicao(p, w, u), -1};
        }
        a = b;
    }
    return {};
}

} // namespace falta
