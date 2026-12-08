#include "game_models.hpp"

#include "obj_model.hpp"

#include <cmath>
#include <iostream>
#include <string>

namespace falta::models {

namespace {

constexpr double kickContactFrame = 13; // quadro da animacao em que o pe toca a bola
const double pi = std::acos(-1.0);

struct Assets {
    bool loaded = false;
    Animation shooterIdle, shooterKick;
    Animation opponentIdle, patrolRun;
    Animation keeperIdle;
    GLuint standsFrame = 0, standsCrowd = 0;
} assets;

std::string findBase() {
    for (std::string base : {"assets/models", "../assets/models", "../../assets/models"})
        if (fileExists(base + "/atacante/parado/parado0001.obj")) return base;
    return {};
}

// Desvia o tempo de cada personagem para eles nao respirarem em sincronia.
double offsetFor(double x, double z) {
    return std::fmod(std::fabs(x * 1.37 + z * 0.73), 3.0);
}

void placed(double x, double y, double z, double yawDegrees) {
    glTranslated(x, y, z);
    glRotated(yawDegrees, 0, 1, 0);
}

} // namespace

bool loadGameModels() {
    const std::string base = findBase();
    if (base.empty()) {
        std::cout << "Modelos: assets/models nao encontrado; usando primitivas.\n";
        return false;
    }
    // Cores do guia de modelagem: cobrador verde, adversario vermelho,
    // patrulha laranja e goleiro amarelo com luvas.
    const ColorOverrides shooter{{"camisa", {0.12f, 0.62f, 0.30f}}, {"meiao", {0.12f, 0.62f, 0.30f}}};
    const ColorOverrides patrol{{"camisa", {0.98f, 0.55f, 0.12f}}, {"meiao", {0.98f, 0.55f, 0.12f}},
                                {"shorts", {0.15f, 0.15f, 0.18f}}};
    const std::string atk = base + "/atacante/", gk = base + "/goleiro/";
    bool ok = assets.shooterIdle.load(atk + "parado", "parado", shooter);
    ok = assets.shooterKick.load(atk + "chute", "chute", shooter) && ok;
    ok = assets.opponentIdle.load(atk + "parado", "parado") && ok;
    ok = assets.patrolRun.load(atk + "corrida", "corrida", patrol) && ok;
    ok = assets.keeperIdle.load(gk + "parado", "parado") && ok;
    assets.standsFrame = compileObj(base + "/arquibancada/arquibancada_estrutura.obj");
    assets.standsCrowd = compileObj(base + "/arquibancada/arquibancada_torcida.obj");
    assets.loaded = ok;
    std::cout << "Modelos: " << (ok ? "carregados de " : "incompletos em ") << base
              << (assets.standsFrame ? " (com arquibancada)" : " (sem arquibancada)") << '\n';
    return ok;
}

bool gameModelsLoaded() { return assets.loaded; }

bool drawShooter(double x, double z, double idleSeconds, double kickSeconds) {
    if (!assets.loaded) return false;
    glPushMatrix();
    placed(x, 0, z, 180); // o modelo olha para +Z; o cobrador olha para o gol
    if (kickSeconds >= 0) assets.shooterKick.drawOnce(kickSeconds, static_cast<int>(kickContactFrame));
    else assets.shooterIdle.drawLoop(idleSeconds);
    glPopMatrix();
    return true;
}

bool drawOpponent(double x, double z, double seconds) {
    if (!assets.loaded) return false;
    glPushMatrix();
    placed(x, 0, z, 0);
    assets.opponentIdle.drawLoop(seconds + offsetFor(x, z));
    glPopMatrix();
    return true;
}

bool drawPatrol(double x, double z, double direction, double seconds) {
    if (!assets.loaded) return false;
    glPushMatrix();
    placed(x, 0, z, direction >= 0 ? 90 : -90);
    assets.patrolRun.drawLoop(seconds + offsetFor(x, z), 30.0);
    glPopMatrix();
    return true;
}

bool drawKeeper(double x, double z, double lift, double seconds) {
    if (!assets.loaded) return false;
    glPushMatrix();
    placed(x, lift, z, 0);
    assets.keeperIdle.drawLoop(seconds);
    glPopMatrix();
    return true;
}

bool drawStands(double celebrate, double seconds) {
    if (!assets.standsFrame) return false;
    // A arquibancada exportada tem a frente em z = 0 e os degraus subindo
    // para -Z, com 40 m ao longo de X.
    struct Placement { double x, z, yaw; };
    const Placement places[] = {
        {0.0, -8.0, 0.0},     // atras do gol
        {-15.0, 12.0, 90.0},  // lateral esquerda, de frente para o campo
        {15.0, 12.0, -90.0},  // lateral direita
    };
    // Gramado escuro entre o campo do jogo e as arquibancadas.
    glColor3f(0.10f, 0.30f, 0.14f);
    glNormal3d(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3d(-15.5, -0.01, -8.5); glVertex3d(-15.5, -0.01, 32.5);
    glVertex3d(15.5, -0.01, 32.5); glVertex3d(15.5, -0.01, -8.5);
    glEnd();
    const double jump = celebrate > 0 ? std::fabs(std::sin(seconds * 2.0 * pi * 2.5)) * 0.25 : 0.0;
    for (const auto& p : places) {
        glPushMatrix();
        placed(p.x, 0, p.z, p.yaw);
        glCallList(assets.standsFrame);
        if (assets.standsCrowd) {
            glTranslated(0, jump, 0);
            glCallList(assets.standsCrowd);
        }
        glPopMatrix();
    }
    return true;
}

} // namespace falta::models
