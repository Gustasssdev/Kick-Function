#include "game_models.hpp"

#include "encenacao.hpp"
#include "obj_model.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>

namespace falta::models {

namespace {

const double pi = std::acos(-1.0);

struct Assets {
    bool loaded = false;
    // Cobrador (verde): todas as animacoes do atacante, na ordem de cena::Animacao.
    std::array<Animation, cena::quantidadeAnimacoes> shooter;
    Animation opponentIdle, patrolRun;   // adversario parado (vermelho) e patrulha (laranja)
    std::array<Animation, cena::quantidadeAnimacoesGoleiro> keeper;
    GLuint standsFrame = 0, standsCrowd = 0;
} assets;

Animation& shooterAnim(cena::Animacao a) { return assets.shooter[static_cast<std::size_t>(a)]; }
Animation& keeperAnim(cena::AnimacaoGoleiro a) { return assets.keeper[static_cast<std::size_t>(a)]; }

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
    const auto inicio = std::chrono::steady_clock::now();
    bool ok = true;
    auto conferir = [&](const Animation& a, const std::string& pasta, int esperado) {
        if (a.empty()) { std::cout << "Modelos: faltam quadros em " << pasta << '\n'; ok = false; return; }
        if (a.count() != esperado || static_cast<int>(a.trajectory().size()) != esperado)
            std::cout << "Modelos: " << pasta << " com " << a.count() << " quadros e " << a.trajectory().size()
                      << " pontos de trajeto (esperado " << esperado << ")\n";
    };
    for (int i = 0; i < cena::quantidadeAnimacoes; ++i) {
        auto a = static_cast<cena::Animacao>(i);
        const std::string pasta = cena::nomePasta(a);
        shooterAnim(a).load(atk + pasta, pasta, shooter);
        conferir(shooterAnim(a), "atacante/" + pasta, cena::quadrosEsperados(a));
    }
    for (int i = 0; i < cena::quantidadeAnimacoesGoleiro; ++i) {
        auto a = static_cast<cena::AnimacaoGoleiro>(i);
        const std::string pasta = cena::nomePasta(a);
        keeperAnim(a).load(gk + pasta, pasta);
        conferir(keeperAnim(a), "goleiro/" + pasta, cena::quadrosEsperados(a));
    }
    ok = assets.opponentIdle.load(atk + "parado", "parado") && ok;
    ok = assets.patrolRun.load(atk + "corrida", "corrida", patrol) && ok;
    assets.standsFrame = compileObj(base + "/arquibancada/arquibancada_estrutura.obj");
    assets.standsCrowd = compileObj(base + "/arquibancada/arquibancada_torcida.obj");
    assets.loaded = ok;
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - inicio).count();
    std::cout << "Modelos: " << (ok ? "carregados de " : "incompletos em ") << base
              << (assets.standsFrame ? " (com arquibancada)" : " (sem arquibancada)")
              << " em " << static_cast<int>(ms) << " ms\n";
    return ok;
}

bool gameModelsLoaded() { return assets.loaded; }

bool drawShooter(double x, double z, double yawDegrees, cena::Animacao animation, double seconds) {
    if (!assets.loaded) return false;
    glPushMatrix();
    placed(x, 0, z, yawDegrees);
    const Animation& a = shooterAnim(animation);
    if (cena::emLaco(animation)) a.drawLoop(seconds); else a.drawOnce(seconds);
    glPopMatrix();
    return true;
}

cena::PontoCena shooterHip(cena::Animacao animation, double seconds) {
    const auto& t = shooterAnim(animation).trajectory();
    if (!assets.loaded || t.empty()) return {0.0, 0.88, 0.0};
    const int n = static_cast<int>(t.size());
    double q = std::max(0.0, seconds) * cena::quadrosPorSegundo;
    if (cena::emLaco(animation) && n > 1) q = std::fmod(q, n - 1.0);
    const int i = std::min(n - 1, static_cast<int>(std::floor(q)));
    const int j = std::min(n - 1, i + 1);
    const double f = std::clamp(q - i, 0.0, 1.0);
    const auto& p = t[static_cast<std::size_t>(i)]; const auto& r = t[static_cast<std::size_t>(j)];
    return {p[0] + (r[0] - p[0]) * f, p[1] + (r[1] - p[1]) * f, p[2] + (r[2] - p[2]) * f};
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

bool drawKeeper(double x, double z, double lift, cena::AnimacaoGoleiro animation, double seconds, bool mirrored) {
    if (!assets.loaded) return false;
    glPushMatrix();
    placed(x, lift, z, 0);
    if (mirrored) glScaled(-1, 1, 1);
    const Animation& a = keeperAnim(animation);
    if (cena::emLaco(animation)) a.drawLoop(seconds); else a.drawOnce(seconds);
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
