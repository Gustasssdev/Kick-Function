#pragma once
// Carregador minimo de OBJ/MTL (v, vn, f, usemtl, Kd) em display lists.

// Mesmos cabecalhos por sistema operacional usados em principal.cpp.
#if defined(_WIN32)
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif
    #include <GL/freeglut.h>
#elif defined(__APPLE__)
    #ifndef GL_SILENCE_DEPRECATION
    #define GL_SILENCE_DEPRECATION
    #endif
    #include <GL/freeglut.h>
#else
    #include <GL/freeglut.h>
#endif

#include <array>
#include <map>
#include <string>
#include <vector>

namespace falta::models {

using Rgb = std::array<float, 3>;
// Troca de cor por sufixo do nome do material (ex.: "camisa" -> verde).
using ColorOverrides = std::map<std::string, Rgb>;

bool fileExists(const std::string& path);

// Compila um .obj numa display list. Retorna 0 se o arquivo nao abrir.
GLuint compileObj(const std::string& objPath, const ColorOverrides& overrides = {});

using Point3 = std::array<double, 3>;
// trajeto.txt: "quadro x y z" do quadril por quadro; indice 0 = quadro 1.
std::vector<Point3> loadTrajectory(const std::string& path);

// Sequencia <prefixo>0001.obj... e o trajeto.txt da pasta.
class Animation {
public:
    bool load(const std::string& folder, const std::string& prefix,
              const ColorOverrides& overrides = {});
    bool empty() const { return frames_.empty(); }
    int count() const { return static_cast<int>(frames_.size()); }
    const std::vector<Point3>& trajectory() const { return trajectory_; }
    // Desenha o quadro do instante `seconds`. Em loop, o ultimo quadro do
    // arquivo (copia do primeiro) e ignorado para nao engasgar.
    void drawLoop(double seconds, double fps = 24.0) const;
    // Desenha a partir de `firstFrame` (1 = primeiro arquivo), sem loop:
    // segura o ultimo quadro quando o tempo passa do fim.
    void drawOnce(double seconds, int firstFrame = 1, double fps = 24.0) const;
    void drawFrame(int index) const; // 0 = primeiro arquivo
private:
    std::vector<GLuint> frames_;
    std::vector<Point3> trajectory_;
};

} // namespace falta::models
