#define NOMINMAX
#include <GL/freeglut.h>
#include <GL/glu.h>

#include "match.hpp"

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
Match match;
ShotParameters parameters = match.phase().initialParameters;
const Flight& flight = match.flight();
const Scene& currentScene() { return match.phase().scene; }
bool adjustableHeight() { return currentScene().world.adjustableHeight; }
std::array<std::string, 4> input{"2.8", "0.75", "-4", "4.8"};
bool inputValid = true, selectAll = false, debugBoxes = false;
bool showTrail = true;
int focus = -1, camera = 0, width = 1280, height = 820, sceneWidth = 940;
double uiScale = 1.0;
GLuint grass = 0;
Event previewEnd;
std::vector<Vec3> previewPoints;
bool smoke = false;
int smokeFrame = 0, smokeExit = 0;
int smokeStage = 0;
bool smokeKeeperCaptured = false;
bool smokeJumpCaptured = false;
auto previousTime = std::chrono::steady_clock::now();
void keyboard(unsigned char key, int, int);
void mouse(int buttonId, int state, int px, int py);
void special(int key, int, int);

struct Rect {
    double x, y, w, h;
    bool contains(double px, double py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

std::string number(double value, int precision = 2) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

double panelX() { return sceneWidth / uiScale; }
Rect functionButton(int i) { return {panelX() + 18.0 + i * 102.0, 110, 96, 36}; }
Rect field(int i) {
    const std::array<double, 4> compactY{208, 284, 471, 533};
    return {panelX() + 18, adjustableHeight() ? compactY[i] : 222.0 + i * 84,
            162, adjustableHeight() ? 34.0 : 38.0};
}
Rect decrement(int i) { auto r = field(i); return {panelX() + 190, r.y, 50, r.h}; }
Rect increment(int i) { auto r = field(i); return {panelX() + 250, r.y, 50, r.h}; }
Rect aimLeft() { return {panelX() + 18, adjustableHeight() ? 364.0 : 410.0, 52, 38}; }
Rect aimRight() { auto r = aimLeft(); r.x = panelX() + 248; return r; }
Rect shootButton() { return {panelX() + 18, adjustableHeight() ? 602.0 : 554.0, 300, 42}; }
Rect nextButton() { return {panelX() + 18, adjustableHeight() ? 651.0 : 612.0, 300, 34}; }
Rect cameraButton() { return {panelX() + 18, adjustableHeight() ? 762.0 : 742.0, 300, 34}; }
Rect trailToggleButton() { return {panelX() - 310, 48, 286, 24}; }

bool fieldEnabled(int i) {
    if (i >= 2) return adjustableHeight();
    return parameters.curve != Curve::Straight && (i == 0 || parameters.curve == Curve::Sine);
}

int nextField(int current) {
    for (int step = 1; step <= 4; ++step) {
        int next = (current + step) % 4;
        if (fieldEnabled(next)) return next;
    }
    return -1;
}

void refreshPreview() {
    previewPoints = preview(parameters, currentScene(), previewEnd, match.phase().preview.end);
}

void validateInput() {
    ShotParameters candidate = parameters;
    auto first = parseNumber(input[0]), frequency = parseNumber(input[1]);
    if (fieldEnabled(0)) {
        if (!first) { inputValid = false; return; }
        candidate.first = *first;
    }
    if (fieldEnabled(1)) {
        if (!frequency) { inputValid = false; return; }
        candidate.frequency = *frequency;
    }
    if (adjustableHeight()) {
        auto a = parseNumber(input[2]), b = parseNumber(input[3]);
        if (!a || !b) { inputValid = false; return; }
        candidate.heightA = *a;
        candidate.heightB = *b;
    }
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
    focus = -1;
    validateInput();
}

void changeParameter(int i, double direction) {
    if (!match.canEdit() || !fieldEnabled(i)) return;
    auto parsed = parseNumber(input[i]);
    const std::array<double, 4> values{parameters.first, parameters.frequency, parameters.heightA, parameters.heightB};
    double current = parsed.value_or(values[i]);
    double limit = parameters.curve == Curve::Sine ? 5.0 : 8.0;
    double low = i == 0 ? -limit : i == 1 ? 0.25 : i == 2 ? -12 : 1;
    double high = i == 0 ? limit : i == 1 ? 2.5 : i == 2 ? -1 : 12;
    double next = std::clamp(current + direction * 0.25, low, high);
    input[i] = number(next);
    validateInput();
}

void changeAim(double delta) {
    if (!match.canEdit()) return;
    parameters.aimDegrees = std::clamp(parameters.aimDegrees + delta, -20.0, 20.0);
    validateInput();
}

void shoot() {
    if (!inputValid || !match.canShoot()) return;
    focus = -1;
    if (match.launch(parameters)) previousTime = std::chrono::steady_clock::now();
}

void nextAction() {
    if (match.state() == MatchState::AttemptComplete) {
        if (match.nextAttempt()) { focus = -1; validateInput(); }
        return;
    }
    bool changed = match.state() == MatchState::PhaseComplete ? match.nextPhase() : match.restartCampaign();
    if (changed) {
        parameters = match.phase().initialParameters;
        input = {number(parameters.first), number(parameters.frequency), number(parameters.heightA), number(parameters.heightB)};
        focus = -1;
        validateInput();
    }
}

bool endScreen() {
    return match.state() == MatchState::Victory || match.state() == MatchState::Defeat ||
           match.state() == MatchState::PhaseComplete;
}

const char* nextActionLabel() {
    if (match.state() == MatchState::Defeat) return "Reiniciar campanha [R]";
    if (match.state() == MatchState::Victory) return "Jogar novamente [R]";
    if (match.state() == MatchState::PhaseComplete) return "Proxima fase [R]";
    return "Proxima tentativa [R]";
}

Rect resultCard() {
    double cardWidth = std::min(490.0, panelX() - 36.0);
    return {(panelX() - cardWidth) / 2, height / uiScale / 2 - 108, cardWidth, 216};
}

Rect resultButton() {
    auto card = resultCard();
    return {card.x + 24, card.y + 153, card.w - 48, 39};
}

void color(float r, float g, float b) { glColor3f(r, g, b); }

void rectangle(Rect r, float red, float green, float blue) {
    color(red, green, blue);
    glBegin(GL_QUADS);
    glVertex2d(r.x, r.y); glVertex2d(r.x + r.w, r.y);
    glVertex2d(r.x + r.w, r.y + r.h); glVertex2d(r.x, r.y + r.h);
    glEnd();
}

void text(double x, double y, const std::string& message, double size = 14) {
    glPushMatrix();
    glTranslated(x, y, 0);
    glScaled(size / 100.0, -size / 100.0, 1);
    glLineWidth(1.25f);
    for (unsigned char c : message) glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    glPopMatrix();
}

void button(Rect r, const std::string& label, bool active = false, bool enabled = true) {
    rectangle(r, active ? 0.12f : 0.12f, active ? 0.48f : 0.20f, active ? 0.43f : 0.25f);
    color(enabled ? 0.95f : 0.45f, enabled ? 0.97f : 0.51f, enabled ? 0.96f : 0.54f);
    text(r.x + 12, r.y + r.h / 2 + 5, label);
}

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

const char* shortOutcome(Outcome outcome) {
    switch (outcome) {
    case Outcome::Goal: return "Gol";
    case Outcome::Opponent: return "Bloqueio";
    case Outcome::Frame: return "Trave";
    case Outcome::Ground: return "Chao";
    case Outcome::Wide: return "Fora";
    case Outcome::Saved: return "Defesa";
    default: return "Em voo";
    }
}

void drawTrailLegend() {
    const bool live = flight.flying();
    const auto& last = match.lastShot();
    const bool recorded = live || last.has_value();
    const double left = panelX() - 322;
    double cardHeight = !recorded ? 91 : adjustableHeight() ? 150 : 132;
    rectangle({left, 18, 310, cardHeight}, .055f, .10f, .14f);
    color(.98f, .80f, .25f);
    text(left + 12, 39, match.phase().preview.fadeStart < match.phase().preview.end ?
         "Amarelo: previa parcial" : "Amarelo: previa completa", 12);
    auto r = trailToggleButton(); rectangle(r, .10f, .17f, .23f);
    color(.24f, .68f, 1.0f);
    text(r.x + 8, r.y + 17, showTrail ? "Azul: rastro visivel [H]" : "Azul: rastro oculto [H]", 12);
    color(.72f, .81f, .85f);
    if (!recorded) { text(left + 12, 94, "Sem cobranca registrada nesta fase", 11); return; }
    const auto& p = live ? flight.parameters() : last->parameters;
    int attempt = live ? match.attemptsUsed() : last->attempt;
    double time = live ? flight.launchTime() : last->launchTime;
    std::string title = live ? "Atual #" : "Ultima #";
    text(left + 12, 94, title + std::to_string(attempt) + ": " +
         shortOutcome(live ? Outcome::None : last->result.outcome), 12);
    std::string curve = p.curve == Curve::Straight ? "Reta" : p.curve == Curve::Quadratic ?
        "Quadratica a=" + number(p.first) : "Seno amp=" + number(p.first) + " f=" + number(p.frequency);
    text(left + 12, 115, curve, 11);
    std::string aim = "Mira=" + number(p.aimDegrees, 1) + " graus";
    if (!currentScene().movingOpponents.empty()) aim += " | ciclo=" + number(std::fmod(time, 4.0)) + "s";
    text(left + 12, 136, aim, 11);
    if (adjustableHeight()) text(left + 12, 157, "A=" + number(p.heightA) + " B=" + number(p.heightB), 11);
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
    glViewport(0, 0, sceneWidth, height);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    double aspect = static_cast<double>(sceneWidth) / height;
    if (camera == 0) gluPerspective(47, aspect, 0.1, 120);
    else {
        double halfHeight = camera == 1 ? 17.5 : 16.5;
        glOrtho(-halfHeight * aspect, halfHeight * aspect, -halfHeight, halfHeight, 0.1, 120);
    }
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    if (camera == 0) gluLookAt(currentScene().world.startX * 0.65, 16, 40,
                              currentScene().world.startX * 0.18, 0.8, 11, 0, 1, 0);
    else if (camera == 1) gluLookAt(0, 45, 12, 0, 0, 12, 0, 0, -1);
    else gluLookAt(42, 1, 12, 0, 1, 12, 0, 1, 0);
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
    const double x = panelX() + 18;
    rectangle({panelX(), 0, 340, height / uiScale}, 0.055f, 0.10f, 0.14f);
    color(0.94f, 0.97f, 0.92f); text(x, 36, "KICK FUNCTION", 22);
    color(0.48f, 0.73f, 0.69f); text(x, 62, "Fase " + std::to_string(match.phaseIndex() + 1) + ": " + match.phase().title, 12);
    color(0.97f, 0.84f, 0.43f);
    text(x, 82, "Tentativas restantes: " + std::to_string(match.attemptsRemaining()) + " / " + std::to_string(match.phase().attempts), 12);
    color(0.78f, 0.85f, 0.85f);
    text(x, 101, "Objetivo: 1 gol em ate " + std::to_string(match.phase().attempts) + " tentativas", 11);
    button(functionButton(0), "Reta [1]", parameters.curve == Curve::Straight, match.canEdit());
    button(functionButton(1), "Quad. [2]", parameters.curve == Curve::Quadratic, match.canEdit());
    button(functionButton(2), "Seno [3]", parameters.curve == Curve::Sine, match.canEdit());
    color(0.95f, 0.80f, 0.40f);
    std::string expression = parameters.curve == Curve::Straight ? "L(u) = 0" :
        parameters.curve == Curve::Quadratic ? "L(u) = a * u^2" : "L(u) = amp * sen(2*pi*f*u)";
    text(x, 175, expression, 14);
    bool editingAllowed = match.canEdit();
    for (int i = 0; i < (adjustableHeight() ? 4 : 2); ++i) {
        bool enabled = fieldEnabled(i) && editingAllowed;
        color(enabled ? 0.83f : 0.41f, enabled ? 0.89f : 0.47f, enabled ? 0.90f : 0.51f);
        std::string label = i == 0 ? (parameters.curve == Curve::Quadratic ? "Coeficiente a lateral" : "Amplitude (metros)") :
                            i == 1 ? "Frequencia (ciclos)" :
                            i == 2 ? "A vertical: -12 a -1" : "B vertical: 1 a 12";
        Rect r = field(i);
        text(x, r.y - 11, label, 13);
        rectangle(r, focus == i ? 0.17f : 0.09f, focus == i ? 0.34f : 0.16f, 0.23f);
        color(enabled ? 0.96f : 0.40f, enabled ? 0.96f : 0.47f, enabled ? 0.91f : 0.50f);
        text(r.x + 10, r.y + 26, fieldEnabled(i) ? input[i] : "--", 18);
        button(decrement(i), "-", false, enabled);
        button(increment(i), "+", false, enabled);
        color(0.47f, 0.62f, 0.66f);
        std::string range = i == 0 ? (parameters.curve == Curve::Quadratic ? "Faixa: -8 a 8" : "Faixa: -5 a 5")
                                   : "Faixa: 0.25 a 2.5";
        if (i < 2) text(x, r.y + r.h + 16, range, 11);
    }
    color(0.83f, 0.89f, 0.90f); text(x, aimLeft().y - 15, "2. Ajuste a mira horizontal");
    button(aimLeft(), "<", false, editingAllowed);
    color(0.94f, 0.96f, 0.91f); text(x + 75, aimLeft().y + 26, number(parameters.aimDegrees, 1) + " graus", 16);
    button(aimRight(), ">", false, editingAllowed);
    color(0.51f, 0.70f, 0.71f);
    text(x, adjustableHeight() ? 422 : 473,
         adjustableHeight() ? "3. Ajuste a altura | sem potencia" : "Altura automatica | sem potencia", 12);
    text(x, adjustableHeight() ? 444 : 498,
         adjustableHeight() ? "Y(u) = A*u^2 + B*u + r" : "H(u) = 4 * u * (1.2 - u)", 13);
    text(x, adjustableHeight() ? 587 : 524, "C fixo: raio da bola = 0.14 m", 12);
    const char* action = flight.flying() ? "BOLA EM MOVIMENTO" :
        !match.canEdit() ? "COBRANCA ENCERRADA" :
        !flight.goalkeeper().ready() ? "GOLEIRO VOLTANDO..." : "COBRAR [Espaco]";
    button(shootButton(), action, true, inputValid && match.canShoot());
    button(nextButton(), nextActionLabel(), false, match.canContinue());
    color(inputValid ? 0.81f : 1.0f, inputValid ? 0.89f : 0.56f, inputValid ? 0.86f : 0.36f);
    if (!inputValid) {
        text(x, adjustableHeight() ? 704 : 680, "Entrada incompleta ou fora da faixa", 12);
        text(x, adjustableHeight() ? 726 : 703, "Ultima previa valida; chute bloqueado", 11);
    } else {
        text(x, adjustableHeight() ? 704 : 680, flight.flying() ? "Percorrendo a funcao..." :
             match.canEdit() ? match.phase().hint : outcomeText(flight.result().outcome), 13);
        text(x, adjustableHeight() ? 726 : 703, std::string("Goleiro: ") +
             (flight.goalkeeper().airborne() ? "saltando" : keeperStateText(flight.goalkeeper().state())), 12);
    }
    color(0.48f, 0.65f, 0.68f);
    text(x, adjustableHeight() ? 747 : 724, currentScene().movingOpponents.empty() ? "Previa sem antecipar a defesa" :
         "Previa nao antecipa jogadores moveis", 11);
    const char* view = camera == 0 ? "Perspectiva 3D" : camera == 1 ? "De cima - plano XZ" : "De lado - plano YZ";
    const char* viewButton = camera == 0 ? "Vista: 3D [V]" : camera == 1 ? "Vista: cima XZ [V]" : "Vista: lado YZ [V]";
    button(cameraButton(), viewButton);
    color(0.48f, 0.65f, 0.68f); text(x, 806, "Tab: campos | H: rastro | Esc: sair", 11);
    rectangle({18, 18, 345, 65}, 0.055f, 0.10f, 0.14f);
    color(0.97f, 0.84f, 0.43f); text(32, 43, view, 17);
    color(0.73f, 0.85f, 0.82f); text(32, 67, "X: lados   Y: altura   Z: avanco", 12);
    if (!currentScene().movingOpponents.empty()) {
        double labelY = height / uiScale - 68;
        rectangle({18, labelY, 345, 54}, 0.055f, 0.10f, 0.14f);
        color(0.98f, 0.73f, 0.40f);
        text(32, labelY + 23, "Laranja: adversarios em patrulha", 13);
        text(32, labelY + 43, "Ciclo: " + number(std::fmod(flight.sceneTime(), 4.0), 1) + " / 4 s", 12);
    }
    if (debugBoxes && currentScene().goalkeeper.enabled) {
        rectangle({18, 95, 345, 112}, 0.055f, 0.10f, 0.14f);
        color(0.4f, 0.94f, 0.88f);
        text(32, 118, std::string("IA: ") + keeperStateText(flight.goalkeeper().state()), 15);
        text(32, 143, "X=" + number(flight.goalkeeper().x()) + "  alvo=" + number(flight.goalkeeper().target()), 12);
        text(32, 166, "Vx=" + number(flight.goalkeeper().velocity()) +
             " | Salto=" + number(flight.goalkeeper().lift()) + " m", 12);
        text(32, 190, "Reacao: " + number(currentScene().goalkeeper.reactionTime) +
             "s | Percepcao: " + number(currentScene().goalkeeper.perceptionDistance, 0) + "m", 12);
    }
    drawTrailLegend();
    if (endScreen()) {
        Rect card = resultCard();
        rectangle(card, 0.055f, 0.10f, 0.14f);
        bool lost = match.state() == MatchState::Defeat;
        color(lost ? 1.0f : 0.45f, lost ? 0.58f : 0.95f, lost ? 0.38f : 0.75f);
        const char* title = lost ? "FIM DAS TENTATIVAS" :
            (match.phaseCount() > 1 && match.state() == MatchState::Victory) ? "CAMPANHA CONCLUIDA!" : "FASE CONCLUIDA!";
        text(card.x + 24, card.y + 41, title, 22);
        color(0.88f, 0.94f, 0.91f);
        std::string description = lost ? "Voce usou as " + std::to_string(match.phase().attempts) + " tentativas." :
            "Gol na tentativa " + std::to_string(match.attemptsUsed()) + " de " + std::to_string(match.phase().attempts) + ".";
        text(card.x + 24, card.y + 77, description, 15);
        text(card.x + 24, card.y + 107,
             match.state() == MatchState::PhaseComplete ? "Um gol permite avancar para a proxima fase." : "Jogar novamente comeca pela primeira fase.", 12);
        text(card.x + 24, card.y + 132,
             match.canContinue() ? "Pressione R ou use o botao abaixo." : "Aguarde o goleiro retornar ao centro.", 12);
        button(resultButton(), nextActionLabel(), true, match.canContinue());
    }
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
          static_cast<int>((inputBox.x + 20) * uiScale),
          static_cast<int>((inputBox.y + 20) * uiScale));
}

void editSmokeField(int index, const std::string& value) {
    clickSmokeRect(field(index));
    for (unsigned char c : value) keyboard(c, 0, 0);
}

void smokeStep() {
    smokeCheck(glGetError() == GL_NO_ERROR, "erro OpenGL");
    if (smokeFrame < 3) {
        const std::array<std::string, 3> names{"3d", "xz", "yz"};
        smokeCheck(capture("build/smoke-" + names[smokeFrame] + ".ppm"), "captura inicial");
        camera = (smokeFrame + 1) % 3;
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
    } else if (smokeStage == 20 && match.canContinue()) {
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
    } else if (smokeStage == 30 && match.canContinue()) {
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
    } else if (smokeStage == 40 && match.canContinue()) {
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
    } else if (smokeStage == 1 && match.canContinue()) {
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
    glClearColor(0.075f, 0.15f, 0.19f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawWorld(); drawInterface();
    if (smoke) smokeStep();
    glutSwapBuffers();
}

void reshape(int w, int h) {
    width = std::max(w, 1); height = std::max(h, 1);
    uiScale = std::max(0.1, std::min(height / 820.0, width / 1050.0));
    sceneWidth = std::max(1, width - static_cast<int>(std::lround(340 * uiScale)));
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) { glutLeaveMainLoop(); return; }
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
    if (key == '\t' && match.canEdit()) { focus = nextField(-1); selectAll = true; }
    glutPostRedisplay();
}

void special(int key, int, int) {
    if (focus >= 0) return;
    if (key == GLUT_KEY_LEFT) changeAim(-0.5);
    if (key == GLUT_KEY_RIGHT) changeAim(0.5);
    glutPostRedisplay();
}

void mouse(int buttonId, int state, int px, int py) {
    if (buttonId != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    double x = px / uiScale, y = py / uiScale;
    if (trailToggleButton().contains(x, y)) { showTrail = !showTrail; focus = -1; }
    else if (cameraButton().contains(x, y)) { camera = (camera + 1) % 3; focus = -1; }
    else if (endScreen() && resultButton().contains(x, y)) nextAction();
    else if (!flight.flying()) {
        bool selected = false;
        for (int i = 0; i < (adjustableHeight() ? 4 : 2); ++i) {
            if (match.canEdit() && fieldEnabled(i) && field(i).contains(x, y)) {
                focus = i; selectAll = true; selected = true;
            }
            if (decrement(i).contains(x, y)) changeParameter(i, -1);
            if (increment(i).contains(x, y)) changeParameter(i, 1);
        }
        if (!selected) focus = -1;
        for (int i = 0; i < 3; ++i)
            if (functionButton(i).contains(x, y)) chooseFunction(static_cast<Curve>(i));
        if (aimLeft().contains(x, y)) changeAim(-0.5);
        if (aimRight().contains(x, y)) changeAim(0.5);
        if (shootButton().contains(x, y)) shoot();
        if (nextButton().contains(x, y)) nextAction();
    }
    glutPostRedisplay();
}

void timer(int) {
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - previousTime).count();
    previousTime = now;
    // Pausas longas nao fazem a bola saltar: descarta-se tempo acima de 50 ms.
    match.advance(smoke ? 1.0 / 60.0 : std::min(elapsed, 0.05));
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}
} // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--smoke-test") smoke = true;
    int glutArgc = 1;
    glutInit(&glutArgc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(width, height);
    glutCreateWindow("Kick Function - mecanica de trajetorias");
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
    setupTexture(); refreshPreview();
    glutDisplayFunc(display); glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard); glutSpecialFunc(special); glutMouseFunc(mouse);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return smokeExit;
}
