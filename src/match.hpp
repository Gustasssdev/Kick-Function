#pragma once

#include "mechanics.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace falta {

struct PreviewPolicy {
    double fadeStart = 1.2;
    double end = 1.2;
};

double previewOpacity(const PreviewPolicy& policy, double progress);
bool previewDashVisible(const PreviewPolicy& policy, double progress);

struct PhaseDefinition {
    std::string id = "frontal";
    std::string title = "Cobranca frontal";
    std::string hint = "Ajuste a funcao e a mira";
    Scene scene;
    ShotParameters initialParameters;
    int attempts = 3;
    PreviewPolicy preview;
};

struct ShotRecord {
    ShotParameters parameters;
    double launchTime = 0.0;
    int attempt = 0;
    Event result;
    std::vector<Vec3> points;
};

// Catalogo jogavel; as fases restantes entram como novas definicoes.
std::vector<PhaseDefinition> initialCampaign();

enum class MatchState { Preparing, Flying, AttemptComplete, PhaseComplete, Victory, Defeat };

class Match {
public:
    explicit Match(std::vector<PhaseDefinition> phases = initialCampaign());
    const PhaseDefinition& phase() const { return phases_[phaseIndex_]; }
    std::size_t phaseIndex() const { return phaseIndex_; }
    std::size_t phaseCount() const { return phases_.size(); }
    int attemptsUsed() const { return attemptsUsed_; }
    int attemptsRemaining() const { return phase().attempts - attemptsUsed_; }
    MatchState state() const { return state_; }
    const Flight& flight() const { return flight_; }
    const std::optional<ShotRecord>& lastShot() const { return lastShot_; }
    bool canEdit() const { return state_ == MatchState::Preparing; }
    bool canShoot() const;
    bool canContinue() const;
    bool launch(const ShotParameters& parameters);
    void advance(double seconds);
    bool nextAttempt();
    bool nextPhase();
    bool restartCampaign();
private:
    void preparePhase();
    std::vector<PhaseDefinition> phases_;
    std::size_t phaseIndex_ = 0;
    int attemptsUsed_ = 0;
    MatchState state_ = MatchState::Preparing;
    Flight flight_;
    std::optional<ShotRecord> lastShot_;
};

} // namespace falta
