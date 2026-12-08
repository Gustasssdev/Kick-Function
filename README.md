# Kick Function — trabalho final de Computação Gráfica

Base **v0.7 em C++17/OpenGL/FreeGLUT, com cinco fases**. Escolha função lateral, parâmetros e mira. Na terceira, ajuste também a altura quadrática e enfrente o goleiro com salto. As duas finais exploram seno e momento da cobrança com patrulhas.

| Fase | Conteúdo |
|---|---|
| 1 | Introdução ao seno |
| 2 | Lateral esquerda, contorno quadrático |
| 3 | Cobrança ao ângulo: altura A/B e salto reativo |
| 4 | Zigue-zague, uma patrulha |
| 5 | Percurso combinado, três patrulhas |

A lateral direita simétrica e o antigo contorno com duas patrulhas saíram da campanha após feedback. Esta é a base do produto mínimo; avaliação manual, modelos/animações finais, menu/seleção de três cobradores e relatório SBC ainda pendentes.

**Para começar a modelagem no Blender:** [guia da dupla, primeira entrega e animações](docs/GUIA_MODELAGEM.md). Começar com um jogador simples; validar a exportação no jogo antes de produzir todos os modelos e movimentos. Importador/reprodução de arquivos externos ainda pendentes.

## Começar no Windows

Da pasta externa `CG_Falta_Matematica`, execute `./CG_Reinicio/run.ps1`. Na raiz `CG_Reinicio`:

```powershell
.\build.ps1 -Test
.\run.ps1
```

Requer MSYS2 UCRT64 com G++/FreeGLUT em `C:\msys64` por padrão; scripts aceitam `-MsysRoot`. PATH configurado somente no processo, compilação em `build/`. Colega ainda precisa validar seu próprio Windows.

## Controles e regras

| Ação | Controle |
|---|---|
| Escolher reta/quadrática/seno | Botões ou 1/2/3 fora dos campos |
| Editar parâmetro | Clique e digite; ponto/vírgula; botões +/− |
| Percorrer campos / sair da edição | Tab / Enter; prévia atualiza antes do Enter |
| Mira horizontal | Setas fora dos campos ou botões |
| Cobrar | Espaço ou botão |
| Próxima tentativa/fase ou reinício | R ou botão contextual |
| Vista 3D / XZ / YZ | V |
| Volumes e diagnóstico | D fora dos campos |
| Fechar | Esc |

Três tentativas por fase, consumidas somente no disparo válido. Gol permite avançar, quinta encerra; terceiro erro em qualquer fase reinicia pela primeira. Sem cancelamento em voo ou renovação por edição. Nova cobrança aguarda recuperação do goleiro, incluindo aterrissagem na terceira. Sem potência.

Na terceira: `Y(u)=A*u²+B*u+r`, A entre −12 e −1, B entre 1 e 12, raio fixo 0,14 m. Campos A/B verticais são distintos do pequeno a lateral. Nas demais fases, altura automática. Rascunhos mantêm a última prévia e bloqueiam chute.

Nas fases 4–5, jogadores laranja patrulham continuamente; relógio não reinicia ao editar/preparar outra tentativa. Ciclo de 4 s no HUD; prévia não antecipa patrulhas ou goleiro. Esperar não gasta tentativa.

[Guia atual e exemplos da terceira fase](docs/FASE_03_ALTURA_V07.md). Solução: Quadrática lateral a=8, mira=−12,5°, A=−6, B=8. O pico fica acima do travessão antes de a bola descer e entrar no canto. [Barreira da segunda](docs/FASE_02_BARREIRA.md), [base matemática](docs/MECANICA_V01.md), [IA](docs/GOLEIRO_IA.md).

## Verificação e continuidade

`./build.ps1 -Test -Smoke` executa seis suítes e campanha na janela real. **510 verificações passaram**: 65 mecânica + 66 IA + 66 partida + 59 barreira + 181 patrulhas/campanha + 73 altura/salto. Campanha 1→5 a 30/60/144 atualizações/s; janela Intel UHD Graphics/OpenGL 4.6, controles verticais, salto, gol no canto, entrada inválida e redimensionamento verificados. [Registro e capturas v0.7](docs/evidencias/VERIFICACAO_ALTURA_V07.md).

[Planejamento](PLANEJAMENTO.md) e [continuidade](AGENTS.md) registram decisões e pendências. Código próprio, sem reaproveitar protótipos. Modelos procedurais; integração das animações do colega ainda pendente.

Checkpoint **v0.7 publicado em 08/12/2026** na `main` de [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function), com código, testes, planejamento, capturas e [guia de modelagem](docs/GUIA_MODELAGEM.md): [commit 821231b](https://github.com/Gustasssdev/Kick-Function/commit/821231b8025e7ebfb2c011c0274805382aff4ff7). Push confirmado por consulta à branch remota; histórico anterior preservado. Esta confirmação documental acompanha o checkpoint em commit posterior. Repositório público, visibilidade preservada. Originais das aulas, compilados e temporários fora do Git.

Prazo informado pela dupla após prorrogação com o professor: **09/12/2026 às 14h**, Fortaleza. Relatório PDF SBC de 2–6 páginas, autoria e pacote ainda pendentes.

## Conteúdo

| Arquivo ou pasta | Finalidade |
|---|---|
| `AGENTS.md` | Contexto durável para os novos chats do projeto |
| `PROMPT_INICIAL.md` | Mensagem pronta para iniciar o novo chat |
| `docs/REQUISITOS_PROFESSOR.md` | Requisitos, entrega e relatório, com fonte identificada |
| `docs/CONTEXTO_DO_JOGO.md` | Ideia, preferências do grupo, pontos a decidir e lições anteriores |
| `docs/ROTEIRO_DO_PLANEJAMENTO.md` | O que a primeira etapa deve esclarecer e produzir |
| `docs/MATERIAIS.md` | Índice dos seis PDFs, print do SIGAA e vídeo |
| `docs/materiais/` | Cópias dos oito materiais originais, com nomes simplificados |
| `docs/materiais/texto/` | Texto extraído dos PDFs para auxiliar a leitura |
| `docs/materiais/MANIFESTO.json` | Origem, tamanho e SHA-256 dos materiais |

Os PDFs e demais materiais foram copiados sem alterar seu conteúdo. O texto extraído não substitui figuras e exemplos visuais do PDF.


## Código e saídas

`src/` contém interface/renderização e núcleo matemático separados. `tests/` contém os testes do núcleo. `build.ps1` e `run.ps1` são os pontos de entrada; `build/` é saída gerada e está no `.gitignore`. As texturas do jogo são procedurais nesta versão; não há modelos externos necessários para executar.

A documentação SBC deve usar capturas da implementação e registrar o que efetivamente foi entregue. Os materiais originais em `docs/materiais/` foram preservados.
