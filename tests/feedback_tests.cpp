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
bool near(double a, double b) { return std::abs(a - b) < 1e-8; }
bool same(Vec3 a, Vec3 b) { return near(a.x,b.x) && near(a.y,b.y) && near(a.z,b.z); }
void finish(Match& match) {
    int frames = 0;
    while (match.state() == MatchState::Flying && frames++ < 600) match.advance(1.0 / 60);
    check(match.state() != MatchState::Flying, "tentativa encerra");
}
}

int main() {
    try {
        auto phases = initialCampaign();
        for (std::size_t i : {0u,1u}) {
            const auto& policy = phases[i].preview;
            check(previewOpacity(policy, 1.1) == 1 && previewDashVisible(policy, 1.1),
                  "duas introdutorias preservam previa completa e continua");
        }
        check(phases[2].preview.end > phases[3].preview.end && phases[3].preview.end > phases[4].preview.end &&
              phases[2].preview.end < 1, "previa encurta gradualmente e nao chega ao gol desde a terceira");
        for (std::size_t i : {2u,3u,4u}) {
            const auto& policy = phases[i].preview;
            check(previewOpacity(policy, 0) == 1 && previewOpacity(policy, policy.fadeStart) == 1 &&
                  previewOpacity(policy, policy.end) == 0 && previewOpacity(policy, 1) == 0,
                  "inicio forte, fim invisivel e gol oculto");
            bool monotonic = true, dashed = false;
            double previous = 1;
            for (int sample = 0; sample <= 100; ++sample) {
                double u = policy.end * sample / 100;
                double alpha = previewOpacity(policy, u);
                monotonic &= alpha >= 0 && alpha <= previous + 1e-10;
                dashed |= alpha > 0 && !previewDashVisible(policy, u);
                previous = alpha;
            }
            check(monotonic && dashed, "desaparecimento progressivo com intervalos tracejados");
            Scene clear = phases[i].scene; clear.opponents.clear(); clear.movingOpponents.clear();
            ShotParameters p;
            Event end;
            auto points = preview(p, clear, end, policy.end);
            check(end.outcome == Outcome::None && near(1 - points.back().z / clear.world.distance, policy.end),
                  "dados da previa tambem param no limite, sem marcador futuro");
            p.first = -5; p.frequency = 2.5; p.aimDegrees = 20;
            points = preview(p, clear, end, policy.end);
            check(near(1 - points.back().z / clear.world.distance, policy.end),
                  "limite visivel nao depende da qualidade da jogada");
        }

        PhaseDefinition test;
        test.scene.opponents.clear(); test.scene.goalkeeper.enabled = false;
        test.preview = {.1,.3};
        ShotParameters shot; shot.curve = Curve::Quadratic; shot.first = 2; shot.aimDegrees = -1;
        Vec3 obstruction = position(shot, test.scene.world, .65);
        test.scene.opponents.push_back({obstruction.x, obstruction.z});
        Event end;
        auto points = preview(shot, test.scene, end, test.preview.end);
        check(end.outcome == Outcome::None && near(points.back().z, 16.8), "colisao oculta nao cria marcador ou extensao de previa");
        Match match({test, phases[0]});
        match.advance(.75);
        check(match.launch(shot) && !match.lastShot() && match.flight().path().empty(),
              "disparo inicia registro sem gerar percurso futuro");
        match.advance(1.0 / 120);
        check(match.flight().path().size() >= 2 && match.flight().path().back().z > 23.9 && !match.lastShot(),
              "primeiro passo registra somente o trecho percorrido");
        shot.first = 8;
        finish(match);
        check(match.lastShot().has_value(), "resultado cria registro da cobranca");
        const auto record = *match.lastShot();
        check(record.result.outcome == Outcome::Opponent && record.attempt == 1 && near(record.launchTime,.75) &&
              record.parameters.first == 2 && record.parameters.aimDegrees == -1, "registro guarda parametros congelados, tentativa e instante");
        check(same(record.points.front(), position(record.parameters, test.scene.world, 0)) &&
              same(record.points.back(), record.result.position), "rastro vai da origem ate contato real");
        bool actualOnly = true;
        double previousU = -1;
        for (auto point : record.points) {
            double u = 1 - point.z / test.scene.world.distance;
            actualOnly &= u >= previousU && u <= record.result.progress + 1e-10 &&
                          same(point, position(record.parameters, test.scene.world, u));
            previousU = u;
        }
        check(actualOnly && record.result.progress > test.preview.end,
              "rastro pode superar previa, mas nunca supera o evento observado");
        match.advance(4);
        check(match.lastShot()->points.size() == record.points.size(), "esperar apos resultado nao prolonga rastro");
        check(match.nextAttempt() && match.flight().path().empty() && match.lastShot()->attempt == 1,
              "preparacao seguinte preserva ultima cobranca separada do novo voo");
        auto invalid = shot; invalid.heightA = 0;
        check(!match.launch(invalid) && match.lastShot()->attempt == 1 && match.attemptsUsed() == 1,
              "entrada invalida nao apaga historico nem consome tentativa");
        check(match.launch(shot) && !match.lastShot(), "novo disparo valido substitui o registro antigo");
        finish(match);
        check(match.lastShot()->attempt == 2 && match.lastShot()->parameters.first == 8 &&
              match.lastShot()->result.outcome == Outcome::Wide, "nova cobranca cria registro proprio");
        check(record.attempt == 1 && record.parameters.first == 2, "registro anterior copiado permanece imutavel");
        check(match.nextAttempt(), "preparar ultima tentativa");
        ShotParameters goal; goal.curve = Curve::Straight; goal.aimDegrees = -6;
        check(match.launch(goal), "cobrar para gol sem renovar tentativas"); finish(match);
        check(match.state() == MatchState::PhaseComplete && match.lastShot()->attempt == 3,
              "gol na ultima tentativa guarda registro e avanca");
        check(match.nextPhase() && !match.lastShot() && match.flight().path().empty(), "nova fase limpa registro");
        check(match.launch(phases[0].initialParameters), "cobranca na ultima fase do catalogo de teste"); finish(match);
        match.advance(4);
        check(match.restartCampaign() && !match.lastShot() && match.flight().path().empty(), "reinicio limpa registro");

        std::size_t count = 0;
        double hitU = 0;
        for (int fps : {30,60,144}) {
            Flight flight; Scene scene; scene.opponents = {{0,12}}; scene.goalkeeper.enabled = false;
            ShotParameters p; p.curve = Curve::Straight;
            check(flight.launch(p), "iniciar registro em diferentes taxas");
            for (int frame=0; flight.flying() && frame < fps*8; ++frame) flight.advance(1.0/fps,scene);
            check(flight.result().outcome == Outcome::Opponent && same(flight.path().back(),flight.result().position),
                  "fim do rastro coincide com colisao em todas as taxas");
            if (!count) { count=flight.path().size(); hitU=flight.progress(); }
            check(flight.path().size()==count && near(flight.progress(),hitU), "registro independente da renderizacao");
            flight.advance(4,scene);
            check(flight.path().size()==count, "nenhuma posicao futura durante recuperacao");
        }

        check(phases[3].scene.opponents.size() == 50 && phases[4].scene.opponents.size() == 24,
              "quarta preservada e quinta redesenhada com jogadores dispersos");
        bool irregular = true, reproducible = true, noActorOverlap = true;
        auto again = initialCampaign();
        const auto& defenders = phases[4].scene.opponents;
        for (std::size_t i=0;i<defenders.size();++i) {
            reproducible &= defenders[i].x==again[4].scene.opponents[i].x && defenders[i].z==again[4].scene.opponents[i].z;
            for (std::size_t j=i+1;j<defenders.size();++j) irregular &= defenders[i].z!=defenders[j].z;
            auto fixed = opponentBox(defenders[i]);
            for (const auto& mover : phases[4].scene.movingOpponents) {
                auto swept = opponentBox(mover.center);
                swept.min.x -= std::abs(mover.amplitude); swept.max.x += std::abs(mover.amplitude);
                noActorOverlap &= !(fixed.min.x < swept.max.x && fixed.max.x > swept.min.x &&
                                    fixed.min.z < swept.max.z && fixed.max.z > swept.min.z);
            }
        }
        check(irregular && reproducible && noActorOverlap,
              "quinta fixa, sem fileiras, sorteio ou patrulhas atravessando jogadores fixos");
        Match alternate({phases[4]}); alternate.advance(1);
        ShotParameters alternative; alternative.first=3.5; alternative.frequency=2.25; alternative.aimDegrees=-4;
        check(alternate.launch(alternative), "rota alternativa na quinta"); finish(alternate);
        check(alternate.flight().result().outcome==Outcome::Goal, "quinta aceita parametros alternativos validados");
        auto bad=phases; bad[2].preview.fadeStart=bad[2].preview.end+1;
        bool rejected=false;
        try { Match invalidPolicy(bad); } catch(const std::invalid_argument&) { rejected=true; }
        check(rejected,"politica de previa invalida rejeitada");
        std::cout << "PASS: " << checks << " verificacoes de previa gradual, rastro real e quinta irregular.\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
