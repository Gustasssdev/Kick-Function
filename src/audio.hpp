#pragma once
// Som com miniaudio. Falhas so imprimem um aviso; o jogo segue em silencio.

#include <string>

namespace falta::audio {

// Abre o dispositivo padrao; false se nao abrir.
bool init();
void shutdown();
bool available();                 // dispositivo aberto

// Procura assets/sons/<nome> na pasta atual e em ate duas acima; vazio se nao achar.
std::string findSound(const std::string& name);

// Musica em streaming; substitui a anterior.
bool playMusic(const std::string& path, bool loop);
// fadeMs = 0 para imediatamente.
void stopMusic(int fadeMs);
bool musicPlaying();
// Som de fundo em laco, independente da musica.
bool playAmbience(const std::string& path, float volume, int fadeInMs);
void stopAmbience(int fadeMs);
// Efeito do inicio; repetir o mesmo arquivo o reinicia.
void playEffect(const std::string& path, float volume = 1.0f);
// Para o efeito, se estiver tocando, com fade opcional.
void stopEffect(const std::string& path, int fadeMs);
bool effectPlaying(const std::string& path);

// Mudo geral; funciona mesmo sem dispositivo.
void setMuted(bool muted);
bool muted();

} // namespace falta::audio
