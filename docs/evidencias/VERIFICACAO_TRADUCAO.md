# Verificação da tradução do código próprio

08/12/2026, Fortaleza. Refatoração validada inicialmente na branch `refatoracao/codigo-portugues`, baseada na v0.9 em `8fa4e8fa44d29c8355895cf541f390ef34f4c15e` e publicada no commit `eed0aa60c26570976eb0842f4b8fefcd1f2ce12f`. Depois, o usuário autorizou integrar/publicar essa versão na `main` e deixar sua pasta local nela. A integração usa avanço direto, sem conflitos. A documentação usa os nomes atuais; o [mapa](../REFATORACAO_PORTUGUES.md) relaciona-os aos anteriores.

## Escopo e equivalência

Renomeados os 11 arquivos C++ de `src/` e os oito arquivos de testes, agora em `testes/`. Identificadores próprios e comentários traduzidos; referências da documentação e scripts atualizados. Acrescentados `compilar.ps1` e `executar.ps1`, mantendo os antigos como atalhos.

A conferência da transformação nos 19 arquivos C++ comparou a sequência de tokens com a base, aceitando somente os nomes/headers próprios previstos e comentários. Números, operadores, strings de execução, chamadas das bibliotecas e estrutura de controle permaneceram iguais. APIs `std::`, OpenGL/FreeGLUT, `std::pair::first/second` e `reset()` de `std::optional` foram preservados. Não foram criados aliases C++ dos nomes antigos nem modificadas as expectativas das asserções para acomodar mudanças de comportamento.

Os auxiliares de migração, cópias de referência, logs temporários, capturas PPM e executáveis ficam em `build/`, ignorado pelo Git. Nenhum arquivo da modelagem ou dos materiais originais foi alterado.

## Compilação e núcleo no Windows

Executado `./compilar.ps1 -Testar`, com MSYS2 UCRT64/FreeGLUT existentes e opções C++17 `-O2 -Wall -Wextra -Wpedantic`. Compilação final sem avisos; oito suítes e **622 verificações aprovadas**, com as mensagens anteriores mantidas como contrato de diagnóstico:

```text
Compilacao OK: build/kick-function.exe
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

Também conferido o encaminhamento dos atalhos: `build.ps1` aceita `-MsysRoot`, `-Test`, `-Smoke`, `-Run`; `run.ps1` encaminha `-MsysRoot`. A verificação desses aliases usou uma raiz MSYS2 propositalmente inexistente e uma cópia isolada do atalho de execução, sem abrir outra sessão de jogo.

## Campanha gráfica e comparação

Executado o novo binário com `--smoke-test` em janela nativa oculta, usando o mesmo modo de teste da v0.9. Callbacks de entrada/arraste, ciclo fixo e framebuffer OpenGL reais:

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

Foram preservadas 45 capturas antigas como referência. **36 foram efetivamente regeneradas pela campanha atual e todas tiveram SHA-256 idêntico antes/depois.** As outras nove eram arquivos históricos de etapas retiradas ou capturas não utilizadas pelo teste atual; não foram contabilizadas como novas verificações visuais. Os PNG da v0.9 permanecem como evidências da mesma aparência.

Isso cobre cinco fases, altura/salto, patrulhas, colisões, histórico, campos inválidos, deslizantes, mira, câmeras, redimensionamento, comemorações, vitória/derrota e reinício. Os limites manuais da v0.9 continuam: mouse/teclado físicos, outros DPIs, minimização prolongada e computador do colega ainda requerem avaliação própria.

## Compartilhamento

Na etapa inicial, a publicação foi restrita à branch de refatoração. A nova autorização da dupla substitui essa restrição: o código em português passa à `main` para servir de base à modelagem e ao estudo. A pasta local permanece na `main`, com os mesmos arquivos. A branch de refatoração e o histórico inglês foram mantidos; a visibilidade do repositório permanece a mesma.

As oito suítes/622 checagens foram reconfirmadas antes desta integração. Os arquivos C++ e scripts são os mesmos já compilados e verificados na refatoração; apenas a documentação de continuidade foi atualizada ao integrar. Por isso, não foi necessário modificar nem repetir a implementação do jogo na pasta local.
