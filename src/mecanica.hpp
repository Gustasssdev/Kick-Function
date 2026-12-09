#pragma once

#include <optional>
#include <limits>
#include <string>
#include <vector>

namespace falta {

constexpr double pi = 3.14159265358979323846;

struct Vetor3 {
    double x{}, y{}, z{};
    Vetor3 operator+(Vetor3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vetor3 operator-(Vetor3 b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vetor3 operator*(double s) const { return {x * s, y * s, z * s}; }
};

enum class TipoCurva { Reta, Quadratica, Seno };

// Configuracao escolhida no painel. Cada lancamento guarda sua propria copia.
struct ParametrosCobranca {
    TipoCurva curva = TipoCurva::Seno;
    double parametroLateral = 2.8;    // amplitude (seno) ou a (quadratica lateral)
    double frequencia = 0.75;
    double miraGraus = 0.0;
    double alturaA = -4.0;
    double alturaB = 4.8;
};

// Valores iniciais de calibracao desta bancada, nao requisitos do professor.
struct Mundo {
    double xInicial = 0.0;
    double distancia = 24.0;
    double raio = 0.14;
    double velocidadeAvanco = 8.0;
    double escalaArco = 4.0;
    double progressoPouso = 1.2;
    double larguraGol = 7.2;
    double alturaGol = 2.4;
    double espessuraTrave = 0.16;
    double toleranciaColisao = 0.001;
    bool alturaAjustavel = false;
};

struct ArcoAltura { double a, b; };
ArcoAltura obterArcoAltura(const ParametrosCobranca& p, const Mundo& w);
double progressoPouso(const ParametrosCobranca& p, const Mundo& w);

// Volume de colisao alinhado aos eixos X/Y/Z (AABB na literatura).
struct CaixaAlinhada { Vetor3 minimo, maximo; };
struct Adversario { double x, z; };

// Patrulha lateral periodica: centro.x + amplitude * sen(2*pi*t/periodo + fase).
struct AdversarioMovel {
    Adversario centro;
    double amplitude = 2.0;
    double periodo = 4.0;
    double fase = 0.0; // radianos
};

struct ConfiguracaoGoleiro {
    bool habilitado = true;
    double z = 0.7;
    double distanciaPercepcao = 8.0;
    double tempoReacao = 0.28;
    double velocidadeMaxima = 2.6;
    double antecipacao = 0.14;
    double meiaLargura = 0.55;
    double altura = 1.9;
    double meiaProfundidade = 0.28;
    double velocidadeRetorno = 1.7;
    double pausaRetorno = 0.25;
    bool saltoHabilitado = false;
    double elevacaoSalto = 0.65;
    double duracaoSalto = 0.85;
    double distanciaSalto = 3.2;
};

struct Cenario {
    Mundo mundo;
    std::vector<Adversario> adversarios{{-2.5, 18.0}, {0.0, 12.0},
                                    {2.3, 7.0}, {-0.8, 3.8}};
    ConfiguracaoGoleiro goleiro;
    std::vector<AdversarioMovel> adversariosMoveis;
};

enum class ResultadoCobranca { Nenhum, Gol, Adversario, Trave, Chao, Fora, Defesa };
struct Evento {
    ResultadoCobranca tipoResultado = ResultadoCobranca::Nenhum;
    double progresso = 0.0;
    Vetor3 posicao;
    int adversario = -1;
};

enum class EstadoGoleiro { Pronto, Observando, Reagindo, Defendendo, Recuperando };

struct ObservacaoBola {
    Vetor3 posicao;
    Vetor3 velocidade;
};

// Nao recebe ParametrosCobranca nem acesso ao avaliador de trajetoria.
// Maquina de estados: decide a partir da bola observada, sem consultar sua curva futura.
class Goleiro {
public:
    void iniciarCobranca();
    void encerrarCobranca();
    void avancar(double segundos, const std::optional<ObservacaoBola>& bola,
                 const ConfiguracaoGoleiro& configuracao, const Mundo& mundo);
    bool pronto() const { return estado_ == EstadoGoleiro::Pronto; }
    EstadoGoleiro estado() const { return estado_; }
    double x() const { return x_; }
    double alvo() const { return alvo_; }
    double velocidade() const { return velocidade_; }
    double tempoReacaoDecorrido() const { return temporizador_; }
    double elevacao() const { return elevacao_; }
    bool noAr() const { return saltando_; }
    bool saltou() const { return saltoUsado_; }
private:
    friend class Cobranca;
    void limitarMovimentoAoContato(double xAnterior, double elevacaoAnterior, double fracao);
    void avancarSalto(double segundos, const ConfiguracaoGoleiro& configuracao);
    EstadoGoleiro estado_ = EstadoGoleiro::Pronto;
    double x_ = 0.0;
    double alvo_ = 0.0;
    double velocidade_ = 0.0;
    double temporizador_ = 0.0;
    double elevacao_ = 0.0, tempoSaltoDecorrido_ = 0.0;
    bool saltando_ = false, saltoUsado_ = false;
};

CaixaAlinhada caixaGoleiro(double x, const ConfiguracaoGoleiro& configuracao, double elevacao = 0.0);
const char* textoEstadoGoleiro(EstadoGoleiro estado);
Evento primeiroEventoGoleiro(const ParametrosCobranca& p, const Cenario& cenario,
                          double de, double ate, double xAnterior, double proximoX,
                          double elevacaoAnterior = 0.0, double proximaElevacao = 0.0);

std::optional<double> interpretarNumero(const std::string& entrada);
bool parametrosValidos(const ParametrosCobranca& p);
Vetor3 calcularPosicao(const ParametrosCobranca& p, const Mundo& w, double u);
double passoSeguroProgresso(const ParametrosCobranca& p, const Mundo& w);
CaixaAlinhada caixaAdversario(const Adversario& adversario);
Adversario posicaoAdversarioMovel(const AdversarioMovel& adversario, double tempoCenario);
Evento primeiroEventoAdversarioMovel(const ParametrosCobranca& p, const Cenario& cenario,
                               double de, double ate, double tempoCenarioInicial);
std::vector<CaixaAlinhada> travesDoGol(const Mundo& w);
double distanciaQuadradaAteCaixa(Vetor3 p, const CaixaAlinhada& caixa);
// Fracao do primeiro contato de uma esfera em movimento retilineo com AABB.
std::optional<double> contatoEsferaCaixa(Vetor3 de, Vetor3 ate, double raio,
                                     const CaixaAlinhada& caixa);
Evento primeiroEvento(const ParametrosCobranca& p, const Cenario& cenario,
                 double de, double ate, bool contabilizarGols = true);
std::vector<Vetor3> gerarPrevia(const ParametrosCobranca& p, const Cenario& cenario,
                          Evento& fim, double progressoMaximo = std::numeric_limits<double>::infinity());
const char* textoResultado(ResultadoCobranca tipoResultado);

// Simula uma unica cobranca em passos fixos; guarda o resultado e o percurso real.
class Cobranca {
public:
    bool iniciarCobranca(const ParametrosCobranca& parametros);
    void reiniciar();
    void avancar(double segundos, const Cenario& cenario);
    bool emVoo() const { return ativa_; }
    bool encerrada() const { return resultado_.tipoResultado != ResultadoCobranca::Nenhum; }
    double progresso() const { return progresso_; }
    double tempoCenario() const { return tempoCenario_; }
    const ParametrosCobranca& parametros() const { return parametros_; }
    const Evento& resultado() const { return resultado_; }
    const Goleiro& goleiro() const { return goleiro_; }
    const std::vector<Vetor3>& percurso() const { return percurso_; }
    double instanteLancamento() const { return instanteLancamento_; }
private:
    ParametrosCobranca parametros_;
    double progresso_ = 0.0;
    double acumulador_ = 0.0;
    double tempoCenario_ = 0.0; // avanca tambem na preparacao; reiniciar da bola preserva
    bool ativa_ = false;
    Evento resultado_;
    Goleiro goleiro_;
    Vetor3 observacaoAnterior_;
    bool temObservacaoAnterior_ = false;
    std::vector<Vetor3> percurso_; // somente posicoes percorridas, sem extensao futura
    double instanteLancamento_ = 0.0;
};

} // namespace falta
