#include "presentation.hpp"

#include <algorithm>
#include <cmath>

namespace falta::ui {

Layout::Layout(int pixelWidth, int pixelHeight, bool collapsed) {
    pixelWidth = std::max(1, pixelWidth); pixelHeight = std::max(1, pixelHeight);
    scale = std::min(pixelWidth / 1050.0, pixelHeight / 820.0);
    width = pixelWidth / scale; height = pixelHeight / scale;
    dock = collapsed ? 48 : 220;
    viewportBottom = static_cast<int>(std::lround((footer + dock) * scale));
    viewportHeight = std::max(1, pixelHeight - viewportBottom - static_cast<int>(std::lround(header * scale)));
}

Rect Layout::tab(int index) const { return {24.0 + index * 164, dockTop() + 8, 150, 40}; }
Rect Layout::function(int index) const { return {154.0 + index * 136, dockTop() + 61, 126, 34}; }
Rect Layout::parameter(int slot, int count) const {
    double column = (width - 48 - 28 * (count - 1)) / count;
    return {24 + slot * (column + 28), dockTop() + 112, column, 92};
}
Rect Layout::value(int slot, int count) const {
    auto r = parameter(slot, count); return {r.x + r.w - 110, r.y - 4, 110, 34};
}
Rect Layout::slider(int slot, int count) const {
    auto r = parameter(slot, count); return {r.x, r.y + 38, r.w, 24};
}

void GoalBanner::update(double seconds, MatchState previous, const Match& match) {
    if (std::isfinite(seconds) && seconds > 0) elapsed_ = std::min(duration, elapsed_ + seconds);
    if (previous == MatchState::Flying &&
        (match.state() == MatchState::PhaseComplete || match.state() == MatchState::Victory) &&
        match.flight().result().outcome == Outcome::Goal)
        elapsed_ = 0;
}

double GoalBanner::progress() const { return std::clamp(elapsed_ / duration, 0.0, 1.0); }

} // namespace falta::ui
