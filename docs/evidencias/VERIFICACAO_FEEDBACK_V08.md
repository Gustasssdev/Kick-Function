# Verificação da prévia gradual e do rastro — v0.8

08/12/2026, Fortaleza. Windows local/PowerShell, G++ UCRT64 `16.2.0-4`, FreeGLUT `3.8.0-1`, pasta com espaços/acentos.

## Núcleo e geometria

Executado `./build.ps1 -Test`; depois `./build.ps1 -Smoke` para o fluxo gráfico. Após pequenos ajustes de texto da legenda/dica, recompilação e repetição gráfica. Para reproduzir tudo: `./build.ps1 -Test -Smoke`. C++17 com `-O2 -Wall -Wextra -Wpedantic`, sem avisos.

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
PASS: 56 verificacoes de previa gradual, rastro real e quinta irregular.
```

**566 checagens passaram**, sendo 56 novas. As 201 direções retas integram uma checagem agregada, sem soma extra.

Nova suíte cobre: prévia completa nas duas primeiras; limites decrescentes/anteriores ao gol nas seguintes; opacidade monotônica/tracejado; dados cortados sem marcador futuro; alcance independente da qualidade da jogada; rastro incremental e contato final exato; parâmetros congelados/instante/tentativa; manutenção entre tentativas; entrada inválida preservando registro; substituição por novo chute; limpeza ao avançar/reiniciar; amostragem independente do FPS; quarta preservada; quinta fixa/irregular e alternativa de solução. Regressões incluem campanha real de cinco fases a 30/60/144 atualizações/s, alturas/salto e patrulhas.

O arranjo final também foi conferido para que a faixa completa das patrulhas não atravesse os volumes dos jogadores fixos. Duas posições foram afastadas durante a revisão; a referência e a alternativa continuaram marcando na verificação final.

Quinta: referência amplitude4/frequência2,25/mira−2° marca em t=1 e encontra patrulha em t=0. Alternativa amplitude3,5/frequência2,25/mira−4° em t=1 também marca. A disposição estática é fixa, com 24 jogadores; não há verificação por tipo de função nem sorteio de resultado.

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
SMOKE_PHASE5_IRREGULAR=PASS
SMOKE_PHASE_DEFEAT=PASS
SMOKE_NO_FOURTH_SHOT=PASS
SMOKE_CAMPAIGN_RESTART=PASS
SMOKE_INPUT_AND_RESIZE=PASS
SMOKE_PREVIEW_AND_HISTORY=PASS
```

Mesmos callbacks de teclado/mouse: duas introdutórias, erro baixo na terceira, nova altura com histórico preservado, H ocultando e botão restaurando sem apagar/consumir tentativa, vistas YZ/XZ/3D com o mesmo limite, redimensionamento 1050×650, salto/defesa, contorno/gol, quarta e quinta, derrota e reinício. Verifica registro atual sem futuro, parâmetros anteriores intactos e limpeza ao mudar de fase/reiniciar. Sem erros OpenGL nos quadros verificados.

Capturas reais de framebuffer, convertidas de PPM para PNG e conferidas visualmente:

| Evidência | Arquivo |
|---|---|
| Tutorial com prévia completa | [primeira](previa-v08-tutorial.png) |
| Prévia nova e tentativa anterior no plano YZ | [comparação](previa-v08-side-history.png) |
| Rastro oculto com registro preservado | [H](previa-v08-hidden.png) |
| Mesmo alcance na vista XZ | [XZ](previa-v08-top-history.png) |
| Última defesa em azul e nova curva parcial | [perspectiva](previa-v08-3d-history.png) |
| Painel/legenda em 1050×650 | [redimensionamento](previa-v08-resize.png) |
| Quarta com corredores preservados | [quarta](fase04-v08-top.png) |
| Quinta irregular e prévia menor | [quinta XZ](fase05-v08-top.png), [3D](fase05-v08-curve.png) |
| Vitória na quinta | [resultado](fase05-v08-goal.png) |

## Limites e continuidade

Avaliação manual de dificuldade/diversão ainda necessária. Corredores da quarta preservados; somente a quinta foi redistribuída. H é preferência visual; não altera colisão/IA ou resultados. Um único registro, sem salvar histórico entre execuções. Modelos procedurais, importação/animações/menu/seleção, segundo PC, DPI/minimização/entrada física, relatório e pacote pendentes.

## Publicação em 08/12

Usuário solicitou envio da versão atual. Recompilação direta encontrou acesso negado ao sobrescrever `build/kick-function.exe`; foi usada saída isolada em `build/publicacao-v08/`, com os mesmos fontes, C++17 e flags. Jogo compilado e sete suítes recompiladas/executadas: **566 checagens passaram novamente**. Mecânica não alterada nesta etapa; a validação gráfica acima continua sendo a execução da implementação v0.8.

Checkpoint `83fbae6570b84c4a64914baaa0e1428ac877df64` publicado na `main`, push e SHA remota confirmados. Código, testes, documentação e capturas incluídos; compilados, temporários e materiais originais excluídos. Confirmação documental em commit posterior.
