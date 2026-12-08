#pragma once
// Carregador minimo de Wavefront OBJ/MTL para OpenGL legado (display lists).
// Le v/vn/f, usemtl e a cor difusa (Kd) do .mtl. Faces com mais de tres
// vertices sao trianguladas em leque. A cor vai por glColor, aproveitando o
// GL_COLOR_MATERIAL ja ativado no jogo.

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

// Sequencia de quadros exportada pelo Blender: <pasta>/<prefixo>0001.obj ...
class Animation {
public:
    bool load(const std::string& folder, const std::string& prefix,
              const ColorOverrides& overrides = {});
    bool empty() const { return frames_.empty(); }
    int count() const { return static_cast<int>(frames_.size()); }
    // Desenha o quadro do instante `seconds`. Em loop, o ultimo quadro do
    // arquivo (copia do primeiro) e ignorado para nao engasgar.
    void drawLoop(double seconds, double fps = 24.0) const;
    // Desenha a partir de `firstFrame` (1 = primeiro arquivo), sem loop:
    // segura o ultimo quadro quando o tempo passa do fim.
    void drawOnce(double seconds, int firstFrame = 1, double fps = 24.0) const;
    void drawFrame(int index) const; // 0 = primeiro arquivo
private:
    std::vector<GLuint> frames_;
};

} // namespace falta::models
