# Cobrança ao ângulo e campanha de cinco fases — v0.7

> Na v0.8, altura, salto e soluções desta terceira foram preservados; a prévia agora desaparece antes do gol e a última cobrança fica registrada em azul. A quinta foi redistribuída, mantendo referências de solução. [Guia atual de prévia/rastro](PREVIA_E_RASTRO_V08.md).

A v0.7 reorganiza a campanha em cinco fases: retira a lateral simétrica e substitui o antigo contorno com duas patrulhas pela cobrança com altura, preservando os dois desafios avançados de seno. A nova cobrança ocupa a terceira fase.

| Fase | Desafio | Altura | Goleiro |
|---|---|---|---|
| 1 | Introdução ao seno | Automática | Reativo, 2,6 m/s |
| 2 | Lateral esquerda | Automática | Reativo, 2,6 m/s |
| 3 | Cobrança ao ângulo | A/B ajustáveis | Reativo com salto, 2,8 m/s |
| 4 | Zigue-zague, uma patrulha | Automática | 3,4 m/s |
| 5 | Percurso combinado, três patrulhas | Automática | 4,2 m/s |

Esquerda mantida por já estar implementada/revisada. A lateral direita duplicada saiu do catálogo. Zigue-zague é a antiga fase 4; percurso combinado é a antiga 6. Três tentativas por fase, vitória somente após a quinta e derrota reiniciando pela primeira. Um gol válido conta em qualquer parte da abertura; não há filtro que obrigue o ângulo ou uma família de função.

## Modelo vertical

Na terceira fase, **Y(u)=A*u²+B*u+r**, com o mesmo progresso `u=8*t/24` da trajetória lateral. A em **[−12;−1]**, B em **[1;12]**, passo dos botões 0,25 e C=r=0,14 m fixo. O pequeno `a` da quadrática lateral é outro parâmetro. Todas as funções laterais continuam disponíveis.

A<0 determina concavidade para baixo; B>0 dá inclinação inicial ascendente. Os dois afetam pico e altura de chegada. Pico em `u=−B/(2A)`; contato com chão quando o centro retorna ao raio, em `u=−B/A`. Uma entrada numérica válida pode tocar o chão antes do gol ou sair acima dele; isso é resultado da tentativa, não erro de digitação. Não há potência.

Prévia, bola e colisões usam `obterArcoAltura()` e a mesma posição 3D. Arcos longos têm prévia limitada ao trecho até u=1,2, sem marcar chão artificial no limite. Nas demais fases, permanece Y=r+4*u*(1,2−u), independentemente dos valores verticais armazenados nos parâmetros.

## Desenho e solução

Bola em X=−6/Z=24. Cinco jogadores formam a barreira em Z=14, X=−6,−5,−4,−3,−2. Um marcador cobre o corredor externo em X=−6,9/Z=16. Caixas existentes de 0,96×1,88×0,56 m.

Solução verificada: **Quadrática lateral a=8; mira=−12,5°; A vertical=−6; B vertical=8**.

```text
X(u) = −6 + 24*u*tan(−12,5°) + 8*u²
Y(u) = 0,14 − 6*u² + 8*u
Z(u) = 24*(1−u)
```

A bola contorna a barreira principal pela esquerda e passa acima da cobertura externa. Pico Y≈2,8067 m em u≈0,6667, antes do gol e acima do travessão. No cruzamento completo, u≈1,005833, centro X≈−3,2581/Y≈2,11646; esfera inteira dentro da abertura e abaixo do travessão de 2,4 m. A mesma curva lateral com A=−4/B=4,8 encontra a cobertura.

Exemplos de aprendizado mantendo os demais parâmetros:

- A=−6/B=9: passa acima do gol.
- A=−6/B=8,3: encontra o travessão.
- A=−12/B=3: pousa antes dos adversários, em u=0,25.
- Reta, mira +14°, A=−6/B=8: cobrança alta central defendida no salto. Com salto desativado no teste isolado, faz gol.

## Goleiro e animação provisória

Salto somente na terceira. O goleiro continua recebendo apenas posição/velocidade observadas da bola após o disparo e percepção. Mantém reação 0,28 s, antecipação 0,14 s e alcance de percepção 8 m. Depois de reagir, considera um salto quando a bola está até 3,2 m à frente e a altura observada com antecipação supera o alcance em pé.

Um salto por cobrança, elevação máxima 0,65 m e duração 0,85 s. Elevação em `4*L*s*(1−s)`, s de zero a um no salto. Simulação em 1/120 s, com movimento linear entre estados para a colisão relativa em X/Y. Corpo, cabeça e luvas sobem com `Goleiro.lift()`; os braços se erguem na pose provisória. O volume acompanha o corpo inteiro, inclusive a base elevada.

Após o resultado, o salto termina e o goleiro retorna ao centro antes de ficar pronto. Preparar outra bola não cancela o salto e não permite cobrar durante a recuperação. A IA não consulta A/B nem o futuro da trajetória. Modelos/animações de Gustavo ainda serão integrados; formato, escala, eixos, origem e nomes de movimentos precisam ser combinados.

## Como experimentar

1. Rodar `./run.ps1` na raiz ou `./CG_Reinicio/run.ps1` na pasta externa.
2. Primeira: seno inicial. Segunda: Quadrática a=8 e mira=−11,5°; gol e R avançam.
3. Terceira: escolher Quadrática, digitar a=8 e ajustar mira para −12,5°. Nos campos **A vertical/B vertical**, usar −6 e 8.
4. Cada número válido atualiza a prévia sem Enter. Campo vazio, sinal ou decimal incompleto mantém a última prévia e bloqueia chute. Tab percorre campos habilitados; Enter sai da edição.
5. V alterna 3D, XZ e YZ; a vista lateral permite ler o pico e a descida. D mostra volume do goleiro e elevação do salto.

Fases 4–5 mantêm referências de seno: amplitude 4, frequência 1,75/mira +2° na quarta; frequência 2,25/mira −2° na quinta. Cobrar perto de 1 s do ciclo repetitivo de 4 s; esperar não gasta tentativa. [Verificações e capturas](evidencias/VERIFICACAO_ALTURA_V07.md).
