// Unico arquivo que compila a implementacao da miniaudio.
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#include "miniaudio.h"

#include "audio.hpp"

#include <fstream>
#include <iostream>
#include <map>
#include <memory>

namespace falta::audio {

namespace {

struct Estado {
    bool aberto = false, mudo = false;
    ma_engine motor{};
    std::unique_ptr<ma_sound> musica, ambiente;
    std::map<std::string, std::unique_ptr<ma_sound>> efeitos;
} estado;

bool existe(const std::string& caminho) { return static_cast<bool>(std::ifstream(caminho)); }

void liberar(std::unique_ptr<ma_sound>& som) {
    if (som) { ma_sound_uninit(som.get()); som.reset(); }
}
void liberarMusica() { liberar(estado.musica); }

std::unique_ptr<ma_sound> abrirFluxo(const std::string& caminho, bool laco) {
    auto som = std::make_unique<ma_sound>();
    const ma_uint32 opcoes = MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION;
    const ma_result r = ma_sound_init_from_file(&estado.motor, caminho.c_str(), opcoes, nullptr, nullptr, som.get());
    if (r != MA_SUCCESS) {
        std::cerr << "Audio: nao foi possivel abrir " << caminho << " (" << ma_result_description(r) << ").\n";
        return nullptr;
    }
    ma_sound_set_looping(som.get(), laco ? MA_TRUE : MA_FALSE);
    return som;
}

} // namespace

bool init() {
    if (estado.aberto) return true;
    ma_engine_config configuracao = ma_engine_config_init();
    const ma_result r = ma_engine_init(&configuracao, &estado.motor);
    if (r != MA_SUCCESS) {
        std::cerr << "Audio: dispositivo nao abriu (" << ma_result_description(r) << "); jogo segue sem som.\n";
        return false;
    }
    estado.aberto = true;
    ma_engine_set_volume(&estado.motor, estado.mudo ? 0.0f : 1.0f);
    return true;
}

void shutdown() {
    if (!estado.aberto) return;
    liberarMusica();
    liberar(estado.ambiente);
    for (auto& efeito : estado.efeitos) ma_sound_uninit(efeito.second.get());
    estado.efeitos.clear();
    ma_engine_uninit(&estado.motor);
    estado.aberto = false;
}

bool available() { return estado.aberto; }

std::string findSound(const std::string& nome) {
    for (std::string base : {"assets/sons/", "../assets/sons/", "../../assets/sons/"})
        if (existe(base + nome)) return base + nome;
    std::cerr << "Audio: assets/sons/" << nome << " nao encontrado; som ignorado.\n";
    return {};
}

bool playMusic(const std::string& caminho, bool laco) {
    if (!estado.aberto || caminho.empty()) return false;
    liberarMusica();
    auto som = abrirFluxo(caminho, laco);
    if (!som) return false;
    if (ma_sound_start(som.get()) != MA_SUCCESS) {
        std::cerr << "Audio: nao foi possivel tocar " << caminho << ".\n";
        ma_sound_uninit(som.get());
        return false;
    }
    estado.musica = std::move(som);
    return true;
}

void stopMusic(int fadeMs) {
    if (!estado.aberto || !estado.musica) return;
    if (fadeMs <= 0) { liberarMusica(); return; }
    // A miniaudio para o som ao fim do fade; o objeto e liberado na proxima troca ou no shutdown.
    ma_sound_stop_with_fade_in_milliseconds(estado.musica.get(), static_cast<ma_uint64>(fadeMs));
}

bool playAmbience(const std::string& caminho, float volume, int fadeInMs) {
    if (!estado.aberto || caminho.empty()) return false;
    liberar(estado.ambiente);
    auto som = abrirFluxo(caminho, true);
    if (!som) return false;
    ma_sound_set_volume(som.get(), volume);
    if (fadeInMs > 0) ma_sound_set_fade_in_milliseconds(som.get(), 0.0f, 1.0f, static_cast<ma_uint64>(fadeInMs));
    if (ma_sound_start(som.get()) != MA_SUCCESS) {
        std::cerr << "Audio: nao foi possivel tocar " << caminho << ".\n";
        ma_sound_uninit(som.get());
        return false;
    }
    estado.ambiente = std::move(som);
    return true;
}

void stopAmbience(int fadeMs) {
    if (!estado.aberto || !estado.ambiente) return;
    if (fadeMs <= 0) liberar(estado.ambiente);
    else ma_sound_stop_with_fade_in_milliseconds(estado.ambiente.get(), static_cast<ma_uint64>(fadeMs));
}

bool musicPlaying() { return estado.aberto && estado.musica && ma_sound_is_playing(estado.musica.get()); }

void playEffect(const std::string& caminho, float volume) {
    if (!estado.aberto || caminho.empty()) return;
    auto& efeito = estado.efeitos[caminho];
    if (!efeito) {
        auto som = std::make_unique<ma_sound>();
        const ma_uint32 opcoes = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION;
        const ma_result r = ma_sound_init_from_file(&estado.motor, caminho.c_str(), opcoes, nullptr, nullptr, som.get());
        if (r != MA_SUCCESS) {
            std::cerr << "Audio: nao foi possivel abrir " << caminho << " (" << ma_result_description(r) << ").\n";
            estado.efeitos.erase(caminho);
            return;
        }
        efeito = std::move(som);
    }
    ma_sound_stop(efeito.get());
    // Um fade de saida anterior deixaria o volume em zero e uma parada agendada.
    ma_sound_reset_stop_time_and_fade(efeito.get());
    ma_sound_set_volume(efeito.get(), volume);
    ma_sound_seek_to_pcm_frame(efeito.get(), 0);
    ma_sound_start(efeito.get());
}

void stopEffect(const std::string& caminho, int fadeMs) {
    if (!estado.aberto) return;
    auto efeito = estado.efeitos.find(caminho);
    if (efeito == estado.efeitos.end() || !ma_sound_is_playing(efeito->second.get())) return;
    if (fadeMs <= 0) ma_sound_stop(efeito->second.get());
    else ma_sound_stop_with_fade_in_milliseconds(efeito->second.get(), static_cast<ma_uint64>(fadeMs));
}

bool effectPlaying(const std::string& caminho) {
    if (!estado.aberto) return false;
    auto efeito = estado.efeitos.find(caminho);
    return efeito != estado.efeitos.end() && ma_sound_is_playing(efeito->second.get());
}

void setMuted(bool mudo) {
    estado.mudo = mudo;
    if (estado.aberto) ma_engine_set_volume(&estado.motor, mudo ? 0.0f : 1.0f);
}

bool muted() { return estado.mudo; }

} // namespace falta::audio
