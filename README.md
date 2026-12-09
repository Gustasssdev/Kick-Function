# Kick Function — trabalho final de Computação Gráfica

**Código em português na `main`.** A base de jogabilidade é a v0.9, com classes, funções, variáveis e arquivos próprios em português. Veja o [mapa dos nomes e arquivos](docs/REFATORACAO_PORTUGUES.md) e o [registro da verificação](docs/evidencias/VERIFICACAO_TRADUCAO.md).

Base **v0.9 em C++17/OpenGL/FreeGLUT, com cinco fases**, com modelos do Blender e a **interface v1.1**: tela inicial (JOGAR, COMO JOGAR, SAIR) e cobrança em tela cheia na vista do cobrador, com barra de chips no topo e painéis de ajuste, círculo de mira e faixa **GOOOOOOOL!!!** após gol confirmado. Escolha função, parâmetros e mira; prévia gradual e rastro da última cobrança preservados. Altura/salto na terceira; seno e patrulhas nas duas finais, com jogadores dispersos somente na quinta.

[Interface v1.1: telas, chips e controles](docs/INTERFACE_V11.md) · [modelos do Blender](docs/MODELOS_BLENDER_V10.md) · [animações v1.2](docs/ANIMACOES_V12.md) · [áudio v1.3](docs/AUDIO_V13.md).

[Painel, controles e comemoração v0.9](docs/PAINEL_E_COMEMORACAO_V09.md). O código em português foi integrado à `main` a partir de [eed0aa6](https://github.com/Gustasssdev/Kick-Function/commit/eed0aa60c26570976eb0842f4b8fefcd1f2ce12f), preservando a jogabilidade e a aparência. Oito suítes e 622 checagens foram verificadas.

| Fase | Conteúdo |
|---|---|
| 1 | Introdução ao seno |
| 2 | Lateral esquerda, contorno quadrático |
| 3 | Cobrança ao ângulo: altura A/B e salto reativo |
| 4 | Zigue-zague, uma patrulha |
| 5 | Percurso combinado irregular, 24 fixos e três patrulhas |

A lateral direita simétrica e o antigo contorno com duas patrulhas foram substituídos na reorganização da campanha. Esta é a base do produto mínimo; avaliação manual, modelos/animações finais, menu/seleção de três cobradores e relatório SBC ainda pendentes.

**Para começar a modelagem no Blender:** [guia da dupla, primeira entrega e animações](docs/GUIA_MODELAGEM.md). Começar com um jogador simples; validar a exportação no jogo antes de produzir todos os modelos e movimentos. Importador/reprodução de arquivos externos ainda pendentes.

## Começar no Windows

Da pasta externa `CG_Falta_Matematica`, execute `./CG_Reinicio/executar.ps1`. Na raiz `CG_Reinicio`:

```powershell
.\compilar.ps1 -Testar
.\executar.ps1
```

No Linux: `./build.sh --test`, `./build.sh --smoke` e `./build.sh --run` (pacotes freeglut, glu e mesa).

Requer MSYS2 UCRT64 com G++/FreeGLUT em `C:\msys64` por padrão; scripts aceitam `-RaizMsys`. Os atalhos `build.ps1`/`run.ps1` e opções antigas continuam compatíveis. PATH configurado somente no processo, compilação em `build/`. A execução no Windows de Gustavo ainda precisa ser validada.

## Controles e regras

| Ação | Controle |
|---|---|
| Começar / sair (tela inicial) | ENTER ou JOGAR / ESC ou SAIR; COMO JOGAR mostra os controles |
| Abrir o painel de um valor | Clique no chip da barra superior; clicar de novo fecha |
| Escolher reta/quadrática/seno | 1/2/3 fora dos campos, ou F (menu de funções) e o botão |
| Editar parâmetro ou mira | Clique no valor do painel e digite; ponto/vírgula; −/+, deslizante ou setas cima/baixo |
| Percorrer valores / sair da edição | Tab (abre o painel do próximo valor) / Enter; prévia atualiza antes do Enter |
| Altura A e B (terceira fase) | Chips ALTURA A/B ou T |
| Mira horizontal | Setas esquerda/direita fora dos campos ou chip MIRA |
| Cobrar | Espaço ou ESPAÇO na barra de teclas; fecha o painel aberto |
| Próxima tentativa/fase ou reinício | R ou botão do cartão de resultado |
| Vista cobrador / 3D / de cima / de lado | V ou botão de vista; a cobrança começa na vista do cobrador |
| Volumes e diagnóstico | D fora dos campos |
| Consultar última cobrança | Botão Última tentativa; ficha com resultado/parâmetros e ciclo quando pertinente |
| Mostrar/ocultar rastro real | H fora dos campos, botão Rastro ou botão na ficha |
| Fechar ficha / painel / jogo | Esc, nessa ordem de prioridade |
| Ligar/desligar o som | M (também na tela inicial) ou clique no indicador do canto inferior direito |

A tela inicial não consome tentativas. Três tentativas por fase, consumidas somente no disparo válido. Gol confirmado comemora por cerca de dois segundos e então permite avançar por R/botão; na quinta, antecede a vitória. Terceiro erro em qualquer fase reinicia pela primeira. Sem cancelamento em voo ou renovação por edição. Nova cobrança aguarda recuperação do goleiro, incluindo aterrissagem na terceira. Sem potência.

Na terceira: `Y(u)=A*u²+B*u+r`, A entre −12 e −1, B entre 1 e 12, raio fixo 0,14 m. Campos A/B verticais são distintos do pequeno a lateral. Nas demais fases, altura automática. Rascunhos mantêm a última prévia e bloqueiam chute.

Nas fases 4–5, jogadores laranja patrulham continuamente; relógio não reinicia ao editar/preparar outra tentativa. Ciclo de 4 s no HUD; prévia não antecipa patrulhas ou goleiro. Esperar não gasta tentativa.

[Guia atual e exemplos da terceira fase](docs/FASE_03_ALTURA_V07.md). Solução: Quadrática lateral a=8, mira=−12,5°, A=−6, B=8. O pico fica acima do travessão antes de a bola descer e entrar no canto. [Barreira da segunda](docs/FASE_02_BARREIRA.md), [base matemática](docs/MECANICA_V01.md), [IA](docs/GOLEIRO_IA.md).

## Prévia e última cobrança

**Amarelo:** prévia atual. Completa nas fases 1–2; nas 3–5, começa forte, fica tracejada e desaparece antes do gol, com alcance progressivamente menor. A mesma janela vale nas três vistas, na projeção e nos marcadores.

**Azul:** percurso realmente realizado. Fica entre tentativas com resultado/parâmetros da cobrança anterior; nas patrulhas, inclui instante do ciclo. Ajustes novos não alteram esse registro. Um novo disparo o substitui; fase/reinício limpa. H/botão oculta sem apagar.

Somente a quinta tem arranjo irregular fixo; a quarta preserva corredores. [Guia da prévia, histórico e nova quinta](docs/PREVIA_E_RASTRO_V08.md).

## Verificação e continuidade

**Interface v1.1 (09/12/2026, Linux, Mesa Intel Iris Xe):** `./build.sh --test` com oito suítes e **690 checagens** (apresentação: 124) e `./build.sh --smoke` com **18 etapas PASS**, incluindo `SMOKE_TITLE_SCREEN` e `SMOKE_CHIP_MENUS`. Windows ainda não testado nesta versão. [Registro](docs/INTERFACE_V11.md).

**Animações v1.2 (09/12/2026, Linux, Mesa Intel Iris Xe):** chute com corrida (bola sai no quadro 31, 1,25 s), goleiro parado/lateral/salto, cinco comemorações sorteadas e três derrotas, com câmeras automáticas. `./build.sh --test` com **734 checagens** (apresentação: 168) e `./build.sh --smoke` com **22 etapas PASS**. Windows ainda não testado. [Registro e roteiro de teste manual](docs/ANIMACOES_V12.md).

Até a v0.9: `./build.ps1 -Test -Smoke` executa oito suítes e campanha gráfica nativa. **622 checagens passaram**: as 566 anteriores e 56 de apresentação, com layout e temporização/precedência do gol. A campanha completa passou em OpenGL Intel UHD Graphics 4.6 no Windows, incluindo as cinco comemorações. [Registro v0.9](docs/evidencias/VERIFICACAO_PAINEL_V09.md); [histórico v0.8](docs/evidencias/VERIFICACAO_FEEDBACK_V08.md).

[Planejamento](PLANEJAMENTO.md) e [continuidade](AGENTS.md) registram decisões e pendências. Código próprio, sem reaproveitar protótipos. Lucas Assunção trabalha na jogabilidade e integração; Gustavo, na modelagem pelo Blender. Os personagens atuais são procedurais; importação e animações externas ainda estão pendentes.

Checkpoint **v0.7 publicado em 08/12/2026** na `main` de [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function), com código, testes, planejamento, capturas e [guia de modelagem](docs/GUIA_MODELAGEM.md): [commit 821231b](https://github.com/Gustasssdev/Kick-Function/commit/821231b8025e7ebfb2c011c0274805382aff4ff7). Push confirmado por consulta à branch remota; histórico anterior preservado. Esta confirmação documental acompanha o checkpoint em commit posterior. Repositório público, visibilidade preservada. Originais das aulas, compilados e temporários fora do Git.

**v0.8 publicada na `main` em 08/12/2026:** [checkpoint 83fbae6](https://github.com/Gustasssdev/Kick-Function/commit/83fbae6570b84c4a64914baaa0e1428ac877df64), com prévia gradual, rastro, quinta irregular, testes, documentação e capturas. Push e SHA remota confirmados; 566 checagens revalidadas. A confirmação documental acompanha em commit posterior. Compilados, temporários e originais das aulas continuam fora do Git.

Prazo de entrega prorrogado com o professor: **09/12/2026 às 14h**, Fortaleza. Relatório PDF SBC de 2–6 páginas, identificação completa da dupla e pacote final ainda pendentes.

## Conteúdo

| Arquivo ou pasta | Finalidade |
|---|---|
| `AGENTS.md` | Diretrizes técnicas e de contribuição |
| `ESCOPO_INICIAL.md` | Registro do escopo inicial e de sua evolução |
| `docs/REQUISITOS_PROFESSOR.md` | Requisitos, entrega e relatório, com fonte identificada |
| `docs/CONTEXTO_DO_JOGO.md` | Objetivo, mecânica, campanha e divisão de trabalho |
| `docs/ROTEIRO_DO_PLANEJAMENTO.md` | Roteiro de planejamento e revisão de etapas |
| `docs/MATERIAIS.md` | Índice dos seis PDFs, print do SIGAA e vídeo |
| `docs/materiais/` | Cópias dos oito materiais originais, com nomes simplificados |
| `docs/materiais/texto/` | Texto extraído dos PDFs para auxiliar a leitura |
| `docs/materiais/MANIFESTO.json` | Origem, tamanho e SHA-256 dos materiais |

Os PDFs e demais materiais foram copiados sem alterar seu conteúdo. O texto extraído não substitui figuras e exemplos visuais do PDF.


## Sons

O hino da tela inicial é a abertura da UEFA Champions League (`assets/sons/hino_inicio.mp3`) e a vinheta de gol é a da Fox Sports (`assets/sons/vinheta_gol.mp3`). Durante a partida tocam a torcida ao fundo (`torcida_ambiente.mp3`), o chute no contato com a bola (`chute.mp3`) e a vaia a cada erro (`vaia.mp3`). Os arquivos foram fornecidos pela equipe e não foram criados por ela: os direitos pertencem aos detentores das obras, e o uso é acadêmico. Eles tocam com a biblioteca [miniaudio](https://github.com/mackron/miniaudio) 0.11.26 (`third_party/miniaudio.h`, domínio público ou MIT-0). Detalhes em [AUDIO_V13.md](docs/AUDIO_V13.md).

## Código e saídas

`src/` contém interface/renderização e núcleo matemático separados. `testes/` contém os testes do núcleo. `compilar.ps1` e `executar.ps1` são os pontos de entrada em português; `build.ps1`/`run.ps1` continuam como atalhos. `build/` é saída gerada e está no `.gitignore`. As texturas do jogo são procedurais nesta versão; não há modelos externos necessários para executar.

A documentação SBC deve usar capturas da implementação e registrar o que efetivamente foi entregue. Os materiais originais em `docs/materiais/` foram preservados.
