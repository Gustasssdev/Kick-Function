#pragma once

#include "apresentacao.hpp"

#include <string>
#include <array>
#include <vector>

namespace falta::tela {

struct Cor { float r, g, b; };
inline constexpr Cor fundo{.063f, .106f, .125f}, painel{.090f, .145f, .169f},
    superficieElevada{.125f, .196f, .220f}, borda{.204f, .278f, .298f},
    texto{.945f, .965f, .953f}, textoSecundario{.663f, .737f, .741f},
    verdeLima{.780f, .961f, .420f}, textoSobreLima{.090f, .141f, .047f},
    amarelo{1.0f, .855f, .502f}, azul{.522f, .808f, 1.0f}, vermelho{.882f, .494f, .459f};
// Paleta da interface v1.1 (prévia aprovada): grafite #1B2227, borda #2E3840, lima #C6F35A.
inline constexpr Cor grafite{.106f, .133f, .153f}, grafiteEscuro{.071f, .094f, .110f},
    grafiteClaro{.153f, .184f, .208f}, bordaGrafite{.180f, .220f, .251f},
    lima{.776f, .953f, .353f}, cinzaRotulo{.604f, .643f, .671f};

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

// Escala logica -> pixels do quadro atual; espessuras de linha sao dadas em pixels pelo OpenGL.
void definirEscalaTela(double escala);
// Texto com espacamento extra entre letras (rotulos em caixa alta).
double larguraEspacada(const std::string& valor, double tamanho, double espacamento);
void escreverEspacado(double x, double linhaBase, const std::string& valor, double tamanho, bool negrito, double espacamento);
// Letras vetoriais do FreeGLUT (somente ASCII), condensadas na horizontal para titulos grandes.
double larguraTraco(const std::string& valor, double alturaMaiuscula, double condensacao = .78, double espacamento = 0);
void escreverTraco(double x, double linhaBase, const std::string& valor, double alturaMaiuscula,
                   double condensacao = .78, double espessura = 3, double espacamento = 0);
void tracoCentralizado(Retangulo retangulo, const std::string& valor, double alturaMaiuscula,
                       double condensacao = .78, double espessura = 3, double espacamento = 0);
// Retangulo arredondado com escolha dos cantos superiores/inferiores e opacidade.
void desenharPainelArredondado(Retangulo retangulo, Cor cor, double raio, bool cantosSuperiores = true,
                               bool cantosInferiores = true, double opacidade = 1.0);
void contornarPainelArredondado(Retangulo retangulo, Cor cor, double raio, bool cantosSuperiores = true,
                                bool cantosInferiores = true, float espessura = 1, bool bordaSuperior = true);
struct Ponto2D { double x, y; };
void preencherPoligono(const std::vector<Ponto2D>& pontos, Cor cor, double opacidade = 1.0); // poligono convexo
void contornarPoligono(const std::vector<Ponto2D>& pontos, Cor cor, float espessura = 1);
// Tecla desenhada (ENTER, ESC, F...); "<>" desenha as setas esquerda/direita.
void desenharTecla(Retangulo retangulo, const std::string& rotulo, bool destaque = false);
void desenharSetaBaixo(double cx, double cy, double tamanho, Cor cor, bool paraCima = false);
// Alto-falante com ondas (som ligado) ou com X (mudo/sem dispositivo) e o texto do estado.
void desenharIndicadorSom(Retangulo retangulo, bool disponivel, bool mudo);

struct EstadoPainel {
    const std::array<std::string, 5>& entrada;
    int menuAberto; // semMenu, menuFuncao ou indice do campo
    bool historicoAberto, mostrarRastro, entradaValida, selecionarTudo, diagnostico;
    int foco, campoInvalido, camera;
    // Posicao da bola projetada na tela (coordenadas logicas) para o circulo de mira.
    bool bolaVisivel; double bolaX, bolaY, raioBola;
    // Corrida do cobrador antes do contato: a partida ainda esta em preparacao,
    // mas a edicao e o novo chute ficam bloqueados.
    bool corridaChute = false;
    // Som: dispositivo aberto e mudo (tecla M).
    bool somDisponivel = false, somMudo = false;
};
void desenharPainel(const DisposicaoInterface& disposicao, const Partida& partida, const ParametrosCobranca& parametros,
             const EstadoPainel& estado, const FaixaGol& comemoracao);

} // namespace falta::tela
