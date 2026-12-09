// Bibliotecas graficas conforme o sistema operacional.
// O jogo usa funcoes exclusivas do FreeGLUT (glutLeaveMainLoop, glutSetOption),
// entao o FreeGLUT e necessario nos tres sistemas.
#if defined(_WIN32)
    // Windows: MSYS2 UCRT64 (g++ ... -lfreeglut -lopengl32 -lglu32)
    #define NOMINMAX   // evita que min/max do windows.h quebrem std::min/std::max
    #include <GL/freeglut.h>
    #include <GL/glu.h>
#elif defined(__APPLE__)
    // macOS: freeglut via Homebrew + XQuartz
    #define GL_SILENCE_DEPRECATION   // a Apple marca o OpenGL como obsoleto
    #include <GL/freeglut.h>
    #include <OpenGL/glu.h>
#else
    // Linux: pacotes freeglut, glu e mesa (g++ ... -lglut -lGLU -lGL)
    #include <GL/freeglut.h>
    #include <GL/glu.h>
#endif

#include "ui_draw.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

namespace falta::ui {
namespace {
std::string number(double value, int precision = 2) {
    std::ostringstream out; out << std::fixed << std::setprecision(precision) << value;
    auto result = out.str(); std::replace(result.begin(), result.end(), '.', ','); return result;
}
std::string curveName(Curve curve) {
    return curve == Curve::Straight ? "Reta" : curve == Curve::Quadratic ? "Quadrática" : "Seno";
}
std::string outcomeName(Outcome outcome) {
    switch (outcome) {
    case Outcome::Goal: return "Gol";
    case Outcome::Opponent: return "Na barreira";
    case Outcome::Frame: return "Na trave";
    case Outcome::Ground: return "No chão";
    case Outcome::Wide: return "Para fora";
    case Outcome::Saved: return "Defesa do goleiro";
    default: return "Em voo";
    }
}
std::string phaseName(const PhaseDefinition& phase) {
    if (phase.id == "frontal") return "Cobrança frontal";
    if (phase.id == "cobranca-angulo") return "Cobrança ao ângulo";
    return phase.title;
}
std::string nextLabel(MatchState state) {
    if (state == MatchState::Defeat) return "Reiniciar campanha [R]";
    if (state == MatchState::Victory) return "Jogar novamente [R]";
    if (state == MatchState::PhaseComplete) return "Próxima fase [R]";
    return "Próxima tentativa [R]";
}
Rect resultCard(const Layout& l) {
    auto a = l.arena(); double w = std::min(540.0, a.w - 48);
    return {(a.w - w) / 2, a.y + a.h / 2 - 108, w, 216};
}

void drawGoal(const Layout& l, const GoalBanner& banner) {
    auto a = l.arena();
    fill(a, background, .28);
    double p = banner.progress(), enter = std::clamp(p / .10, 0.0, 1.0);
    double exit = std::clamp((p - .86) / .14, 0.0, 1.0);
    double offset = -l.width * std::pow(1 - enter, 3) + l.width * exit * exit * exit;
    double w = std::min(920.0, l.width - 48);
    Rect band{(l.width - w) / 2 + offset, a.y + a.h / 2 - 76, w, 152};
    surface(band, background, 5);
    fill({band.x, band.y, band.w, 3}, lime);
    fill({band.x, band.y + band.h - 3, band.w, 3}, lime);
    const std::string goal = "GOOOOOOOL!!!";
    // Letras vetoriais grandes: mantem nitidez no impacto e em redimensionamentos.
    double size = 64 * (1 + .09 * std::sin(std::min(p / .16, 1.0) * pi));
    double extent = glutStrokeLength(GLUT_STROKE_ROMAN, reinterpret_cast<const unsigned char*>(goal.c_str())) * size / 100;
    tint(lime); glLineWidth(static_cast<float>(5.0 * l.scale));
    glPushMatrix(); glTranslated(band.x + (band.w - extent) / 2, band.y + 96, 0);
    glScaled(size / 100, -size / 100, 1);
    for (unsigned char c : goal) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();
    tint(ink); centered({band.x, band.y + 112, band.w, 26}, "BOA COBRANÇA!", 15, true);
}

void drawHistory(const Layout& l, const Match& match, const HudState& s) {
    const auto& f = match.flight(); const auto& last = match.lastShot();
    const bool live = f.flying(), recorded = live || last.has_value();
    control(l.history(), s.historyOpen ? "Fechar histórico [Esc]" : "Última tentativa", s.historyOpen, recorded);
    if (!s.historyOpen) return;
    auto r = l.historyCard(); surface(r, panel); outline(r, border);
    tint(ink); label(r.x + 16, r.y + 28, live ? "Cobrança em andamento" : "Última tentativa", 19, true);
    if (!recorded) { tint(muted); label(r.x + 16, r.y + 63, "Nenhuma cobrança nesta fase.", 14); return; }
    const auto& p = live ? f.parameters() : last->parameters;
    int attempt = live ? match.attemptsUsed() : last->attempt;
    double time = live ? f.launchTime() : last->launchTime;
    tint(blue); label(r.x + 16, r.y + 53, "Tentativa " + std::to_string(attempt) + " · " + outcomeName(live ? Outcome::None : last->result.outcome), 14);
    std::vector<std::pair<std::string, std::string>> cells{{"Função", curveName(p.curve)}, {"Mira", number(p.aimDegrees, 1) + " graus"}};
    if (p.curve != Curve::Straight) cells.push_back({p.curve == Curve::Sine ? "Amplitude" : "Curvatura lateral", number(p.first)});
    if (p.curve == Curve::Sine) cells.push_back({"Frequência", number(p.frequency)});
    if (match.phase().scene.world.adjustableHeight) {
        cells.push_back({"Curva vertical · A", number(p.heightA)});
        cells.push_back({"Subida inicial · B", number(p.heightB)});
    }
    if (!match.phase().scene.movingOpponents.empty()) cells.push_back({"Instante no ciclo", number(std::fmod(time, 4.0)) + " s"});
    for (std::size_t i = 0; i < cells.size(); ++i) {
        double x = r.x + 16 + (i % 2) * 148, y = r.y + 79 + (i / 2) * 34;
        tint(muted); label(x, y, cells[i].first, 12);
        tint(ink); label(x, y + 17, cells[i].second, 15, true);
    }
    control(l.historyTrail(), s.showTrail ? "Ocultar trajetória passada [H]" : "Mostrar trajetória passada [H]", false);
}

void drawParameters(const Layout& l, const Match& match, const ShotParameters& p, const HudState& s) {
    const bool height = s.heightTab && match.phase().scene.world.adjustableHeight;
    std::vector<int> order = height ? std::vector<int>{2, 3, 4} : p.curve == Curve::Sine ?
        std::vector<int>{0, 1, 4} : p.curve == Curve::Quadratic ? std::vector<int>{0, 4} : std::vector<int>{4};
    const std::array<std::string, 5> labels{
        p.curve == Curve::Quadratic ? "Curvatura lateral · a" : "Amplitude",
        "Frequência · f", "Curva vertical · A", "Subida inicial · B", "Mira horizontal"};
    const std::array<std::string, 5> hints{
        p.curve == Curve::Quadratic ? "O sinal muda o lado da curva." : "Tamanho dos desvios para os lados.",
        "Quantidade de movimentos de ida e volta.", "Mais negativo acentua a curva para baixo.",
        "Maior valor aumenta a inclinação inicial.", "Negativo: esquerda. Positivo: direita."};
    const std::array<double, 5> values{p.first, p.frequency, p.heightA, p.heightB, p.aimDegrees};
    const double limit = p.curve == Curve::Sine ? 5 : 8;
    const std::array<double, 5> low{-limit, .25, -12, 1, -20}, high{limit, 2.5, -1, 12, 20};
    for (std::size_t slot = 0; slot < order.size(); ++slot) {
        int i = order[slot]; auto r = l.parameter(static_cast<int>(slot), static_cast<int>(order.size()));
        auto value = l.value(static_cast<int>(slot), static_cast<int>(order.size()));
        tint(ink); label(r.x, r.y + 19, labels[i], 16, true);
        surface(value, background, 5);
        outline(value, s.focus == i ? lime : !s.inputValid && (s.invalidField == i || s.invalidField < 0) ? red : border);
        if (s.focus == i && s.selectAll) fill({value.x + 4, value.y + 4, value.w - 32, value.h - 8}, raised);
        tint(ink);
        double size = std::min(19.0, (value.w - 34) / std::max(1.0, textWidth(s.input[i], 1)));
        label(value.x + 6, value.y + 24, s.input[i], size, true);
        if (s.focus == i && !s.selectAll)
            fill({value.x + 7 + textWidth(s.input[i], size), value.y + 7, 1.2, 20}, lime);
        control({value.x + value.w - 24, value.y, 24, value.h / 2}, "+", false);
        control({value.x + value.w - 24, value.y + value.h / 2, 24, value.h / 2}, "-", false);
        auto track = l.slider(static_cast<int>(slot), static_cast<int>(order.size()));
        double ratio = std::clamp((values[i] - low[i]) / (high[i] - low[i]), 0.0, 1.0);
        surface({track.x, track.y + 10, track.w, 5}, border, 2);
        if (ratio > 0) surface({track.x, track.y + 10, track.w * ratio, 5}, lime, 2);
        surface({track.x + track.w * ratio - 7, track.y + 5, 14, 14}, lime, 7);
        tint(muted); label(r.x, r.y + 83, hints[i], 13);
    }
}
}

void drawHud(const Layout& l, const Match& match, const ShotParameters& p, const HudState& s, const GoalBanner& celebration) {
    const auto& f = match.flight(); const auto& phase = match.phase();
    fill({0, 0, l.width, l.header}, background);
    fill({0, l.header - 1, l.width, 1}, border);
    surface({24, 23, 34, 34}, lime, 5); tint(onLime); centered({24, 23, 34, 34}, "K", 25, true);
    tint(ink); label(70, 47, "KICK", 26, true); tint(lime); label(138, 47, "FUNCTION", 26, true);
    std::string index = match.phaseIndex() + 1 < 10 ? "0" : "";
    index += std::to_string(match.phaseIndex() + 1);
    tint(ink); label(330, 49, index, 31, true);
    tint(muted); label(378, 49, "/ " + std::to_string(match.phaseCount()), 14);
    label(422, 29, "CAMPANHA", 12, true);
    tint(ink); label(422, 51, phaseName(phase), 18, true);
    const std::string attempts = std::to_string(match.attemptsRemaining()) + " tentativas restantes";
    tint(ink); label(l.width - 24 - textWidth(attempts, 15), 35, attempts, 15);
    for (int i = 0; i < phase.attempts; ++i)
        surface({l.width - 24 - (phase.attempts - i) * 29.0, 48, 23, 4}, i < match.attemptsUsed() ? border : lime, 2);

    surface({24, l.header + 18, 168, 34}, background);
    tint(yellow); label(34, l.header + 40, phase.preview.end == phase.preview.fadeStart ? "- Prévia completa" : "- Prévia parcial", 14);
    control(l.trail(), s.showTrail ? "Azul: rastro ativo [H]" : "Azul: rastro oculto [H]");
    tint(blue); fill({l.trail().x + 5, l.trail().y + 7, 2, 20}, blue);
    const char* view = s.camera == 0 ? "Vista 3D [V]" : s.camera == 1 ? "Vista de cima [V]" : "Vista de lado [V]";
    control(l.camera(), view);

    if (!phase.scene.movingOpponents.empty()) {
        surface({24, l.dockTop() - 44, 330, 30}, background);
        tint(yellow); label(35, l.dockTop() - 24, "Patrulhas · ciclo " + number(std::fmod(f.sceneTime(), 4.0), 1) + " / 4 s", 14);
    }
    if (s.debug) {
        surface({24, l.header + 66, 360, 84}, background);
        tint(blue); label(36, l.header + 90, std::string("IA: ") + keeperStateText(f.goalkeeper().state()), 15);
        tint(muted); label(36, l.header + 113, "X " + number(f.goalkeeper().x()) + " · alvo " + number(f.goalkeeper().target()), 14);
        label(36, l.header + 136, "Salto " + number(f.goalkeeper().lift()) + " m · D: ocultar", 14);
    }

    fill({0, l.dockTop(), l.width, l.dock}, panel);
    if (s.collapsed) {
        tint(muted); label(24, l.dockTop() + 30, curveName(p.curve) + " · mira " + number(p.aimDegrees, 1) + " graus", 15);
        control(l.collapse(), "Ajustar cobrança", false, match.canEdit());
    } else {
        fill({0, l.dockTop(), l.width, 2}, lime);
        for (int i = 0; i < 2; ++i) {
            auto tab = l.tab(i);
            bool active = (i == 1) == s.heightTab;
            tint(active ? ink : muted);
            centered(tab, i == 0 ? "Trajetória [T]" : phase.scene.world.adjustableHeight ? "Altura [T]" : "Altura automática", 16, active);
            if (active) fill({tab.x, l.dockTop() + 51, tab.w, 3}, lime);
        }
        control(l.collapse(), "Recolher", false);
        fill({24, l.dockTop() + 53, l.width - 48, 1}, border);
        if (!s.heightTab) {
            tint(muted); label(24, l.dockTop() + 84, "Função lateral", 14);
            for (int i = 0; i < 3; ++i) control(l.function(i), curveName(static_cast<Curve>(i)) + " [" + std::to_string(i + 1) + "]", p.curve == static_cast<Curve>(i));
            if (!phase.scene.world.adjustableHeight) { tint(muted); label(l.width - 230, l.dockTop() + 84, "Altura automática", 14); }
        } else { tint(muted); label(24, l.dockTop() + 85, "Ajuste a curva vertical e acompanhe a prévia.", 15); }
        drawParameters(l, match, p, s);
    }
    fill({0, l.height - l.footer, l.width, l.footer}, background);
    fill({0, l.height - l.footer, l.width, 1}, border);
    const bool ready = s.inputValid && match.canShoot();
    std::string status = !s.inputValid ? "Entrada incompleta ou fora da faixa. Última prévia mantida; chute bloqueado." :
        celebration.active() ? "Gol confirmado!" : f.flying() ? "Bola em movimento. Acompanhe a cobrança." :
        !match.canEdit() ? outcomeName(f.result().outcome) : !f.goalkeeper().ready() ? "Aguarde o goleiro voltar à posição." :
        s.heightTab ? "A e B trabalham juntos na altura da bola." : phase.hint;
    tint(!s.inputValid ? red : muted);
    label(24, l.height - 44, status, 15);
    tint(muted); label(24, l.height - 20, "Tab: valores  |  Enter: sair do campo  |  V: vista  |  H: rastro  |  Esc: sair", 12);
    std::string action = f.flying() ? "EM VOO..." : match.canEdit() ? "COBRAR [Espaço]" : nextLabel(match.state());
    control(l.primary(), action, true, match.canEdit() ? ready : celebration.canContinue(match));

    drawHistory(l, match, s);
    if (celebration.active()) { drawGoal(l, celebration); return; }
    if (match.state() == MatchState::Victory || match.state() == MatchState::Defeat || match.state() == MatchState::PhaseComplete) {
        auto card = resultCard(l); fill(l.arena(), background, .23); surface(card, background); outline(card, border);
        bool lost = match.state() == MatchState::Defeat;
        tint(lost ? red : lime);
        label(card.x + 24, card.y + 41, lost ? "FIM DAS TENTATIVAS" : match.state() == MatchState::Victory ? "CAMPANHA CONCLUÍDA!" : "FASE CONCLUÍDA!", 25, true);
        tint(ink); label(card.x + 24, card.y + 78, lost ? "Você usou as três tentativas." : "Gol na tentativa " + std::to_string(match.attemptsUsed()) + " de " + std::to_string(phase.attempts) + ".", 18);
        tint(muted); label(card.x + 24, card.y + 108, match.state() == MatchState::PhaseComplete ? "Seu próximo desafio está pronto." : "Jogar novamente começa pela primeira fase.", 15);
        label(card.x + 24, card.y + 132, celebration.canContinue(match) ? "Continue pelo botão ou pela tecla R." : "Aguarde o goleiro retornar à posição.", 14);
        control({card.x + 24, card.y + 153, card.w - 48, 39}, nextLabel(match.state()), true, celebration.canContinue(match));
    }
}
} // namespace falta::ui
