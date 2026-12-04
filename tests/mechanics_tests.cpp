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
bool near(double a, double b, double tolerance = 1e-7) {
    return std::abs(a - b) <= tolerance;
}
}

int main() {
    try {
        check(parseNumber("2,75") && near(*parseNumber("2,75"), 2.75), "virgula decimal");
        check(parseNumber("-.5") && near(*parseNumber("-.5"), -0.5), "decimal negativo");
        check(parseNumber("+3.2") && near(*parseNumber("+3.2"), 3.2), "sinal positivo");
        for (const auto& bad : {"", "-", "+", "1.", "1,", "NaN", "inf", "1,2.3", "2e3", "3x"})
            check(!parseNumber(bad), std::string("rejeitar entrada: ") + bad);
        check(!parseNumber(std::string(500, '9')), "overflow");

        Scene scene;
        ShotParameters p;
        check(validParameters(p), "parametros iniciais");
        p.frequency = 3;
        check(!validParameters(p), "frequencia fora da faixa");
        p.frequency = .75;
        p.first = 6;
        check(!validParameters(p), "amplitude fora da faixa");
        p.first = 1;
        p.frequency = 1;
        for (double u : {0.0, .25, .5, .75, 1.0}) {
            Vec3 point = position(p, scene.world, u);
            check(near(point.x, std::sin(2 * pi * u)), "seno lateral");
            check(near(point.y, scene.world.radius + 4 * u * (1.2 - u)), "altura independente");
            check(near(point.z, 24 * (1 - u)), "avanco em Z");
        }
        Vec3 start = position(p, scene.world, 0);
        check(near(start.x, 0) && near(start.y, scene.world.radius) && near(start.z, 24), "ancoragem");
        check(near(position(p, scene.world, .6).y, 1.58), "pico do arco automatico");
        check(near(position(p, scene.world, 1.2).y, scene.world.radius), "chao apos o gol");
        p.curve = Curve::Quadratic; p.first = -4;
        check(near(position(p, scene.world, .5).x, -1), "quadratica lateral");

        Aabb unit{{0, 0, 0}, {1, 1, 1}};
        auto hit = sweptSphereBox({-1, .5, .5}, {2, .5, .5}, .1, unit);
        check(hit && near(*hit, .3), "primeiro contato varrido");
        check(!sweptSphereBox({-1, 1.2, 1.2}, {2, 1.2, 1.2}, .25, unit),
              "quina nao deve virar caixa expandida");
        check(sweptSphereBox({-1, 1.1, .5}, {2, 1.1, .5}, .1, unit).has_value(), "tangencia");
        auto overlap = sweptSphereBox({.5, .5, .5}, {.6, .5, .5}, .1, unit);
        check(overlap && near(*overlap, 0), "inicio dentro da caixa");

        p = {};
        Event goal = firstEvent(p, scene, 0, 1.3);
        check(goal.outcome == Outcome::Goal, "solucao inicial deve passar pelos adversarios");
        check(near(goal.progress, 1 + scene.world.radius / scene.world.distance), "esfera inteira cruza");
        Scene empty = scene; empty.opponents.clear();
        check(firstEvent(p, empty, 0, 1.0).outcome == Outcome::None,
              "centro na linha ainda nao e gol");
        p.curve = Curve::Straight;
        check(firstEvent(p, scene, 0, 1.3).outcome == Outcome::Opponent, "reta bloqueada");
        p.aimDegrees = 20;
        check(firstEvent(p, empty, 0, 1.3).outcome == Outcome::Wide, "bola fora da abertura");
        p.aimDegrees = std::atan(3.6 / 24.0) * 180.0 / pi;
        check(firstEvent(p, empty, 0, 1.3).outcome == Outcome::Frame, "trave antes do gol");
        p = {};
        check(firstEvent(p, empty, 0, 1.3, false).outcome == Outcome::Ground,
              "previa livre continua apos o gol ate o chao");

        Scene winding = empty;
        winding.opponents = {{3, 18}};
        p.first = 3; p.frequency = 1;
        Event windingHit = firstEvent(p, winding, 0, 1);
        check(windingHit.outcome == Outcome::Opponent && windingHit.progress < .25,
              "detectar obstaculo entre extremos de um ciclo inteiro");
        Event end;
        auto points = preview(p, winding, end);
        check(end.outcome == Outcome::Opponent && near(points.back().x, end.position.x),
              "previa termina no contato");
        double step = safeProgressStep(p, winding.world);
        double maximumObserved = 0;
        for (double u = 0; u + step <= 1.2; u += step) {
            Vec3 chord = (position(p, winding.world, u) + position(p, winding.world, u + step)) * .5;
            Vec3 error = position(p, winding.world, u + step / 2) - chord;
            maximumObserved = std::max(maximumObserved, std::sqrt(error.x * error.x + error.y * error.y));
        }
        check(maximumObserved <= winding.world.collisionTolerance, "limite de erro da corda");

        double resultU = -1;
        for (int fps : {30, 60, 144}) {
            Flight flight;
            ShotParameters source;
            flight.launch(source);
            source.first = -5;
            check(near(flight.parameters().first, 2.8), "parametros congelados no disparo");
            int frames = 0;
            while (flight.flying() && ++frames < fps * 10) flight.advance(1.0 / fps, scene);
            check(flight.result().outcome == Outcome::Goal, "gol independente do FPS");
            if (resultU < 0) resultU = flight.progress();
            check(near(flight.progress(), resultU), "mesmo evento em diferentes FPS");
            double stopped = flight.progress();
            flight.advance(10, scene);
            check(near(flight.progress(), stopped), "evento encerra voo uma vez");
            flight.reset();
            check(!flight.flying() && !flight.finished() && near(flight.progress(), 0), "reinicio");
        }
        std::cout << "PASS: " << checks << " verificacoes de matematica, entrada, colisoes e fluxo.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
