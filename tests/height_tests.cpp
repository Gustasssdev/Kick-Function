#include "../src/match.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

using namespace falta;
namespace {
int checks = 0;
void check(bool condition, const std::string& message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}
bool near(double a, double b, double e = 1e-7) { return std::abs(a - b) < e; }
Flight simulate(const ShotParameters& p, const Scene& scene, int fps = 60) {
    Flight flight;
    check(flight.launch(p), "parametros numericos validos podem ser disparados");
    for (int i = 0; flight.flying() && i < fps * 8; ++i) flight.advance(1.0 / fps, scene);
    check(flight.finished(), "tentativa encerra");
    return flight;
}
}

int main() {
    try {
        auto phases = initialCampaign();
        const auto& scene = phases[2].scene;
        check(phases.size() == 5 && scene.world.adjustableHeight && scene.goalkeeper.jumpEnabled &&
              scene.movingOpponents.empty(), "terceira combina altura, barreira fixa e goleiro com salto");
        bool fixedOthers = true;
        for (std::size_t i : {0u, 1u, 3u, 4u})
            fixedOthers &= !phases[i].scene.world.adjustableHeight && !phases[i].scene.goalkeeper.jumpEnabled;
        check(fixedOthers, "altura e goleiro anteriores preservados nas demais fases");
        ShotParameters corner;
        corner.curve = Curve::Quadratic; corner.first = 8; corner.aimDegrees = -12.5;
        corner.heightA = -6; corner.heightB = 8;
        check(validParameters(corner), "solucao dentro dos limites");
        for (double bad : {0., 1., -12.1, -0.5, std::numeric_limits<double>::infinity()}) {
            auto p = corner; p.heightA = bad;
            check(!validParameters(p), "A vertical invalido rejeitado");
        }
        for (double bad : {0., -1., 12.1, std::numeric_limits<double>::quiet_NaN()}) {
            auto p = corner; p.heightB = bad;
            check(!validParameters(p), "B vertical invalido rejeitado");
        }
        auto minimum = corner; minimum.heightA = -12; minimum.heightB = 1;
        auto maximum = corner; maximum.heightA = -1; maximum.heightB = 12;
        check(validParameters(minimum) && validParameters(maximum), "extremos numericos aceitos mesmo quando nao marcam");

        const auto& w = scene.world;
        auto start = position(corner, w, 0);
        check(near(start.x, -6) && start.y == w.radius && start.z == 24, "C=r ancora bola no chao");
        double peakU = -corner.heightB / (2 * corner.heightA);
        auto peak = position(corner, w, peakU);
        check(near(peakU, 2.0 / 3) && peak.y > w.goalHeight, "pico acima do travessao antes da chegada");
        const double crossing = 1 + w.radius / w.distance;
        auto goal = position(corner, w, crossing);
        check(goal.y + w.radius < w.goalHeight && goal.y > 1.9 && std::abs(goal.x) > 3 &&
              std::abs(goal.x) + w.radius < w.goalWidth / 2, "bola inteira entra perto do canto superior");
        bool outside = true;
        for (double u = .399; u <= .435; u += .003)
            outside &= position(corner, w, u).x + w.radius < opponentBox(scene.opponents.front()).min.x;
        check(outside && position(corner, w, 1.0 / 3).y - w.radius > 1.88,
              "solucao passa por fora da barreira e por cima da cobertura externa");
        auto changed = corner; changed.heightA = -8;
        check(!near(position(changed, w, .5).y, position(corner, w, .5).y) &&
              !near(landingProgress(changed, w), landingProgress(corner, w)), "A altera arco e pouso");
        changed = corner; changed.heightB = 9;
        check(!near(position(changed, w, .5).y, position(corner, w, .5).y) &&
              !near(landingProgress(changed, w), landingProgress(corner, w)), "B altera arco e pouso");
        check(near(position(corner, phases[1].scene.world, .6).y, position(ShotParameters{}, phases[1].scene.world, .6).y),
              "altura personalizada nao vaza para fase automatica");

        Scene empty = scene; empty.opponents.clear(); empty.goalkeeper.enabled = false;
        auto early = corner; early.heightA = -12; early.heightB = 3;
        auto ground = firstEvent(early, empty, 0, 1.2);
        check(ground.outcome == Outcome::Ground && near(ground.progress, .25) && near(ground.position.y, w.radius),
              "pouso usa raiz real da quadratica, sem depender do antigo u=1.2");
        Event end;
        auto points = preview(early, empty, end);
        check(end.outcome == Outcome::Ground && near(points.back().z, 18) && near(points.back().y, w.radius),
              "previa termina no mesmo chao do voo");
        preview(maximum, empty, end);
        check(end.outcome == Outcome::None, "limite de desenho nao inventa contato em arco longo");

        ShotParameters low = corner; low.heightA = -4; low.heightB = 4.8;
        check(firstEvent(low, scene, 0, 1.2).outcome == Outcome::Opponent, "arco baixo encontra a barreira");
        auto high = corner; high.heightB = 9;
        check(simulate(high, scene).result().outcome == Outcome::Wide, "altura excessiva passa acima do gol");
        auto frame = corner; frame.heightB = 8.3;
        check(simulate(frame, scene).result().outcome == Outcome::Frame, "contato com travessao precede gol");
        check(simulate(early, scene).result().outcome == Outcome::Ground, "arco curto toca chao antes da barreira");

        Goalkeeper keeper;
        auto settings = scene.goalkeeper;
        BallObservation ball{{0, 2.4, 3}, {0, -.5, -8}};
        constexpr double tick = 1.0 / 120;
        keeper.advance(1, ball, settings, w);
        check(keeper.ready() && keeper.lift() == 0, "nao salta antes da cobranca");
        keeper.startShot();
        auto distant = ball; distant.position.z = 18;
        keeper.advance(.5, distant, settings, w);
        check(!keeper.jumped() && keeper.state() == KeeperState::Observing, "nao antecipa percepcao");
        for (int i = 0; i < 33; ++i) keeper.advance(tick, ball, settings, w);
        check(!keeper.jumped() && keeper.state() == KeeperState::Reacting, "atraso de reacao vale para salto");
        keeper.advance(tick, ball, settings, w);
        check(!keeper.jumped(), "transicao de reacao nao salta no mesmo passo");
        keeper.advance(tick, ball, settings, w);
        check(keeper.jumped() && keeper.airborne(), "observacao alta proxima inicia salto");
        double maximumLift = 0;
        for (int i = 0; i < 140; ++i) {
            keeper.advance(tick, ball, settings, w);
            maximumLift = std::max(maximumLift, keeper.lift());
        }
        check(maximumLift > .6 && maximumLift <= settings.jumpLift + 1e-10 && !keeper.airborne() && keeper.lift() == 0,
              "altura limitada, aterrissagem e um salto por tentativa");
        keeper.finishShot();
        keeper.advance(2, std::nullopt, settings, w);
        check(keeper.ready(), "pousado e recuperado fica pronto");

        auto central = corner; central.curve = Curve::Straight; central.aimDegrees = 14;
        auto noJump = scene; noJump.goalkeeper.jumpEnabled = false;
        check(simulate(central, noJump).result().outcome == Outcome::Goal, "bola central alta supera goleiro sem salto");
        for (int fps : {30, 60, 144}) {
            auto saved = simulate(central, scene, fps);
            check(saved.result().outcome == Outcome::Saved && saved.goalkeeper().jumped() && saved.goalkeeper().lift() > 0,
                  "mesma bola defendida por contato durante salto");
            check(!saved.goalkeeper().ready(), "defesa em voo exige pouso antes de reinicio");
            saved.reset();
            check(saved.goalkeeper().airborne(), "preparar bola preserva salto em andamento");
            saved.advance(4, scene);
            check(saved.goalkeeper().ready() && saved.goalkeeper().lift() == 0, "retorna ao chao e ao centro");
            auto scored = simulate(corner, scene, fps);
            check(scored.result().outcome == Outcome::Goal && scored.goalkeeper().jumped(), "canto supera salto sem gol sorteado");
        }
        auto standing = firstGoalkeeperEvent(central, scene, .94, .995, 0, 0);
        auto rising = firstGoalkeeperEvent(central, scene, .94, .995, 0, 0, 0, .65);
        check(standing.outcome == Outcome::None && rising.outcome == Outcome::Saved,
              "colisao relativa inclui movimento em Y");
        auto liftedBox = goalkeeperBox(0, settings, .5);
        check(liftedBox.min.y == .5 && near(liftedBox.max.y, 2.4), "volume inteiro acompanha altura do corpo");

        auto bad = phases; bad[2].scene.goalkeeper.jumpDuration = 0;
        bool rejected = false;
        try { Match invalid(bad); } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "salto com duracao invalida rejeitado");
        std::cout << "PASS: " << checks << " verificacoes de altura, travessao, chao e salto reativo.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
