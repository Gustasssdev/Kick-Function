#include "../src/match.hpp"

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
ShotParameters solution(std::size_t index) {
    ShotParameters p;
    if (index == 1 || index == 2) {
        p.curve = Curve::Quadratic;
        p.first = 8;
        p.aimDegrees = index == 2 ? -12.5 : -11.5;
        if (index == 2) { p.heightA = -6; p.heightB = 8; }
    } else if (index >= 3) {
        p.first = 4;
        p.frequency = index == 3 ? 1.75 : 2.25;
        p.aimDegrees = index == 3 ? 2 : -2;
    }
    return p;
}
void waitUntil(Match& match, double time, int fps) {
    for (int frames = 0; match.flight().sceneTime() + 1e-9 < time; ++frames) {
        if (frames > fps * 10) throw std::runtime_error("tempo de espera excedido");
        match.advance(1.0 / fps);
    }
}
void shoot(Match& match, const ShotParameters& p, int fps) {
    check(match.launch(p), "disparo permitido");
    int frames = 0;
    while (match.state() == MatchState::Flying && frames++ < fps * 8) match.advance(1.0 / fps);
    check(match.state() != MatchState::Flying, "tentativa termina");
}
void advancePhase(Match& match) {
    match.advance(4);
    check(match.nextPhase() && match.attemptsRemaining() == 3 && match.flight().sceneTime() == 0,
          "nova fase reinicia contador e ciclo");
}
}

int main() {
    try {
        auto phases = initialCampaign();
        check(phases.size() == 5 && phases[2].id == "cobranca-angulo" && phases[3].id == "zigue-zague" &&
              phases[4].id == "percurso-combinado", "catalogo real de cinco fases na ordem aprovada");
        MovingOpponent patrol{{1, 12}, 2, 4, 0};
        check(std::abs(movingOpponentAt(patrol, 0).x - 1) < 1e-10 &&
              std::abs(movingOpponentAt(patrol, 1).x - 3) < 1e-10 &&
              std::abs(movingOpponentAt(patrol, 3).x + 1) < 1e-10 &&
              std::abs(movingOpponentAt(patrol, 4).x - 1) < 1e-10,
              "patrulha periodica limitada e reproduzivel");

        Scene crossing; crossing.opponents.clear(); crossing.goalkeeper.enabled = false;
        crossing.movingOpponents = {{{2, 12}, 2, .3, pi / 2}};
        ShotParameters straight; straight.curve = Curve::Straight;
        auto hit = firstMovingOpponentEvent(straight, crossing, .45, .55, 0);
        check(hit.outcome == Outcome::Opponent && hit.progress > .45 && hit.progress < .55,
              "detecta travessia completa entre extremos livres de um ciclo rapido");
        double dense = 1;
        for (double u = .45; u <= .55; u += 1e-5) {
            auto box = opponentBox(movingOpponentAt(crossing.movingOpponents[0], (u - .45) * 3));
            if (squaredDistanceToBox(position(straight, crossing.world, u), box) <= .14 * .14) { dense = u; break; }
        }
        check(dense < .55 && std::abs(hit.progress - dense) < .001,
              "colisao continua concorda com referencia densa independente");
        crossing.movingOpponents = {{{0, 8}, 0, 4, 0}, {{0, 18}, 0, 4, 0}};
        hit = firstMovingOpponentEvent(straight, crossing, 0, 1, 0);
        check(hit.outcome == Outcome::Opponent && hit.opponent == 1 && hit.progress < .3,
              "primeiro contato independe da ordem de cadastro");
        crossing.movingOpponents = {{{0, -2}, 0, 4, 0}};
        Flight before; before.launch(straight); before.advance(4, crossing);
        check(before.result().outcome == Outcome::Goal, "gol anterior ao obstaculo atras da linha tem prioridade");

        for (std::size_t i = 3; i < 5; ++i) {
            const auto& scene = phases[i].scene;
            check(scene.movingOpponents.size() == (i == 3 ? 1u : 3u) && scene.goalkeeper.maxSpeed > 2.6,
                  "toda fase avancada ja tem patrulha e goleiro mais rapido");
            Event end; preview(solution(i), scene, end);
            check(end.outcome == Outcome::Ground, "solucao libera corredores fixos; previa nao preve patrulhas");
            check(firstEvent(phases[i].initialParameters, scene, 0, 1.2).outcome == Outcome::Opponent,
                  "configuracao inicial nao resolve o desafio matematico");
            for (int fps : {30, 60, 144}) {
                Match wrongTime({phases[i]});
                shoot(wrongTime, solution(i), fps);
                check(wrongTime.flight().result().outcome == Outcome::Opponent &&
                      wrongTime.flight().result().opponent >= static_cast<int>(scene.opponents.size()),
                      "curva correta em t=0 encontra adversario movel");
                double timeBefore = wrongTime.flight().sceneTime();
                check(wrongTime.nextAttempt() && wrongTime.flight().sceneTime() == timeBefore,
                      "nova tentativa preserva ciclo dos adversarios");
                Match rightTime({phases[i]});
                waitUntil(rightTime, 1, fps);
                check(rightTime.attemptsUsed() == 0 && rightTime.canEdit(), "esperar nao gasta tentativa nem bloqueia edicao");
                shoot(rightTime, solution(i), fps);
                check(rightTime.state() == MatchState::Victory && rightTime.flight().result().outcome == Outcome::Goal,
                      "mesma curva em t=1 marca com goleiro ativo");
            }
        }

        for (int fps : {30, 60, 144}) {
            Match campaign;
            for (std::size_t i = 0; i < 5; ++i) {
                if (i >= 3) waitUntil(campaign, 1, fps);
                shoot(campaign, solution(i), fps);
                check(campaign.flight().result().outcome == Outcome::Goal && campaign.attemptsUsed() == 1 &&
                      campaign.state() == (i == 4 ? MatchState::Victory : MatchState::PhaseComplete),
                      "campanha real avanca e so termina na quinta");
                if (i != 4) advancePhase(campaign);
            }
            check(!campaign.nextPhase() && !campaign.launch(solution(4)), "vitoria nao libera fase nem chute extra");
            campaign.advance(4);
            check(campaign.restartCampaign() && campaign.phase().id == "frontal" && campaign.flight().sceneTime() == 0,
                  "vitoria final permite reinicio completo");
        }

        for (std::size_t failAt = 2; failAt < 5; ++failAt) {
            Match failed;
            for (std::size_t i = 0; i < failAt; ++i) {
                if (i >= 3) waitUntil(failed, 1, 60);
                shoot(failed, solution(i), 60);
                advancePhase(failed);
            }
            for (int attempt = 0; attempt < 3; ++attempt) {
                shoot(failed, failed.phase().initialParameters, 60);
                failed.advance(4);
                if (attempt < 2) check(failed.nextAttempt(), "preparar proxima tentativa sem renovar contador");
            }
            check(failed.state() == MatchState::Defeat && failed.attemptsRemaining() == 0 &&
                  !failed.launch(solution(failAt)) && !failed.nextAttempt() && !failed.nextPhase(),
                  "terceiro erro em fase avancada bloqueia quarta tentativa");
            check(failed.restartCampaign() && failed.phase().id == "frontal" && failed.attemptsRemaining() == 3,
                  "derrota avancada preserva regra de reinicio pela primeira");
        }
        auto invalid = phases; invalid[3].scene.movingOpponents[0].period = 0;
        bool rejected = false;
        try { Match bad(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "periodo invalido rejeitado antes da simulacao");
        std::cout << "PASS: " << checks << " verificacoes de movimento, momento da cobranca e cinco fases.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
