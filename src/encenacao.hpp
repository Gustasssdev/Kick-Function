#pragma once
// Animacoes dos personagens, sem OpenGL. So le o estado da partida.

#include <array>
#include <limits>
#include <string>

namespace falta::cena {

inline constexpr double quadrosPorSegundo = 24.0;

// Animacoes do atacante (tools/blender/jogador.py).
enum class Animacao {
    Parado, Corrida, Chute,
    ComemoracaoMortal, ComemoracaoSiu, ComemoracaoJoelhos, ComemoracaoPele, ComemoracaoBracos,
    DerrotaAgachado, DerrotaDeitado, DerrotaCabisbaixo
};
inline constexpr int quantidadeAnimacoes = 11;
// Animacoes do goleiro.
enum class AnimacaoGoleiro { Parado, Lateral, Salto, Defesa };
inline constexpr int quantidadeAnimacoesGoleiro = 4;

const char* nomePasta(Animacao animacao);
const char* nomePasta(AnimacaoGoleiro animacao);
int quadrosEsperados(Animacao animacao);
int quadrosEsperados(AnimacaoGoleiro animacao);
bool emLaco(Animacao animacao);
bool emLaco(AnimacaoGoleiro animacao);
// Do quadro 1 ao ultimo, em segundos.
double duracao(Animacao animacao);
double duracao(AnimacaoGoleiro animacao);

// Ponto do mundo (X lateral, Y altura, Z avanco).
struct PontoCena { double x = 0, y = 0, z = 0; };
// Ponto local do modelo -> mundo: gira em Y (como glRotated) e soma a origem.
PontoCena paraMundo(double origemX, double origemZ, double guinadaGraus, PontoCena local);

// Cobrador parado em (bola.x - 0,82; bola.z + 2,80); o pe toca a bola no quadro 31.
inline constexpr double recuoLateralCobrador = 0.82, recuoCobrador = 2.80;
inline constexpr int quadroContatoChute = 31;
inline constexpr double instanteContatoChute = (quadroContatoChute - 1) / quadrosPorSegundo; // 1,25 s
PontoCena posicaoCobradorParado(double bolaX, double bolaZ);

// Relogio do chute: corrida ate o contato; quem chama lanca a bola e chama lancar().
class CorridaChute {
public:
    bool iniciar();
    void avancar(double segundos); // para no contato ate lancar()
    void lancar();
    void encerrar();
    bool ativa() const { return tempo_ >= 0; }
    bool emCorrida() const { return tempo_ >= 0 && !lancada_; }
    bool lancada() const { return tempo_ >= 0 && lancada_; }
    double tempo() const { return tempo_; } // < 0 = parado
    double ateContato() const {
        return emCorrida() ? instanteContatoChute - tempo_ : std::numeric_limits<double>::infinity();
    }
private:
    double tempo_ = -1.0;
    bool lancada_ = false;
};

// Comemoracao ou derrota: toca uma vez e segura a pose final ate encerrar().
class Encenacao {
public:
    void iniciar(Animacao animacao, double origemX, double origemZ, double guinadaGraus);
    void avancar(double segundos);
    void encerrar() { ativa_ = false; tempo_ = 0.0; }
    bool ativa() const { return ativa_; }
    bool tocando() const { return ativa_ && tempo_ < duracao(animacao_); }
    bool comemoracao() const;
    Animacao animacao() const { return animacao_; }
    double tempo() const { return tempo_; }
    double origemX() const { return origemX_; }
    double origemZ() const { return origemZ_; }
    double guinada() const { return guinada_; }
private:
    bool ativa_ = false;
    Animacao animacao_ = Animacao::Parado;
    double tempo_ = 0.0, origemX_ = 0.0, origemZ_ = 0.0, guinada_ = 0.0;
};

// u em [0; 1): pele 40%; mortal, siu, joelhos e bracos 15% cada.
Animacao sortearComemoracao(double u);
// Diagonal rumo a lateral mais proxima: -135 (esquerda) ou 135 graus.
double guinadaComemoracao(double x);
// Camera a 4 m do quadril, na diagonal da frente (ou atras, no siu).
inline constexpr double distanciaCameraComemoracao = 4.0, alturaCameraComemoracao = 1.5;
PontoCena olhoComemoracao(PontoCena quadril, double guinadaGraus, bool atras);
inline bool cameraAtrasNaComemoracao(Animacao animacao) { return animacao == Animacao::ComemoracaoSiu; }

// Agachado ou cabisbaixo (50% cada); deitado na derrota da campanha.
Animacao sortearDerrota(double u, bool derrotaCampanha);
// Camera fixa a 3,5 m, de frente e na diagonal. No deitado, mais alta e mirando o chao.
inline constexpr double distanciaCameraDerrota = 3.5, alturaCameraDerrota = 1.3, alturaCameraDeitado = 2.0;
PontoCena olhoDerrota(double x, double z, bool deitado = false);
PontoCena alvoDerrota(double x, double z, bool deitado = false, double queda = 1.0);

// Goleiro: salto se noAr(), lateral se |v| > 0,3 m/s (espelhada para -X), senao parado.
inline constexpr double velocidadeMinimaLateral = 0.3;
class AnimadorGoleiro {
public:
    void atualizar(double segundos, bool noAr, double velocidadeLateral);
    void reiniciar() { tempoSalto_ = -1.0; velocidade_ = 0.0; }
    AnimacaoGoleiro animacao() const;
    double tempo(double relogioLaco) const { return tempoSalto_ >= 0 ? tempoSalto_ : relogioLaco; }
    bool espelhado() const { return animacao() == AnimacaoGoleiro::Lateral && velocidade_ < 0; }
private:
    double tempoSalto_ = -1.0, velocidade_ = 0.0;
};

} // namespace falta::cena
