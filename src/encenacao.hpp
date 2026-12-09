#pragma once
// Encenacao dos personagens: quais animacoes existem, quanto duram e, nas etapas
// seguintes, quando cada uma toca. Nao depende de OpenGL e nao altera regras,
// fisica da bola ou decisoes da IA do goleiro: so le o estado da partida.

#include <array>
#include <limits>
#include <string>

namespace falta::cena {

inline constexpr double quadrosPorSegundo = 24.0;

// Animacoes do atacante exportadas por tools/blender/jogador.py.
enum class Animacao {
    Parado, Corrida, Chute,
    ComemoracaoMortal, ComemoracaoSiu, ComemoracaoJoelhos, ComemoracaoPele, ComemoracaoBracos,
    DerrotaAgachado, DerrotaDeitado, DerrotaCabisbaixo
};
inline constexpr int quantidadeAnimacoes = 11;
// Animacoes do goleiro.
enum class AnimacaoGoleiro { Parado, Lateral, Salto, Defesa };
inline constexpr int quantidadeAnimacoesGoleiro = 4;

const char* nomePasta(Animacao animacao);          // ex.: "comemoracao_siu"
const char* nomePasta(AnimacaoGoleiro animacao);   // ex.: "lateral"
int quadrosEsperados(Animacao animacao);           // quadros exportados (parado 49, chute 50...)
int quadrosEsperados(AnimacaoGoleiro animacao);
bool emLaco(Animacao animacao);                    // parado e corrida repetem o primeiro quadro no fim
bool emLaco(AnimacaoGoleiro animacao);             // parado e lateral
// Duracao de uma animacao tocada uma vez (do quadro 1 ao ultimo), em segundos.
double duracao(Animacao animacao);
double duracao(AnimacaoGoleiro animacao);

// Ponto do mundo (X lateral, Y altura, Z avanco).
struct PontoCena { double x = 0, y = 0, z = 0; };
// Leva um ponto local do modelo (que olha para +Z) para o mundo: gira em torno
// de Y por `guinadaGraus` (como glRotated) e soma a origem (origemX, 0, origemZ).
PontoCena paraMundo(double origemX, double origemZ, double guinadaGraus, PontoCena local);

// Chute com corrida: no Blender a bola fica em (-0,82; 2,80) na referencia do
// modelo; girado 180 graus para olhar o gol, o cobrador parado fica em
// (bola.x - 0,82; bola.z + 2,80). O pe toca a bola no quadro 31.
inline constexpr double recuoLateralCobrador = 0.82, recuoCobrador = 2.80;
inline constexpr int quadroContatoChute = 31;
inline constexpr double instanteContatoChute = (quadroContatoChute - 1) / quadrosPorSegundo; // 1,25 s
PontoCena posicaoCobradorParado(double bolaX, double bolaZ);

// Relogio da animacao de chute. iniciar() comeca no quadro 1; durante a corrida
// (antes do contato) a bola nao saiu e a interface bloqueia edicao e novo chute.
// No contato, quem chama lanca a bola na partida e registra com lancar().
class CorridaChute {
public:
    bool iniciar();                       // false se ja existe um chute em andamento
    void avancar(double segundos);        // nunca passa do contato antes de lancar()
    void lancar();                        // bola saiu: segue a animacao ate o fim
    void encerrar();                      // volta ao cobrador parado
    bool ativa() const { return tempo_ >= 0; }
    bool emCorrida() const { return tempo_ >= 0 && !lancada_; }
    bool lancada() const { return tempo_ >= 0 && lancada_; }
    double tempo() const { return tempo_; } // segundos desde o quadro 1 (< 0 = parado)
    double ateContato() const {
        return emCorrida() ? instanteContatoChute - tempo_ : std::numeric_limits<double>::infinity();
    }
private:
    double tempo_ = -1.0;
    bool lancada_ = false;
};

// Encenacao do cobrador depois do chute (comemoracao do gol ou derrota): uma
// animacao tocada uma vez a partir de uma origem e guinada; segura a pose final
// ate encerrar() (proxima tentativa, fase ou reinicio).
class Encenacao {
public:
    void iniciar(Animacao animacao, double origemX, double origemZ, double guinadaGraus);
    void avancar(double segundos);
    void encerrar() { ativa_ = false; tempo_ = 0.0; }
    bool ativa() const { return ativa_; }                         // tocando ou segurando a pose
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

// Sorteio da comemoracao com u em [0; 1): pele 40%; mortal, siu, joelhos e
// bracos 15% cada.
Animacao sortearComemoracao(double u);
// Guinada para correr na diagonal (rumo ao gol) ate a lateral mais proxima:
// x < 0 -> lateral esquerda (-135 graus); senao, direita (135 graus).
double guinadaComemoracao(double x);
// Olho da camera de comemoracao: a `distancia` m do quadril, na diagonal da
// frente do jogador (do lado da lateral), ou atras dele (siu); altura fixa.
inline constexpr double distanciaCameraComemoracao = 4.0, alturaCameraComemoracao = 1.5;
PontoCena olhoComemoracao(PontoCena quadril, double guinadaGraus, bool atras);
// A camera do siu fica atras: ele corre de costas e gira 180 graus para posar.
inline bool cameraAtrasNaComemoracao(Animacao animacao) { return animacao == Animacao::ComemoracaoSiu; }

// Derrota: erro sem gol sorteia agachado ou cabisbaixo (50% cada, u em [0; 1));
// o terceiro erro da fase (derrota da campanha) usa deitado.
Animacao sortearDerrota(double u, bool derrotaCampanha);
// Camera fixa da derrota: de frente para o cobrador (que olha o gol, -Z), na
// diagonal (40 graus, do lado de x), a 3,5 m e 1,3 m de altura, mirando o
// quadril. Deitado: 2 m de altura; a mira desce com o quadril (0 = em pe,
// 1 = deitado) ate o chao a frente dele, para o corpo ficar acima do cartao de
// fim das tentativas, no centro da tela.
inline constexpr double distanciaCameraDerrota = 3.5, alturaCameraDerrota = 1.3, alturaCameraDeitado = 2.0;
PontoCena olhoDerrota(double x, double z, bool deitado = false);
PontoCena alvoDerrota(double x, double z, bool deitado = false, double queda = 1.0);

// Animacao do goleiro a partir do estado que a IA ja produziu (so leitura):
// salto enquanto noAr() (do quadro 1, altura vinda de elevacao()); lateral
// quando |velocidade| > 0,3 m/s, espelhada para -X; senao, parado em laco.
inline constexpr double velocidadeMinimaLateral = 0.3;
class AnimadorGoleiro {
public:
    void atualizar(double segundos, bool noAr, double velocidadeLateral);
    void reiniciar() { tempoSalto_ = -1.0; velocidade_ = 0.0; }
    AnimacaoGoleiro animacao() const;
    // Tempo para desenhar: o do salto, ou o relogio geral para os lacos.
    double tempo(double relogioLaco) const { return tempoSalto_ >= 0 ? tempoSalto_ : relogioLaco; }
    bool espelhado() const { return animacao() == AnimacaoGoleiro::Lateral && velocidade_ < 0; }
private:
    double tempoSalto_ = -1.0, velocidade_ = 0.0;
};

} // namespace falta::cena
