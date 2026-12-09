# Kick Function — trabalho final de Computação Gráfica

**Código próprio em português na `main`.** A dupla autorizou integrar a refatoração `eed0aa6`, antes publicada em `refatoracao/codigo-portugues`, para servir de base à modelagem e ao estudo. A jogabilidade continua sendo a v0.9. Classes, funções, variáveis e arquivos próprios estão em português; a pasta local `CG_Reinicio` usa a mesma versão na `main`. Veja o [mapa dos nomes e arquivos](docs/REFATORACAO_PORTUGUES.md) e o [registro da verificação](docs/evidencias/VERIFICACAO_TRADUCAO.md).

Base **v0.9 em C++17/OpenGL/FreeGLUT, com cinco fases**. Painel esportivo grafite/verde-lima na faixa inferior, abas, deslizantes e faixa **GOOOOOOOL!!!** após gol confirmado. Escolha função, parâmetros e mira; prévia gradual e rastro da última cobrança preservados. Altura/salto na terceira; seno e patrulhas nas duas finais, com jogadores dispersos somente na quinta.

[Painel, controles e comemoração v0.9](docs/PAINEL_E_COMEMORACAO_V09.md). **Publicada na `main` em 08/12/2026:** [checkpoint 2316e64](https://github.com/Gustasssdev/Kick-Function/commit/2316e64ec8e57bd511a31f010a1518f9b05aae0a), com código, testes, documentação e seis capturas. Push e SHA remota confirmados; esta confirmação documental acompanha em commit posterior. Oito suítes/622 checagens reconfirmadas antes do envio.

| Fase | Conteúdo |
|---|---|
| 1 | Introdução ao seno |
| 2 | Lateral esquerda, contorno quadrático |
| 3 | Cobrança ao ângulo: altura A/B e salto reativo |
| 4 | Zigue-zague, uma patrulha |
| 5 | Percurso combinado irregular, 24 fixos e três patrulhas |

A lateral direita simétrica e o antigo contorno com duas patrulhas saíram da campanha após feedback. Esta é a base do produto mínimo; avaliação manual, modelos/animações finais, menu/seleção de três cobradores e relatório SBC ainda pendentes.

**Para começar a modelagem no Blender:** [guia da dupla, primeira entrega e animações](docs/GUIA_MODELAGEM.md). Começar com um jogador simples; validar a exportação no jogo antes de produzir todos os modelos e movimentos. Importador/reprodução de arquivos externos ainda pendentes.

## Começar no Windows

Da pasta externa `CG_Falta_Matematica`, execute `./CG_Reinicio/executar.ps1`. Na raiz `CG_Reinicio`:

```powershell
.\compilar.ps1 -Testar
.\executar.ps1
```

Requer MSYS2 UCRT64 com G++/FreeGLUT em `C:\msys64` por padrão; scripts aceitam `-RaizMsys`. Os atalhos `build.ps1`/`run.ps1` e opções antigas continuam compatíveis. PATH configurado somente no processo, compilação em `build/`. Colega ainda precisa validar seu próprio Windows.

## Controles e regras

| Ação | Controle |
|---|---|
| Escolher reta/quadrática/seno | Botões ou 1/2/3 fora dos campos |
| Trajetória / altura | Abas ou T fora dos campos; altura ajustável na terceira |
| Editar parâmetro ou mira | Clique e digite; ponto/vírgula; deslizantes, +/− ou setas cima/baixo no campo |
| Recolher/reabrir painel | Botão; automático durante voo/resultado |
| Percorrer campos / sair da edição | Tab / Enter; prévia atualiza antes do Enter |
| Mira horizontal | Setas fora dos campos ou botões |
| Cobrar | Espaço ou botão |
| Próxima tentativa/fase ou reinício | R ou botão contextual |
| Vista 3D / XZ / YZ | V |
| Volumes e diagnóstico | D fora dos campos |
| Consultar última cobrança | Botão Última tentativa; ficha com resultado/parâmetros e ciclo quando pertinente |
| Mostrar/ocultar rastro real | H fora dos campos, legenda azul ou botão na ficha |
| Fechar ficha / sair da edição / fechar jogo | Esc, conforme o contexto |

Três tentativas por fase, consumidas somente no disparo válido. Gol confirmado comemora por cerca de dois segundos e então permite avançar por R/botão; na quinta, antecede a vitória. Terceiro erro em qualquer fase reinicia pela primeira. Sem cancelamento em voo ou renovação por edição. Nova cobrança aguarda recuperação do goleiro, incluindo aterrissagem na terceira. Sem potência.

Na terceira: `Y(u)=A*u²+B*u+r`, A entre −12 e −1, B entre 1 e 12, raio fixo 0,14 m. Campos A/B verticais são distintos do pequeno a lateral. Nas demais fases, altura automática. Rascunhos mantêm a última prévia e bloqueiam chute.

Nas fases 4–5, jogadores laranja patrulham continuamente; relógio não reinicia ao editar/preparar outra tentativa. Ciclo de 4 s no HUD; prévia não antecipa patrulhas ou goleiro. Esperar não gasta tentativa.

[Guia atual e exemplos da terceira fase](docs/FASE_03_ALTURA_V07.md). Solução: Quadrática lateral a=8, mira=−12,5°, A=−6, B=8. O pico fica acima do travessão antes de a bola descer e entrar no canto. [Barreira da segunda](docs/FASE_02_BARREIRA.md), [base matemática](docs/MECANICA_V01.md), [IA](docs/GOLEIRO_IA.md).

## Prévia e última cobrança

**Amarelo:** prévia atual. Completa nas fases 1–2; nas 3–5, começa forte, fica tracejada e desaparece antes do gol, com alcance progressivamente menor. A mesma janela vale nas três vistas, na projeção e nos marcadores.

**Azul:** percurso realmente realizado. Fica entre tentativas com resultado/parâmetros da cobrança anterior; nas patrulhas, inclui instante do ciclo. Ajustes novos não alteram esse registro. Um novo disparo o substitui; fase/reinício limpa. H/botão oculta sem apagar.

Somente a quinta tem arranjo irregular fixo; a quarta preserva corredores. [Guia da prévia, histórico e nova quinta](docs/PREVIA_E_RASTRO_V08.md).

## Verificação e continuidade

`./build.ps1 -Test -Smoke` executa oito suítes e campanha gráfica nativa. **622 checagens passaram**: as 566 anteriores e 56 de apresentação, com layout e temporização/precedência do gol. A campanha completa passou em OpenGL Intel UHD Graphics 4.6 no Windows, incluindo as cinco comemorações. [Registro v0.9](docs/evidencias/VERIFICACAO_PAINEL_V09.md); [histórico v0.8](docs/evidencias/VERIFICACAO_FEEDBACK_V08.md).

[Planejamento](PLANEJAMENTO.md) e [continuidade](AGENTS.md) registram decisões e pendências. Código próprio, sem reaproveitar protótipos. Modelos procedurais; integração das animações do colega ainda pendente.

Checkpoint **v0.7 publicado em 08/12/2026** na `main` de [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function), com código, testes, planejamento, capturas e [guia de modelagem](docs/GUIA_MODELAGEM.md): [commit 821231b](https://github.com/Gustasssdev/Kick-Function/commit/821231b8025e7ebfb2c011c0274805382aff4ff7). Push confirmado por consulta à branch remota; histórico anterior preservado. Esta confirmação documental acompanha o checkpoint em commit posterior. Repositório público, visibilidade preservada. Originais das aulas, compilados e temporários fora do Git.

**v0.8 publicada na `main` em 08/12/2026:** [checkpoint 83fbae6](https://github.com/Gustasssdev/Kick-Function/commit/83fbae6570b84c4a64914baaa0e1428ac877df64), com prévia gradual, rastro, quinta irregular, testes, documentação e capturas. Push e SHA remota confirmados; 566 checagens revalidadas. A confirmação documental acompanha em commit posterior. Compilados, temporários e originais das aulas continuam fora do Git.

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

`src/` contém interface/renderização e núcleo matemático separados. `testes/` contém os testes do núcleo. `compilar.ps1` e `executar.ps1` são os pontos de entrada em português; `build.ps1`/`run.ps1` continuam como atalhos. `build/` é saída gerada e está no `.gitignore`. As texturas do jogo são procedurais nesta versão; não há modelos externos necessários para executar.

A documentação SBC deve usar capturas da implementação e registrar o que efetivamente foi entregue. Os materiais originais em `docs/materiais/` foram preservados.
