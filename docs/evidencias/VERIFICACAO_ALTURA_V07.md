# Verificação de cinco fases, altura e salto — v0.7

08/12/2026, Fortaleza. Windows local, PowerShell, G++ UCRT64 `16.2.0-4`, FreeGLUT `3.8.0-1`, pasta com espaços e acentos. Comando de verificação completa: `./build.ps1 -Test -Smoke`. Após ajustar espaçamento de rótulos do painel, recompilação e repetição gráfica com `./build.ps1 -Smoke`. C++17 `-O2 -Wall -Wextra -Wpedantic`, sem avisos.

## Núcleo

```text
Build OK: build/kick-function.exe
PASS: 65 verificacoes de matematica, entrada, colisoes e fluxo.
SAVE_SAMPLE amplitude=2.8 frequency=1.5
PASS: 66 verificacoes de IA, colisao movel e equilibrio.
PASS: 66 verificacoes de fase, tentativas, vitoria e derrota.
WALL_STRAIGHT_SAMPLES=201/201
PASS: 59 verificacoes de barreira lateral e campanha introdutoria.
PASS: 181 verificacoes de movimento, momento da cobranca e cinco fases.
PASS: 73 verificacoes de altura, travessao, chao e salto reativo.
```

**510 checagens passaram.** Amostragem de 201 retas integra uma checagem agregada, sem soma extra. Total menor que v0.6 acompanha retirada dos cenários redundantes; não representa falha de testes. Históricos preservados.

Cobertura nova: ordem de cinco fases; altura/salto limitados à terceira; A/B válidos e inválidos; ancoragem C=r; pico acima do travessão com chegada dentro da abertura; passagem externa e acima da cobertura; pouso pela raiz da função; prévia sem falso chão no horizonte; arcos baixo/alto/curto; contato no travessão; atraso/percepção antes do salto; uma elevação limitada por tentativa; aterrissagem/recuperação; bola alta central defendida somente com salto; colisão relativa em Y e volume elevado. Gols e defesas a 30/60/144 atualizações/s.

Campanha real completa 1→5 nessas taxas, vitória somente na quinta e derrotas em cada desafio posterior com reinício pela primeira. Regressões de patrulhas, relógio, entradas, colisões e primeira/lateral preservadas.

## Janela real

```text
GL_VENDOR=Intel
GL_RENDERER=Intel(R) UHD Graphics
GL_VERSION=4.6.0 - Build 26.20.100.6911
SMOKE_PHASE1_COMPLETE=PASS
SMOKE_PHASE2_WALL=PASS
SMOKE_PHASE2_QUADRATIC_GOAL=PASS
SMOKE_HEIGHT_INPUT=PASS
SMOKE_KEEPER_JUMP=PASS
SMOKE_CORNER_GOAL=PASS
SMOKE_PHASE4_TIMED_GOAL=PASS
SMOKE_PHASE5_TIMED_GOAL=PASS
SMOKE_PHASE_DEFEAT=PASS
SMOKE_NO_FOURTH_SHOT=PASS
SMOKE_CAMPAIGN_RESTART=PASS
SMOKE_INPUT_AND_RESIZE=PASS
```

Mesmos callbacks de teclado/mouse: passa pelas duas introdutórias, erra com arco baixo, testa A incompleto/Tab/atualização sem Enter/botões, ajusta A/B, mostra vista lateral e redimensiona para 1050×650. Cobra alta central, registra salto e defesa, prepara última tentativa preservando recuperação e altura ao trocar de função lateral, ajusta contorno e faz gol no canto na terceira tentativa. Avança pelas senoides e confirma vitória na quinta. Depois verifica regressões de defesa, derrota, quarta tentativa bloqueada e reinício. Sem erros OpenGL nos quadros verificados.

Capturas reais de framebuffer convertidas para PNG; vistas, controles e salto inspecionados:

| Evidência | Arquivo |
|---|---|
| Arco inicial baixo | [barreira](fase03-v07-wall.png) |
| Pico e descida no plano YZ | [vista lateral](fase03-v07-side.png) |
| Controles em 1050×650 | [redimensionamento](fase03-v07-resize.png) |
| Corpo/luvas elevados na defesa | [salto](fase03-v07-jump.png) |
| Curva lateral e altura | [perspectiva](fase03-v07-curve.png), [XZ](fase03-v07-top.png) |
| Gol no canto e avanço | [terceira](fase03-v07-goal.png) |
| Zigue-zague na quarta | [quarta](fase04-v07-goal.png) |
| Percurso combinado e vitória final | [quinta](fase05-v07-goal.png) |

## Limites

Avaliação manual de diversão/dificuldade ainda pendente. Modelos e poses procedurais; arquivos/animações finais do colega não importados. Corpo/luvas usam volume único aproximado. Altura ajustável e salto somente na terceira. Menu/seleção de cobradores, segundo Windows, DPI/minimização, entrada física, relatório SBC e pacote final pendentes. Nenhum envio novo ao GitHub.

## Publicação posterior em 08/12

Após o registro de implementação acima, a dupla solicitou envio ao GitHub e guia para o colega começando no Blender. Seis suítes recompiladas por `./build.ps1 -Test`, novamente com 510 checagens aprovadas. Mecânica não alterada nesta etapa; guia, links e regra de modelos OBJ acrescentados. Checkpoint `821231b8025e7ebfb2c011c0274805382aff4ff7` publicado na `main`, SHA remota conferida. Ver [guia de modelagem](../GUIA_MODELAGEM.md). Esta confirmação documental acompanha em commit posterior; originais e compilados continuam fora do Git.
