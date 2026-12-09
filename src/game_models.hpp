#pragma once
// Personagens e cenario feitos no Blender (assets/models/). Cada funcao
// retorna false quando o modelo nao foi carregado, para o jogo desenhar a
// versao com primitivas no lugar.

#include "encenacao.hpp"

namespace falta::models {

// Chamar uma vez, depois de criar a janela (precisa do contexto OpenGL).
// Procura assets/models a partir da pasta atual e de ate duas acima.
bool loadGameModels();
bool gameModelsLoaded();

// Cobrador (verde) com origem em (x, 0, z), girado `yawDegrees` em torno de Y
// (o modelo olha para +Z; 180 = olhando para o gol). Animacoes em laco
// (parado, corrida) repetem; as demais seguram o ultimo quadro.
bool drawShooter(double x, double z, double yawDegrees, cena::Animacao animation, double seconds);
// Posicao do quadril do cobrador no instante `seconds` da animacao, na
// referencia do modelo (trajeto.txt, interpolado). Sem modelos: (0; 0,88; 0).
cena::PontoCena shooterHip(cena::Animacao animation, double seconds);
// Adversario parado olhando para o cobrador (+Z).
bool drawOpponent(double x, double z, double seconds);
// Adversario em patrulha lateral; direction > 0 anda para +X.
bool drawPatrol(double x, double z, double direction, double seconds);
// Goleiro olhando para o cobrador; lift = altura do salto reativo.
// animation: parado/lateral em laco, salto do quadro 1 (segura o ultimo).
// mirrored espelha em X (lateral para -X; GL_NORMALIZE corrige as normais).
bool drawKeeper(double x, double z, double lift, cena::AnimacaoGoleiro animation, double seconds, bool mirrored = false);
// Arquibancadas atras do gol e nas laterais; celebrate em [0,1] faz a
// torcida pular (0 = parada).
bool drawStands(double celebrate, double seconds);

} // namespace falta::models
