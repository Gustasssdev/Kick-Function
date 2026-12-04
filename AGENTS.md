# Projeto: trabalho final de Computação Gráfica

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
- Planejar quatro fases e seleção de ao menos três cobradores.
- Na bancada atual, X é lateral, Y altura e Z avanço; progresso normalizado pelo avanço em Z, com velocidade em Z fixa e velocidade total variável. A altura é automática e quadrática; C=r ancora a bola no chão, não é deslocamento lateral. Não voltar silenciosamente ao antigo domínio por distancia horizontal percorrida.
- Usar os slides do professor como base técnica e manter o projeto compreensível para apresentação da dupla.

## Ambiente e execução

Confirme a pasta de trabalho e o ambiente reais. O usuário utiliza Windows e relatou MSYS2 UCRT64/FreeGLUT. Verifique o que está instalado antes de definir comandos. Testar em Linux não comprova que o programa compila e abre no Windows. Uma pasta GitHub não substitui a configuração das bibliotecas no computador de cada integrante.

Centralize o trabalho no projeto aberto. Preserve os materiais originais. Registre diferenças de plataforma e evite ambiguidade com símbolos de bibliotecas, como a função WinAPI `Arc`.

## Registro do trabalho

Mantenha decisões e progresso em arquivos do repositório, com requisitos rastreáveis, etapas, dependências e critérios de aceite. Diferencie trabalho planejado, implementado e verificado. Relate o que foi testado e em qual plataforma.

Use português claro. Faça perguntas quando uma resposta do grupo alterar a proposta, o modelo matemático ou a arquitetura. Evite escolher esses pontos silenciosamente. O remoto da dupla é `https://github.com/Gustasssdev/Kick-Function`, origin/main. Em 04/12/2026, o usuário autorizou expressamente publicar o checkpoint de todo o código e planejamento. Preservar o histórico e não alterar visibilidade por conta própria. Fora desse envio solicitado, não publicar trabalho novo sem autorização aplicável. Originais das aulas ficam locais; código, docs e evidências são versionados.

## Estado de continuidade: duas fases v0.4

A campanha tem fase frontal e lateral esquerda. Três tentativas por fase, gol avança/conclui, terceiro erro causa derrota; R/botão é contextual e derrota em qualquer fase reinicia pela primeira. Não permitir reset em voo, quarta cobrança nem renovação por edição. `Match` controla estados e contadores; `PhaseDefinition` fornece dados; interface só lê `Flight`. A progressão real 1→2 foi testada, não apenas catálogo fictício. Fases 3 e 4 pendentes.

A dupla pediu barreira que favoreça a quadrática por fora. Implementada na lateral: `World.startX=-6`, D=24 e quatro adversários compactos/inclinados. Solução verificada: a=8 e mira=-11,5°. A reta para o mesmo alvo é bloqueada; outras funções seguem disponíveis e não há filtro de tipo para marcar gol. Use `World.startX` na posição da bola, prévia, cobrador e câmera; não presumir X inicial igual a zero. Altura automática e dificuldade do goleiro mantidas; design/personagens adiados.

Ver `docs/FASE_02_BARREIRA.md` e `docs/evidencias/VERIFICACAO_FASE02_V04.md`. Foram verificadas 253 checagens, uma amostragem de 201 direções retas e campanha gráfica real no Windows. Materiais originais e evidências anteriores preservados; checkpoint de código `09bcd92` publicado em `origin/main`; confirmação registrada no planejamento. Push pelo Git do Windows; conector de escrita retornou 403. A branch local acompanha `origin/main`.

## Pausa solicitada pela dupla

Em 04/12/2026 o usuário pediu pausa, atualização do planejamento e envio do código ao GitHub. Checkpoint enviado ao GitHub. Não iniciar fases 3–4 nem novos incrementos até o usuário retomar. Ler as seções 11, 14 e 15 de `PLANEJAMENTO.md` para etapas concluídas e sequência posterior. Estado: v0.4, duas fases, 253 verificações e campanha gráfica Windows já verificadas.
