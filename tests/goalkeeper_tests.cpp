#include "../src/mechanics.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace falta;
namespace {
int checks = 0;
void check(bool condition, const std::string& message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}
bool near(double a, double b, double epsilon = 1e-7) { return std::abs(a - b) <= epsilon; }
Flight simulate(const ShotParameters& p, const Scene& scene, int fps = 60) {
    Flight flight;
    check(flight.launch(p), "lancar cobranca com goleiro pronto");
    for (int frame = 0; flight.flying() && frame < 10 * fps; ++frame)
        flight.advance(1.0 / fps, scene);
    check(flight.finished(), "tentativa deve terminar");
    return flight;
}
}

int main() {
    try {
        Scene scene;
        const double tick = 1.0 / 120.0;
        Goalkeeper keeper;
        BallObservation ball{{2, 1.2, 6}, {0, 0, -8}};
        keeper.advance(1, ball, scene.goalkeeper, scene.world);
        check(keeper.ready() && near(keeper.x(), 0), "nao reage antes do chute");
        keeper.startShot();
        check(keeper.state() == KeeperState::Observing, "estado observando apos chute");
        auto far = ball; far.position.z = 18;
        keeper.advance(.5, far, scene.goalkeeper, scene.world);
        check(keeper.state() == KeeperState::Observing && near(keeper.x(), 0), "fora da percepcao");
        for (int i = 0; i < 33; ++i) keeper.advance(tick, ball, scene.goalkeeper, scene.world);
        check(keeper.state() == KeeperState::Reacting && near(keeper.x(), 0), "respeitar atraso de 0.28 s");
        keeper.advance(tick, ball, scene.goalkeeper, scene.world);
        check(keeper.state() == KeeperState::Defending && near(keeper.x(), 0), "transicao sem antecipar movimento");
        keeper.advance(tick, ball, scene.goalkeeper, scene.world);
        check(keeper.x() > 0 && keeper.x() <= scene.goalkeeper.maxSpeed * tick + 1e-10, "velocidade limitada");
        check(near(keeper.target(), 2), "alvo observado");
        ball.velocity.x = -20;
        keeper.advance(tick, ball, scene.goalkeeper, scene.world);
        check(near(keeper.target(), -.8) && keeper.velocity() < 0, "corrigir direcao pela velocidade observada");
        ball.position.x = 100;
        ball.velocity.x = 0;
        bool withinSpeed = true;
        for (int i = 0; i < 300; ++i) {
            double previous = keeper.x();
            keeper.advance(tick, ball, scene.goalkeeper, scene.world);
            withinSpeed &= std::abs(keeper.x() - previous) <= scene.goalkeeper.maxSpeed * tick + 1e-10;
        }
        const double edge = scene.world.goalWidth / 2 - scene.goalkeeper.halfWidth;
        check(withinSpeed, "nenhum passo teletransporta");
        check(near(keeper.x(), edge) && near(keeper.target(), edge), "limite do gol considera largura do corpo");
        keeper.finishShot();
        check(keeper.state() == KeeperState::Recovering && near(keeper.x(), edge), "recuperacao nao teletransporta");
        bool recoverySpeed = true;
        for (int i = 0; i < 400; ++i) {
            double previous = keeper.x();
            keeper.advance(tick, std::nullopt, scene.goalkeeper, scene.world);
            recoverySpeed &= std::abs(keeper.x() - previous) <= scene.goalkeeper.recoverySpeed * tick + 1e-10;
        }
        check(recoverySpeed && keeper.ready() && near(keeper.x(), 0), "volta ao centro e fica pronto");

        ShotParameters p; p.curve = Curve::Straight;
        Event moving = firstGoalkeeperEvent(p, scene, .96, .98, -2, 2);
        check(moving.outcome == Outcome::Saved, "colisao com goleiro cruzando entre extremos");
        check(firstGoalkeeperEvent(p, scene, .96, .98, 2, 3).outcome == Outcome::None,
              "sem defesa quando a bola nao toca o goleiro");

        Scene empty = scene; empty.opponents.clear();
        Flight central = simulate(p, empty);
        check(central.result().outcome == Outcome::Saved, "cobranca central defendida por contato");
        const auto at = central.result().position;
        check(at.z > 0 && at.y >= scene.world.radius, "defesa antes do gol");
        p = {};
        Flight corner = simulate(p, scene);
        check(corner.result().outcome == Outcome::Goal, "solucao com seno ainda faz gol");
        p.curve = Curve::Straight;
        Flight blocked = simulate(p, scene);
        check(blocked.result().outcome == Outcome::Opponent, "adversario anterior tem prioridade");
        auto disabled = empty; disabled.goalkeeper.enabled = false;
        Flight noKeeper = simulate(p, disabled);
        check(noKeeper.result().outcome == Outcome::Goal, "modo sem goleiro apenas para diagnostico");
        check(firstGoalkeeperEvent(p, disabled, .96, .98, -2, 2).outcome == Outcome::None,
              "colisao desativada no diagnostico");
        Event endWith, endWithout;
        auto withKeeper = preview(p, empty, endWith);
        auto withoutKeeper = preview(p, disabled, endWithout);
        check(withKeeper.size() == withoutKeeper.size() && near(endWith.progress, endWithout.progress),
              "previa nao simula nem antecipa goleiro");

        p = {};
        double contact = -1, snapshot = 0;
        for (int fps : {30, 60, 144}) {
            Flight flight;
            check(flight.launch(p), "lancar teste de FPS");
            for (int i = 0; i < fps * 5 / 2; ++i) flight.advance(1.0 / fps, scene);
            if (contact < 0) snapshot = flight.goalkeeper().x();
            check(near(flight.goalkeeper().x(), snapshot), "mesma posicao do goleiro aos 2.5 s");
            while (flight.flying()) flight.advance(1.0 / fps, scene);
            if (contact < 0) contact = flight.progress();
            check(flight.result().outcome == Outcome::Goal && near(flight.progress(), contact), "resultado independente de FPS");
            check(!flight.goalkeeper().ready(), "goleiro em recuperacao apos resultado");
            double previous = flight.goalkeeper().x();
            flight.reset();
            check(near(flight.goalkeeper().x(), previous), "nova tentativa nao reposiciona instantaneamente");
            check(!flight.launch(p), "aguarda recuperacao antes de lancar de novo");
            flight.advance(4, scene);
            check(flight.goalkeeper().ready() && flight.launch(p), "libera cobranca apos recuperacao");
        }

        // Editar parametros/reiniciar a bola nao pode atrasar o relogio de recuperacao.
        p = {};
        Flight editing = simulate(p, scene, 120);
        Flight uninterrupted = editing;
        for (int i = 0; i < 120; ++i) {
            editing.reset();
            editing.advance(tick / 2, scene);
            uninterrupted.advance(tick / 2, scene);
        }
        check(near(editing.goalkeeper().x(), uninterrupted.goalkeeper().x()),
              "edicao nao descarta tempo de recuperacao");

        // Procura amostras reais na cena com adversarios, sem alterar suas posicoes.
        bool foundSave = false, foundGoal = false;
        for (double frequency : {.5, .75, 1.25, 1.5, 1.75, 2.25}) {
            ShotParameters sample; sample.frequency = frequency;
            auto flight = simulate(sample, scene);
            if (flight.result().outcome == Outcome::Saved) {
                foundSave = true;
                std::cout << "SAVE_SAMPLE amplitude=" << sample.first << " frequency=" << frequency << '\n';
            }
            foundGoal |= flight.result().outcome == Outcome::Goal;
        }
        check(foundSave && foundGoal, "cena oferece defesa e gol possiveis");
        std::cout << "PASS: " << checks << " verificacoes de IA, colisao movel e equilibrio.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
