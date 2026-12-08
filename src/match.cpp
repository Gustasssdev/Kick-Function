#include "match.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace falta {

namespace {
void corridor(Scene& scene, double z, double gapX) {
    for (int x = -9; x <= 9; ++x)
        if (std::abs(x - gapX) >= 1.2) scene.opponents.push_back({static_cast<double>(x), z});
}

void patrol(Scene& scene, double x, double z, double amplitude) {
    constexpr double period = 4.0;
    // A passagem fica fechada para a solucao de referencia se o chute ocorrer
    // em t=0; abre perto de t=1 e repete a cada quatro segundos.
    double arrival = (scene.world.distance - z) / scene.world.forwardSpeed;
    scene.movingOpponents.push_back({{x, z}, amplitude, period, -2.0 * pi * arrival / period});
}
}

std::vector<PhaseDefinition> initialCampaign() {
    PhaseDefinition left;
    left.id = "lateral-esquerda";
    left.title = "Lateral esquerda";
    left.hint = "Contorne a barreira pela esquerda";
    left.scene.world.startX = -6.0;
    // Barreira compacta inclinada em relacao a linha do gol. A curva pode
    // passar pelo corredor externo esquerdo e retornar para a abertura.
    left.scene.opponents = {{-4.5, 14.0}, {-3.55, 14.24}, {-2.6, 14.48}, {-1.65, 14.72}};
    left.initialParameters.curve = Curve::Straight;
    left.initialParameters.aimDegrees = 14.0;

    PhaseDefinition corner;
    corner.id = "cobranca-angulo";
    corner.title = "Cobranca ao angulo";
    corner.hint = "Combine curva, altura e mira";
    corner.scene.world.startX = -6.0;
    corner.scene.world.adjustableHeight = true;
    // Barreira principal e um marcador cobrindo o corredor externo: exige
    // combinar o contorno lateral com altura, sem obrigar uma familia de funcao.
    corner.scene.opponents = {{-6, 14}, {-5, 14}, {-4, 14}, {-3, 14}, {-2, 14}, {-6.9, 16}};
    corner.scene.goalkeeper.jumpEnabled = true;
    corner.scene.goalkeeper.maxSpeed = 2.8;
    corner.initialParameters = left.initialParameters;

    PhaseDefinition zigzag;
    zigzag.id = "zigue-zague";
    zigzag.title = "Zigue-zague";
    zigzag.hint = "Alterne lados e observe a patrulha";
    zigzag.scene.opponents.clear();
    corridor(zigzag.scene, 20.64, 4.0);
    corridor(zigzag.scene, 13.68, -3.5);
    corridor(zigzag.scene, 6.96, 4.5);
    patrol(zigzag.scene, -0.031, 10.56, 2.2);
    zigzag.scene.goalkeeper.maxSpeed = 3.4;
    zigzag.initialParameters.curve = Curve::Straight;

    PhaseDefinition combined;
    combined.id = "percurso-combinado";
    combined.title = "Percurso combinado";
    combined.hint = "Combine curva, mira e momento";
    combined.scene.opponents.clear();
    corridor(combined.scene, 21.6, 4.0);
    corridor(combined.scene, 16.8, -4.0);
    corridor(combined.scene, 10.8, 3.5);
    corridor(combined.scene, 5.28, -4.5);
    patrol(combined.scene, -0.058, 18.72, 2.2);
    patrol(combined.scene, -0.620, 13.44, 2.5);
    patrol(combined.scene, -1.320, 7.68, 2.8);
    combined.scene.goalkeeper.maxSpeed = 4.2;
    combined.initialParameters.curve = Curve::Straight;
    return {PhaseDefinition{}, left, corner, zigzag, combined};
}

Match::Match(std::vector<PhaseDefinition> phases) : phases_(std::move(phases)) {
    if (phases_.empty()) throw std::invalid_argument("A campanha precisa de ao menos uma fase.");
    for (const auto& phase : phases_) {
        if (phase.attempts <= 0 || !validParameters(phase.initialParameters))
            throw std::invalid_argument("Fase com tentativas ou parametros iniciais invalidos.");
        const auto& keeper = phase.scene.goalkeeper;
        if (keeper.jumpEnabled && (!std::isfinite(keeper.jumpDuration) || keeper.jumpDuration <= 0 ||
            !std::isfinite(keeper.jumpLift) || keeper.jumpLift < 0 || !std::isfinite(keeper.jumpDistance)))
            throw std::invalid_argument("Salto com parametros invalidos.");
        for (const auto& opponent : phase.scene.movingOpponents)
            if (!std::isfinite(opponent.period) || opponent.period <= 0 ||
                !std::isfinite(opponent.amplitude) || !std::isfinite(opponent.phase) ||
                !std::isfinite(opponent.center.x) || !std::isfinite(opponent.center.z))
                throw std::invalid_argument("Patrulha com parametros invalidos.");
    }
}

bool Match::canShoot() const {
    return canEdit() && attemptsRemaining() > 0 && flight_.goalkeeper().ready();
}

bool Match::canContinue() const {
    if (state_ == MatchState::AttemptComplete) return true;
    return (state_ == MatchState::PhaseComplete || state_ == MatchState::Victory ||
            state_ == MatchState::Defeat) && flight_.goalkeeper().ready();
}

bool Match::launch(const ShotParameters& parameters) {
    if (!canShoot() || !flight_.launch(parameters)) return false;
    ++attemptsUsed_;
    state_ = MatchState::Flying;
    return true;
}

void Match::advance(double seconds) {
    flight_.advance(seconds, phase().scene);
    if (state_ != MatchState::Flying || !flight_.finished()) return;
    if (flight_.result().outcome == Outcome::Goal)
        state_ = phaseIndex_ + 1 < phases_.size() ? MatchState::PhaseComplete : MatchState::Victory;
    else state_ = attemptsRemaining() > 0 ? MatchState::AttemptComplete : MatchState::Defeat;
}

bool Match::nextAttempt() {
    if (state_ != MatchState::AttemptComplete) return false;
    // Reinicia a bola, preservando tentativas e o retorno fisico do goleiro.
    flight_.reset();
    state_ = MatchState::Preparing;
    return true;
}

void Match::preparePhase() {
    attemptsUsed_ = 0;
    flight_ = Flight{};
    state_ = MatchState::Preparing;
}

bool Match::nextPhase() {
    if (state_ != MatchState::PhaseComplete || !canContinue()) return false;
    ++phaseIndex_;
    preparePhase();
    return true;
}

bool Match::restartCampaign() {
    if ((state_ != MatchState::Victory && state_ != MatchState::Defeat) || !canContinue()) return false;
    phaseIndex_ = 0;
    preparePhase();
    return true;
}

} // namespace falta
