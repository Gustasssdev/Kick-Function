# Verificação da barreira lateral e campanha — v0.4

Data: 04/12/2026, contexto de Fortaleza. Windows local, PowerShell, pasta original com espaços e acentos. G++ UCRT64 `16.2.0-4`, FreeGLUT `3.8.0-1`.

## Núcleo e geometria

Comando: `./build.ps1 -Test -Smoke`. Compilação C++17 com `-O2 -Wall -Wextra -Wpedantic`, sem avisos no registro.

```text
Build OK: build/kick-function.exe
PASS: 65 verificacoes de matematica, entrada, colisoes e fluxo.
SAVE_SAMPLE amplitude=2.8 frequency=1.5
PASS: 66 verificacoes de IA, colisao movel e equilibrio.
PASS: 66 verificacoes de fase, tentativas, vitoria e derrota.
WALL_STRAIGHT_SAMPLES=201/201
PASS: 56 verificacoes de barreira, origem lateral e campanha real.
```

Total: **253 verificações passaram**. As 201 rotas amostradas fazem parte de uma verificação agregada da nova suíte, não são somadas novamente ao total.

A nova suíte cobre: duas fases reais no catálogo; origem lateral e ancoragem da bola; translação sem alterar forma/altura/domínio; parâmetros do goleiro preservados; reta para o mesmo alvo bloqueada; amostragem da abertura; margem externa da quadrática; prévia ancorada e livre da barreira; progressão real 1→2, bloqueio da reta e gol quadrático a 30/60/144 atualizações por segundo; reinício após vitória e após derrota na segunda fase.

As regressões isoladas da primeira fase usam um catálogo explícito com apenas a fase frontal, preservando os testes de vitória na última fase e do gol na terceira tentativa. Os testes de layout validam o catálogo real com duas fases; não se confunde mais progressão fictícia com conteúdo jogável.

Resultado geométrico reproduzido: a=8, mira=-11,5°, X inicial=-6 e Z inicial=24; a bola passa por fora e faz gol com a IA ativa. A reta para o mesmo alvo no plano do gol (mira aproximada +7,40°) colide com a extremidade externa da barreira. A amostragem numérica não é prova sobre todos os parâmetros contínuos.

## Janela real e fluxo

```text
GL_VENDOR=Intel
GL_RENDERER=Intel(R) UHD Graphics
GL_VERSION=4.6.0 - Build 26.20.100.6911
SMOKE_PHASE1_COMPLETE=PASS
SMOKE_PHASE2_WALL=PASS
SMOKE_PHASE2_QUADRATIC_GOAL=PASS
SMOKE_PHASE_DEFEAT=PASS
SMOKE_NO_FOURTH_SHOT=PASS
SMOKE_CAMPAIGN_RESTART=PASS
SMOKE_INPUT_AND_RESIZE=PASS
```

O teste abre a janela real e usa os mesmos callbacks de teclado/mouse. Percorre a primeira fase, clica em “Próxima fase”, verifica origem/câmera/contador da lateral, dispara uma reta bloqueada, configura a=8 e mira=-11,5° pelos controles, mostra a vista XZ e marca com a quadrática. Depois reinicia a campanha pela primeira fase e verifica entradas incompletas, defesa, três erros/derrota, bloqueio da quarta tentativa, redimensionamento e novo reinício. Nenhum erro foi relatado por `glGetError()` nos quadros verificados.

Capturas reais de framebuffer, convertidas de PPM para PNG e inspecionadas:

| Evidência | Arquivo |
|---|---|
| Barreira e reta inicial bloqueada | [fase02-v04-wall.png](fase02-v04-wall.png) |
| Quadrática na vista XZ | [fase02-v04-top.png](fase02-v04-top.png) |
| Contorno externo em perspectiva | [fase02-v04-curve.png](fase02-v04-curve.png) |
| Gol com a quadrática e goleiro ativo | [fase02-v04-goal.png](fase02-v04-goal.png) |

O [desenho matemático](fase02-barreira-desenho.png) é um diagrama da geometria; não substitui essas capturas de execução. Também foi exportado em [SVG](fase02-barreira-desenho.svg).

## Limites

Duas fases disponíveis, quatro planejadas. Dificuldade do goleiro e altura automática preservadas; outras funções continuam livres. Uma máquina Windows verificada. Ainda faltam avaliação manual da diversão, testes no PC de Gustavo, DPI/minimização, fases 3–4, modelos/seleção de cobradores, menu, relatório SBC e pacote final. Nenhum conteúdo enviado ao GitHub.
