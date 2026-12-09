# Projeto: trabalho final de Computação Gráfica

## Código em português na main — contexto atual

A tradução foi validada e publicada inicialmente em `refatoracao/codigo-portugues`, commit `eed0aa60c26570976eb0842f4b8fefcd1f2ce12f`, a partir de `8fa4e8fa44d29c8355895cf541f390ef34f4c15e` (v0.9). Depois, o usuário informou que o colega ainda iniciará a modelagem e autorizou expressamente integrar/publicar essa versão na `main` e deixar a pasta local nela para estudo. Essa autorização substitui a restrição anterior a publicar somente a branch. A integração é por avanço direto, sem conflitos, preservando o histórico; a branch de refatoração permanece como referência. Não reverter a `main` aos nomes ingleses. Preservar `assets/` e o contrato de modelagem. Publicações futuras continuam dependendo de autorização aplicável.

Tipos/métodos, variáveis, comentários e arquivos próprios agora estão em português. `src/principal.cpp`, `mecanica.hpp/.cpp`, `goleiro.cpp`, `partida.hpp/.cpp`, `apresentacao.hpp/.cpp`, `desenho_interface.hpp/.cpp`, `painel.cpp`; testes em `testes/testes_*.cpp`. Classes centrais: `Partida`, `Cobranca`, `Goleiro`, `ParametrosCobranca`, `Cenario`, `Mundo`, `Evento`, `ResultadoCobranca`. `falta::tela` substitui o namespace da interface. As referências abaixo foram atualizadas aos novos símbolos; saídas históricas dos testes permanecem literais.

Comandos preferenciais: `./compilar.ps1 -Testar -TesteGrafico` e `./executar.ps1`; da pasta externa, `./CG_Reinicio/executar.ps1`. `build.ps1`/`run.ps1` e aliases antigos continuam válidos. Não traduzir APIs C++/OpenGL/FreeGLUT, `main`, identificadores matemáticos convencionais ou os contratos de diagnóstico `--smoke-test`/`SMOKE_*`. Não usar aliases C++ dos tipos ingleses para contornar referências esquecidas.

Mesmas 622 checagens e campanha gráfica Windows aprovadas; as oito suítes foram reconfirmadas para esta integração. Auditoria dos 19 arquivos C++ preservou números, operadores, strings de execução e fluxo; 36 capturas efetivamente regeneradas ficaram idênticas às referências. Nove arquivos antigos de captura não usados pela campanha atual foram excluídos dessa contagem. [Mapa/guia](docs/REFATORACAO_PORTUGUES.md) e [evidência](docs/evidencias/VERIFICACAO_TRADUCAO.md). Esta integração muda somente referências Git e documentação de continuidade; não altera lógica, balanceamento, imagens, modelo matemático ou IA.

## Contexto e objetivo

Lucas Assunção e seu colega estão reiniciando o projeto do zero para planejar corretamente e trabalhar em uma pasta local, possivelmente sincronizada com GitHub. A ideia é um jogo 3D de cobrança de faltas, com trajetória de altura definida por coeficientes de uma função quadrática.

A tarefa inicial foi ler os materiais, esclarecer decisões e documentar o planejamento. O usuário posteriormente solicitou avançar na mecânica e revisou a ideia: funções predefinidas com parâmetros para trajetórias, incluindo desvios laterais como seno, e adversários estáticos espalhados pelo campo. Escolheu explicitamente função lateral ajustável com arco vertical automático na primeira versão. A bancada foi implementada do zero em C++17/FreeGLUT. Na v0.2, a dupla aprovou e foi implementado o goleiro reativo: observa somente posição/velocidade da bola após o chute e entrada na região de percepção, aguarda reação, segue alvo com velocidade limitada, defende por colisão móvel e retorna ao centro. Não consultar parâmetros/futuro da curva para decidir o movimento da IA. Consulte `docs/MECANICA_V01.md`, `docs/GOLEIRO_IA.md`, `docs/evidencias/VERIFICACAO_GOLEIRO_V02.md` e as pendências em `PLANEJAMENTO.md`. Dentro da etapa autorizada, execute tarefas rotineiras sem exigir confirmações repetidas; não retome código dos protótipos.

## Ordem de leitura

1. `docs/REQUISITOS_PROFESSOR.md` e o PDF original da aula 21.
2. `docs/CONTEXTO_DO_JOGO.md`.
3. `docs/ROTEIRO_DO_PLANEJAMENTO.md`.
4. `docs/MATERIAIS.md` e os slides associados às decisões técnicas.
5. Print do SIGAA e vídeo quando forem relevantes para conferir enunciado e aparência.

Os requisitos do professor devem ser conferidos nos materiais originais. Sugestões de design e decisões de um protótipo não são exigências do enunciado.

## Preferências expressas pelo grupo

- Preservar a ideia de cobrança de faltas em um ambiente 3D em OpenGL/GLUT.
- Trabalhar com mira e funções predefinidas com parâmetros, permitindo percursos laterais não realistas. A restrição original a A/B/C para altura foi revista; não aplicá-la automaticamente a todas as funções.
- Atualizar a prévia em tempo real quando o número informado for válido.
- Não usar controle de potência.
- Cinco fases: seno inicial, lateral esquerda, cobrança ao ângulo, zigue-zague e percurso combinado irregular. Seleção de três cobradores ainda pendente.
- Na bancada atual, X é lateral, Y altura e Z avanço; progresso normalizado pelo avanço em Z, com velocidade em Z fixa e velocidade total variável. Altura automática nas fases 1/2/4/5; na terceira, A/B verticais ajustáveis. C=r ancora a bola no chão, não é deslocamento lateral. Não voltar silenciosamente ao antigo domínio por distancia horizontal percorrida.
- Usar os slides do professor como base técnica e manter o projeto compreensível para apresentação da dupla.

## Ambiente e execução

Confirme a pasta de trabalho e o ambiente reais. O usuário utiliza Windows e relatou MSYS2 UCRT64/FreeGLUT. Verifique o que está instalado antes de definir comandos. Testar em Linux não comprova que o programa compila e abre no Windows. Uma pasta GitHub não substitui a configuração das bibliotecas no computador de cada integrante.

Centralize o trabalho no projeto aberto. Preserve os materiais originais. Registre diferenças de plataforma e evite ambiguidade com símbolos de bibliotecas, como a função WinAPI `Arc`.

## Registro do trabalho

Mantenha decisões e progresso em arquivos do repositório, com requisitos rastreáveis, etapas, dependências e critérios de aceite. Diferencie trabalho planejado, implementado e verificado. Relate o que foi testado e em qual plataforma.

Use português claro. Faça perguntas quando uma resposta do grupo alterar a proposta, o modelo matemático ou a arquitetura. Evite escolher esses pontos silenciosamente. O remoto da dupla é `https://github.com/Gustasssdev/Kick-Function`, origin/main. Em 04/12/2026, o usuário autorizou expressamente publicar o checkpoint de todo o código e planejamento. Preservar o histórico e não alterar visibilidade por conta própria. Fora desse envio solicitado, não publicar trabalho novo sem autorização aplicável. Originais das aulas ficam locais; código, docs e evidências são versionados.

## Estado de continuidade: prévia/rastro e quinta irregular v0.8

Implementação autorizada após debate: prévia completa nas fases 1–2, parcial nas três seguintes e gradualmente menor; distribuição irregular SOMENTE na quinta; última cobrança azul preservada entre tentativas. Não reintroduzir seis fases ou a lateral simétrica removida.

`DefinicaoFase.previa`/`PoliticaPrevia` configuram forte→fim em progresso normalizado: 1–2 completa até 1,2; terceira 0,28→0,72; quarta 0,10→0,46; quinta 0,06→0,30. `opacidadePrevia()` e `trechoPreviaVisivel()` controlam aparência. `gerarPrevia(...,progressoMaximo)` corta os próprios dados/eventos; todas as câmeras/projeção/pontos/marcadores obedecem. Não desenhar futuros eventos fora da janela nem condicionar o alcance ao sucesso. Rascunhos preservam última prévia válida e bloqueiam chute.

`Cobranca.percurso()` registra apenas intervalos avançados e contato final; `instanteLancamento()` guarda instante. `Partida.ultimaCobranca()` copia parâmetros, tentativa, instante, resultado e pontos ao finalizar. Nova preparação preserva, lançamento válido substitui, fase/reinício limpa. Entrada inválida não apaga. Azul fino/contínuo e marcador final; amarelo forte/tracejado/desaparecendo para a previsão atual. H fora dos campos ou botão da legenda altera só visibilidade, sem perder dados/consumir tentativa. Preferência visual persiste entre fases; dados não. Ficha mostra resultado/parâmetros antigos e ciclo somente com patrulhas. Sem histórico entre execuções.

Quarta preservada: 50 fixos nos três corredores, uma patrulha, goleiro 3,4 m/s; solução seno amplitude 4/frequência 1,75/mira +2°, t=1 s do ciclo. Quinta: 24 fixos X/Z dispersos, sem fileiras ou sorteio, três patrulhas e goleiro 4,2 m/s. Solução amplitude 4/frequência 2,25/mira −2°, t=1; alternativa amplitude 3,5/frequência 2,25/mira −4°. Mesma referência em t=0 encontra patrulha. Não impor família por regra ou afirmar que todas têm solução. Dados em `criarCampanhaInicial()`; patrulhas não atravessam volumes dos fixos no novo layout.

Demais regras/modelo da v0.7 preservados. Cinco fases: frontal/seno, lateral esquerda, cobrança ao ângulo, zigue-zague, percurso combinado. Três tentativas, gol avança, vitória na quinta, derrota reinicia pela primeira. Sem reset em voo/quarta cobrança/renovação por edição; checkpoint não aprovado. `Partida` controla regras, interface lê dados.

Altura ajustável SOMENTE na terceira: Y=r+A*u²+B*u, A em [−12;−1], B em [1;12], C=r=0,14 fixo. `obterArcoAltura()` compartilha cálculo, pouso em −B/A e horizonte base 1,2; prévia visível ainda limitada pela fase. Outras fases automáticas. Solução terceira: a lateral 8/mira−12,5°/A−6/B8, pico 2,8067 m e chegada X≈−3,2581/Y≈2,11646. Contorno externo e cobertura alta. Salto reativo só na terceira: até 0,65 m/0,85 s após percepção/reação, um por chute e recuperação após pouso. IA só lê posição/velocidade observadas, nunca parâmetros/futuro. Corpo/volume em X/Y alinhados. `Mundo.xInicial` obrigatório em posição/prévia/cobrador/câmera. Sem potência, avanço Z fixo.

Verificado v0.8: 566 checagens (65 mecânica + 66 IA + 66 partida + 59 barreira + 181 patrulhas/campanha + 73 altura/salto + 56 feedback). Campanha real 1→5 a 30/60/144 atualizações/s e janela OpenGL Windows, H/botão, histórico, terceira, quinta e resize. `docs/PREVIA_E_RASTRO_V08.md` e `docs/evidencias/VERIFICACAO_FEEDBACK_V08.md` são referências atuais; históricos preservados. Avaliação manual, segundo PC/entrada física/DPI, modelos/menu, relatório e pacote pendentes.

Colega começará no Blender. `docs/GUIA_MODELAGEM.md`: primeiro `.blend`+OBJ/MTL estático, validar importação antes de todos os movimentos. Importador/reprodução ainda pendentes. Convenções/metas são propostas de integração. Modelos OBJ em `assets/models/` são permitidos pelo Git; não confundir com objetos compilados ignorados.

## Painel esportivo e faixa de gol v0.9 — estado atual publicado

Dupla aprovou a prévia grafite/verde-lima e autorizou implementação. Não acrescentar fases. Interface agora inferior/recolhível, campo na largura completa, HUD superior, abas Trajetória/Altura (terceira apenas), deslizantes/valores/mira digitável e ficha Última tentativa sob consulta. Fórmulas fora da tela principal, matemática documentada. H/legenda/ficha alternam desenho sem apagar histórico; V e D preservados. T troca abas fora dos campos. Tab percorre apenas valores visíveis; cima/baixo no campo incrementa; Esc fecha ficha, sai da edição ou encerra, conforme o contexto.

`apresentacao.hpp/.cpp`: layout lógico/pixel compartilhado e `FaixaGol`. `desenho_interface.hpp/.cpp`/`painel.cpp`: atlas de texto gerado em memória com Helvetica FreeGLUT, acentos, formas 2D e desenho do HUD. Não há HTML/navegador em execução, novas fontes ou motor externo. Fontes de orientação e integração: `docs/PAINEL_E_COMEMORACAO_V09.md`.

Faixa GOOOOOOOL!!! por dois segundos após transição real BolaEmVoo→FaseConcluida/Vitoria com ResultadoCobranca::Gol; nunca por prévia ou erro. Durante faixa, R/botões não avançam nem reiniciam; recuperação do goleiro continua. Depois resultado/continuidade explícita; quinto gol antecede vitória. UI lê resultado de Partida e não conta gols/tentativas. Reinício limpa faixa. Não reintroduzir resultado sobreposto à comemoração ou disparos/avanços durante ela.

Oito suítes, **622 checagens** (566 anteriores + 56 apresentação) passaram, assim como campanha OpenGL Windows com os cinco gols/celebrações. `--smoke-test` renderiza explicitamente no timer para permitir janela nativa oculta; execução comum continua pelo callback de exibição GLUT. Evidências em `docs/evidencias/VERIFICACAO_PAINEL_V09.md`. Matemática, colisão, IA e layout de adversários não foram alterados. Publicação solicitada pelo usuário e concluída em 08/12: checkpoint `2316e64ec8e57bd511a31f010a1518f9b05aae0a` na `main`, com push/SHA remota confirmados; esta confirmação documental acompanha em commit posterior. Oito suítes/622 checagens reconfirmadas antes do envio. Revisão manual/DPI/segundo PC, modelos/menu e entrega acadêmica continuam pendentes. Publicações futuras dependem de autorização aplicável.

## Sincronização e prazo

Publicação v0.8 solicitada expressamente pelo usuário concluída em 08/12: código/testes/docs/capturas em `83fbae6570b84c4a64914baaa0e1428ac877df64`, na `main`, SHA remota confirmada. Sete suítes e 566 checagens revalidadas; a recompilação usou saída isolada em `build/publicacao-v08/` após falha ao sobrescrever o executável principal. Mecânica não alterada nesta publicação. Esta confirmação documental acompanha em commit posterior. Histórico/visibilidade pública preservados; v0.7 anterior em `821231b`/`d4c7ddc`. Publicações futuras dependem de autorização aplicável; pedidos anteriores não valem indefinidamente. Originais/compilados fora do Git.

Prazo informado: **09/12/2026 às 14h**, Fortaleza, após prorrogação. Original 08/12 às 23h59 apenas histórico. Relatório SBC 2–6 páginas, nomes/matrículas, pacote/apresentação ainda pendentes. Consultar `PLANEJAMENTO.md`.
