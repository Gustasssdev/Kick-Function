#pragma once

#include "mecanica.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace falta {

struct PoliticaPrevia {
    double inicioDesvanecimento = 1.2;
    double fim = 1.2;
};

double opacidadePrevia(const PoliticaPrevia& politica, double progresso);
bool trechoPreviaVisivel(const PoliticaPrevia& politica, double progresso);

struct DefinicaoFase {
    std::string id = "frontal";
    std::string titulo = "Cobranca frontal";
    std::string dica = "Ajuste a funcao e a mira";
    Cenario cenario;
    ParametrosCobranca parametrosIniciais;
    int tentativas = 3;
    PoliticaPrevia previa;
};

struct RegistroCobranca {
    ParametrosCobranca parametros;
    double instanteLancamento = 0.0;
    int tentativa = 0;
    Evento resultado;
    std::vector<Vetor3> pontos;
};

// Catalogo jogavel; as fases restantes entram como novas definicoes.
std::vector<DefinicaoFase> criarCampanhaInicial();

enum class EstadoPartida { Preparacao, BolaEmVoo, TentativaEncerrada, FaseConcluida, Vitoria, Derrota };

// Regras da campanha: fases, tentativas e passagem de um resultado para o proximo estado.
// A simulacao pertence a Cobranca; o painel apenas consulta estas regras.
class Partida {
public:
    explicit Partida(std::vector<DefinicaoFase> fases = criarCampanhaInicial());
    const DefinicaoFase& fase() const { return fases_[indiceFase_]; }
    std::size_t indiceFase() const { return indiceFase_; }
    std::size_t quantidadeFases() const { return fases_.size(); }
    int tentativasUsadas() const { return tentativasUsadas_; }
    int tentativasRestantes() const { return fase().tentativas - tentativasUsadas_; }
    EstadoPartida estado() const { return estado_; }
    const Cobranca& cobranca() const { return cobranca_; }
    const std::optional<RegistroCobranca>& ultimaCobranca() const { return ultimaCobranca_; }
    bool podeEditar() const { return estado_ == EstadoPartida::Preparacao; }
    bool podeCobrar() const;
    bool podeContinuar() const;
    bool iniciarCobranca(const ParametrosCobranca& parametros);
    void avancar(double segundos);
    bool proximaTentativa();
    bool proximaFase();
    bool reiniciarCampanha();
private:
    void prepararFase();
    std::vector<DefinicaoFase> fases_;
    std::size_t indiceFase_ = 0;
    int tentativasUsadas_ = 0;
    EstadoPartida estado_ = EstadoPartida::Preparacao;
    Cobranca cobranca_;
    std::optional<RegistroCobranca> ultimaCobranca_;
};

} // namespace falta
