#include "match.hpp"

#include <stdexcept>
#include <utility>

namespace falta {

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
    return {PhaseDefinition{}, left};
}

Match::Match(std::vector<PhaseDefinition> phases) : phases_(std::move(phases)) {
    if (phases_.empty()) throw std::invalid_argument("A campanha precisa de ao menos uma fase.");
    for (const auto& phase : phases_)
        if (phase.attempts <= 0 || !validParameters(phase.initialParameters))
            throw std::invalid_argument("Fase com tentativas ou parametros iniciais invalidos.");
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
