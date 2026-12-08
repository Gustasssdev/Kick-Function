#pragma once
// Personagens e cenario feitos no Blender (assets/models/). Cada funcao
// retorna false quando o modelo nao foi carregado, para o jogo desenhar a
// versao com primitivas no lugar.

namespace falta::models {

// Chamar uma vez, depois de criar a janela (precisa do contexto OpenGL).
// Procura assets/models a partir da pasta atual e de ate duas acima.
bool loadGameModels();
bool gameModelsLoaded();

// Cobrador olhando para o gol (-Z). kickSeconds < 0 = parado; >= 0 = tempo
// desde a saida da bola (a animacao comeca no quadro do contato com a bola).
bool drawShooter(double x, double z, double idleSeconds, double kickSeconds);
// Adversario parado olhando para o cobrador (+Z).
bool drawOpponent(double x, double z, double seconds);
// Adversario em patrulha lateral; direction > 0 anda para +X.
bool drawPatrol(double x, double z, double direction, double seconds);
// Goleiro olhando para o cobrador; lift = altura do salto reativo.
bool drawKeeper(double x, double z, double lift, double seconds);
// Arquibancadas atras do gol e nas laterais; celebrate em [0,1] faz a
// torcida pular (0 = parada).
bool drawStands(double celebrate, double seconds);

} // namespace falta::models
