# Contexto do jogo e decisões a revisar

## Objetivo do reinício

O grupo decidiu reiniciar o projeto porque a preparação e o planejamento anteriores não foram suficientes. A nova implementação deve começar do zero em uma pasta local, possivelmente compartilhada por GitHub. O objetivo desta transferência é conservar materiais, requisitos e aprendizados.

Não há código do jogo neste pacote. O nome “Falta Matemática” foi apenas um nome provisório dos protótipos, e não uma escolha obrigatória para o novo projeto.

## Ideia original

Jogo de cobrança de faltas, com objetivo de acertar o gol. O jogador escolhe parâmetros de uma função para determinar a curva da bola. A aparência deve ser 3D, mesmo que parte da jogabilidade seja restrita a um plano.

A referência visual está em `materiais/Referencia_Chute_Livre.mp4`: campo, cobrador, barreira e goleiro. O vídeo serve como inspiração; o diferencial proposto é a construção do arco pela função.

O grupo imaginou quatro fases, com cobranças de diferentes posições do campo. Também deseja uma tela de seleção de ao menos três cobradores e estrutura para adicionar outros. Messi, Cristiano Ronaldo, Neymar e Pirlo foram citados como referências de personagens; a obtenção e a apresentação dos modelos ainda precisam ser planejadas.

## Preferências já expressas pelo grupo

| Tema | Preferência a levar para o novo planejamento |
|---|---|
| Dimensionalidade | Jogo e objetos em 3D, com percepção clara de volume |
| Função | Controlar o arco de altura da bola |
| Entrada | Selecionar valores A, B e C, com campos numéricos e/ou controles de ajuste |
| Atualização | Mostrar os efeitos dos valores válidos em tempo real, sem depender de Enter |
| Mira horizontal | Manter controle independente da direção para os lados |
| Potência | Removida por decisão do grupo; não reintroduzir sem discutir |
| Prévia | A bola deve seguir a mesma trajetória prevista, até uma colisão interromper o movimento |
| Fases | Planejar quatro situações com dificuldade crescente |
| Personagens | Ao menos três selecionáveis; possibilidade de cadastrar outros |

Preservar essas preferências não significa reaproveitar a arquitetura do protótipo. O planejamento deve dizer como cada uma será atendida e quais detalhes ainda dependem de decisão.

## Pontos que precisam ser definidos antes da implementação

1. **Domínio da função:** a variável representa tempo, distância percorrida ou um parâmetro normalizado? A escolha afeta os valores de A/B/C e a interpretação da curva.
2. **Ancoragem e C:** numa função `A*u² + B*u + C`, C determina o valor inicial em `u = 0`. No protótipo anterior, C elevava a posição inicial da bola. Isso precisa ser rediscutido para combinar a seleção de C com uma cobrança que faça sentido visualmente. Não alterar C silenciosamente nem afirmar que ele muda a curva mantendo sempre a bola no chão.
3. **Pico do arco:** A e B influenciam juntos o instante e a altura máxima. C desloca o gráfico verticalmente. Não ensinar que cada coeficiente controla isoladamente uma única medida.
4. **Movimento horizontal:** definir uma regra fixa que preserve a trajetória desenhada, sem devolver o controle de potência ao jogador.
5. **Mira e câmera:** definir a relação entre direção do chute, câmera e leitura da altura. Uma câmera atrás e acima do cobrador foi discutida e aprovada no protótipo; deve ser detalhada no novo planejamento.
6. **Prévia e obstáculos:** decidir se mostrar a curva livre, o trecho até uma colisão prevista ou ambos. Explicar o comportamento do goleiro em relação à prévia.
7. **Progressão:** definir posição da bola, barreira e dificuldade do goleiro em cada fase.
8. **Regras de partida:** número de tentativas, condição para avançar, reinício, vitória e derrota. Três tentativas e um gol para avançar foram sugestões anteriores, não exigências do professor.
9. **Personagens:** definir modelagem, formatos de arquivo, animações compartilhadas e diferenças apenas visuais ou também de jogabilidade.
10. **Escopo inicial:** escolher uma primeira entrega pequena e verificável no computador da dupla.

## Lições dos protótipos anteriores

- A entrada livre da função apresentou dificuldade para digitar o símbolo de quadrado no Windows. Selecionar coeficientes e desenhar a expressão automaticamente evita depender desse símbolo.
- A curva antes era atualizada só após Enter. O novo comportamento deve reagir a cada número válido.
- Rascunhos como campo vazio ou apenas “−” precisam de um comportamento definido: manter o último valor válido com indicação clara e impedir cobrança inválida é uma opção já experimentada.
- Testar em Linux não garante compilação no Windows. Houve conflito entre o tipo `Arc` do jogo e a função WinAPI `Arc`, corrigido usando `falta::Arc`.
- A grande área foi desenhada larga demais. O novo campo precisa de proporções e marcações coerentes, com responsabilidades visuais separadas das colisões.
- Constantes como 19 m/s, distância inicial de 19 m, limites A/B/C e a altura inicial do centro da bola vieram de escolhas de protótipo. Não são requisitos e não devem entrar automaticamente como definições finais.
- O protótipo não concluiu seleção de jogadores, quatro fases, relatório ou pacote final da disciplina. O reinício não deve registrar essas etapas como prontas.

## Ambiente relatado

Windows, MSYS2 UCRT64, G++ e FreeGLUT. As versões instaladas e os caminhos devem ser verificados no novo ambiente, sem assumir que o computador do colega será igual.

Ainda falta informar no novo planejamento a identificação completa da dupla, matrículas, pasta definitiva e escolha final do fluxo Git/GitHub.
