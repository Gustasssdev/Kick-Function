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

#include "match.hpp"
#include "presentation.hpp"
#include "ui_draw.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
using namespace falta;
using Rect = ui::Rect;
Match match;
ShotParameters parameters = match.phase().initialParameters;
const Flight& flight = match.flight();
const Scene& currentScene() { return match.phase().scene; }
bool adjustableHeight() { return currentScene().world.adjustableHeight; }
std::array<std::string, 5> input{"2.8", "0.75", "-4", "4.8", "0.0"};
bool inputValid = true, selectAll = false, debugBoxes = false;
bool showTrail = true;
bool heightTab = false, controlsCollapsed = false, historyOpen = false;
int dragging = -1, invalidField = -1;
ui::GoalBanner goalBanner;
int focus = -1, camera = 0, width = 1280, height = 820;
double uiScale = 1.0;
GLuint grass = 0;
Event previewEnd;
std::vector<Vec3> previewPoints;
bool smoke = false;
int smokeFrame = 0, smokeExit = 0;
int smokeStage = 0;
bool smokeKeeperCaptured = false;
bool smokeJumpCaptured = false;
int smokeBannerPhase = -1, smokeBannerCount = 0;
auto previousTime = std::chrono::steady_clock::now();
void keyboard(unsigned char key, int, int);
void mouse(int buttonId, int state, int px, int py);
void motion(int px, int py);
void special(int key, int, int);

bool dockCollapsed() { return controlsCollapsed || !match.canEdit(); }
ui::Layout layout() { return {width, height, dockCollapsed()}; }
bool canContinue() { return goalBanner.canContinue(match); }

std::string number(double value, int precision = 2) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

Rect functionButton(int i) { return layout().function(i); }
Rect cameraButton() { return layout().camera(); }
Rect trailToggleButton() { return layout().trail(); }
Rect shootButton() { return layout().primary(); }
Rect nextButton() { return shootButton(); }

std::vector<int> visibleFields() {
    if (heightTab && adjustableHeight()) return {2, 3, 4};
    if (parameters.curve == Curve::Sine) return {0, 1, 4};
    if (parameters.curve == Curve::Quadratic) return {0, 4};
    return {4};
}

int fieldSlot(int index) {
    const auto fields = visibleFields();
    auto found = std::find(fields.begin(), fields.end(), index);
    return found == fields.end() ? -1 : static_cast<int>(found - fields.begin());
}
Rect field(int i) {
    int slot = fieldSlot(i);
    if (slot < 0) return {-2000, -2000, 0, 0};
    return layout().value(slot, static_cast<int>(visibleFields().size()));
}
Rect increment(int i) { auto r = field(i); return {r.x + r.w - 24, r.y, 24, r.h / 2}; }
Rect decrement(int i) { auto r = increment(i); r.y += r.h; return r; }
Rect slider(int i) {
    int slot = fieldSlot(i);
    if (slot < 0) return {-2000, -2000, 0, 0};
    return layout().slider(slot, static_cast<int>(visibleFields().size()));
}

bool fieldEnabled(int i) {
    if (i == 4) return true;
    if (i >= 2) return adjustableHeight();
    return parameters.curve != Curve::Straight && (i == 0 || parameters.curve == Curve::Sine);
}

int nextField(int current) {
    const auto fields = visibleFields();
    auto found = std::find(fields.begin(), fields.end(), current);
    return found == fields.end() || ++found == fields.end() ? fields.front() : *found;
}

void refreshPreview() {
    previewPoints = preview(parameters, currentScene(), previewEnd, match.phase().preview.end);
}

void validateInput() {
    invalidField = -1;
    ShotParameters candidate = parameters;
    auto first = parseNumber(input[0]), frequency = parseNumber(input[1]);
    if (fieldEnabled(0)) {
        if (!first) { inputValid = false; invalidField = 0; return; }
        candidate.first = *first;
    }
    if (fieldEnabled(1)) {
        if (!frequency) { inputValid = false; invalidField = 1; return; }
        candidate.frequency = *frequency;
    }
    if (adjustableHeight()) {
        auto a = parseNumber(input[2]), b = parseNumber(input[3]);
        if (!a || !b) { inputValid = false; invalidField = !a ? 2 : 3; return; }
        candidate.heightA = *a;
        candidate.heightB = *b;
    }
    auto aim = parseNumber(input[4]);
    if (!aim) { inputValid = false; invalidField = 4; return; }
    candidate.aimDegrees = *aim;
    inputValid = validParameters(candidate);
    if (inputValid) {
        parameters = candidate;
        refreshPreview();
    }
}

void chooseFunction(Curve curve) {
    if (!match.canEdit()) return;
    parameters.curve = curve;
    parameters.first = curve == Curve::Quadratic ? -3.0 : 2.8;
    parameters.frequency = 0.75;
    input[0] = number(parameters.first); input[1] = number(parameters.frequency);
    focus = -1; heightTab = false; controlsCollapsed = false;
    validateInput();
}

void changeParameter(int i, double direction) {
    if (!match.canEdit() || !fieldEnabled(i)) return;
    auto parsed = parseNumber(input[i]);
    const std::array<double, 5> values{parameters.first, parameters.frequency, parameters.heightA, parameters.heightB, parameters.aimDegrees};
    double current = parsed.value_or(values[i]);
    double limit = parameters.curve == Curve::Sine ? 5.0 : 8.0;
    double low = i == 0 ? -limit : i == 1 ? 0.25 : i == 2 ? -12 : i == 3 ? 1 : -20;
    double high = i == 0 ? limit : i == 1 ? 2.5 : i == 2 ? -1 : i == 3 ? 12 : 20;
    double next = std::clamp(current + direction * (i == 4 ? .5 : .25), low, high);
    input[i] = number(next);
    validateInput();
}

void changeAim(double delta) {
    if (!match.canEdit()) return;
    parameters.aimDegrees = std::clamp(parameters.aimDegrees + delta, -20.0, 20.0);
    input[4] = number(parameters.aimDegrees);
    validateInput();
}

void shoot() {
    if (!inputValid || !match.canShoot()) return;
    focus = -1; dragging = -1; historyOpen = false;
    if (match.launch(parameters)) previousTime = std::chrono::steady_clock::now();
}

void nextAction() {
    if (goalBanner.active()) return;
    if (match.state() == MatchState::AttemptComplete) {
        if (match.nextAttempt()) { focus = -1; controlsCollapsed = false; validateInput(); }
        return;
    }
    bool changed = match.state() == MatchState::PhaseComplete ? match.nextPhase() : match.restartCampaign();
    if (changed) {
        parameters = match.phase().initialParameters;
        input = {number(parameters.first), number(parameters.frequency), number(parameters.heightA), number(parameters.heightB), number(parameters.aimDegrees)};
        focus = -1; dragging = -1; controlsCollapsed = false; historyOpen = false;
        heightTab = adjustableHeight(); goalBanner.reset();
        validateInput();
    }
}

bool endScreen() {
    return match.state() == MatchState::Victory || match.state() == MatchState::Defeat ||
           match.state() == MatchState::PhaseComplete;
}

Rect resultCard() {
    auto arena = layout().arena();
    double cardWidth = std::min(540.0, arena.w - 48);
    return {(arena.w - cardWidth) / 2, arena.y + arena.h / 2 - 108, cardWidth, 216};
}

Rect resultButton() {
    auto card = resultCard();
    return {card.x + 24, card.y + 153, card.w - 48, 39};
}

void color(float r, float g, float b) { glColor3f(r, g, b); }

void box(Vec3 center, Vec3 size, float red, float green, float blue) {
    color(red, green, blue);
    glPushMatrix();
    glTranslated(center.x, center.y, center.z);
    glScaled(size.x, size.y, size.z);
    glutSolidCube(1.0);
    glPopMatrix();
}

void sphere(Vec3 center, double radius, float red, float green, float blue) {
    color(red, green, blue);
    glPushMatrix();
    glTranslated(center.x, center.y, center.z);
    glutSolidSphere(radius, 24, 18);
    glPopMatrix();
}

void player(double x, double z, bool shooter = false, bool keeper = false, bool moving = false, double lift = 0.0) {
    glPushMatrix(); glTranslated(0, lift, 0);
    float red = keeper ? 0.97f : shooter ? 0.15f : 0.85f;
    float green = keeper ? 0.73f : moving ? 0.48f : shooter ? 0.55f : 0.22f;
    box({x - 0.16, 0.42, z}, {0.20, 0.64, 0.24}, 0.14f, 0.18f, 0.24f);
    box({x + 0.16, 0.42, z}, {0.20, 0.64, 0.24}, 0.14f, 0.18f, 0.24f);
    box({x - 0.16, 0.10, z - 0.07}, {0.24, 0.18, 0.36}, 0.07f, 0.09f, 0.12f);
    box({x + 0.16, 0.10, z - 0.07}, {0.24, 0.18, 0.36}, 0.07f, 0.09f, 0.12f);
    box({x, 1.10, z}, {0.61, 0.72, 0.39}, red, green, 0.32f);
    double armsY = keeper && lift > 0.02 ? 1.5 : 1.07;
    box({x - 0.39, armsY, z}, {0.16, 0.64, 0.23}, red, green, 0.32f);
    box({x + 0.39, armsY, z}, {0.16, 0.64, 0.23}, red, green, 0.32f);
    sphere({x, 1.65, z}, 0.22, 0.85f, 0.64f, 0.45f);
    if (keeper) {
        double handY = lift > 0.02 ? 1.8 : 1.07;
        sphere({x - 0.47, handY, z - 0.05}, 0.08, 0.95f, 0.95f, 0.86f);
        sphere({x + 0.47, handY, z - 0.05}, 0.08, 0.95f, 0.95f, 0.86f);
    }
    glPopMatrix();
}

void wireBox(const Aabb& b) {
    Vec3 center = (b.min + b.max) * 0.5, size = b.max - b.min;
    glPushMatrix();
    glTranslated(center.x, center.y, center.z);
    glScaled(size.x, size.y, size.z);
    glutWireCube(1.0);
    glPopMatrix();
}

void setupTexture() {
    std::array<unsigned char, 64 * 64 * 3> pixels{};
    unsigned seed = 2026;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) {
        seed = seed * 1664525u + 1013904223u;
        int noise = static_cast<int>((seed >> 24) % 17);
        std::size_t i = static_cast<std::size_t>((y * 64 + x) * 3);
        pixels[i] = static_cast<unsigned char>(35 + noise);
        pixels[i + 1] = static_cast<unsigned char>(95 + noise + ((y / 16) % 2) * 16);
        pixels[i + 2] = static_cast<unsigned char>(55 + noise);
    }
    glGenTextures(1, &grass);
    glBindTexture(GL_TEXTURE_2D, grass);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
}

void fieldScene() {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, grass);
    color(0.95f, 0.95f, 0.95f);
    glNormal3d(0, 1, 0);
    glBegin(GL_QUADS);
    glTexCoord2d(0, 0); glVertex3d(-13, 0, -5);
    glTexCoord2d(0, 8); glVertex3d(-13, 0, 29);
    glTexCoord2d(6, 8); glVertex3d(13, 0, 29);
    glTexCoord2d(6, 0); glVertex3d(13, 0, -5);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    color(0.77f, 0.91f, 0.81f);
    glLineWidth(1.5f);
    auto rectangle3D = [](double left, double right, double back, double front) {
        glBegin(GL_LINE_LOOP);
        glVertex3d(left, 0.015, back); glVertex3d(right, 0.015, back);
        glVertex3d(right, 0.015, front); glVertex3d(left, 0.015, front);
        glEnd();
    };
    rectangle3D(-11, 11, 0, 27);
    rectangle3D(-8, 8, 0, 8);
    rectangle3D(-4.5, 4.5, 0, 3);
    glEnable(GL_LIGHTING);
}

void goalScene() {
    for (auto b : goalFrame(currentScene().world))
        box((b.min + b.max) * 0.5, b.max - b.min, 0.91f, 0.94f, 0.94f);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    color(0.45f, 0.62f, 0.61f);
    const double half = currentScene().world.goalWidth / 2.0;
    glBegin(GL_LINES);
    for (double x = -half; x <= half + 0.01; x += 0.3) {
        glVertex3d(x, 0, -1.8); glVertex3d(x, currentScene().world.goalHeight, -1.8);
    }
    for (double y = 0; y <= currentScene().world.goalHeight + 0.01; y += 0.3) {
        glVertex3d(-half, y, -1.8); glVertex3d(half, y, -1.8);
    }
    for (double x : {-half, half}) {
        glVertex3d(x, currentScene().world.goalHeight, 0);
        glVertex3d(x, currentScene().world.goalHeight, -1.8);
        glVertex3d(x, 0, -1.8); glVertex3d(x, currentScene().world.goalHeight, -1.8);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void drawTrajectory() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    const auto& policy = match.phase().preview;
    const double distance = currentScene().world.distance;
    const auto progressOf = [distance](Vec3 p) { return 1.0 - p.z / distance; };
    for (bool ground : {true, false}) {
        glLineWidth(ground ? 1.0f : 3.0f);
        glBegin(GL_LINES);
        for (std::size_t i = 1; i < previewPoints.size(); ++i) {
            double u = (progressOf(previewPoints[i - 1]) + progressOf(previewPoints[i])) * .5;
            if (!previewDashVisible(policy, u)) continue;
            for (auto p : {previewPoints[i - 1], previewPoints[i]}) {
                float alpha = static_cast<float>(previewOpacity(policy, progressOf(p)));
                if (ground) glColor4f(.24f, .50f, .46f, alpha * .7f);
                else glColor4f(inputValid ? .98f : .80f, inputValid ? .80f : .42f, .25f, alpha);
                glVertex3d(p.x, ground ? .025 : p.y, p.z);
            }
        }
        glEnd();
    }
    for (std::size_t i = 0; i < previewPoints.size(); i += 14) {
        auto p = previewPoints[i];
        double u = progressOf(p);
        if (u > policy.fadeStart || previewOpacity(policy, u) <= 0) continue;
        glColor4f(1.0f, .88f, .46f, static_cast<float>(previewOpacity(policy, u)));
        glPushMatrix(); glTranslated(p.x, p.y, p.z);
        glutSolidSphere(0.045, 8, 6); glPopMatrix();
    }
    double markerAlpha = previewOpacity(policy, previewEnd.progress);
    if ((previewEnd.outcome == Outcome::Opponent || previewEnd.outcome == Outcome::Frame) && markerAlpha > 0) {
        glColor4f(.95f, .30f, .25f, static_cast<float>(markerAlpha));
        auto p = previewEnd.position;
        glPushMatrix(); glTranslated(p.x, p.y, p.z); glutSolidSphere(.12, 12, 8); glPopMatrix();
    }
    const std::vector<Vec3>* path = flight.flying() ? &flight.path() :
        match.lastShot() ? &match.lastShot()->points : nullptr;
    if (showTrail && path && !path->empty()) {
        glColor4f(.24f, .68f, 1.0f, .76f); glLineWidth(1.8f);
        glBegin(GL_LINE_STRIP);
        for (auto p : *path) glVertex3d(p.x, p.y, p.z);
        glEnd();
        if (!flight.flying()) {
            auto p = path->back();
            glPushMatrix(); glTranslated(p.x, p.y, p.z); glutSolidSphere(.10, 12, 8); glPopMatrix();
        }
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawBall() {
    const auto& p = flight.flying() || flight.finished() ? flight.parameters() : parameters;
    Vec3 center = position(p, currentScene().world, flight.progress());
    sphere(center, currentScene().world.radius, 0.98f, 0.98f, 0.90f);
    glDisable(GL_LIGHTING);
    color(0.12f, 0.18f, 0.21f);
    glPushMatrix(); glTranslated(center.x, center.y, center.z);
    glutWireSphere(currentScene().world.radius * 1.008, 8, 4);
    glPopMatrix();
    glEnable(GL_LIGHTING);
}

void drawWorld() {
    const auto hud = layout();
    glViewport(0, hud.viewportBottom, width, hud.viewportHeight);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    double aspect = static_cast<double>(width) / hud.viewportHeight;
    if (camera == 0) gluPerspective(47, aspect, 0.1, 120);
    else {
        double halfHeight = camera == 1 ? 17.5 : std::max(5.0, 17.0 / aspect);
        glOrtho(-halfHeight * aspect, halfHeight * aspect, -halfHeight, halfHeight, 0.1, 120);
    }
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    if (camera == 0) gluLookAt(currentScene().world.startX * 0.65, 16, 40,
                              currentScene().world.startX * 0.18, 0.8, 11, 0, 1, 0);
    else if (camera == 1) gluLookAt(0, 45, 12, 0, 0, 12, 0, 0, -1);
    else gluLookAt(42, 4, 12, 0, 4, 12, 0, 1, 0);
    GLfloat sunlight[] = {-8, 18, 16, 0};
    glLightfv(GL_LIGHT0, GL_POSITION, sunlight);
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    fieldScene(); goalScene();
    for (auto opponent : currentScene().opponents) player(opponent.x, opponent.z);
    for (const auto& patrol : currentScene().movingOpponents) {
        auto opponent = movingOpponentAt(patrol, flight.sceneTime());
        player(opponent.x, opponent.z, false, false, true);
        glDisable(GL_LIGHTING); color(0.98f, 0.65f, 0.28f); glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex3d(patrol.center.x - patrol.amplitude, 0.035, patrol.center.z);
        glVertex3d(patrol.center.x + patrol.amplitude, 0.035, patrol.center.z);
        glEnd(); glEnable(GL_LIGHTING);
    }
    if (currentScene().goalkeeper.enabled)
        player(flight.goalkeeper().x(), currentScene().goalkeeper.z, false, true, false, flight.goalkeeper().lift());
    player(currentScene().world.startX - 0.7, currentScene().world.distance + 1.0, true);
    drawTrajectory(); drawBall();
    if (debugBoxes) {
        glDisable(GL_LIGHTING); color(0.95f, 0.36f, 0.40f); glLineWidth(1.4f);
        for (auto o : currentScene().opponents) wireBox(opponentBox(o));
        for (const auto& o : currentScene().movingOpponents)
            wireBox(opponentBox(movingOpponentAt(o, flight.sceneTime())));
        for (auto b : goalFrame(currentScene().world)) wireBox(b);
        if (currentScene().goalkeeper.enabled) {
            color(0.4f, 0.94f, 0.88f);
            wireBox(goalkeeperBox(flight.goalkeeper().x(), currentScene().goalkeeper, flight.goalkeeper().lift()));
            double target = flight.goalkeeper().target(), z = currentScene().goalkeeper.z;
            glBegin(GL_LINES);
            glVertex3d(target - 0.25, 0.04, z); glVertex3d(target + 0.25, 0.04, z);
            glVertex3d(target, 0.04, z - 0.25); glVertex3d(target, 0.04, z + 0.25);
            glVertex3d(-currentScene().world.goalWidth / 2, 0.04, z + currentScene().goalkeeper.perceptionDistance);
            glVertex3d(currentScene().world.goalWidth / 2, 0.04, z + currentScene().goalkeeper.perceptionDistance);
            glEnd();
        }
    }
}

void drawInterface() {
    glViewport(0, 0, width, height);
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, width / uiScale, height / uiScale, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    const ui::HudState state{input, heightTab, dockCollapsed(), historyOpen, showTrail,
                             inputValid, selectAll, debugBoxes, focus, invalidField, camera};
    ui::drawHud(layout(), match, parameters, state, goalBanner);
}

bool capture(const std::string& path) {
    std::vector<unsigned char> data(static_cast<std::size_t>(width * height * 3));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = height - 1; y >= 0; --y)
        out.write(reinterpret_cast<const char*>(data.data() + y * width * 3), width * 3);
    return static_cast<bool>(out);
}

void smokeCheck(bool condition, const char* message) {
    if (!condition) { std::cerr << "SMOKE_FAIL=" << message << '\n'; smokeExit = 1; }
}

void clickSmokeRect(Rect inputBox) {
    mouse(GLUT_LEFT_BUTTON, GLUT_DOWN,
          static_cast<int>((inputBox.x + inputBox.w / 2) * uiScale),
          static_cast<int>((inputBox.y + inputBox.h / 2) * uiScale));
    mouse(GLUT_LEFT_BUTTON, GLUT_UP, 0, 0);
}

void editSmokeField(int index, const std::string& value) {
    if (index < 4) clickSmokeRect(layout().tab(index >= 2 ? 1 : 0));
    clickSmokeRect(field(index));
    for (unsigned char c : value) keyboard(c, 0, 0);
}

void smokeStep() {
    smokeCheck(glGetError() == GL_NO_ERROR, "erro OpenGL");
    if (goalBanner.active() && goalBanner.progress() > .2 && goalBanner.progress() < .7 &&
        smokeBannerPhase != static_cast<int>(match.phaseIndex())) {
        smokeBannerPhase = static_cast<int>(match.phaseIndex()); ++smokeBannerCount;
        smokeCheck(capture("build/smoke-goal-banner-phase" + std::to_string(match.phaseIndex() + 1) + ".ppm"), "captura faixa de gol");
        auto phase = match.phaseIndex(); auto attempts = match.attemptsUsed();
        keyboard('r', 0, 0); clickSmokeRect(resultButton()); clickSmokeRect(shootButton());
        smokeCheck(match.phaseIndex() == phase && match.attemptsUsed() == attempts,
                   "comemoracao bloqueia avanco/reinicio sem alterar tentativas");
    }
    if (smokeFrame < 3) {
        const std::array<std::string, 3> names{"3d", "xz", "yz"};
        smokeCheck(capture("build/smoke-" + names[smokeFrame] + ".ppm"), "captura inicial");
        camera = (smokeFrame + 1) % 3;
        if (smokeFrame == 2) {
            auto track = slider(1);
            mouse(GLUT_LEFT_BUTTON, GLUT_DOWN, static_cast<int>(track.x * uiScale), static_cast<int>((track.y + 12) * uiScale));
            motion(static_cast<int>((track.x + track.w) * uiScale), 0);
            mouse(GLUT_LEFT_BUTTON, GLUT_UP, 0, 0);
            smokeCheck(parameters.frequency == 2.5 && dragging == -1, "arrastar deslizante usa faixa e soltar encerra arraste");
            editSmokeField(1, "0.75"); keyboard('\r', 0, 0);
            editSmokeField(4, "-1,5"); keyboard('\r', 0, 0);
            smokeCheck(inputValid && parameters.aimDegrees == -1.5, "mira editavel aceita virgula e atualiza previa");
            for (int i = 0; i < 3; ++i) special(GLUT_KEY_RIGHT, 0, 0);
            int oldHeight = layout().viewportHeight;
            clickSmokeRect(layout().collapse());
            smokeCheck(dockCollapsed() && layout().viewportHeight > oldHeight, "recolher libera campo");
            clickSmokeRect(layout().collapse());
            smokeCheck(!dockCollapsed() && parameters.aimDegrees == 0 && parameters.frequency == .75,
                       "reabrir preserva calibracao e atalhos");
        }
    } else if (smokeFrame == 3) {
        keyboard('r', 0, 0);
        smokeCheck(match.attemptsRemaining() == 3, "R durante preparacao");
        shoot(); shoot();
        smokeCheck(match.attemptsUsed() == 1, "disparo contado uma vez");
    } else if (smokeStage == 0 && match.state() == MatchState::PhaseComplete) {
        smokeCheck(capture("build/smoke-phase-win.ppm"), "captura conclusao da primeira fase");
        smokeCheck(match.attemptsRemaining() == 2, "gol na primeira tentativa");
        keyboard('1', 0, 0); keyboard(' ', 0, 0);
        smokeCheck(parameters.curve == Curve::Sine && match.attemptsUsed() == 1 && !flight.flying(),
                   "conclusao bloqueia edicao e novo chute");
        if (!flight.goalkeeper().ready()) {
            keyboard('r', 0, 0);
            smokeCheck(match.state() == MatchState::PhaseComplete, "aguarda retorno antes de avancar");
        }
        std::cout << "SMOKE_PHASE1_COMPLETE=PASS\n";
        smokeStage = 20;
    } else if (smokeStage == 20 && canContinue()) {
        clickSmokeRect(resultButton());
        smokeCheck(match.phaseIndex() == 1 && match.attemptsRemaining() == 3 &&
                   currentScene().world.startX == -6.0 && parameters.curve == Curve::Straight,
                   "segunda fase carrega origem e parametros proprios");
        smokeStage = 21;
    } else if (smokeStage == 21) {
        smokeCheck(capture("build/smoke-phase2-wall.ppm"), "captura barreira e rota direta");
        shoot();
        smokeStage = 22;
    } else if (smokeStage == 22 && match.state() == MatchState::AttemptComplete) {
        smokeCheck(flight.result().outcome == Outcome::Opponent && match.attemptsRemaining() == 2,
                   "barreira bloqueia chute direto");
        clickSmokeRect(nextButton()); keyboard('2', 0, 0);
        editSmokeField(0, "8"); keyboard('\r', 0, 0);
        for (int i = 0; i < 51; ++i) special(GLUT_KEY_LEFT, 0, 0);
        smokeCheck(std::abs(parameters.aimDegrees + 11.5) < 1e-9 && inputValid,
                   "quadratica externa configurada pelos controles");
        smokeStage = 23;
    } else if (smokeStage == 23 && match.canShoot()) {
        camera = 1;
        smokeStage = 24;
    } else if (smokeStage == 24) {
        smokeCheck(capture("build/smoke-phase2-top.ppm"), "captura vista de cima da barreira");
        camera = 0;
        smokeStage = 25;
    } else if (smokeStage == 25) {
        smokeCheck(capture("build/smoke-phase2-curve.ppm"), "captura curva externa");
        shoot();
        smokeStage = 26;
    } else if (smokeStage == 26 && match.state() == MatchState::PhaseComplete) {
        smokeCheck(flight.result().outcome == Outcome::Goal && match.phaseIndex() == 1 &&
                   match.attemptsRemaining() == 1, "quadratica contorna barreira e faz gol");
        smokeCheck(capture("build/smoke-phase2-goal.ppm"), "captura gol da segunda fase");
        std::cout << "SMOKE_PHASE2_WALL=PASS\nSMOKE_PHASE2_QUADRATIC_GOAL=PASS\n";
        smokeStage = 30;
    } else if (smokeStage == 30 && canContinue()) {
        clickSmokeRect(resultButton());
        smokeCheck(match.phaseIndex() == 2 && match.phaseCount() == 5 && match.attemptsRemaining() == 3 &&
                   adjustableHeight() && currentScene().goalkeeper.jumpEnabled && parameters.curve == Curve::Straight,
                   "terceira fase carrega altura e salto");
        smokeStage = 31;
    } else if (smokeStage == 31) {
        smokeCheck(capture("build/smoke-corner-wall.ppm"), "captura arco baixo bloqueado");
        shoot();
        smokeStage = 32;
    } else if (smokeStage == 32 && match.state() == MatchState::AttemptComplete) {
        smokeCheck(flight.result().outcome == Outcome::Opponent && match.attemptsRemaining() == 2,
                   "arco baixo encontra barreira");
        clickSmokeRect(nextButton());
        double lastY = previewPoints.back().y;
        editSmokeField(2, "-"); shoot();
        smokeCheck(!inputValid && !flight.flying() && match.attemptsRemaining() == 2 &&
                   previewPoints.back().y == lastY, "A incompleto conserva previa e bloqueia chute");
        keyboard('\t', 0, 0);
        smokeCheck(focus == 3, "Tab percorre campos verticais com reta selecionada");
        keyboard('8', 0, 0); keyboard('\r', 0, 0);
        editSmokeField(2, "-6");
        smokeCheck(inputValid && parameters.heightA == -6 && parameters.heightB == 8,
                   "altura atualiza antes do Enter");
        keyboard('\r', 0, 0);
        clickSmokeRect(increment(2)); clickSmokeRect(decrement(2));
        smokeCheck(parameters.heightA == -6, "botoes de altura usam mesmo parametro");
        camera = 2;
        smokeStage = 33;
    } else if (smokeStage == 33) {
        smokeCheck(match.lastShot() && match.lastShot()->attempt == 1 &&
                   match.lastShot()->parameters.heightA == -4 && match.lastShot()->parameters.heightB == 4.8 &&
                   parameters.heightA == -6 && parameters.heightB == 8,
                   "rastro mantem parametros anteriores durante novo ajuste");
        smokeCheck(1.0 - previewPoints.back().z / currentScene().world.distance <= match.phase().preview.end + 1e-10 &&
                   previewEnd.outcome == Outcome::None, "previa parcial nao revela chegada ou marcador oculto");
        smokeCheck(capture("build/smoke-corner-side.ppm"), "captura arco acima do travessao e descida");
        keyboard('h', 0, 0);
        smokeCheck(!showTrail && match.lastShot()->attempt == 1 && match.attemptsRemaining() == 2,
                   "H oculta somente desenho, sem apagar registro ou consumir tentativa");
        smokeStage = 133;
    } else if (smokeStage == 133) {
        smokeCheck(capture("build/smoke-history-hidden.ppm"), "captura rastro oculto");
        clickSmokeRect(trailToggleButton());
        smokeCheck(showTrail && match.lastShot()->attempt == 1, "botao restaura rastro");
        camera = 1;
        smokeStage = 134;
    } else if (smokeStage == 134) {
        smokeCheck(capture("build/smoke-history-top.ppm"), "captura mesma previa limitada em XZ");
        clickSmokeRect(layout().history());
        smokeCheck(historyOpen, "historico abre sob consulta");
        smokeStage = 135;
    } else if (smokeStage == 135) {
        smokeCheck(capture("build/smoke-history-panel.ppm"), "captura ficha de historico");
        clickSmokeRect(layout().historyTrail());
        smokeCheck(!showTrail && match.lastShot() && match.lastShot()->attempt == 1,
                   "ficha oculta rastro sem apagar cobranca");
        clickSmokeRect(layout().historyTrail());
        keyboard(27, 0, 0);
        smokeCheck(!historyOpen && showTrail, "Esc fecha ficha sem sair do jogo");
        camera = 2;
        glutReshapeWindow(1050, 650);
        smokeStage = 34;
    } else if (smokeStage == 34 && match.canShoot()) {
        smokeCheck(width == 1050 && height == 650, "painel de quatro campos redimensionado");
        smokeCheck(capture("build/smoke-corner-resize.ppm"), "captura controles verticais reduzidos");
        camera = 0;
        shoot();
        smokeStage = 35;
    } else if (smokeStage == 35) {
        if (flight.flying()) {
            smokeCheck(!match.lastShot() && !flight.path().empty() &&
                       1.0 - flight.path().back().z / currentScene().world.distance <= flight.progress() + 1e-10,
                       "rastro em voo substitui anterior e acompanha somente bola percorrida");
        }
        if (!smokeJumpCaptured && flight.flying() && flight.goalkeeper().lift() > .25) {
            smokeJumpCaptured = true;
            smokeCheck(capture("build/smoke-corner-jump.ppm"), "captura salto observado");
        }
        if (match.state() == MatchState::AttemptComplete) {
            smokeCheck(flight.result().outcome == Outcome::Saved && flight.goalkeeper().jumped() &&
                       match.attemptsRemaining() == 1, "salto defende bola central alta");
            keyboard('r', 0, 0); keyboard('2', 0, 0);
            editSmokeField(0, "8"); keyboard('\r', 0, 0);
            for (int i = 0; i < 53; ++i) special(GLUT_KEY_LEFT, 0, 0);
            smokeCheck(parameters.heightA == -6 && parameters.heightB == 8 &&
                       std::abs(parameters.aimDegrees + 12.5) < 1e-9, "trocar funcao lateral preserva altura");
            glutReshapeWindow(1280, 820);
            smokeStage = 36;
        }
    } else if (smokeStage == 36 && match.canShoot()) {
        camera = 1;
        smokeStage = 37;
    } else if (smokeStage == 37) {
        smokeCheck(capture("build/smoke-corner-top.ppm"), "captura contorno XZ");
        camera = 0;
        smokeStage = 38;
    } else if (smokeStage == 38) {
        smokeCheck(match.lastShot() && match.lastShot()->attempt == 2 &&
                   match.lastShot()->result.outcome == Outcome::Saved, "defesa registrada antes da ultima tentativa");
        smokeCheck(capture("build/smoke-corner-curve.ppm"), "captura curva e altura ajustadas");
        shoot(); smokeStage = 39;
    } else if (smokeStage == 39 && match.state() == MatchState::PhaseComplete) {
        smokeCheck(flight.result().outcome == Outcome::Goal && match.attemptsRemaining() == 0 && smokeJumpCaptured,
                   "gol no angulo na terceira tentativa avanca para zigue-zague");
        smokeCheck(capture("build/smoke-corner-goal.ppm"), "captura gol no canto superior");
        std::cout << "SMOKE_HEIGHT_INPUT=PASS\nSMOKE_KEEPER_JUMP=PASS\nSMOKE_CORNER_GOAL=PASS\n";
        smokeStage = 40;
    } else if (smokeStage == 40 && canContinue()) {
        clickSmokeRect(resultButton());
        auto index = match.phaseIndex();
        smokeCheck(index >= 3 && index <= 4 && match.attemptsRemaining() == 3 &&
                   !currentScene().movingOpponents.empty() && !match.lastShot(),
                   "fase avancada carrega patrulhas e limpa historico anterior");
        keyboard('3', 0, 0);
        editSmokeField(0, "4"); keyboard('\r', 0, 0);
        editSmokeField(1, index == 3 ? "1.75" : "2.25"); keyboard('\r', 0, 0);
        for (int i = 0; i < 4; ++i) special(index == 3 ? GLUT_KEY_RIGHT : GLUT_KEY_LEFT, 0, 0);
        smokeCheck(inputValid, "parametros avancados configurados pelos controles");
        camera = 1;
        smokeStage = 41;
    } else if (smokeStage == 41) {
        smokeCheck(1 - previewPoints.back().z / currentScene().world.distance <= match.phase().preview.end + 1e-10,
                   "limite visual diminui nas fases finais");
        if (match.phaseIndex() == 4)
            smokeCheck(currentScene().opponents.size() == 24, "quinta carrega adversarios dispersos");
        smokeCheck(capture("build/smoke-phase" + std::to_string(match.phaseIndex() + 1) + "-top.ppm"),
                   "captura corredores e patrulhas XZ");
        camera = 0;
        smokeStage = 42;
    } else if (smokeStage == 42) {
        const double cycle = std::fmod(flight.sceneTime(), 4.0);
        if (cycle >= 1.0 - 1e-9 && cycle < 1.025 && match.canShoot()) {
            smokeCheck(capture("build/smoke-phase" + std::to_string(match.phaseIndex() + 1) + "-curve.ppm"),
                       "captura momento de cobranca avancada");
            keyboard(' ', 0, 0);
            smokeCheck(match.attemptsUsed() == 1, "esperar ciclo nao consome tentativa");
            smokeStage = 43;
        }
    } else if (smokeStage == 43 && endScreen()) {
        auto index = match.phaseIndex();
        smokeCheck(flight.result().outcome == Outcome::Goal &&
                   match.state() == (index == 4 ? MatchState::Victory : MatchState::PhaseComplete),
                   "gol avancado e vitoria somente na quinta");
        smokeCheck(capture("build/smoke-phase" + std::to_string(index + 1) + "-goal.ppm"), "captura gol avancado");
        std::cout << "SMOKE_PHASE" << index + 1 << "_TIMED_GOAL=PASS\n";
        if (index == 4) std::cout << "SMOKE_PHASE5_IRREGULAR=PASS\n";
        smokeStage = index == 4 ? 1 : 40;
    } else if (smokeStage == 1 && canContinue()) {
        clickSmokeRect(resultButton());
        smokeCheck(match.canEdit() && match.attemptsRemaining() == 3, "reiniciar vitoria");
        editSmokeField(0, "-");
        shoot();
        smokeCheck(!inputValid && !flight.flying() && match.attemptsRemaining() == 3,
                   "entrada invalida nao consome tentativa");
        smokeStage = 2;
    } else if (smokeStage == 2) {
        smokeCheck(capture("build/smoke-invalid.ppm"), "captura entrada invalida");
        keyboard('2', 0, 0);
        smokeCheck(inputValid && std::abs(parameters.first + 2) < 1e-9, "atualizacao sem Enter");
        keyboard('\r', 0, 0); keyboard('2', 0, 0);
        smokeCheck(parameters.curve == Curve::Quadratic, "seletor quadratica");
        keyboard('1', 0, 0);
        glutReshapeWindow(1050, 650);
        smokeStage = 3;
    } else if (smokeStage == 3 && match.canShoot()) {
        smokeCheck(width == 1050 && height == 650, "redimensionamento");
        smokeCheck(capture("build/smoke-resize.ppm"), "captura redimensionamento");
        keyboard(' ', 0, 0);
        smokeCheck(match.attemptsRemaining() == 2, "primeiro chute da nova campanha");
        smokeStage = 4;
    } else if (smokeStage == 4 && match.state() == MatchState::AttemptComplete) {
        smokeCheck(flight.result().outcome == Outcome::Opponent && match.attemptsRemaining() == 2,
                   "bloqueio consome uma tentativa");
        smokeCheck(capture("build/smoke-blocked.ppm"), "captura bloqueio");
        keyboard('3', 0, 0); keyboard(' ', 0, 0);
        smokeCheck(parameters.curve == Curve::Straight && match.attemptsRemaining() == 2,
                   "resultado requer continuar antes de editar");
        clickSmokeRect(nextButton()); keyboard('3', 0, 0);
        editSmokeField(1, "1.5"); keyboard('\r', 0, 0);
        if (!flight.goalkeeper().ready()) {
            shoot();
            smokeCheck(!flight.flying() && match.attemptsRemaining() == 2, "retorno bloqueia chute sem consumir");
        }
        smokeStage = 5;
    } else if (smokeStage == 5 && match.canShoot()) {
        keyboard(' ', 0, 0);
        smokeCheck(match.attemptsRemaining() == 1, "segundo chute consome tentativa");
        smokeStage = 6;
    } else if (smokeStage == 6) {
        if (!smokeKeeperCaptured && flight.flying() && flight.progress() > .90 &&
            flight.goalkeeper().state() == KeeperState::Defending) {
            debugBoxes = true;
            smokeKeeperCaptured = true;
        } else if (debugBoxes && flight.flying()) {
            smokeCheck(capture("build/smoke-keeper-tracking.ppm"), "captura IA");
            debugBoxes = false;
        }
        if (match.state() == MatchState::AttemptComplete) {
            smokeCheck(flight.result().outcome == Outcome::Saved && match.attemptsRemaining() == 1,
                       "defesa deixa uma tentativa");
            smokeCheck(capture("build/smoke-keeper-save.ppm"), "captura defesa");
            keyboard('r', 0, 0); keyboard('1', 0, 0);
            smokeStage = 7;
        }
    } else if (smokeStage == 7 && match.canShoot()) {
        keyboard(' ', 0, 0);
        smokeCheck(match.attemptsRemaining() == 0, "ultima tentativa em andamento");
        smokeStage = 8;
    } else if (smokeStage == 8 && match.state() == MatchState::Defeat) {
        smokeCheck(capture("build/smoke-phase-defeat.ppm"), "captura derrota");
        keyboard('3', 0, 0); keyboard(' ', 0, 0);
        smokeCheck(parameters.curve == Curve::Straight && !flight.flying() && match.attemptsUsed() == 3,
                   "nao existe quarta tentativa");
        if (!flight.goalkeeper().ready()) {
            keyboard('r', 0, 0);
            smokeCheck(match.state() == MatchState::Defeat, "reinicio aguarda retorno");
        }
        std::cout << "SMOKE_PHASE_DEFEAT=PASS\nSMOKE_NO_FOURTH_SHOT=PASS\n";
        smokeStage = 9;
    } else if (smokeStage == 9 && match.canContinue()) {
        keyboard('r', 0, 0);
        smokeCheck(match.state() == MatchState::Preparing && match.phaseIndex() == 0 &&
                   match.attemptsRemaining() == 3 && parameters.curve == Curve::Sine && inputValid,
                   "reinicio restaura fase, tentativas e parametros iniciais");
        smokeStage = 10;
    } else if (smokeStage == 10) {
        smokeCheck(!match.lastShot() && flight.path().empty(), "reinicio limpa historico");
        smokeCheck(capture("build/smoke-phase-restart.ppm"), "captura reinicio");
        smokeCheck(smokeKeeperCaptured, "goleiro defendeu durante teste");
        smokeCheck(smokeBannerCount == 5 && !goalBanner.active(), "cinco gols celebrados uma vez; reinicio limpa faixa");
        std::cout << "SMOKE_GOAL_CELEBRATION=" << (smokeExit == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_SPORTS_PANEL=" << (smokeExit == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_CAMPAIGN_RESTART=" << (smokeExit == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_INPUT_AND_RESIZE=" << (smokeExit == 0 ? "PASS" : "FAIL") << '\n';
        std::cout << "SMOKE_PREVIEW_AND_HISTORY=" << (smokeExit == 0 ? "PASS" : "FAIL") << '\n';
        glutLeaveMainLoop();
    }
    if (++smokeFrame > 4000) {
        std::cerr << "SMOKE_TIMEOUT_STAGE=" << smokeStage << '\n';
        smokeExit = 1;
        glutLeaveMainLoop();
    }
}

void display() {
    glClearColor(0.063f, 0.106f, 0.125f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawWorld(); drawInterface();
    if (smoke) smokeStep();
    glutSwapBuffers();
}

void reshape(int w, int h) {
    width = std::max(w, 1); height = std::max(h, 1);
    uiScale = layout().scale;
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) {
        if (historyOpen) historyOpen = false;
        else if (focus >= 0) focus = -1;
        else glutLeaveMainLoop();
        glutPostRedisplay(); return;
    }
    if (focus >= 0 && match.canEdit()) {
        if (key == '\t' || key == '\r') {
            focus = key == '\r' ? -1 : nextField(focus);
            selectAll = true;
        } else if (key == 8 || key == 127) {
            if (selectAll) input[focus].clear();
            else if (!input[focus].empty()) input[focus].pop_back();
            selectAll = false; validateInput();
        } else if ((key >= '0' && key <= '9') || key == '.' || key == ',' || key == '-' || key == '+') {
            if (selectAll) input[focus].clear();
            selectAll = false;
            if (input[focus].size() < 16) input[focus].push_back(static_cast<char>(key));
            validateInput();
        }
        glutPostRedisplay(); return;
    }
    if (key == '1') chooseFunction(Curve::Straight);
    if (key == '2') chooseFunction(Curve::Quadratic);
    if (key == '3') chooseFunction(Curve::Sine);
    if (key == ' ') shoot();
    if (key == 'r' || key == 'R') nextAction();
    if (key == 'v' || key == 'V') camera = (camera + 1) % 3;
    if (key == 'd' || key == 'D') debugBoxes = !debugBoxes;
    if (key == 'h' || key == 'H') showTrail = !showTrail;
    if ((key == 't' || key == 'T') && match.canEdit() && adjustableHeight()) {
        heightTab = !heightTab; controlsCollapsed = false; focus = -1;
    }
    if (key == '\t' && match.canEdit()) { controlsCollapsed = false; focus = nextField(-1); selectAll = true; }
    glutPostRedisplay();
}

void special(int key, int, int) {
    if (focus >= 0) {
        if (key == GLUT_KEY_UP) changeParameter(focus, 1);
        if (key == GLUT_KEY_DOWN) changeParameter(focus, -1);
        glutPostRedisplay(); return;
    }
    if (key == GLUT_KEY_LEFT) changeAim(-0.5);
    if (key == GLUT_KEY_RIGHT) changeAim(0.5);
    glutPostRedisplay();
}

void dragParameter(int index, double x) {
    if (!match.canEdit() || !fieldEnabled(index)) return;
    auto r = slider(index);
    double limit = parameters.curve == Curve::Sine ? 5 : 8;
    const std::array<double, 5> low{-limit, .25, -12, 1, -20}, high{limit, 2.5, -1, 12, 20};
    double step = index == 4 ? .5 : .25;
    double value = low[index] + std::clamp((x - r.x) / r.w, 0.0, 1.0) * (high[index] - low[index]);
    value = std::clamp(low[index] + std::round((value - low[index]) / step) * step, low[index], high[index]);
    input[index] = number(value); validateInput();
}

void motion(int px, int) {
    if (dragging >= 0) { dragParameter(dragging, px / uiScale); glutPostRedisplay(); }
}

void mouse(int buttonId, int state, int px, int py) {
    if (buttonId != GLUT_LEFT_BUTTON) return;
    if (state == GLUT_UP) { dragging = -1; return; }
    double x = px / uiScale, y = py / uiScale;
    const auto hud = layout();
    if (historyOpen && hud.historyCard().contains(x, y)) {
        if (hud.historyTrail().contains(x, y)) showTrail = !showTrail;
        glutPostRedisplay(); return;
    }
    if (hud.history().contains(x, y) && (flight.flying() || match.lastShot())) {
        historyOpen = !historyOpen; focus = -1;
    } else if (trailToggleButton().contains(x, y)) { showTrail = !showTrail; focus = -1; }
    else if (cameraButton().contains(x, y)) { camera = (camera + 1) % 3; focus = -1; }
    else if (endScreen() && !goalBanner.active() && resultButton().contains(x, y)) nextAction();
    else if (shootButton().contains(x, y)) {
        focus = -1; if (match.canEdit()) shoot(); else nextAction();
    } else if (match.canEdit()) {
        if (hud.collapse().contains(x, y)) { controlsCollapsed = !controlsCollapsed; focus = -1; }
        else if (!dockCollapsed()) {
            bool selected = false;
            if (hud.tab(0).contains(x, y)) { heightTab = false; focus = -1; selected = true; }
            else if (hud.tab(1).contains(x, y) && adjustableHeight()) { heightTab = true; focus = -1; selected = true; }
            else {
                if (!heightTab) for (int i = 0; i < 3; ++i)
                    if (functionButton(i).contains(x, y)) { chooseFunction(static_cast<Curve>(i)); selected = true; }
                for (int i : visibleFields()) {
                    if (increment(i).contains(x, y)) { changeParameter(i, 1); selected = true; }
                    else if (decrement(i).contains(x, y)) { changeParameter(i, -1); selected = true; }
                    else if (field(i).contains(x, y)) { focus = i; selectAll = true; selected = true; }
                    else if (slider(i).contains(x, y)) { dragging = i; focus = -1; dragParameter(i, x); selected = true; }
                }
            }
            if (!selected) focus = -1;
        }
    }
    glutPostRedisplay();
}

void timer(int) {
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - previousTime).count();
    previousTime = now;
    // Pausas longas nao fazem a bola saltar: descarta-se tempo acima de 50 ms.
    double step = smoke ? 1.0 / 60.0 : std::min(elapsed, 0.05);
    auto before = match.state();
    match.advance(step);
    goalBanner.update(smoke ? step : elapsed, before, match);
    // A verificacao tambem pode usar uma janela oculta, sem depender de eventos
    // de exposicao do Windows para renderizar/ler o framebuffer real.
    if (smoke) display(); else glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}
} // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--smoke-test") smoke = true;
    int glutArgc = 1;
    glutInit(&glutArgc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(width, height);
    glutCreateWindow("Kick Function");
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);
    GLfloat ambient[]{0.28f, 0.30f, 0.32f, 1};
    GLfloat diffuse[]{0.85f, 0.86f, 0.78f, 1};
    GLfloat specular[]{0.25f, 0.25f, 0.25f, 1};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 24);
    std::cout << "GL_VENDOR=" << glGetString(GL_VENDOR) << '\n'
              << "GL_RENDERER=" << glGetString(GL_RENDERER) << '\n'
              << "GL_VERSION=" << glGetString(GL_VERSION) << std::endl;
    setupTexture(); ui::setupFont(); refreshPreview();
    glutDisplayFunc(smoke ? +[] {} : display); glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard); glutSpecialFunc(special); glutMouseFunc(mouse); glutMotionFunc(motion);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return smokeExit;
}
