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
- Cinco fases: seno inicial, lateral esquerda, cobrança ao ângulo, zigue-zague e percurso combinado. Seleção de três cobradores ainda pendente.
- Na bancada atual, X é lateral, Y altura e Z avanço; progresso normalizado pelo avanço em Z, com velocidade em Z fixa e velocidade total variável. Altura automática nas fases 1/2/4/5; na terceira, A/B verticais ajustáveis. C=r ancora a bola no chão, não é deslocamento lateral. Não voltar silenciosamente ao antigo domínio por distancia horizontal percorrida.
- Usar os slides do professor como base técnica e manter o projeto compreensível para apresentação da dupla.

## Ambiente e execução

Confirme a pasta de trabalho e o ambiente reais. O usuário utiliza Windows e relatou MSYS2 UCRT64/FreeGLUT. Verifique o que está instalado antes de definir comandos. Testar em Linux não comprova que o programa compila e abre no Windows. Uma pasta GitHub não substitui a configuração das bibliotecas no computador de cada integrante.

Centralize o trabalho no projeto aberto. Preserve os materiais originais. Registre diferenças de plataforma e evite ambiguidade com símbolos de bibliotecas, como a função WinAPI `Arc`.

## Registro do trabalho

Mantenha decisões e progresso em arquivos do repositório, com requisitos rastreáveis, etapas, dependências e critérios de aceite. Diferencie trabalho planejado, implementado e verificado. Relate o que foi testado e em qual plataforma.

Use português claro. Faça perguntas quando uma resposta do grupo alterar a proposta, o modelo matemático ou a arquitetura. Evite escolher esses pontos silenciosamente. O remoto da dupla é `https://github.com/Gustasssdev/Kick-Function`, origin/main. Em 04/12/2026, o usuário autorizou expressamente publicar o checkpoint de todo o código e planejamento. Preservar o histórico e não alterar visibilidade por conta própria. Fora desse envio solicitado, não publicar trabalho novo sem autorização aplicável. Originais das aulas ficam locais; código, docs e evidências são versionados.

## Estado de continuidade: cinco fases v0.7

Feedback aprovado e implementação autorizada em 08/12: retirar uma lateral simétrica e substituir o antigo contorno com duas patrulhas pela cobrança com altura. Catálogo atual: 1 frontal/seno, 2 lateral esquerda, 3 cobrança ao ângulo, 4 zigue-zague (antiga 4), 5 percurso combinado (antiga 6). Esquerda mantida; direita removida por redundância. Não reintroduzir automaticamente seis fases ou a antiga quinta.

Altura ajustável SOMENTE na terceira: `Y(u)=A*u²+B*u+r`, A em [−12;−1], B em [1;12], campos separados de a lateral, C=r=0,14 fixo. `World.adjustableHeight`, `ShotParameters.heightA/heightB` e `heightArc()` compartilham modelo entre prévia, voo e colisões. Pouso usa raiz positiva −B/A; prévia longa para em u=1,2 sem inventar chão. Outras fases ignoram A/B e mantêm arco automático. Não habilitar altura em todas sem decisão da dupla. Sem potência; avanço em Z fixo.

Terceira: bola X=−6/Z=24; barreira em Z=14 com X=−6,−5,−4,−3,−2 e cobertura externa X=−6,9/Z=16. Solução Quadrática lateral a=8/mira −12,5°, A=−6/B=8. Pico 2,8067 m antes do gol; bola inteira cruza X≈−3,2581/Y≈2,11646. Passa por fora da barreira principal e acima da cobertura; qualquer gol válido conta. A=−4/B=4,8 encontra cobertura; B=9 sai acima; B=8,3 toca travessão; A=−12/B=3 cai antes. Reta/mira+14°/A−6/B8 é defendida no salto.

Goleiro: só observa posição/velocidade após chute/percepção e respeita reação. Salto habilitado somente na terceira, um por cobrança, alcance vertical 0,65 m e duração 0,85 s, gatilho até 3,2 m à frente após reação e altura observada. `Goalkeeper.lift()` move pose e AABB inteira; colisão relativa inclui X/Y. Pouso e retorno ao centro necessários antes de nova cobrança; reset da bola não cancela salto. Modelos provisórios, braços elevados; animações finais do colega ainda não importadas. Velocidades 2,6/2,6/2,8/3,4/4,2 m/s, percepção 8 m, reação 0,28 s e antecipação 0,14 s.

Fase 2 mantém a=8/mira−11,5°. Senoides preservadas: quarta amplitude4/frequência1,75/mira+2° com uma patrulha; quinta amplitude4/frequência2,25/mira−2° com três. Ciclo de 4 s, solução em t=1, bloqueio em t=0. `Flight.sceneTime()` avança durante edição/resultados; nova tentativa preserva, nova fase/campanha zera. Render/colisão usam `movingOpponentAt()`, prévia ignora futuro de móveis/goleiro. `World.startX` continua necessário em bola, prévia, cobrador e câmera.

Regras: três tentativas por fase, gol avança, vitória somente na quinta e derrota sempre reinicia pela primeira. Checkpoint após tutorial não aprovado. `Match` controla regras; não permitir reset em voo, quarta cobrança, renovação por edição ou resultado duplicado.

Verificado: 510 checagens (65 mecânica + 66 IA + 66 partida + 59 barreira + 181 patrulhas/campanha + 73 altura/salto), campanha real 1→5 a 30/60/144 atualizações/s e janela OpenGL Windows. Controles A/B, Tab, rascunhos, salto/defesa, gol no canto na última tentativa e resize verificados. Guia `docs/FASE_03_ALTURA_V07.md`, evidências `docs/evidencias/VERIFICACAO_ALTURA_V07.md`; históricos preservados.

Pendente: avaliação manual da nova terceira e equilíbrio; contrato/importação de modelos/animações (espera/chute, lateral/salto/retorno), menu/seleção; segundo PC, entrada física/DPI/minimização; relatório SBC e pacote. Combinar formato, escala, eixos, origem nos pés e nomes das animações antes da integração.

Em 08/12, usuário pediu publicação de todo o progresso e guia de modelagem. Confirmou que o colega começará no Blender. `docs/GUIA_MODELAGEM.md` orienta uma primeira entrega estática `.blend` + OBJ/MTL, com proposta posterior de quadros OBJ baseada nas aulas. Convenções e metas são propostas de integração; importador/reprodução continuam pendentes. Exportações em `assets/models/` ficam fora da regra global que ignora objetos compilados `.obj`.

## Sincronização e prazo

Publicação de 08/12 expressamente solicitada pelo usuário concluída: checkpoint v0.7 e `docs/GUIA_MODELAGEM.md` em `origin/main`, commit `821231b8025e7ebfb2c011c0274805382aff4ff7`. GitHub confirmou a mesma SHA após push pelo Git do Windows, histórico anterior preservado e sem mudanças remotas antes do envio. Uma confirmação documental acompanha em commit posterior. Seis suítes recompiladas e 510 verificações passaram nesta publicação; não houve mudança na mecânica nesta etapa. Originais/compilados fora do Git; modelos Wavefront em `assets/models/` permitidos. Publicações futuras exigem autorização aplicável; este pedido não autoriza enviar alterações indefinidamente.

Prazo informado pelo usuário após prorrogação: **09/12/2026 às 14h**, Fortaleza. Original 08/12 às 23h59 somente histórico. Relatório SBC 2–6 páginas, nomes/matrículas, pacote e apresentação pendentes. Consultar `PLANEJAMENTO.md` para etapas.
