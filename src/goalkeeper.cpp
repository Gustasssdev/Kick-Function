#include "mechanics.hpp"

#include <algorithm>
#include <cmath>

namespace falta {

void Goalkeeper::startShot() {
    if (!ready()) return;
    state_ = KeeperState::Observing;
    target_ = x_;
    timer_ = velocity_ = 0.0;
    jumpUsed_ = false;
}

void Goalkeeper::finishShot() {
    if (state_ == KeeperState::Waiting || state_ == KeeperState::Recovering) return;
    state_ = KeeperState::Recovering;
    target_ = 0.0;
    timer_ = velocity_ = 0.0;
}

void Goalkeeper::truncateMotion(double previousX, double previousLift, double fraction) {
    x_ = previousX + (x_ - previousX) * std::clamp(fraction, 0.0, 1.0);
    lift_ = previousLift + (lift_ - previousLift) * std::clamp(fraction, 0.0, 1.0);
}

void Goalkeeper::advanceJump(double seconds, const GoalkeeperSettings& settings) {
    if (!jumping_) return;
    jumpElapsed_ = std::min(settings.jumpDuration, jumpElapsed_ + seconds);
    double u = jumpElapsed_ / settings.jumpDuration;
    lift_ = 4.0 * settings.jumpLift * u * (1.0 - u);
    if (jumpElapsed_ >= settings.jumpDuration - 1e-10) {
        jumping_ = false;
        lift_ = 0.0;
    }
}

void Goalkeeper::advance(double seconds, const std::optional<BallObservation>& ball,
                         const GoalkeeperSettings& settings, const World& world) {
    if (!settings.enabled) {
        *this = Goalkeeper{};
        return;
    }
    if (seconds <= 0.0 || !std::isfinite(seconds)) return;
    velocity_ = 0.0;
    advanceJump(seconds, settings);
    if (state_ == KeeperState::Waiting) return;
    if (state_ == KeeperState::Recovering) {
        double delta = std::clamp(-x_, -settings.recoverySpeed * seconds,
                                  settings.recoverySpeed * seconds);
        x_ += delta;
        velocity_ = delta / seconds;
        if (std::abs(x_) < 1e-10 && !jumping_) {
            x_ = 0.0;
            timer_ += seconds;
            if (timer_ + 1e-12 >= settings.recoveryPause) {
                state_ = KeeperState::Waiting;
                timer_ = 0.0;
            }
        } else timer_ = 0.0;
        return;
    }
    if (!ball) return;
    if (state_ == KeeperState::Observing) {
        double distance = ball->position.z - settings.z;
        if (distance > settings.perceptionDistance || distance < -settings.halfDepth)
            return;
        state_ = KeeperState::Reacting;
        timer_ = 0.0;
    }
    if (state_ == KeeperState::Reacting) {
        timer_ += seconds;
        if (timer_ + 1e-12 >= settings.reactionTime) state_ = KeeperState::Defending;
        // A transicao ocorre no limite do passo; movimento so no proximo passo.
        return;
    }
    const double limit = std::max(0.0, world.goalWidth / 2.0 - settings.halfWidth);
    target_ = std::clamp(ball->position.x + ball->velocity.x * settings.anticipation,
                         -limit, limit);
    double delta = std::clamp(target_ - x_, -settings.maxSpeed * seconds,
                              settings.maxSpeed * seconds);
    x_ += delta;
    velocity_ = delta / seconds;
    const double distance = ball->position.z - settings.z;
    const double observedHeight = ball->position.y + ball->velocity.y * settings.anticipation;
    if (settings.jumpEnabled && !jumpUsed_ && distance >= 0 && distance <= settings.jumpDistance &&
        observedHeight + world.radius > settings.height) {
        jumpUsed_ = jumping_ = true;
        jumpElapsed_ = 0.0;
    }
}

Aabb goalkeeperBox(double x, const GoalkeeperSettings& settings, double lift) {
    return {{x - settings.halfWidth, lift, settings.z - settings.halfDepth},
            {x + settings.halfWidth, lift + settings.height, settings.z + settings.halfDepth}};
}

const char* keeperStateText(KeeperState state) {
    switch (state) {
    case KeeperState::Waiting: return "pronto";
    case KeeperState::Observing: return "observando";
    case KeeperState::Reacting: return "reagindo";
    case KeeperState::Defending: return "defendendo";
    case KeeperState::Recovering: return "voltando ao centro";
    }
    return "pronto";
}

Event firstGoalkeeperEvent(const ShotParameters& p, const Scene& scene,
                           double from, double to, double previousX, double nextX,
                           double previousLift, double nextLift) {
    if (!scene.goalkeeper.enabled || to <= from) return {};
    const auto& w = scene.world;
    Aabb stationary = goalkeeperBox(0.0, scene.goalkeeper);
    const double step = safeProgressStep(p, w);
    // Referencial relativo: a caixa fica fixa; subtrai-se o deslocamento do goleiro.
    for (double a = from; a < to - 1e-12;) {
        double b = std::min(to, a + step);
        double startX = previousX + (nextX - previousX) * (a - from) / (to - from);
        double endX = previousX + (nextX - previousX) * (b - from) / (to - from);
        Vec3 start = position(p, w, a), finish = position(p, w, b);
        start.x -= startX;
        finish.x -= endX;
        start.y -= previousLift + (nextLift - previousLift) * (a - from) / (to - from);
        finish.y -= previousLift + (nextLift - previousLift) * (b - from) / (to - from);
        if (auto hit = sweptSphereBox(start, finish, w.radius + w.collisionTolerance, stationary)) {
            double u = a + *hit * (b - a);
            return {Outcome::Saved, u, position(p, w, u), -1};
        }
        a = b;
    }
    return {};
}

} // namespace falta
