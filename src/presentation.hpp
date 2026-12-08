#pragma once

#include "match.hpp"

namespace falta::ui {

struct Rect {
    double x = 0, y = 0, w = 0, h = 0;
    bool contains(double px, double py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

// Uma mesma geometria para desenhar e testar cliques, em coordenadas logicas.
// O viewport OpenGL usa pixels e origem inferior; os controles usam origem superior.
struct Layout {
    double scale, width, height;
    double header = 80, footer = 78, dock;
    int viewportBottom, viewportHeight;
    Layout(int pixelWidth, int pixelHeight, bool collapsed);
    double dockTop() const { return height - footer - dock; }
    Rect arena() const { return {0, header, width, dockTop() - header}; }
    Rect tab(int index) const;
    Rect function(int index) const;
    Rect parameter(int slot, int count) const;
    Rect value(int slot, int count) const;
    Rect slider(int slot, int count) const;
    Rect primary() const { return {width - 264, height - footer + 14, 240, 50}; }
    Rect collapse() const { return {width - 158, dockTop() + 10, 134, 34}; }
    Rect history() const { return {width - 224, header + 18, 200, 34}; }
    Rect camera() const { return {width - 406, header + 18, 170, 34}; }
    Rect trail() const { return {204, header + 18, 202, 34}; }
    Rect historyCard() const { return {width - 344, header + 62, 320, 232}; }
    Rect historyTrail() const { auto r = historyCard(); return {r.x + 14, r.y + 182, r.w - 28, 34}; }
};

// Apresentacao: nao altera tentativas, resultado, fisica ou recuperacao do goleiro.
// O evento e uma transicao real do voo para gol; uma previa nunca aciona a faixa.
class GoalBanner {
public:
    static constexpr double duration = 2.0;
    void update(double seconds, MatchState previous, const Match& match);
    bool active() const { return elapsed_ < duration; }
    double progress() const;
    bool canContinue(const Match& match) const { return !active() && match.canContinue(); }
    void reset() { elapsed_ = duration; }
private:
    double elapsed_ = duration;
};

} // namespace falta::ui
