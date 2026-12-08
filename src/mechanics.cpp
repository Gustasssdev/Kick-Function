#include "mechanics.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <limits>

namespace falta {

std::optional<double> parseNumber(const std::string& input) {
    if (input.empty()) return {};
    std::string normalized = input;
    std::replace(normalized.begin(), normalized.end(), ',', '.');
    std::size_t i = (normalized[0] == '-' || normalized[0] == '+') ? 1 : 0;
    bool digit = false, decimal = false;
    for (; i < normalized.size(); ++i) {
        char c = normalized[i];
        if (c >= '0' && c <= '9') digit = true;
        else if (c == '.' && !decimal) decimal = true;
        else return {};
    }
    if (!digit || normalized.back() == '.') return {};
    if (normalized[0] == '+') normalized.erase(0, 1);
    double value = 0.0;
    auto converted = std::from_chars(normalized.data(),
                                     normalized.data() + normalized.size(), value);
    if (converted.ec != std::errc{} ||
        converted.ptr != normalized.data() + normalized.size() || !std::isfinite(value))
        return {};
    return value;
}

bool validParameters(const ShotParameters& p) {
    if (!std::isfinite(p.heightA) || p.heightA < -12.0 || p.heightA > -1.0 ||
        !std::isfinite(p.heightB) || p.heightB < 1.0 || p.heightB > 12.0) return false;
    if (!std::isfinite(p.aimDegrees) || std::abs(p.aimDegrees) > 20.0) return false;
    if (p.curve == Curve::Straight) return true;
    if (!std::isfinite(p.first)) return false;
    if (p.curve == Curve::Quadratic) return std::abs(p.first) <= 8.0;
    if (p.curve != Curve::Sine) return false;
    return std::abs(p.first) <= 5.0 && std::isfinite(p.frequency) &&
           p.frequency >= 0.25 && p.frequency <= 2.5;
}

HeightArc heightArc(const ShotParameters& p, const World& w) {
    return w.adjustableHeight ? HeightArc{p.heightA, p.heightB} :
                                HeightArc{-w.arcScale, w.arcScale * w.landingProgress};
}

double landingProgress(const ShotParameters& p, const World& w) {
    if (!w.adjustableHeight) return w.landingProgress;
    return -p.heightB / p.heightA;
}

Vec3 position(const ShotParameters& p, const World& w, double u) {
    double lateral = 0.0;
    if (p.curve == Curve::Quadratic) lateral = p.first * u * u;
    if (p.curve == Curve::Sine) lateral = p.first * std::sin(2.0 * pi * p.frequency * u);
    const auto height = heightArc(p, w);
    return {w.startX + w.distance * u * std::tan(p.aimDegrees * pi / 180.0) + lateral,
            w.radius + height.a * u * u + height.b * u,
            w.distance * (1.0 - u)};
}

double safeProgressStep(const ShotParameters& p, const World& w) {
    double lateralSecond = 0.0;
    if (p.curve == Curve::Quadratic) lateralSecond = 2.0 * std::abs(p.first);
    if (p.curve == Curve::Sine)
        lateralSecond = std::abs(p.first) * std::pow(2.0 * pi * p.frequency, 2);
    const double bound = std::hypot(lateralSecond, 2.0 * heightArc(p, w).a);
    // Erro entre curva e corda <= max|P''| * du^2 / 8.
    return std::min(0.01, std::sqrt(8.0 * w.collisionTolerance / bound));
}

Aabb opponentBox(const Opponent& o) {
    return {{o.x - 0.48, 0.0, o.z - 0.28}, {o.x + 0.48, 1.88, o.z + 0.28}};
}

Opponent movingOpponentAt(const MovingOpponent& opponent, double sceneTime) {
    return {opponent.center.x + opponent.amplitude *
            std::sin(2.0 * pi * sceneTime / opponent.period + opponent.phase), opponent.center.z};
}

Event firstMovingOpponentEvent(const ShotParameters& p, const Scene& scene,
                               double from, double to, double sceneTimeAtFrom) {
    const auto& w = scene.world;
    Event best;
    const double duration = w.distance / w.forwardSpeed;
    double ballSecond = p.curve == Curve::Quadratic ? 2.0 * std::abs(p.first) :
        p.curve == Curve::Sine ? std::abs(p.first) * std::pow(2.0 * pi * p.frequency, 2) : 0.0;
    for (std::size_t i = 0; i < scene.movingOpponents.size(); ++i) {
        const auto& opponent = scene.movingOpponents[i];
        // Limite da curvatura relativa inclui bola E patrulha, mesmo se um
        // ciclo inteiro ocorrer entre duas observacoes. Nao amostrar so as pontas.
        double relativeSecond = std::hypot(ballSecond + std::abs(opponent.amplitude) *
                                std::pow(2.0 * pi * duration / opponent.period, 2), 2.0 * heightArc(p, w).a);
        double step = std::min(0.01, std::sqrt(8.0 * w.collisionTolerance / relativeSecond));
        const auto stationary = opponentBox({0.0, opponent.center.z});
        for (double a = from; a < to - 1e-12;) {
            double b = std::min(to, a + step);
            Vec3 start = position(p, w, a), finish = position(p, w, b);
            start.x -= movingOpponentAt(opponent, sceneTimeAtFrom + (a - from) * duration).x;
            finish.x -= movingOpponentAt(opponent, sceneTimeAtFrom + (b - from) * duration).x;
            if (auto hit = sweptSphereBox(start, finish, w.radius + w.collisionTolerance, stationary)) {
                double u = a + *hit * (b - a);
                if (best.outcome == Outcome::None || u < best.progress - 1e-10)
                    best = {Outcome::Opponent, u, position(p, w, u),
                            static_cast<int>(scene.opponents.size() + i)};
                break;
            }
            a = b;
        }
    }
    return best;
}

std::vector<Aabb> goalFrame(const World& w) {
    const double half = w.goalWidth / 2.0, t = w.postSize;
    return {{{-half - t, 0.0, -t}, {-half, w.goalHeight + t, t}},
            {{half, 0.0, -t}, {half + t, w.goalHeight + t, t}},
            {{-half, w.goalHeight, -t}, {half, w.goalHeight + t, t}}};
}

double squaredDistanceToBox(Vec3 p, const Aabb& b) {
    const auto sq = [](double v, double lo, double hi) {
        double d = v - std::clamp(v, lo, hi);
        return d * d;
    };
    return sq(p.x, b.min.x, b.max.x) + sq(p.y, b.min.y, b.max.y) +
           sq(p.z, b.min.z, b.max.z);
}

std::optional<double> sweptSphereBox(Vec3 from, Vec3 to, double radius,
                                     const Aabb& box) {
    const Vec3 delta = to - from;
    const std::array<double, 3> origin{from.x, from.y, from.z};
    const std::array<double, 3> velocity{delta.x, delta.y, delta.z};
    const std::array<double, 3> low{box.min.x, box.min.y, box.min.z};
    const std::array<double, 3> high{box.max.x, box.max.y, box.max.z};
    std::vector<double> breaks{0.0, 1.0};
    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(velocity[axis]) < 1e-14) continue;
        for (double edge : {low[axis], high[axis]}) {
            double t = (edge - origin[axis]) / velocity[axis];
            if (t > 0.0 && t < 1.0) breaks.push_back(t);
        }
    }
    std::sort(breaks.begin(), breaks.end());
    // A distancia quadrada a uma caixa e quadratica por trecho entre faces.
    for (std::size_t k = 0; k + 1 < breaks.size(); ++k) {
        double left = breaks[k], right = breaks[k + 1];
        if (squaredDistanceToBox(from + delta * left, box) <= radius * radius + 1e-12)
            return left;
        double a = 0.0, b = 0.0, c = -radius * radius;
        for (int axis = 0; axis < 3; ++axis) {
            double middle = origin[axis] + velocity[axis] * (left + right) / 2.0;
            if (middle >= low[axis] && middle <= high[axis]) continue;
            double offset = origin[axis] - (middle < low[axis] ? low[axis] : high[axis]);
            a += velocity[axis] * velocity[axis];
            b += 2.0 * velocity[axis] * offset;
            c += offset * offset;
        }
        if (a < 1e-20) continue;
        double discriminant = b * b - 4.0 * a * c;
        if (discriminant < -1e-12) continue;
        double contact = (-b - std::sqrt(std::max(0.0, discriminant))) / (2.0 * a);
        if (contact >= left - 1e-10 && contact <= right + 1e-10)
            return std::clamp(contact, left, right);
    }
    return {};
}

Event firstEvent(const ShotParameters& p, const Scene& scene,
                 double from, double to, bool scoreGoals) {
    const World& w = scene.world;
    Event best;
    best.progress = std::numeric_limits<double>::infinity();
    auto consider = [&](Outcome type, double u, int opponent = -1) {
        // Contatos ganham de gol em empate numerico; sao consultados primeiro.
        if (u >= from - 1e-10 && u <= to + 1e-10 && u < best.progress - 1e-10)
            best = {type, u, position(p, w, u), opponent};
    };
    const double step = safeProgressStep(p, w);
    const auto frames = goalFrame(w);
    for (double a = from; a < to - 1e-12;) {
        double b = std::min(to, a + step);
        Vec3 start = position(p, w, a), finish = position(p, w, b);
        const double conservativeRadius = w.radius + w.collisionTolerance;
        for (std::size_t i = 0; i < scene.opponents.size(); ++i)
            if (auto hit = sweptSphereBox(start, finish, conservativeRadius,
                                          opponentBox(scene.opponents[i])))
                consider(Outcome::Opponent, a + *hit * (b - a), static_cast<int>(i));
        for (const auto& frame : frames)
            if (auto hit = sweptSphereBox(start, finish, conservativeRadius, frame))
                consider(Outcome::Frame, a + *hit * (b - a));
        a = b;
        if (best.outcome != Outcome::None) break;
    }
    consider(Outcome::Ground, landingProgress(p, w));
    if (scoreGoals) {
        const double crossing = 1.0 + w.radius / w.distance;
        Vec3 at = position(p, w, crossing);
        bool inside = std::abs(at.x) + w.radius < w.goalWidth / 2.0 &&
                      at.y - w.radius > 0.0 && at.y + w.radius < w.goalHeight;
        consider(inside ? Outcome::Goal : Outcome::Wide, crossing);
    }
    if (best.outcome == Outcome::None) return {};
    return best;
}

std::vector<Vec3> preview(const ShotParameters& p, const Scene& scene, Event& end, double maxProgress) {
    std::vector<Vec3> points;
    // Arcos ajustaveis podem pousar muito depois do gol. Limitar a previa
    // ao trecho jogavel, sem inventar contato com o chao no fim do desenho.
    const double horizon = std::min(maxProgress, scene.world.adjustableHeight ?
                                   std::min(landingProgress(p, scene.world), 1.2) : scene.world.landingProgress);
    end = firstEvent(p, scene, 0.0, horizon, false);
    double limit = end.outcome == Outcome::None ? horizon : end.progress;
    double step = safeProgressStep(p, scene.world);
    for (double u = 0.0; u < limit; u += step) points.push_back(position(p, scene.world, u));
    points.push_back(position(p, scene.world, limit));
    return points;
}

const char* outcomeText(Outcome outcome) {
    switch (outcome) {
    case Outcome::Goal: return "GOL!";
    case Outcome::Opponent: return "Bola bloqueada por adversario";
    case Outcome::Frame: return "Na trave!";
    case Outcome::Ground: return "A bola tocou o chao";
    case Outcome::Wide: return "Para fora!";
    case Outcome::Saved: return "Defesa do goleiro!";
    default: return "Prepare sua trajetoria";
    }
}

bool Flight::launch(const ShotParameters& parameters) {
    if (active_ || !validParameters(parameters) || !goalkeeper_.ready()) return false;
    reset();
    parameters_ = parameters;
    launchTime_ = sceneTime_;
    active_ = true;
    goalkeeper_.startShot();
    return true;
}

void Flight::reset() {
    if (active_) goalkeeper_.finishShot();
    active_ = false;
    progress_ = 0.0;
    hasPreviousObservation_ = false;
    result_ = {};
    path_.clear();
}

void Flight::advance(double seconds, const Scene& scene) {
    if (seconds <= 0.0 || !std::isfinite(seconds)) return;
    accumulator_ += seconds;
    constexpr double tick = 1.0 / 120.0;
    while (accumulator_ + 1e-12 >= tick) {
        accumulator_ -= tick;
        const double timeAtStart = sceneTime_;
        sceneTime_ += tick;
        if (!active_) {
            goalkeeper_.advance(tick, std::nullopt, scene.goalkeeper, scene.world);
            continue;
        }
        const Vec3 observed = position(parameters_, scene.world, progress_);
        if (path_.empty()) path_.push_back(observed);
        const Vec3 velocity = hasPreviousObservation_ ? (observed - previousObservation_) * (1.0 / tick)
                                                       : Vec3{};
        previousObservation_ = observed;
        hasPreviousObservation_ = true;
        const double previousKeeperX = goalkeeper_.x();
        const double previousKeeperLift = goalkeeper_.lift();
        goalkeeper_.advance(tick, BallObservation{observed, velocity}, scene.goalkeeper, scene.world);
        double next = progress_ + tick * scene.world.forwardSpeed / scene.world.distance;
        Event hit = firstEvent(parameters_, scene, progress_, next);
        Event moving = firstMovingOpponentEvent(parameters_, scene, progress_, next, timeAtStart);
        if (moving.outcome != Outcome::None &&
            (hit.outcome == Outcome::None || moving.progress <= hit.progress + 1e-10)) hit = moving;
        Event save = firstGoalkeeperEvent(parameters_, scene, progress_, next,
                                          previousKeeperX, goalkeeper_.x(), previousKeeperLift, goalkeeper_.lift());
        if (save.outcome != Outcome::None &&
            (hit.outcome == Outcome::None || save.progress <= hit.progress + 1e-10)) hit = save;
        const double previousProgress = progress_;
        if (hit.outcome != Outcome::None) {
            goalkeeper_.truncateMotion(previousKeeperX, previousKeeperLift,
                                        (hit.progress - progress_) / (next - progress_));
            result_ = hit;
            progress_ = hit.progress;
            active_ = false;
            if (scene.goalkeeper.enabled) goalkeeper_.finishShot();
        } else progress_ = next;
        // Registrar apenas o intervalo realmente avancado, inclusive o ponto
        // exato de parada. Subdivisao conserva a precisao visual da curva.
        const double step = safeProgressStep(parameters_, scene.world);
        for (double u = previousProgress + step; u < progress_ - 1e-12; u += step)
            path_.push_back(position(parameters_, scene.world, u));
        path_.push_back(position(parameters_, scene.world, progress_));
    }
}

} // namespace falta
