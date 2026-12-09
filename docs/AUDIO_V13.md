# Áudio (v1.3)

09/12/2026, branch `modelos-blender`. O jogo ganhou música na tela inicial, torcida de fundo, som do chute, vinheta no gol e vaia no erro. Regras, mecânica e testes de lógica não mudaram.

## Biblioteca

[miniaudio](https://github.com/mackron/miniaudio) **0.11.26**, um único cabeçalho em `third_party/miniaudio.h`. A licença, à escolha entre domínio público e MIT-0, está em `third_party/miniaudio_LICENSE`. A biblioteca decodifica MP3, WAV e FLAC sem dependência extra.

- **Linux:** liga com `-lpthread -lm -ldl` e escolhe o backend em tempo de execução. Neste PC usou PulseAudio, a 48 kHz em estéreo.
- **Windows:** não precisa de bibliotecas extras (WASAPI/DirectSound carregados em tempo de execução).
- **Compilação:** só `src/audio.cpp` define `MINIAUDIO_IMPLEMENTATION`. O cabeçalho entra com `-isystem`, para os avisos internos da biblioteca não aparecerem com `-Wall -Wextra -Wpedantic`. Como essa compilação leva cerca de 18 s, o `build.sh` guarda `build/audio.o` e só o refaz quando `audio.cpp`, `audio.hpp` ou `miniaudio.h` mudam.

Não foi preciso recorrer ao SDL2_mixer: a miniaudio compilou sem avisos, abriu o dispositivo e decodificou os dois arquivos na primeira tentativa.

## Arquivos

| Arquivo no jogo | Original (`~/Documentos/Sons`) | Formato | Duração |
|---|---|---|---|
| `assets/sons/hino_inicio.mp3` | `intro-uefa-champions-league2.mp3` | MP3, 48 kHz, mono, 64 kbit/s | 18,6 s |
| `assets/sons/vinheta_gol.mp3` | `vinheta-de-gol-do-fox-sports.mp3` | MP3, 44,1 kHz, estéreo, 128 kbit/s | 15,7 s |
| `assets/sons/torcida_ambiente.mp3` | `the-sound-of-fans-cheering.mp3` | MP3, 44,1 kHz, estéreo | 23,3 s |
| `assets/sons/chute.mp3` | `football-pass-sound.mp3` | MP3, 44,1 kHz, estéreo | 0,6 s |
| `assets/sons/vaia.mp3` | `the-sound-of-a-disgruntled-crowd-of-fans-in-the-stadium-booing-the-referee-they-don39t-like.mp3` | MP3, 44,1 kHz, mono | 9,0 s |

Todos já eram MP3 e foram copiados sem conversão. Três deles trazem uma imagem de capa embutida, que a miniaudio ignora. São obras de terceiros: a abertura da UEFA Champions League, a vinheta de gol da Fox Sports e efeitos de torcida, chute e vaia. Foram fornecidas pela equipe para uso acadêmico e os direitos pertencem aos detentores. **O repositório no GitHub é público:** publicar esses arquivos nele os redistribui. Decidir antes do push (ver Pendências).

## Quando cada som toca

| Momento | Som |
|---|---|
| Abertura do jogo (tela inicial) | Hino em laço, em streaming. |
| JOGAR ou ENTER | O hino faz fade out de 1 s e a torcida entra com fade de 1,5 s. |
| Toda a partida | Torcida em laço, a 35% do volume, para os outros sons se destacarem. |
| Contato do pé com a bola (quadro 31 do chute) | Som do chute, uma vez. |
| Erro: bola na barreira, defesa ou fora (inclusive o terceiro erro) | Vaia, uma vez. |
| Próxima tentativa (R ou botão) | A vaia, se ainda estiver tocando, faz fade out de 1 s. |
| Início da faixa GOOOOOOOL!!! (gol confirmado) | Vinheta uma vez. Um novo gol reinicia a vinheta do começo. |
| Próxima fase ou reinício da campanha (R ou botão) | A vinheta (1,5 s) e a vaia (1 s), se ainda estiverem tocando, fazem fade out. |
| M, ou clique no indicador do canto inferior direito | Mudo geral (música e efeitos), na tela inicial e na partida. |

O indicador mostra **SOM [M]** com ondas em lima quando o som está ligado, **MUDO [M]** com um X e **SEM SOM [M]** quando o dispositivo não abriu. COMO JOGAR ganhou a linha da tecla M.

## Falhas

O jogo nunca trava nem fecha por causa do som:

- **Dispositivo que não abre:** aviso `Audio: dispositivo nao abriu (...)` no terminal; o indicador mostra SEM SOM.
- **Arquivo ausente:** aviso `Audio: assets/sons/<nome> nao encontrado; som ignorado.`
- **Arquivo inválido:** aviso `Audio: nao foi possivel abrir ...`.

Todas as funções de `audio.hpp` simplesmente não fazem nada sem dispositivo. `assets/sons` é procurado na pasta atual e em até duas acima, como `assets/models`.

No `--smoke-test` o dispositivo não é aberto (`Audio: desligado no --smoke-test`). O smoke confere isso e testa o mudo pela tecla M e pelo clique no indicador; o mudo funciona mesmo sem dispositivo.

## Código

- `src/audio.hpp/.cpp`, no namespace `falta::audio`:
  - `init()`, `shutdown()`, `available()`;
  - `findSound(nome)`;
  - `playMusic(caminho, laco)`, `stopMusic(fadeMs)`, `musicPlaying()`;
  - `playAmbience(caminho, volume, fadeInMs)`, `stopAmbience(fadeMs)`;
  - `playEffect(caminho, volume)`, `stopEffect(caminho, fadeMs)`, `effectPlaying(caminho)`;
  - `setMuted(bool)`, `muted()`.
- `src/principal.cpp`: abre o áudio e inicia o hino no `main` (fora do smoke). Faz o fade em `iniciarCampanha()`, toca a vinheta no mesmo quadro em que a faixa de gol começa e trata M e o clique no indicador. Encerra o áudio na saída do laço do GLUT.
- `src/desenho_interface.*`: `desenharIndicadorSom`. `apresentacao.hpp`: `som()` nas duas disposições.
- `build.sh` e `compilar.ps1` (atalho `build.ps1`) passam a compilar `src/audio.cpp`.

## Verificado

No CachyOS (Mesa, Intel Iris Xe, PulseAudio):

- `./build.sh --test`: oito suítes, 734 checagens, sem mudança.
- `./build.sh --smoke`: 22 etapas PASS.
- Execução normal: o jogo aparece no PulseAudio como fluxo ativo (`kick-function`, `miniaudio:0`).
- Sem `assets/sons`: só os avisos, e o jogo segue rodando.
- Fade da vinheta, num programa à parte com o dispositivo aberto e mudo: continua tocando no meio do fade, para no fim e toca de novo inteira no gol seguinte.

A audição do hino, do fade, da vinheta e do mudo fica para o teste manual. **Windows não testado.**

## Pendências

- Teste manual com som (roteiro abaixo) e compilação no Windows/MSYS2.
- Decidir se os MP3 vão para o GitHub público ou ficam só locais, com `assets/sons/*.mp3` no `.gitignore` e cópia manual no pacote de entrega.

## Roteiro de teste manual

1. `./build.sh --run`: a tela inicial abre com o hino em laço. Espere mais de 19 s para ouvir o reinício do laço.
2. Aperte M: o hino some e o indicador muda para MUDO. Aperte M de novo ou clique no indicador para voltar.
3. ENTER ou JOGAR: o hino diminui até sumir em cerca de 1 s e a torcida vai aparecendo ao fundo.
4. Aperte Espaço: o som do chute toca no momento em que o pé toca a bola, e não ao apertar a tecla.
5. Erre um chute: a vaia toca; ao apertar R, ela some aos poucos.
6. Faça o gol da fase 1: a vinheta da Fox toca quando a faixa GOOOOOOOL!!! entra. Ao fim da comemoração, aperte R ou o botão de próxima fase: a vinheta diminui até sumir em cerca de 1,5 s. No gol seguinte, ela volta a tocar inteira.
7. Na partida, com M ligado, faça outro gol: nada toca. Desligue o mudo e confira que o som volta.
8. Rode a partir de outra pasta sem `assets/sons`, ou renomeie a pasta: o terminal mostra os avisos e o jogo funciona em silêncio.
