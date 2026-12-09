#!/usr/bin/env bash
# Compilacao no Linux (Arch/CachyOS: sudo pacman -S --needed base-devel freeglut glu mesa;
# Ubuntu/Debian: sudo apt install build-essential freeglut3-dev).
#   ./build.sh          compila build/kick-function
#   ./build.sh --test   compila e roda as oito suites de testes
#   ./build.sh --smoke  compila e roda a verificacao grafica (--smoke-test)
#   ./build.sh --run    compila e abre o jogo
# No Windows, use compilar.ps1 (ou o atalho build.ps1).
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
COMUNS=(-std=c++17 -O2 -Wall -Wextra -Wpedantic)
NUCLEO=(src/mecanica.cpp src/goleiro.cpp src/partida.cpp src/apresentacao.cpp src/encenacao.cpp)
# src/audio.cpp contem a implementacao da miniaudio (~18 s para compilar): o objeto
# so e refeito quando audio.cpp, audio.hpp ou third_party/miniaudio.h mudam.
# -isystem: avisos de dentro da miniaudio nao entram na compilacao do jogo.
if [[ ! -f build/audio.o || src/audio.cpp -nt build/audio.o || src/audio.hpp -nt build/audio.o ||
      third_party/miniaudio.h -nt build/audio.o ]]; then
  g++ "${COMUNS[@]}" -isystem third_party -c src/audio.cpp -o build/audio.o
fi
g++ "${COMUNS[@]}" src/principal.cpp src/desenho_interface.cpp src/painel.cpp src/tela_inicial.cpp \
    src/obj_model.cpp src/game_models.cpp "${NUCLEO[@]}" build/audio.o \
    -lglut -lGLU -lGL -lpthread -lm -ldl -o build/kick-function
echo "Compilacao OK: build/kick-function"
for opcao in "$@"; do
  case "$opcao" in
    --test)
      for suite in mecanica goleiro partida disposicao_fases fases_avancadas altura previa_rastro apresentacao; do
        g++ "${COMUNS[@]}" "testes/testes_${suite}.cpp" "${NUCLEO[@]}" -o "build/${suite}-testes"
        if ! saida=$("./build/${suite}-testes" 2>&1); then
          printf '%s\n' "$saida"
          echo "Falha nos testes: ${suite}" >&2
          exit 1
        fi
        echo "Testes ${suite}: OK (${saida##*$'\n'})"
      done ;;
    # vblank_mode=0 (Mesa) e __GL_SYNC_TO_VBLANK=0 (NVIDIA): se a janela do teste ficar
    # encoberta ou em outra area de trabalho, a troca de quadros espera o vsync e trava.
    --smoke) vblank_mode=0 __GL_SYNC_TO_VBLANK=0 ./build/kick-function --smoke-test ;;
    --run) ./build/kick-function ;;
    *) echo "Opcao desconhecida: $opcao" >&2; exit 2 ;;
  esac
done
