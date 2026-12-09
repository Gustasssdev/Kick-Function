# Verificação da base de seis fases — v0.6

08/12/2026, contexto de Fortaleza. Windows local, PowerShell, G++ UCRT64 `16.2.0-4`, FreeGLUT `3.8.0-1`. Pasta com espaços e acentos.

## Compilação e núcleo

Executados `./build.ps1 -Test` e o teste gráfico do executável. Após reposicionar o aviso das patrulhas para não cobrir corredores, recompilação e nova campanha gráfica com `./build.ps1 -Smoke`. Para reproduzir tudo: `./build.ps1 -Test -Smoke`. C++17, `-O2 -Wall -Wextra -Wpedantic`, sem avisos.

```text
Build OK: build/kick-function.exe
PASS: 65 verificacoes de matematica, entrada, colisoes e fluxo.
SAVE_SAMPLE amplitude=2.8 frequency=1.5
PASS: 66 verificacoes de IA, colisao movel e equilibrio.
PASS: 66 verificacoes de fase, tentativas, vitoria e derrota.
WALL_STRAIGHT_SAMPLES=201/201
RIGHT_WALL_STRAIGHT_SAMPLES=201/201
PASS: 113 verificacoes de barreiras espelhadas e campanha real.
PASS: 229 verificacoes de movimento, momento da cobranca e seis fases.
```

Total: **539 verificações passaram**. As 402 retas amostradas integram duas verificações agregadas, sem soma adicional ao total.

A suíte nova cobre movimento periódico; colisão móvel com ciclo completo entre extremos livres; comparação do primeiro contato com amostragem densa independente; ordem entre vários móveis e entre gol/obstáculo; período inválido; relógio preservado ao preparar outra tentativa; espera gratuita; solução bloqueada em t=0 e gol em t=1 nas fases 4–6, a 30/60/144 atualizações/s.

Percorre também as seis fases reais a essas três taxas, com vitória somente após a sexta, três tentativas novas por fase, ciclo zerado ao avançar e reinício final. Derrota em cada avançada bloqueia quarta cobrança e reinicia pela frontal. As regressões das três introdutórias usam catálogo isolado explicitamente; a nova suíte verifica a campanha real completa.

## Janela real

```text
GL_VENDOR=Intel
GL_RENDERER=Intel(R) UHD Graphics
GL_VERSION=4.6.0 - Build 26.20.100.6911
SMOKE_PHASE1_COMPLETE=PASS
SMOKE_PHASE2_WALL=PASS
SMOKE_PHASE2_QUADRATIC_GOAL=PASS
SMOKE_PHASE3_WALL=PASS
SMOKE_PHASE3_QUADRATIC_GOAL=PASS
SMOKE_PHASE4_TIMED_GOAL=PASS
SMOKE_PHASE5_TIMED_GOAL=PASS
SMOKE_PHASE6_TIMED_GOAL=PASS
SMOKE_PHASE_DEFEAT=PASS
SMOKE_NO_FOURTH_SHOT=PASS
SMOKE_CAMPAIGN_RESTART=PASS
SMOKE_INPUT_AND_RESIZE=PASS
```

Teste abre janela e usa os mesmos callbacks de teclado/mouse: conclui introdução, configura parâmetros/mira das avançadas, mostra vista XZ, aguarda a janela do ciclo e cobra. Confirma gols, avanço e vitória na sexta. Reinicia e verifica entrada incompleta, defesa, três erros, quarta tentativa bloqueada, redimensionamento e novo reinício. Sem erros de OpenGL nos quadros verificados.

Capturas reais de framebuffer em 1280×820, convertidas de PPM para PNG. Vistas XZ e perspectiva foram conferidas visualmente; a identificação das patrulhas fica no canto inferior esquerdo para preservar a leitura dos corredores.

| Fase | Vista XZ | Perspectiva / momento da cobrança | Resultado |
|---|---|---|---|
| 4 | [corredores](fase04-v06-top.png) | [seno e patrulha](fase04-v06-curve.png) | [gol](fase04-v06-goal.png) |
| 5 | [contorno](fase05-v06-top.png) | [quadrática e duas patrulhas](fase05-v06-curve.png) | [gol](fase05-v06-goal.png) |
| 6 | [percurso](fase06-v06-top.png) | [seno e três patrulhas](fase06-v06-curve.png) | [vitória final](fase06-v06-goal.png) |

## Limites

Base funcional, sem avaliação manual de diversão/dificuldade das avançadas. Altura automática, modelos provisórios, sem menu/seleção de cobradores ou importação dos modelos de Gustavo. Movimentos somente laterais, periódicos e determinísticos; prévia não antecipa móveis. Uma máquina Windows verificada; entrada física, DPI/minimização, segundo PC e integração final pendentes. Relatório SBC e pacote ainda não concluídos. Nenhum envio novo ao GitHub nesta etapa.
