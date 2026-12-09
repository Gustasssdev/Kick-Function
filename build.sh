#!/usr/bin/env bash
# Linux: ./build.sh [--test | --smoke | --run]. Dependencias: freeglut, glu, mesa. Windows: compilar.ps1.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
COMUNS=(-std=c++17 -O2 -Wall -Wextra -Wpedantic)
NUCLEO=(src/mecanica.cpp src/goleiro.cpp src/partida.cpp src/apresentacao.cpp src/encenacao.cpp)
# audio.o (miniaudio, ~18 s) so e recompilado quando o audio muda.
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
    # Sem vsync: com a janela encoberta, a troca de quadros travaria o teste.
    --smoke) vblank_mode=0 __GL_SYNC_TO_VBLANK=0 ./build/kick-function --smoke-test ;;
    --run) ./build/kick-function ;;
    *) echo "Opcao desconhecida: $opcao" >&2; exit 2 ;;
  esac
done
