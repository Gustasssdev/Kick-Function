# Animações do jogador e do goleiro (v1.2)

09/12/2026, branch `modelos-blender`. Integração das animações v2 geradas por `tools/blender/jogador.py`. Regras, fases, mecânica da bola e IA do goleiro **não mudaram**: as animações só leem o estado da partida. A única mudança de tempo visível é que a bola sai 1,25 s depois do Espaço, no contato do pé. A contagem de tentativas e a simulação continuam as mesmas.

## Geração

Blender 3.6.23 (`~/.local/bin/blender-3.6 --background --python tools/blender/jogador.py`), saída terminando em `VERIFICACAO: OK`. Cada pasta tem `nome0001.obj`… e `trajeto.txt`. Cada linha `quadro x y z` dá a posição do quadril em coordenadas OpenGL, relativa à origem do modelo, que olha para +Z. A cena completa está em `assets/blend/jogador.blend`.

## Animações e quando tocam

| Papel | Animação | Quadros | Quando toca |
|---|---|---|---|
| Cobrador | `parado` | 49 (laço) | Antes do chute. Também é usada pelos adversários fixos, em vermelho. |
| Patrulha | `corrida` | 17 (laço) | Patrulhas das fases 4 e 5, em laranja. |
| Cobrador | `chute` | 50 | Começa no Espaço ou no botão. A bola sai no quadro 31, que dá 1,25 s; no fim a animação segura a pose. |
| Cobrador | `comemoracao_pele` | 56 | Gol, com **40%** de chance. |
| Cobrador | `comemoracao_mortal` | 60 | Gol, **15%**. |
| Cobrador | `comemoracao_siu` | 58 | Gol, **15%**. A câmera fica atrás do jogador. |
| Cobrador | `comemoracao_joelhos` | 62 | Gol, **15%**. |
| Cobrador | `comemoracao_bracos` | 58 | Gol, **15%**. |
| Cobrador | `derrota_agachado` | 84 | Erro sem gol, **50%**. |
| Cobrador | `derrota_cabisbaixo` | 94 | Erro sem gol, **50%**. |
| Cobrador | `derrota_deitado` | 74 | Terceiro erro da fase, que é a derrota da campanha. |
| Goleiro | `parado` | 25 (laço) | Quando \|velocidade lateral\| ≤ 0,3 m/s. |
| Goleiro | `lateral` | 13 (laço) | Quando \|velocidade lateral\| > 0,3 m/s. A animação anda para +X; para −X é espelhada com `glScaled(-1,1,1)`. |
| Goleiro | `salto` | 21 | Fase 3, enquanto `noAr()`, a partir do quadro 1. A altura continua vindo de `elevacao()`. |
| Goleiro | `defesa` | 36 | Carregada, mas não usada: o goleiro do jogo não mergulha. |

Nos laços o último quadro, cópia do primeiro, é pulado. As animações tocadas uma vez seguram o último quadro até a próxima tentativa, a troca de fase ou o reinício.

## Comportamento

- **Chute com corrida.**
  - O cobrador parado fica em `(bola.x − 0,82; bola.z + 2,80)`, girado 180°.
  - O passo do relógio é dividido no contato, para a bola sair exatamente em 1,25 s.
  - Durante a corrida ficam bloqueados os chips, os painéis, Tab, F, T, a mira e um novo chute.
  - A vista do cobrador começa atrás dele, acompanha o quadril durante a corrida e depois segue a bola.
- **Comemoração.**
  - Parte do quadril do último quadro do chute e corre na diagonal, rumo ao gol, para a lateral mais próxima: x < 0 vai para a esquerda (guinada −135°), senão para a direita (135°).
  - Câmera automática:
    - Segue o quadril, com suavização. O olho fica a 4 m e 1,5 m de altura, na diagonal da frente do jogador, do lado da lateral.
    - No siu ela fica atrás.
    - Adversários entre a câmera e o jogador não são desenhados. Isso é só desenho; as colisões não mudam.
  - A faixa GOOOOOOOL!!! e o bloqueio de R/continuar duram a comemoração: de 2,29 a 2,54 s, contra 2 s antes. Depois a câmera volta à vista escolhida.
  - A faixa subiu para o terço superior, com fundo menos escurecido, para não cobrir o jogador.
- **Derrota.**
  - A animação toca no ponto onde o chute terminou, com o jogador olhando o gol.
  - Câmera fixa de frente, na diagonal de 40°, a 3,5 m e 1,3 m de altura, enquanto a animação toca.
  - No deitado a câmera fica a 2 m de altura e a mira desce com o quadril, para o corpo ficar acima do cartão "FIM DAS TENTATIVAS".
  - R/continuar seguem liberados como antes.
- **Carregamento.** A tela inicial mostra "Carregando..." no lugar do JOGAR até os 15 conjuntos carregarem, em cerca de 0,4 s neste PC. ENTER e JOGAR esperam o fim.

## Código

- `src/encenacao.hpp/.cpp` (sem OpenGL; namespace `falta::cena`):
  - catálogo das animações;
  - `CorridaChute`, `Encenacao` e `AnimadorGoleiro`;
  - sorteios `sortearComemoracao` e `sortearDerrota`;
  - `paraMundo` e as câmeras `olhoComemoracao`, `olhoDerrota` e `alvoDerrota`.
- `src/obj_model.*`: `loadTrajectory()` lê o `trajeto.txt`; `Animation::trajectory()` o expõe.
- `src/game_models.*`: carrega tudo, com as cores por papel. As funções `drawShooter(x, z, guinada, animação, t)`, `shooterHip()` e `drawKeeper(…, animação, t, espelhado)`.
- `src/principal.cpp`: estado da corrida e da encenação, `edicaoLiberada()`, câmera 4 (encenação) e as etapas novas do smoke.
- `src/apresentacao.*`: `FaixaGol` com duração variável (`duracaoPadrao` = 2 s).

## Mudanças no `--smoke-test`

O teste chutava e conferia as tentativas no mesmo quadro. Agora:

- **Verificações no contato:** as que dependem da saída da bola rodam quando ela sai, no quadro 31, com as **mesmas condições**. Antes disso, o teste confere que a corrida começou sem lançar a bola e sem consumir tentativa.
- **Fases 4 e 5:** o Espaço é apertado 1,25 s antes, no ciclo 3,75 s, para a bola sair no mesmo ponto do ciclo das patrulhas (1,0 s). Uma checagem nova confere esse ciclo.
- **Corrida bloqueada:** a cada corrida, o teste tenta editar, abrir painel, usar Tab ou F, mudar a mira e chutar de novo, e confere que nada mudou.
- **Animações:** comemorações numa sequência fixa, uma por gol, cobrindo as cinco; derrotas alternando agachado e cabisbaixo; goleiro lateral e espelhado observados.
- **Etapas novas:** `SMOKE_KICK_RUNUP`, `SMOKE_KEEPER_ANIMATION`, `SMOKE_GOAL_ANIMATION` e `SMOKE_DEFEAT_ANIMATION`. Agora são 22 etapas.
- **Capturas:** a nova `smoke-title-loading.ppm`. As capturas de gol e de erro agora mostram as câmeras automáticas.

## Verificado

No CachyOS (Mesa, Intel Iris Xe, sessão gráfica real):

- `./build.sh --test`: oito suítes, **734 checagens**; a de apresentação passou de 124 para 168.
- `./build.sh --smoke`: **22 etapas PASS**, em cerca de 3.700 quadros de um limite de 4.000.

As capturas foram conferidas a olho: corrida na vista do cobrador, as cinco comemorações, as três derrotas e o goleiro lateral, espelhado e saltando.

**Não testado no Windows.** O `compilar.ps1` recebeu `src/encenacao.cpp`.

## Roteiro de teste manual

Rode `./build.sh --run` (no Windows, `./executar.ps1`). Os sorteios são aleatórios: repita gols e erros até ver cada animação.

1. **Carregamento:** ao abrir, JOGAR mostra "Carregando..." por um instante; ENTER durante esse tempo não inicia.
2. **Parado:** na vista do cobrador, o jogador respira atrás e à esquerda da bola, sem engasgo no fim do laço. Os adversários vermelhos respiram fora de sincronia.
3. **Chute:** aperte Espaço. A corrida dura 1,25 s e a bola sai quando o pé a toca. Durante a corrida, F, Tab, setas, chips e um novo Espaço não fazem nada, e o placar só conta a tentativa quando a bola sai. Depois do toque o jogador termina o movimento e fica parado. Confira também nas vistas 3D, de cima e de lado (V).
4. **Corrida (patrulha):** na fase 4 ou 5, as patrulhas laranja correm viradas para o lado em que andam.
5. **Goleiro:**
   - Parado em laço.
   - Ao se deslocar para a direita (+X) dá passos laterais; para a esquerda, os mesmos passos espelhados.
   - Na fase 3, no salto, agacha, sobe com os braços erguidos e pousa; o corpo e as luvas acompanham a caixa de colisão (D mostra os volumes).
6. **Comemorações** (faça gols até ver as cinco):
   - **Pelé** (a mais frequente): soco no ar.
   - **Mortal:** salto mortal.
   - **Siu:** câmera atrás, giro de 180° e pose de frente.
   - **Joelhos:** escorrega de joelhos.
   - **Braços:** braços abertos.

   Em todas, o jogador corre na diagonal para a lateral mais próxima, a câmera o acompanha de frente, a faixa dura até o fim da comemoração e R/continuar só liberam depois. Em seguida a vista anterior volta.
7. **Derrotas:**
   - Erre de propósito: o jogador fica agachado ou cabisbaixo onde terminou o chute, com a câmera de frente e na diagonal; depois a vista volta.
   - Erre as três tentativas de uma fase: ele cai deitado, visível acima do cartão "FIM DAS TENTATIVAS".
   - R continua funcionando como antes.
8. **Sem regressão:** tentativas, avanço de fase, vitória na quinta e reinício da campanha seguem iguais.

## Pendências

- Avaliação manual pelo roteiro acima.
- Teste no Windows/MSYS2.
- Nas fases 4 e 5 a corrida da comemoração atravessa adversários fixos, porque o modelo não desvia.
