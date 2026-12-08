#include "../src/presentation.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace falta;
namespace {
int checks = 0;
void check(bool condition, const char* message) {
    ++checks; if (!condition) throw std::runtime_error(message);
}
bool inside(ui::Rect inner, ui::Rect outer) {
    return inner.w > 0 && inner.h > 0 && inner.x >= outer.x - 1e-8 && inner.y >= outer.y - 1e-8 &&
        inner.x + inner.w <= outer.x + outer.w + 1e-8 && inner.y + inner.h <= outer.y + outer.h + 1e-8;
}
void finish(Match& match, const ShotParameters& p, ui::GoalBanner& banner) {
    check(match.launch(p), "disparo de teste valido");
    for (int i = 0; i < 600 && match.state() == MatchState::Flying; ++i) {
        auto before = match.state(); match.advance(1.0 / 60); banner.update(1.0 / 60, before, match);
    }
}
}
int main() {
    try {
        for (auto size : {std::pair<int, int>{1280, 820}, {1050, 650}, {800, 600}, {1920, 1080}, {2560, 1080}}) {
            ui::Layout open(size.first, size.second, false), closed(size.first, size.second, true);
            ui::Rect window{0, 0, open.width, open.height};
            check(inside(open.arena(), window) && inside(closed.arena(), window), "campo cabe na janela com painel aberto/fechado");
            check(open.viewportBottom > 0 && open.viewportBottom + open.viewportHeight < size.second,
                  "viewport nao invade HUD superior nem painel inferior");
            check(closed.viewportHeight > open.viewportHeight && closed.width == open.width,
                  "recolher libera area vertical e preserva toda a largura");
            check(inside(open.primary(), window) && inside(open.historyCard(), open.arena()), "acao e historico cabem na janela");
            check(open.trail().x + open.trail().w < open.camera().x && open.camera().x + open.camera().w < open.history().x,
                  "legenda, vista e historico tem alvos separados");
            for (int count : {1, 2, 3}) {
                bool fit = true;
                for (int slot = 0; slot < count; ++slot) {
                    auto card = open.parameter(slot, count), track = open.slider(slot, count), value = open.value(slot, count);
                    fit = fit && inside(track, {0, open.dockTop(), open.width, open.dock}) &&
                        inside(value, {0, open.dockTop(), open.width, open.dock}) && card.y + card.h < open.primary().y;
                    if (slot) fit = fit && open.parameter(slot - 1, count).x + open.parameter(slot - 1, count).w < card.x;
                }
                check(fit, "campos e deslizantes visiveis nao se sobrepoem nem invadem rodape");
            }
        }
        ui::GoalBanner banner;
        Match tutorial;
        Event end; auto path = preview(ShotParameters{}, tutorial.phase().scene, end);
        auto predicted = firstEvent(ShotParameters{}, tutorial.phase().scene, 0, 1.1, true);
        check(predicted.outcome == Outcome::Goal && !path.empty() && !banner.active(), "prever gol nao comemora");
        banner.update(.1, MatchState::Preparing, tutorial);
        check(!banner.active() && banner.progress() == 1, "preparacao nao inicia faixa");
        ShotParameters miss; miss.curve = Curve::Straight;
        finish(tutorial, miss, banner);
        check(tutorial.state() == MatchState::AttemptComplete && !banner.active(), "bloqueio nao comemora");
        tutorial.advance(4); tutorial.nextAttempt();
        finish(tutorial, ShotParameters{}, banner);
        check(tutorial.state() == MatchState::PhaseComplete && banner.active() && banner.progress() == 0,
              "gol confirmado inicia faixa na fase atual");
        tutorial.advance(4);
        check(tutorial.canContinue() && !banner.canContinue(tutorial), "apresentacao aguarda dois segundos mesmo com goleiro pronto");
        for (int i = 0; i < 119; ++i) banner.update(1.0 / 60, MatchState::PhaseComplete, tutorial);
        check(banner.active() && tutorial.attemptsUsed() == 2 && tutorial.phaseIndex() == 0,
              "animacao nao conta gol novamente nem muda fase ou tentativas");
        banner.update(.02, MatchState::PhaseComplete, tutorial);
        check(!banner.active() && banner.canContinue(tutorial), "fim da faixa libera continuidade sem iniciar outra faixa");
        banner.update(1, MatchState::PhaseComplete, tutorial);
        check(!banner.active(), "gol antigo nao reinicia comemoracao a cada quadro");
        Match finalOnly({initialCampaign().front()});
        finish(finalOnly, ShotParameters{}, banner);
        check(finalOnly.state() == MatchState::Victory && banner.active(), "ultimo gol comemora antes da vitoria");
        double progress = banner.progress();
        banner.update(-1, MatchState::Victory, finalOnly);
        banner.update(std::numeric_limits<double>::quiet_NaN(), MatchState::Victory, finalOnly);
        check(banner.progress() == progress, "tempo invalido nao corrompe animacao");
        banner.update(2, MatchState::Victory, finalOnly);
        check(!banner.active() && !banner.canContinue(finalOnly), "fim visual ainda respeita recuperacao real do goleiro");
        finalOnly.advance(4);
        check(banner.canContinue(finalOnly) && finalOnly.restartCampaign(), "vitoria libera reinicio somente apos recuperacao");
        banner.reset();
        check(!banner.active() && finalOnly.attemptsRemaining() == 3, "reinicio sem faixa antiga e com contador correto");
        std::cout << "Presentation tests: " << checks << " checks passed\n";
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
