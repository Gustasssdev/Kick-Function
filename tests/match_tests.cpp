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
void completeShot(Match& match, const ShotParameters& parameters, int fps = 60) {
    match.advance(4); // Aguarda recuperacao; nao altera tentativas.
    check(match.launch(parameters), "disparo valido");
    int frames = 0;
    while (match.state() == MatchState::Flying && frames++ < fps * 10) match.advance(1.0 / fps);
    check(match.state() != MatchState::Flying, "resultado encerra tentativa");
}
}

int main() {
    try {
        const std::vector<PhaseDefinition> firstOnly{initialCampaign().front()};
        Match match(firstOnly);
        ShotParameters miss; miss.curve = Curve::Straight;
        ShotParameters goal;
        check(match.phaseCount() == 1 && match.phaseIndex() == 0, "campanha isolada para regressao da primeira fase");
        check(match.attemptsRemaining() == 3 && match.canEdit() && match.canShoot(), "inicio pronto com tres tentativas");
        check(!match.nextAttempt() && !match.nextPhase() && !match.restartCampaign(), "R nao renova tentativas durante preparacao");
        auto invalid = goal; invalid.frequency = 10;
        check(!match.launch(invalid) && match.attemptsRemaining() == 3, "entrada invalida nao consome tentativa");
        check(match.launch(miss) && match.attemptsRemaining() == 2, "consome somente no disparo");
        check(!match.canEdit() && !match.launch(goal) && match.attemptsUsed() == 1, "disparo duplicado bloqueado");
        check(!match.nextAttempt() && !match.restartCampaign(), "nao cancela voo para recuperar tentativa");
        match.advance(4);
        check(match.state() == MatchState::AttemptComplete && match.flight().result().outcome == Outcome::Opponent,
              "erro com tentativas restantes");
        match.advance(4);
        check(match.attemptsRemaining() == 2 && !match.canEdit(), "resultado contado uma vez e requer continuar");
        check(match.nextAttempt() && match.attemptsRemaining() == 2 && match.canEdit(), "continua sem renovar contador");
        completeShot(match, miss);
        check(match.state() == MatchState::AttemptComplete && match.attemptsRemaining() == 1, "segundo erro");
        check(match.nextAttempt(), "preparar ultima tentativa");
        completeShot(match, miss);
        check(match.state() == MatchState::Defeat && match.attemptsRemaining() == 0, "terceiro erro causa derrota");
        match.advance(4);
        check(!match.launch(goal) && !match.nextAttempt() && !match.canEdit(), "derrota bloqueia quarta tentativa e edicao");
        check(match.restartCampaign() && match.attemptsRemaining() == 3 && match.phaseIndex() == 0,
              "reinicio da derrota volta ao inicio");
        completeShot(match, goal);
        check(match.state() == MatchState::Victory && match.attemptsRemaining() == 2, "um gol conclui a fase disponivel");
        check(!match.canEdit() && !match.launch(miss) && !match.nextAttempt(), "vitoria nao aceita cobranca extra");
        check(!match.restartCampaign(), "aguarda goleiro antes de reiniciar campanha");
        match.advance(4);
        check(match.restartCampaign() && match.attemptsRemaining() == 3, "reinicio depois da vitoria");
        completeShot(match, miss); match.nextAttempt();
        completeShot(match, miss); match.nextAttempt();
        completeShot(match, goal);
        check(match.state() == MatchState::Victory && match.attemptsRemaining() == 0,
              "gol na ultima tentativa tem prioridade sobre derrota");

        Match saved(firstOnly);
        auto defended = goal; defended.frequency = 1.5;
        completeShot(saved, defended);
        check(saved.flight().result().outcome == Outcome::Saved && saved.attemptsRemaining() == 2,
              "defesa consome uma tentativa");
        double keeperX = saved.flight().goalkeeper().x();
        check(saved.nextAttempt() && std::abs(saved.flight().goalkeeper().x() - keeperX) < 1e-10,
              "continuar nao teletransporta goleiro");
        check(saved.canEdit() && !saved.canShoot() && !saved.launch(goal) && saved.attemptsRemaining() == 2,
              "pode preparar mas nao chutar durante retorno");

        Match wide(firstOnly);
        auto outside = miss; outside.aimDegrees = 20;
        completeShot(wide, outside);
        check(wide.flight().result().outcome == Outcome::Wide && wide.attemptsRemaining() == 2,
              "bola fora consome uma tentativa");

        // Catalogo isolado apenas para testar regras, sem depender do desenho da segunda fase.
        auto phases = firstOnly;
        auto second = phases[0]; second.id = "teste-segunda"; phases.push_back(second);
        Match sequence(phases);
        completeShot(sequence, goal);
        check(sequence.state() == MatchState::PhaseComplete && !sequence.nextPhase(),
              "avanco espera recuperacao");
        sequence.advance(4);
        check(sequence.nextPhase() && sequence.phaseIndex() == 1 && sequence.attemptsRemaining() == 3,
              "nova fase tem suas tres tentativas");
        completeShot(sequence, miss); sequence.nextAttempt();
        completeShot(sequence, miss); sequence.nextAttempt();
        completeShot(sequence, miss); sequence.advance(4);
        check(sequence.state() == MatchState::Defeat && sequence.restartCampaign() && sequence.phaseIndex() == 0,
              "derrota em fase posterior reinicia campanha inteira");
        completeShot(sequence, goal); sequence.advance(4); sequence.nextPhase();
        completeShot(sequence, goal);
        check(sequence.state() == MatchState::Victory, "vitoria somente ao concluir ultima fase do catalogo");

        for (int fps : {30, 60, 144}) {
            Match deterministic(firstOnly);
            completeShot(deterministic, goal, fps);
            check(deterministic.state() == MatchState::Victory && deterministic.attemptsUsed() == 1,
                  "regras independentes da taxa de atualizacao");
        }
        bool rejectedEmpty = false, rejectedAttempts = false;
        try { Match empty(std::vector<PhaseDefinition>{}); } catch (const std::invalid_argument&) { rejectedEmpty = true; }
        auto bad = firstOnly; bad[0].attempts = 0;
        try { Match invalidPhase(bad); } catch (const std::invalid_argument&) { rejectedAttempts = true; }
        check(rejectedEmpty && rejectedAttempts, "catalogo e regras invalidas rejeitados");
        std::cout << "PASS: " << checks << " verificacoes de fase, tentativas, vitoria e derrota.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
