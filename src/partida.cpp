#include "partida.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace falta {

double opacidadePrevia(const PoliticaPrevia& politica, double u) {
    if (u < 0 || u > politica.fim) return 0;
    if (politica.inicioDesvanecimento == politica.fim || u <= politica.inicioDesvanecimento) return 1;
    return std::clamp((politica.fim - u) / (politica.fim - politica.inicioDesvanecimento), 0.0, 1.0);
}

bool trechoPreviaVisivel(const PoliticaPrevia& politica, double u) {
    if (opacidadePrevia(politica, u) <= 0) return false;
    return u <= politica.inicioDesvanecimento || std::fmod(u - politica.inicioDesvanecimento, .035) < .020;
}

namespace {
void adicionarCorredor(Cenario& cenario, double z, double xPassagem) {
    for (int x = -9; x <= 9; ++x)
        if (std::abs(x - xPassagem) >= 1.2) cenario.adversarios.push_back({static_cast<double>(x), z});
}

void patrulha(Cenario& cenario, double x, double z, double amplitude) {
    constexpr double periodo = 4.0;
    // A passagem fica fechada para a solucao de referencia se o chute ocorrer
    // em t=0; abre perto de t=1 e repete a cada quatro segundos.
    double tempoChegada = (cenario.mundo.distancia - z) / cenario.mundo.velocidadeAvanco;
    cenario.adversariosMoveis.push_back({{x, z}, amplitude, periodo, -2.0 * pi * tempoChegada / periodo});
}
}

std::vector<DefinicaoFase> criarCampanhaInicial() {
    DefinicaoFase esquerda;
    esquerda.id = "lateral-esquerda";
    esquerda.titulo = "Lateral esquerda";
    esquerda.dica = "Contorne a barreira pela esquerda";
    esquerda.cenario.mundo.xInicial = -6.0;
    // Barreira compacta inclinada em relacao a linha do gol. A curva pode
    // passar pelo corredor externo esquerdo e retornar para a abertura.
    esquerda.cenario.adversarios = {{-4.5, 14.0}, {-3.55, 14.24}, {-2.6, 14.48}, {-1.65, 14.72}};
    esquerda.parametrosIniciais.curva = TipoCurva::Reta;
    esquerda.parametrosIniciais.miraGraus = 14.0;

    DefinicaoFase canto;
    canto.id = "cobranca-angulo";
    canto.titulo = "Cobranca ao angulo";
    canto.dica = "Combine curva, altura e mira";
    canto.cenario.mundo.xInicial = -6.0;
    canto.cenario.mundo.alturaAjustavel = true;
    // Barreira principal e um marcador cobrindo o corredor externo: exige
    // combinar o contorno lateral com altura, sem obrigar uma familia de funcao.
    canto.cenario.adversarios = {{-6, 14}, {-5, 14}, {-4, 14}, {-3, 14}, {-2, 14}, {-6.9, 16}};
    canto.cenario.goleiro.saltoHabilitado = true;
    canto.cenario.goleiro.velocidadeMaxima = 2.8;
    canto.parametrosIniciais = esquerda.parametrosIniciais;
    canto.previa = {.28, .72};

    DefinicaoFase zigueZague;
    zigueZague.id = "zigue-zague";
    zigueZague.titulo = "Zigue-zague";
    zigueZague.dica = "Alterne lados e observe a patrulha";
    zigueZague.cenario.adversarios.clear();
    adicionarCorredor(zigueZague.cenario, 20.64, 4.0);
    adicionarCorredor(zigueZague.cenario, 13.68, -3.5);
    adicionarCorredor(zigueZague.cenario, 6.96, 4.5);
    patrulha(zigueZague.cenario, -0.031, 10.56, 2.2);
    zigueZague.cenario.goleiro.velocidadeMaxima = 3.4;
    zigueZague.parametrosIniciais.curva = TipoCurva::Reta;
    zigueZague.previa = {.10, .46};

    DefinicaoFase combinado;
    combinado.id = "percurso-combinado";
    combinado.titulo = "Percurso combinado";
    combinado.dica = "Leia espacos e observe patrulhas";
    // Disposicao irregular fixa, com rotas validadas; sem fileiras que
    // desenhem a funcao para o jogador e sem sorteio a cada tentativa.
    combinado.cenario.adversarios = {{-4.8, 21.0}, {-1.0, 20.5}, {0.0, 20.0}, {5.6, 19.1},
                                {1.1, 17.9}, {-1.9, 17.1}, {4.5, 16.7}, {-5.6, 15.9},
                                {1.5, 15.4}, {3.8, 14.2}, {-4.3, 13.5}, {3.3, 12.6},
                                {-0.8, 12.0}, {-5.4, 11.1}, {0.8, 9.9}, {5.3, 9.0},
                                {3.0, 8.2}, {-5.6, 7.6}, {0.4, 6.5}, {4.5, 5.8},
                                {-2.3, 4.4}, {1.1, 3.4}, {-3.7, 2.8}, {-1.7, 2.0}};
    patrulha(combinado.cenario, -0.058, 18.72, 2.2);
    patrulha(combinado.cenario, -0.620, 13.44, 2.5);
    patrulha(combinado.cenario, -1.320, 7.68, 2.8);
    combinado.cenario.goleiro.velocidadeMaxima = 4.2;
    combinado.parametrosIniciais.curva = TipoCurva::Reta;
    combinado.previa = {.06, .30};
    return {DefinicaoFase{}, esquerda, canto, zigueZague, combinado};
}

Partida::Partida(std::vector<DefinicaoFase> fases) : fases_(std::move(fases)) {
    if (fases_.empty()) throw std::invalid_argument("A campanha precisa de ao menos uma fase.");
    for (const auto& fase : fases_) {
        if (fase.tentativas <= 0 || !parametrosValidos(fase.parametrosIniciais))
            throw std::invalid_argument("Fase com tentativas ou parametros iniciais invalidos.");
        if (!std::isfinite(fase.previa.fim) || !std::isfinite(fase.previa.inicioDesvanecimento) ||
            fase.previa.fim <= 0 || fase.previa.inicioDesvanecimento < 0 || fase.previa.inicioDesvanecimento > fase.previa.fim)
            throw std::invalid_argument("Limites de previa invalidos.");
        const auto& goleiro = fase.cenario.goleiro;
        if (goleiro.saltoHabilitado && (!std::isfinite(goleiro.duracaoSalto) || goleiro.duracaoSalto <= 0 ||
            !std::isfinite(goleiro.elevacaoSalto) || goleiro.elevacaoSalto < 0 || !std::isfinite(goleiro.distanciaSalto)))
            throw std::invalid_argument("Salto com parametros invalidos.");
        for (const auto& adversario : fase.cenario.adversariosMoveis)
            if (!std::isfinite(adversario.periodo) || adversario.periodo <= 0 ||
                !std::isfinite(adversario.amplitude) || !std::isfinite(adversario.fase) ||
                !std::isfinite(adversario.centro.x) || !std::isfinite(adversario.centro.z))
                throw std::invalid_argument("Patrulha com parametros invalidos.");
    }
}

bool Partida::podeCobrar() const {
    return podeEditar() && tentativasRestantes() > 0 && cobranca_.goleiro().pronto();
}

bool Partida::podeContinuar() const {
    if (estado_ == EstadoPartida::TentativaEncerrada) return true;
    return (estado_ == EstadoPartida::FaseConcluida || estado_ == EstadoPartida::Vitoria ||
            estado_ == EstadoPartida::Derrota) && cobranca_.goleiro().pronto();
}

bool Partida::iniciarCobranca(const ParametrosCobranca& parametros) {
    if (!podeCobrar() || !cobranca_.iniciarCobranca(parametros)) return false;
    ultimaCobranca_.reset();
    ++tentativasUsadas_;
    estado_ = EstadoPartida::BolaEmVoo;
    return true;
}

void Partida::avancar(double segundos) {
    cobranca_.avancar(segundos, fase().cenario);
    if (estado_ != EstadoPartida::BolaEmVoo || !cobranca_.encerrada()) return;
    ultimaCobranca_ = RegistroCobranca{cobranca_.parametros(), cobranca_.instanteLancamento(), tentativasUsadas_, cobranca_.resultado(), cobranca_.percurso()};
    if (cobranca_.resultado().tipoResultado == ResultadoCobranca::Gol)
        estado_ = indiceFase_ + 1 < fases_.size() ? EstadoPartida::FaseConcluida : EstadoPartida::Vitoria;
    else estado_ = tentativasRestantes() > 0 ? EstadoPartida::TentativaEncerrada : EstadoPartida::Derrota;
}

bool Partida::proximaTentativa() {
    if (estado_ != EstadoPartida::TentativaEncerrada) return false;
    // Reinicia a bola, preservando tentativas e o retorno fisico do goleiro.
    cobranca_.reiniciar();
    estado_ = EstadoPartida::Preparacao;
    return true;
}

void Partida::prepararFase() {
    tentativasUsadas_ = 0;
    cobranca_ = Cobranca{};
    ultimaCobranca_.reset();
    estado_ = EstadoPartida::Preparacao;
}

bool Partida::proximaFase() {
    if (estado_ != EstadoPartida::FaseConcluida || !podeContinuar()) return false;
    ++indiceFase_;
    prepararFase();
    return true;
}

bool Partida::reiniciarCampanha() {
    if ((estado_ != EstadoPartida::Vitoria && estado_ != EstadoPartida::Derrota) || !podeContinuar()) return false;
    indiceFase_ = 0;
    prepararFase();
    return true;
}

} // namespace falta
