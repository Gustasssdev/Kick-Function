#include "../src/match.hpp"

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
void finish(Match& match, const ShotParameters& parameters, int fps = 60) {
    match.advance(4);
    check(match.launch(parameters), "lancar tentativa da campanha");
    int frames = 0;
    while (match.state() == MatchState::Flying && frames++ < fps * 10) match.advance(1.0 / fps);
    check(match.state() != MatchState::Flying, "tentativa tem resultado");
}
}

int main() {
    try {
        auto phases = initialCampaign();
        check(phases.size() == 5 && phases[1].id == "lateral-esquerda" &&
              phases[2].id == "cobranca-angulo", "cinco fases sem lateral duplicada");
        const std::vector<PhaseDefinition> tutorials(phases.begin(), phases.begin() + 2);
        const auto& left = phases[1].scene;
        check(left.world.startX == -6 && left.opponents.size() == 4, "posicao lateral e barreira compacta");
        const auto& old = phases[0].scene.goalkeeper;
        check(left.goalkeeper.maxSpeed == old.maxSpeed && left.goalkeeper.reactionTime == old.reactionTime &&
              left.goalkeeper.perceptionDistance == old.perceptionDistance && left.goalkeeper.anticipation == old.anticipation,
              "dificuldade do goleiro preservada");
        ShotParameters curve; curve.curve = Curve::Quadratic; curve.first = 8; curve.aimDegrees = -11.5;
        check(validParameters(curve), "solucao usa limites de entrada existentes");
        auto start = position(curve, left.world, 0);
        check(start.x == -6 && start.z == 24 && start.y == left.world.radius, "bola ancorada na origem lateral");
        World centered = left.world; centered.startX = 0;
        bool translation = true;
        for (double u : {0., .25, .5, .75, 1.}) {
            auto a = position(curve, left.world, u), b = position(curve, centered, u);
            translation &= std::abs(a.x - b.x + 6) < 1e-10 && a.y == b.y && a.z == b.z;
        }
        check(translation, "origem desloca a trajetoria sem alterar forma, altura ou dominio");
        auto final = position(curve, left.world, 1);
        ShotParameters direct; direct.curve = Curve::Straight;
        direct.aimDegrees = std::atan((final.x - left.world.startX) / left.world.distance) * 180 / pi;
        check(firstEvent(direct, left, 0, 1.2).outcome == Outcome::Opponent,
              "reta para o mesmo ponto de chegada bate na barreira");
        int blocked = 0;
        const double rightmost = left.world.startX + left.world.distance * std::tan(20 * pi / 180) - .01;
        for (int i = 0; i <= 200; ++i) {
            double target = -3.45 + (rightmost + 3.45) * i / 200.;
            direct.aimDegrees = std::atan((target - left.world.startX) / left.world.distance) * 180 / pi;
            if (validParameters(direct) && firstEvent(direct, left, 0, 1.2).outcome == Outcome::Opponent) ++blocked;
        }
        check(blocked == 201, "amostragem de rotas retas encontra a barreira");
        std::cout << "WALL_STRAIGHT_SAMPLES=" << blocked << "/201\n";
        double outerEdge = 100;
        for (auto opponent : left.opponents) outerEdge = std::min(outerEdge, opponentBox(opponent).min.x);
        bool outside = true;
        for (double u = .36; u <= .45; u += .005)
            outside &= position(curve, left.world, u).x + left.world.radius < outerEdge;
        check(outside, "quadratica passa pela extremidade externa esquerda");
        Event end;
        auto points = preview(curve, left, end);
        check(end.outcome == Outcome::Ground && points.front().x == -6, "previa livre contorna barreira e permanece ancorada");
        check(firstEvent(phases[1].initialParameters, left, 0, 1.2).outcome == Outcome::Opponent,
              "preparacao inicial mostra o desafio da barreira");

        for (int fps : {30, 60, 144}) {
            Match campaign(tutorials); // Regressao isolada das duas fases de introducao.
            finish(campaign, phases[0].initialParameters, fps);
            check(campaign.state() == MatchState::PhaseComplete, "gol na primeira libera segunda");
            campaign.advance(4);
            check(campaign.nextPhase() && campaign.attemptsRemaining() == 3, "segunda inicia com tres tentativas");
            finish(campaign, phases[1].initialParameters, fps);
            check(campaign.flight().result().outcome == Outcome::Opponent && campaign.attemptsRemaining() == 2,
                  "chute direto perde uma tentativa");
            check(campaign.nextAttempt(), "nova preparacao na fase lateral");
            finish(campaign, curve, fps);
            check(campaign.state() == MatchState::Victory && campaign.flight().result().outcome == Outcome::Goal &&
                  campaign.attemptsRemaining() == 1, "quadratica conclui catalogo isolado de duas introdutorias");
            check(!campaign.nextPhase() && !campaign.launch(curve), "catalogo isolado encerrado nao aceita chute extra");
            campaign.advance(4);
            check(campaign.restartCampaign() && campaign.phaseIndex() == 0 && campaign.attemptsRemaining() == 3,
                  "reinicio retorna a primeira fase");
        }
        Match failed(tutorials);
        finish(failed, phases[0].initialParameters); failed.advance(4); failed.nextPhase();
        for (int attempt = 0; attempt < 3; ++attempt) {
            finish(failed, phases[1].initialParameters);
            if (attempt < 2) failed.nextAttempt();
        }
        failed.advance(4);
        check(failed.state() == MatchState::Defeat && !failed.launch(curve) && failed.restartCampaign() &&
              failed.phaseIndex() == 0 && failed.attemptsRemaining() == 3, "derrota lateral reinicia pela primeira");
        std::cout << "PASS: " << checks << " verificacoes de barreira lateral e campanha introdutoria.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
