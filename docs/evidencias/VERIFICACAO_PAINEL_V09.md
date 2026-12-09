# Verificação do painel esportivo e da faixa de gol — v0.9

08/12/2026, Fortaleza. Windows local, PowerShell, MSYS2 UCRT64 e FreeGLUT existentes. Publicação solicitada após a implementação: checkpoint `2316e64ec8e57bd511a31f010a1518f9b05aae0a` enviado à `main`, com SHA remota conferida. Esta confirmação documental acompanha em commit posterior. As oito suítes/622 checagens foram reconfirmadas antes do envio; o registro gráfico abaixo é da implementação final, sem nova alteração de código nesta publicação.

## Compilação e testes automatizados

Executado `./build.ps1 -Test`; após ajustes finais apenas na apresentação/callbacks gráficos, recompilado com `./build.ps1` e repetida a campanha gráfica completa. C++17, `-O2 -Wall -Wextra -Wpedantic`, compilação final sem avisos. `./build.ps1 -Test -Smoke` reproduz a verificação completa.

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
Presentation tests: 56 checks passed
```

**622 checagens**: 566 regressões e 56 novas de apresentação. A nova suíte verifica regiões/campos sem sobreposição, viewport fora do HUD/dock, expansão do campo ao recolher, gatilho por gol real, ausência de comemoração na preparação/prévia/bloqueio, duração, resultado contado uma vez, manutenção da fase/tentativas, quinto gol, recuperação do goleiro, tempo inválido e reinício. Layouts: 1280×820, 1050×650, 800×600, 1920×1080 e 2560×1080.

Uma asserção inicial da nova suíte supunha que `gerarPrevia()` retornasse gol. Foi corrigida: a prévia consulta eventos fixos sem pontuar; `primeiroEvento(..., contabilizarGols=true)` foi usado somente como previsão de teste, sem alterar a partida ou acionar a faixa. A física não foi modificada. No Windows, o atlas usa a constante OpenGL 1.1 `GL_CLAMP`, disponível nos cabeçalhos existentes.

## Execução gráfica nativa

O teste foi iniciado com `Start-Process -WindowStyle Hidden`, perfil/bibliotecas normais do projeto e argumento `--smoke-test`. O próprio modo de teste desenha no timer, usa os callbacks reais de mouse/teclado/arraste e captura o framebuffer OpenGL. Não depende de a janela receber eventos de exposição. Uma primeira execução oculta, antes dessa adaptação, foi encerrada sem progresso; o teste foi repetido com sucesso após a correção. Não foi encerrada uma sessão interativa do usuário.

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
SMOKE_GOAL_CELEBRATION=PASS
SMOKE_SPORTS_PANEL=PASS
SMOKE_CAMPAIGN_RESTART=PASS
SMOKE_INPUT_AND_RESIZE=PASS
SMOKE_PREVIEW_AND_HISTORY=PASS
```

Conferido no fluxo gráfico:

- Arrastar deslizante da frequência até o limite e soltar; voltar à calibração por digitação.
- Mira digitada com vírgula decimal e setas fora do campo; Tab/Enter e seleção de função.
- Recolher/reabrir alterando área do campo e preservando os parâmetros.
- Aba de altura na terceira; rascunho A bloqueando chute sem apagar a última prévia; +/− ajustando o coeficiente; valores anteriores preservados na ficha.
- Abrir histórico, ocultar/restaurar rastro pelo botão da ficha e fechar com Esc sem encerrar o jogo. H/legenda também preservados.
- Cinco gols reais, cada um com uma comemoração; R/cliques de continuidade durante a faixa não alteram fase ou tentativas. Vitória somente na quinta; reinício sem faixa antiga.
- Defesa, bloqueio, terceiro erro/derrota, ausência de quarta tentativa, recuperação/aterrissagem e reinício da campanha.
- Redimensionamento real 1050×650, câmeras 3D/XZ/YZ, texto com acentos e ausência de erro OpenGL nos quadros verificados.

## Capturas

Framebuffers reais PPM convertidos para PNG, sem alteração da composição; inspecionados visualmente:

| Evidência | Arquivo |
|---|---|
| Painel completo na primeira fase | [Painel](painel-v09.png) |
| Altura e prévia parcial no plano YZ | [Altura](painel-v09-altura.png) |
| Histórico sob consulta, parâmetros antigos e novo arco | [Ficha](painel-v09-historico.png) |
| Faixa central no primeiro gol | [Gol](painel-v09-gol.png) |
| Faixa do último gol, antes da vitória | [Quinto gol](painel-v09-gol-final.png) |
| Controles/altura em 1050×650 | [Resize](painel-v09-resize.png) |

## Limites e continuidade

Verificação gráfica automatizada com framebuffer real; não equivale a um teste físico de mouse/teclado, outro DPI, minimização prolongada ou computador do colega. As resoluções adicionais foram verificadas por invariantes do layout, não por captura em cada monitor. A dupla ainda deve experimentar a leitura dos textos, o arraste, o tempo da faixa e o campo durante a cobrança.

Modelos procedurais preservados; nenhuma alteração no trabalho de Blender do colega. Importação/animações, menu/seleção de cobradores, relatório SBC e pacote continuam pendentes. Não há novos arquivos de fontes, imagens de terceiros, dependências ou motor. A matemática, IA, colisões, dificuldade e cinco fases continuam as da v0.8.
