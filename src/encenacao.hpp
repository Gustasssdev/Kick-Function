#pragma once
// Encenacao dos personagens: quais animacoes existem, quanto duram e, nas etapas
// seguintes, quando cada uma toca. Nao depende de OpenGL e nao altera regras,
// fisica da bola ou decisoes da IA do goleiro: so le o estado da partida.

#include <array>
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

} // namespace falta::cena
