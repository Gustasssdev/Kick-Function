# Prévia gradual, última cobrança e quinta irregular — v0.8

Implementação autorizada após debate da dupla: duas fases introdutórias com prévia completa; redução gradual nas três seguintes; distribuição irregular somente na quinta; registro visual da última tentativa para aprender com o resultado.

## O que aparece antes de cobrar

Amarelo representa a **prévia atual**, atualizada com parâmetros válidos. O início é forte; nas fases com limitação, passa a tracejado e perde opacidade até desaparecer. O trecho mostrado permanece matematicamente exato.

| Fase | Trecho forte até u | Desaparece em u | Leitura |
|---|---|---|---|
| 1 — Seno inicial | 1,2 | 1,2 | Completa até primeiro obstáculo fixo/chão |
| 2 — Lateral esquerda | 1,2 | 1,2 | Completa até primeiro obstáculo fixo/chão |
| 3 — Cobrança ao ângulo | 0,28 | 0,72 | Trecho maior para interpretar a subida; chegada oculta |
| 4 — Zigue-zague | 0,10 | 0,46 | Início visível, restante exige antecipação |
| 5 — Percurso combinado | 0,06 | 0,30 | Prévia mais curta, com cenário irregular |

`u=0` é a bola inicial e `u=1` é o plano do gol; são frações do avanço em Z, não do comprimento da curva. Os valores são calibração inicial, sujeita ao feedback. Se houver contato fixo antes do limite, a prévia termina nesse contato.

O alcance é definido por fase e não depende de a configuração fazer gol. A mesma regra vale na perspectiva, XZ, YZ, na projeção do gramado, nos pontos e nos marcadores. Eventos além do trecho visível não são desenhados. A prévia não prevê goleiro nem patrulhas.

## Registro azul: o que já aconteceu

O rastro azul começa a ser registrado quando a bola avança. Cresce apenas até a posição atual e termina exatamente no evento real: gol, defesa, trave, chão, saída ou bloqueio. Não existe extensão calculada depois da colisão.

Ao terminar uma tentativa, fica guardado **um único registro**:

- Linha azul fina com marcador no fim do percurso real.
- Número da tentativa e resultado.
- Função lateral, parâmetros e mira daquela cobrança.
- A/B verticais na terceira fase.
- Instante do ciclo do disparo nas fases com patrulhas.

Durante a preparação seguinte, o azul permanece enquanto o amarelo responde aos novos ajustes. Esses dois conjuntos de parâmetros são independentes. Entrada inválida não apaga o registro. Ao disparar novamente, a cobrança anterior dá lugar ao percurso real da nova bola. Mudar de fase ou reiniciar limpa o registro.

**H**, fora dos campos numéricos, ou o botão azul da legenda mostra/oculta o rastro. Essa opção afeta só a visualização; o registro continua guardado. A preferência de visibilidade permanece ao trocar de fase, mas os dados da fase anterior são limpos.

O ciclo registrado explica uma diferença importante: nas patrulhas, a mesma curva pode encontrar jogadores em outras posições quando disparada em outro instante. A linha azul é o histórico da tentativa, e não uma promessa do próximo resultado.

## Quinta fase irregular

A quarta conserva suas três fileiras/corredores e uma patrulha. A quinta substitui quatro fileiras por **24 adversários fixos dispersos**, com posições distintas em profundidade e sem sorteio entre tentativas. As três patrulhas, o goleiro a 4,2 m/s e a altura automática são preservados. O desenho não apresenta passagens alinhadas desenhando uma senoide.

Uma solução de referência continua sendo **Seno, amplitude 4, frequência 2,25 e mira −2°**, disparando perto de 1 s do ciclo de quatro segundos. Em t=0, encontra uma patrulha. Uma alternativa verificada usa **amplitude 3,5, frequência 2,25 e mira −4°** em t=1. Nenhuma regra obriga uma família ou aceita só esses parâmetros; qualquer gol válido conta. A nova disposição aumenta a necessidade de ler os espaços, sem afirmar que todas as famílias têm solução.

As posições ficam em `criarCampanhaInicial()` de `src/partida.cpp`. Fases 1–4, fórmulas, alturas, limites e regras de tentativas permanecem iguais. Não há nova fase nem potência.

## Organização do código

- `DefinicaoFase.previa`: alcance e início do desaparecimento por fase.
- `opacidadePrevia()` / `trechoPreviaVisivel()`: regras compartilhadas e testáveis de apresentação.
- `gerarPrevia(..., progressoMaximo)`: limita os próprios dados da prévia, sem carregar marcador futuro para a interface.
- `Cobranca.percurso()` / `instanteLancamento()`: posições percorridas e instante real do disparo, gravados durante a simulação.
- `Partida.ultimaCobranca()`: cópia do último resultado, parâmetros, tentativa e pontos; preservada entre tentativas e limpa ao avançar/reiniciar.
- `src/principal.cpp`: amarelo/azul, transparência, tracejado, legenda e controle H/botão.

No relatório SBC, descrever a previsão parcial como recurso de dificuldade/aprendizado, e o azul como registro do percurso efetivo. O tracejado usa segmentos e transparência OpenGL; o armazenamento do histórico não interfere na IA ou na trajetória.

## Como experimentar

1. Rodar `./run.ps1` na raiz, ou `./CG_Reinicio/run.ps1` da pasta externa.
2. Conferir prévia completa nas fases 1 e 2. Soluções anteriores continuam válidas.
3. Na terceira, comparar uma tentativa baixa com novos A/B; V permite comparar a subida na vista lateral. A chegada amarela desaparece, mas o azul termina onde a tentativa anterior realmente parou.
4. Usar H ou clicar na legenda para ocultar/restaurar o azul. Ajustar números não muda os valores do registro anterior.
5. Comparar a quarta com a quinta: a primeira mantém corredores; a última tem jogadores dispersos e prévia menor.

[Verificações e capturas Windows](evidencias/VERIFICACAO_FEEDBACK_V08.md). [Guia de altura/salto](FASE_03_ALTURA_V07.md). [Guia de modelagem](GUIA_MODELAGEM.md). v0.8 publicada na `main` em 08/12, checkpoint `83fbae6`, com confirmação remota e atualização documental posterior.
