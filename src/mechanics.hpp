#pragma once

#include <optional>
#include <limits>
#include <string>
#include <vector>

namespace falta {

constexpr double pi = 3.14159265358979323846;

struct Vec3 {
    double x{}, y{}, z{};
    Vec3 operator+(Vec3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vec3 operator-(Vec3 b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
};

enum class Curve { Straight, Quadratic, Sine };

struct ShotParameters {
    Curve curve = Curve::Sine;
    double first = 2.8;    // amplitude (seno) ou a (quadratica lateral)
    double frequency = 0.75;
    double aimDegrees = 0.0;
    double heightA = -4.0;
    double heightB = 4.8;
};

// Valores iniciais de calibracao desta bancada, nao requisitos do professor.
struct World {
    double startX = 0.0;
    double distance = 24.0;
    double radius = 0.14;
    double forwardSpeed = 8.0;
    double arcScale = 4.0;
    double landingProgress = 1.2;
    double goalWidth = 7.2;
    double goalHeight = 2.4;
    double postSize = 0.16;
    double collisionTolerance = 0.001;
    bool adjustableHeight = false;
};

struct HeightArc { double a, b; };
HeightArc heightArc(const ShotParameters& p, const World& w);
double landingProgress(const ShotParameters& p, const World& w);

struct Aabb { Vec3 min, max; };
struct Opponent { double x, z; };

// Patrulha lateral periodica: centro.x + amplitude * sen(2*pi*t/period + phase).
struct MovingOpponent {
    Opponent center;
    double amplitude = 2.0;
    double period = 4.0;
    double phase = 0.0; // radianos
};

struct GoalkeeperSettings {
    bool enabled = true;
    double z = 0.7;
    double perceptionDistance = 8.0;
    double reactionTime = 0.28;
    double maxSpeed = 2.6;
    double anticipation = 0.14;
    double halfWidth = 0.55;
    double height = 1.9;
    double halfDepth = 0.28;
    double recoverySpeed = 1.7;
    double recoveryPause = 0.25;
    bool jumpEnabled = false;
    double jumpLift = 0.65;
    double jumpDuration = 0.85;
    double jumpDistance = 3.2;
};

struct Scene {
    World world;
    std::vector<Opponent> opponents{{-2.5, 18.0}, {0.0, 12.0},
                                    {2.3, 7.0}, {-0.8, 3.8}};
    GoalkeeperSettings goalkeeper;
    std::vector<MovingOpponent> movingOpponents;
};

enum class Outcome { None, Goal, Opponent, Frame, Ground, Wide, Saved };
struct Event {
    Outcome outcome = Outcome::None;
    double progress = 0.0;
    Vec3 position;
    int opponent = -1;
};

enum class KeeperState { Waiting, Observing, Reacting, Defending, Recovering };

struct BallObservation {
    Vec3 position;
    Vec3 velocity;
};

// Nao recebe ShotParameters nem acesso ao avaliador de trajetoria.
class Goalkeeper {
public:
    void startShot();
    void finishShot();
    void advance(double seconds, const std::optional<BallObservation>& ball,
                 const GoalkeeperSettings& settings, const World& world);
    bool ready() const { return state_ == KeeperState::Waiting; }
    KeeperState state() const { return state_; }
    double x() const { return x_; }
    double target() const { return target_; }
    double velocity() const { return velocity_; }
    double reactionElapsed() const { return timer_; }
    double lift() const { return lift_; }
    bool airborne() const { return jumping_; }
    bool jumped() const { return jumpUsed_; }
private:
    friend class Flight;
    void truncateMotion(double previousX, double previousLift, double fraction);
    void advanceJump(double seconds, const GoalkeeperSettings& settings);
    KeeperState state_ = KeeperState::Waiting;
    double x_ = 0.0;
    double target_ = 0.0;
    double velocity_ = 0.0;
    double timer_ = 0.0;
    double lift_ = 0.0, jumpElapsed_ = 0.0;
    bool jumping_ = false, jumpUsed_ = false;
};

Aabb goalkeeperBox(double x, const GoalkeeperSettings& settings, double lift = 0.0);
const char* keeperStateText(KeeperState state);
Event firstGoalkeeperEvent(const ShotParameters& p, const Scene& scene,
                          double from, double to, double previousX, double nextX,
                          double previousLift = 0.0, double nextLift = 0.0);

std::optional<double> parseNumber(const std::string& input);
bool validParameters(const ShotParameters& p);
Vec3 position(const ShotParameters& p, const World& w, double u);
double safeProgressStep(const ShotParameters& p, const World& w);
Aabb opponentBox(const Opponent& opponent);
Opponent movingOpponentAt(const MovingOpponent& opponent, double sceneTime);
Event firstMovingOpponentEvent(const ShotParameters& p, const Scene& scene,
                               double from, double to, double sceneTimeAtFrom);
std::vector<Aabb> goalFrame(const World& w);
double squaredDistanceToBox(Vec3 p, const Aabb& box);
// Fracao do primeiro contato de uma esfera em movimento retilineo com AABB.
std::optional<double> sweptSphereBox(Vec3 from, Vec3 to, double radius,
                                     const Aabb& box);
Event firstEvent(const ShotParameters& p, const Scene& scene,
                 double from, double to, bool scoreGoals = true);
std::vector<Vec3> preview(const ShotParameters& p, const Scene& scene,
                          Event& end, double maxProgress = std::numeric_limits<double>::infinity());
const char* outcomeText(Outcome outcome);

class Flight {
public:
    bool launch(const ShotParameters& parameters);
    void reset();
    void advance(double seconds, const Scene& scene);
    bool flying() const { return active_; }
    bool finished() const { return result_.outcome != Outcome::None; }
    double progress() const { return progress_; }
    double sceneTime() const { return sceneTime_; }
    const ShotParameters& parameters() const { return parameters_; }
    const Event& result() const { return result_; }
    const Goalkeeper& goalkeeper() const { return goalkeeper_; }
    const std::vector<Vec3>& path() const { return path_; }
    double launchTime() const { return launchTime_; }
private:
    ShotParameters parameters_;
    double progress_ = 0.0;
    double accumulator_ = 0.0;
    double sceneTime_ = 0.0; // avanca tambem na preparacao; reset da bola preserva
    bool active_ = false;
    Event result_;
    Goalkeeper goalkeeper_;
    Vec3 previousObservation_;
    bool hasPreviousObservation_ = false;
    std::vector<Vec3> path_; // somente posicoes percorridas, sem extensao futura
    double launchTime_ = 0.0;
};

} // namespace falta
