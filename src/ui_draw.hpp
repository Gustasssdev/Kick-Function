#pragma once

#include "presentation.hpp"

#include <string>
#include <array>

namespace falta::ui {

struct Color { float r, g, b; };
inline constexpr Color background{.063f, .106f, .125f}, panel{.090f, .145f, .169f},
    raised{.125f, .196f, .220f}, border{.204f, .278f, .298f},
    ink{.945f, .965f, .953f}, muted{.663f, .737f, .741f},
    lime{.780f, .961f, .420f}, onLime{.090f, .141f, .047f},
    yellow{1.0f, .855f, .502f}, blue{.522f, .808f, 1.0f}, red{.882f, .494f, .459f};

// Atlas gerado em memoria a partir da fonte do FreeGLUT; nenhum arquivo/font externo.
void setupFont();
void releaseFont();
double textWidth(const std::string& value, double size);
void label(double x, double baseline, const std::string& value, double size = 16, bool bold = false);
void fill(Rect rect, Color color, double alpha = 1.0);
void surface(Rect rect, Color color, double radius = 7);
void outline(Rect rect, Color color, float thickness = 1);
void tint(Color color);
void centered(Rect rect, const std::string& value, double size = 16, bool bold = false);
void control(Rect rect, const std::string& value, bool selected = false, bool enabled = true);

struct HudState {
    const std::array<std::string, 5>& input;
    bool heightTab, collapsed, historyOpen, showTrail, inputValid, selectAll, debug;
    int focus, invalidField, camera;
};
void drawHud(const Layout& layout, const Match& match, const ShotParameters& parameters,
             const HudState& state, const GoalBanner& celebration);

} // namespace falta::ui
