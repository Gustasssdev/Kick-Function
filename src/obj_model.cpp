#include "obj_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace falta::models {

namespace {

struct V3 { float x = 0, y = 0, z = 0; };

std::string folderOf(const std::string& path) {
    auto slash = path.find_last_of("/\\");
    return slash == std::string::npos ? std::string() : path.substr(0, slash + 1);
}

bool endsWith(const std::string& value, const std::string& suffix) {
    return value.size() >= suffix.size() &&
           value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::map<std::string, Rgb> readMtl(const std::string& path) {
    std::map<std::string, Rgb> colors;
    std::ifstream in(path);
    std::string line, current;
    while (std::getline(in, line)) {
        std::istringstream s(line);
        std::string key;
        s >> key;
        if (key == "newmtl") s >> current;
        else if (key == "Kd" && !current.empty()) {
            Rgb c{0.8f, 0.8f, 0.8f};
            s >> c[0] >> c[1] >> c[2];
            colors[current] = c;
        }
    }
    return colors;
}

// Indice OBJ (1-based, negativo = relativo ao fim) para 0-based.
int resolve(int index, std::size_t size) {
    return index > 0 ? index - 1 : static_cast<int>(size) + index;
}

} // namespace

bool fileExists(const std::string& path) {
    std::ifstream in(path);
    return in.good();
}

GLuint compileObj(const std::string& objPath, const ColorOverrides& overrides) {
    std::ifstream in(objPath);
    if (!in) return 0;
    std::vector<V3> positions, normals;
    std::map<std::string, Rgb> materials;
    Rgb currentColor{0.8f, 0.8f, 0.8f};

    GLuint list = glGenLists(1);
    glNewList(list, GL_COMPILE);
    glBegin(GL_TRIANGLES);
    std::string line;
    while (std::getline(in, line)) {
        if (line.size() < 2) continue;
        std::istringstream s(line);
        std::string key;
        s >> key;
        if (key == "v") {
            V3 p; s >> p.x >> p.y >> p.z; positions.push_back(p);
        } else if (key == "vn") {
            V3 n; s >> n.x >> n.y >> n.z; normals.push_back(n);
        } else if (key == "mtllib") {
            std::string name; s >> name;
            materials = readMtl(folderOf(objPath) + name);
        } else if (key == "usemtl") {
            std::string name; s >> name;
            auto found = materials.find(name);
            currentColor = found != materials.end() ? found->second : Rgb{0.8f, 0.8f, 0.8f};
            for (const auto& [suffix, color] : overrides)
                if (endsWith(name, suffix)) currentColor = color;
            glColor3f(currentColor[0], currentColor[1], currentColor[2]);
        } else if (key == "f") {
            std::vector<int> vi, ni;
            std::string token;
            while (s >> token) {
                int v = 0, t = 0, n = 0;
                if (std::sscanf(token.c_str(), "%d/%d/%d", &v, &t, &n) == 3 ||
                    std::sscanf(token.c_str(), "%d//%d", &v, &n) == 2) {
                    vi.push_back(resolve(v, positions.size()));
                    ni.push_back(resolve(n, normals.size()));
                } else if (std::sscanf(token.c_str(), "%d", &v) == 1) {
                    vi.push_back(resolve(v, positions.size()));
                    ni.push_back(-1);
                }
            }
            if (vi.size() < 3) continue;
            // Normal da face, usada quando o arquivo nao traz vn.
            const V3 &a = positions[vi[0]], &b = positions[vi[1]], &c = positions[vi[2]];
            V3 u{b.x - a.x, b.y - a.y, b.z - a.z}, w{c.x - a.x, c.y - a.y, c.z - a.z};
            V3 face{u.y * w.z - u.z * w.y, u.z * w.x - u.x * w.z, u.x * w.y - u.y * w.x};
            for (std::size_t k = 1; k + 1 < vi.size(); ++k) {
                for (std::size_t corner : {std::size_t{0}, k, k + 1}) {
                    int n = ni[corner];
                    if (n >= 0 && n < static_cast<int>(normals.size()))
                        glNormal3f(normals[n].x, normals[n].y, normals[n].z);
                    else glNormal3f(face.x, face.y, face.z);
                    const V3& p = positions[vi[corner]];
                    glVertex3f(p.x, p.y, p.z);
                }
            }
        }
    }
    glEnd();
    glEndList();
    return list;
}

std::vector<Point3> loadTrajectory(const std::string& path) {
    std::vector<Point3> points;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream s(line);
        int frame = 0; Point3 p{};
        if (!(s >> frame >> p[0] >> p[1] >> p[2]) || frame < 1) continue;
        if (static_cast<std::size_t>(frame) > points.size()) points.resize(static_cast<std::size_t>(frame), p);
        points[static_cast<std::size_t>(frame - 1)] = p;
    }
    return points;
}

bool Animation::load(const std::string& folder, const std::string& prefix,
                     const ColorOverrides& overrides) {
    frames_.clear();
    trajectory_ = loadTrajectory(folder + "/trajeto.txt");
    for (int i = 1; i < 1000; ++i) {
        char name[64];
        std::snprintf(name, sizeof name, "%s%04d.obj", prefix.c_str(), i);
        std::string path = folder + "/" + name;
        if (!fileExists(path)) break;
        if (GLuint list = compileObj(path, overrides)) frames_.push_back(list);
    }
    return !frames_.empty();
}

void Animation::drawFrame(int index) const {
    if (frames_.empty()) return;
    if (index < 0) index = 0;
    if (index >= count()) index = count() - 1;
    glCallList(frames_[static_cast<std::size_t>(index)]);
}

void Animation::drawLoop(double seconds, double fps) const {
    if (frames_.empty()) return;
    int cycle = count() > 1 ? count() - 1 : 1;
    int index = static_cast<int>(std::floor(seconds * fps)) % cycle;
    if (index < 0) index += cycle;
    drawFrame(index);
}

void Animation::drawOnce(double seconds, int firstFrame, double fps) const {
    drawFrame(firstFrame - 1 + static_cast<int>(std::floor(std::max(0.0, seconds) * fps)));
}

} // namespace falta::models
