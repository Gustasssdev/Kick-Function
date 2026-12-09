#pragma once
// Modelos do Blender. Retornam false sem modelos (o jogo usa primitivas).

#include "encenacao.hpp"

namespace falta::models {

// Depois de criar a janela; procura assets/models ate duas pastas acima.
bool loadGameModels();
bool gameModelsLoaded();

// Cobrador girado em Y (o modelo olha para +Z; 180 = para o gol).
bool drawShooter(double x, double z, double yawDegrees, cena::Animacao animation, double seconds);
// Quadril na referencia do modelo (trajeto.txt, interpolado).
cena::PontoCena shooterHip(cena::Animacao animation, double seconds);
// Adversario parado olhando para o cobrador (+Z).
bool drawOpponent(double x, double z, double seconds);
// Adversario em patrulha lateral; direction > 0 anda para +X.
bool drawPatrol(double x, double z, double direction, double seconds);
// Goleiro; lift = altura do salto; mirrored espelha em X.
bool drawKeeper(double x, double z, double lift, cena::AnimacaoGoleiro animation, double seconds, bool mirrored = false);
// Arquibancadas atras do gol e nas laterais; celebrate em [0,1] faz a
// torcida pular (0 = parada).
bool drawStands(double celebrate, double seconds);

} // namespace falta::models
