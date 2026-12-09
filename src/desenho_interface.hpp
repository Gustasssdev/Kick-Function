#pragma once

#include "apresentacao.hpp"

#include <string>
#include <array>

namespace falta::tela {

struct Cor { float r, g, b; };
inline constexpr Cor fundo{.063f, .106f, .125f}, painel{.090f, .145f, .169f},
    superficieElevada{.125f, .196f, .220f}, borda{.204f, .278f, .298f},
    texto{.945f, .965f, .953f}, textoSecundario{.663f, .737f, .741f},
    verdeLima{.780f, .961f, .420f}, textoSobreLima{.090f, .141f, .047f},
    amarelo{1.0f, .855f, .502f}, azul{.522f, .808f, 1.0f}, vermelho{.882f, .494f, .459f};

// Atlas gerado em memoria a partir da fonte do FreeGLUT; nenhum arquivo/fonte externo.
void prepararFonte();
void liberarFonte();
double larguraTexto(const std::string& valor, double tamanho);
void escreverTexto(double x, double linhaBase, const std::string& valor, double tamanho = 16, bool negrito = false);
void preencher(Retangulo retangulo, Cor cor, double opacidade = 1.0);
void desenharSuperficie(Retangulo retangulo, Cor cor, double raio = 7);
void desenharContorno(Retangulo retangulo, Cor cor, float espessura = 1);
void definirCor(Cor cor);
void textoCentralizado(Retangulo retangulo, const std::string& valor, double tamanho = 16, bool negrito = false);
void desenharControle(Retangulo retangulo, const std::string& valor, bool selecionado = false, bool habilitado = true);

struct EstadoPainel {
    const std::array<std::string, 5>& entrada;
    bool abaAltura, recolhido, historicoAberto, mostrarRastro, entradaValida, selecionarTudo, diagnostico;
    int foco, campoInvalido, camera;
};
void desenharPainel(const DisposicaoInterface& disposicao, const Partida& partida, const ParametrosCobranca& parametros,
             const EstadoPainel& estado, const FaixaGol& comemoracao);

} // namespace falta::tela
