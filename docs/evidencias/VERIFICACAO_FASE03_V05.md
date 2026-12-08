# Verificação da lateral direita espelhada — v0.5

Data: 08/12/2026, contexto de Fortaleza. Windows local, PowerShell, pasta com espaços e acentos. G++ UCRT64 `16.2.0-4`, FreeGLUT `3.8.0-1`.

## Núcleo e campanha

Execução registrada: `./build.ps1 -Test`, seguida de `./build/kick-function.exe --smoke-test` com `C:\msys64\ucrt64\bin` no PATH do processo. Compilação C++17 com `-O2 -Wall -Wextra -Wpedantic`, sem avisos. Para reproduzir as duas partes com um comando: `./build.ps1 -Test -Smoke`.

```text
Build OK: build/kick-function.exe
PASS: 65 verificacoes de matematica, entrada, colisoes e fluxo.
SAVE_SAMPLE amplitude=2.8 frequency=1.5
PASS: 66 verificacoes de IA, colisao movel e equilibrio.
PASS: 66 verificacoes de fase, tentativas, vitoria e derrota.
WALL_STRAIGHT_SAMPLES=201/201
RIGHT_WALL_STRAIGHT_SAMPLES=201/201
PASS: 113 verificacoes de barreiras espelhadas e campanha real.
```

Total: **310 verificações passaram**. As 402 rotas retas amostradas (201 de cada lado) integram duas verificações agregadas; não são somadas novamente ao total. A amostragem é evidência numérica da barreira, não prova sobre todos os valores contínuos.

Cobertura do incremento:

- Bola direita apoiada no chão, prévia refletida em X com altura/avanço/corte preservados e trajetória pela extremidade externa.
- Reta inicial e reta para o mesmo alvo da quadrática bloqueadas na fase 3.
- Campanha real 1→2→3 a 30/60/144 atualizações por segundo; fase 2 deixa de encerrar a campanha.
- Gol com a=−8, mira=+11,5° e IA ativa na direita. Posição/instante do gol e posição final do goleiro equivalentes por reflexão à esquerda.
- Três novas tentativas ao avançar; recuperação antes da fase seguinte; bloqueio de cobranças extras e de avanço depois da terceira.
- Três erros nas fases 2 e 3 causam derrota, bloqueiam quarta tentativa e permitem reiniciar pela primeira com três tentativas.
- Regressões de mecânica, entrada, colisões, IA e partida preservadas.

## Janela OpenGL real

```text
GL_VENDOR=Intel
GL_RENDERER=Intel(R) UHD Graphics
GL_VERSION=4.6.0 - Build 26.20.100.6911
SMOKE_PHASE1_COMPLETE=PASS
SMOKE_PHASE2_WALL=PASS
SMOKE_PHASE2_QUADRATIC_GOAL=PASS
SMOKE_PHASE3_WALL=PASS
SMOKE_PHASE3_QUADRATIC_GOAL=PASS
SMOKE_PHASE_DEFEAT=PASS
SMOKE_NO_FOURTH_SHOT=PASS
SMOKE_CAMPAIGN_RESTART=PASS
SMOKE_INPUT_AND_RESIZE=PASS
```

O teste abre a janela real e usa os mesmos callbacks de teclado/mouse. Após marcar na fase 2, clica em “Próxima fase”, verifica origem X=+6, mira inicial −14° e contador 3/3; dispara a reta bloqueada, escolhe Quadrática, digita −8 e ajusta a mira para +11,5° pelas setas. Mostra a vista XZ, cobra em perspectiva e confirma vitória somente após a terceira fase. Em seguida reinicia e percorre os cenários anteriores de entrada inválida, defesa, derrota, bloqueio da quarta tentativa e redimensionamento. Nenhum erro OpenGL nos quadros verificados.

Capturas reais de framebuffer, convertidas de PPM para PNG e inspecionadas em 1280×820:

| Evidência | Arquivo |
|---|---|
| Barreira direita e reta inicial bloqueada | [fase03-v05-wall.png](fase03-v05-wall.png) |
| Quadrática espelhada na vista XZ | [fase03-v05-top.png](fase03-v05-top.png) |
| Contorno externo em perspectiva | [fase03-v05-curve.png](fase03-v05-curve.png) |
| Gol na terceira e encerramento da campanha atual | [fase03-v05-goal.png](fase03-v05-goal.png) |

## Limites e continuidade

Três fases disponíveis, quatro planejadas. A dificuldade do goleiro e a altura automática não mudaram; design/personagens continuam adiados. A revisão manual anterior da fase 2 foi confirmada pelo usuário, mas a nova fase ainda precisa da avaliação da dupla. O teste gráfico é automatizado; teclado/mouse físico, DPI/minimização e o segundo PC ainda precisam de validação. Menu, seleção/modelos de cobradores, relatório SBC e pacote final permanecem pendentes. Incremento v0.5 somente local, sem novo envio ao GitHub.
