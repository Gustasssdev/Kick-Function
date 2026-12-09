#pragma once
// Som do jogo com a miniaudio (third_party/miniaudio.h): uma musica por vez
// (com laco e fade) e efeitos curtos. Toda falha (sem dispositivo, arquivo
// ausente ou formato invalido) so imprime um aviso: o jogo segue em silencio.

#include <string>

namespace falta::audio {

// Abre o dispositivo padrao. Retorna false (com aviso) se nao abrir.
bool init();
void shutdown();
bool available();                 // dispositivo aberto

// Procura assets/sons/<nome> na pasta atual e em ate duas acima.
// Retorna vazio (com aviso) se nao achar.
std::string findSound(const std::string& name);

// Toca `path` como musica (streaming), trocando a anterior.
bool playMusic(const std::string& path, bool loop);
// Para a musica com fade de `fadeMs` milissegundos (0 = imediato).
void stopMusic(int fadeMs);
bool musicPlaying();
// Som de fundo em laco (torcida), independente da musica, com fade de entrada.
bool playAmbience(const std::string& path, float volume, int fadeInMs);
void stopAmbience(int fadeMs);
// Toca um efeito do comeco; repetir o mesmo arquivo reinicia o efeito.
void playEffect(const std::string& path, float volume = 1.0f);
// Para o efeito com fade de `fadeMs` milissegundos (0 = imediato), se estiver tocando.
void stopEffect(const std::string& path, int fadeMs);
bool effectPlaying(const std::string& path);

// Mudo geral (musica e efeitos). Vale mesmo sem dispositivo.
void setMuted(bool muted);
bool muted();

} // namespace falta::audio
