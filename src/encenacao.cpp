#include "encenacao.hpp"

#include <algorithm>
#include <cmath>

namespace falta::cena {
namespace {
struct Ficha { const char* pasta; int quadros; bool laco; };
constexpr std::array<Ficha, quantidadeAnimacoes> fichas{{
    {"parado", 49, true}, {"corrida", 17, true}, {"chute", 50, false},
    {"comemoracao_mortal", 60, false}, {"comemoracao_siu", 58, false}, {"comemoracao_joelhos", 62, false},
    {"comemoracao_pele", 56, false}, {"comemoracao_bracos", 58, false},
    {"derrota_agachado", 84, false}, {"derrota_deitado", 74, false}, {"derrota_cabisbaixo", 94, false},
}};
constexpr std::array<Ficha, quantidadeAnimacoesGoleiro> fichasGoleiro{{
    {"parado", 25, true}, {"lateral", 13, true}, {"salto", 21, false}, {"defesa", 36, false},
}};
const Ficha& ficha(Animacao a) { return fichas[static_cast<std::size_t>(a)]; }
const Ficha& ficha(AnimacaoGoleiro a) { return fichasGoleiro[static_cast<std::size_t>(a)]; }
}

const char* nomePasta(Animacao a) { return ficha(a).pasta; }
const char* nomePasta(AnimacaoGoleiro a) { return ficha(a).pasta; }
int quadrosEsperados(Animacao a) { return ficha(a).quadros; }
int quadrosEsperados(AnimacaoGoleiro a) { return ficha(a).quadros; }
bool emLaco(Animacao a) { return ficha(a).laco; }
bool emLaco(AnimacaoGoleiro a) { return ficha(a).laco; }
double duracao(Animacao a) { return (ficha(a).quadros - 1) / quadrosPorSegundo; }
double duracao(AnimacaoGoleiro a) { return (ficha(a).quadros - 1) / quadrosPorSegundo; }

PontoCena paraMundo(double origemX, double origemZ, double guinadaGraus, PontoCena p) {
    const double a = guinadaGraus * std::acos(-1.0) / 180.0, c = std::cos(a), s = std::sin(a);
    return {origemX + p.x * c + p.z * s, p.y, origemZ - p.x * s + p.z * c};
}

PontoCena posicaoCobradorParado(double bolaX, double bolaZ) {
    return {bolaX - recuoLateralCobrador, 0.0, bolaZ + recuoCobrador};
}

bool CorridaChute::iniciar() {
    if (ativa()) return false;
    tempo_ = 0.0; lancada_ = false;
    return true;
}

void CorridaChute::avancar(double segundos) {
    if (!ativa() || !std::isfinite(segundos) || segundos <= 0) return;
    tempo_ += segundos;
    if (!lancada_) tempo_ = std::min(tempo_, instanteContatoChute);
}

void CorridaChute::lancar() {
    if (!emCorrida()) return;
    tempo_ = instanteContatoChute; lancada_ = true;
}

void CorridaChute::encerrar() { tempo_ = -1.0; lancada_ = false; }

void AnimadorGoleiro::atualizar(double segundos, bool noAr, double velocidadeLateral) {
    if (!std::isfinite(segundos) || segundos < 0) segundos = 0;
    tempoSalto_ = noAr ? (tempoSalto_ < 0 ? 0.0 : tempoSalto_ + segundos) : -1.0;
    velocidade_ = std::isfinite(velocidadeLateral) ? velocidadeLateral : 0.0;
}

AnimacaoGoleiro AnimadorGoleiro::animacao() const {
    if (tempoSalto_ >= 0) return AnimacaoGoleiro::Salto;
    return std::abs(velocidade_) > velocidadeMinimaLateral ? AnimacaoGoleiro::Lateral : AnimacaoGoleiro::Parado;
}

} // namespace falta::cena
