# Base das seis fases — v0.6

> Histórico v0.6, substituído pela campanha de cinco fases na v0.7. Zigue-zague é a quarta e percurso combinado a quinta; contorno/retorno com duas patrulhas foi substituído pela cobrança ao ângulo com altura/salto. Ver [guia atual](FASE_03_ALTURA_V07.md).

Configuração v0.6, de 08/12/2026: três fases introdutórias e três desafios avançados, explorando trajetórias irreais resolvidas com funções. Esta versão estabeleceu a base dos desafios, ainda com altura automática. Foi substituída pela campanha de cinco fases na v0.7; o documento preserva a geometria e os testes daquele incremento.

## Desafios e soluções de referência

| Fase | Função | Parâmetros | Mira | Adversários móveis | Velocidade do goleiro |
|---|---|---|---|---|---|
| 1 — Frontal | Seno | amplitude 2,8; frequência 0,75 | 0° | 0 | 2,6 m/s |
| 2 — Esquerda | Quadrática | a=8 | −11,5° | 0 | 2,6 m/s |
| 3 — Direita | Quadrática | a=−8 | +11,5° | 0 | 2,6 m/s |
| 4 — Zigue-zague | Seno | amplitude 4; frequência 1,75 | +2° | 1 | 3,4 m/s |
| 5 — Contorno e retorno | Quadrática | a=8 | −11,5° | 2 | 3,8 m/s |
| 6 — Percurso combinado | Seno | amplitude 4; frequência 2,25 | −2° | 3 | 4,2 m/s |

Nas avançadas, cobrar perto de **1 s ou 3 s do ciclo de quatro segundos** permite passar pelas patrulhas com essas curvas. A cobrança em 1 s foi verificada com IA ativa a 30/60/144 atualizações/s; em 0 s, a mesma curva encontra um adversário móvel. Esses exemplos não provam exclusividade das soluções. Todas as famílias continuam disponíveis.

A fase 4 exige alternar lados por três passagens e observar uma patrulha. A quinta coloca duas barreiras à esquerda e duas patrulhas em diferentes profundidades, exigindo contorno/retorno com uma janela conjunta. A sexta tem quatro passagens alternadas e três patrulhas ao longo do caminho, favorecendo uma senoide de frequência maior.

Na quinta, a percepção do goleiro foi calibrada em **6 m**, com velocidade 3,8 m/s; nas outras, são 8 m. O alcance menor mantém a rota quadrática possível dentro dos coeficientes atuais. Reação 0,28 s, antecipação 0,14 s, dimensões e algoritmo reativo preservados. A dificuldade vem do conjunto, não de aumentar todos os números ao mesmo tempo. A dupla ainda precisa avaliar diversão e equilíbrio.

## Geometria

Distância inicial 24 m, avanço em Z de 8 m/s, raio 0,14 m e altura automática inalterados. Origem lateral X=0 nas fases 4 e 6; X=−6 na quinta.

Cada barreira é uma fileira de adversários em X inteiro de −9 a +9. São omitidos os jogadores com `|X − centro da passagem| < 1,2`. Cada caixa tem 0,96×1,88×0,56 m; espaçamentos remanescentes impedem a bola de passar entre jogadores. São 50, 33 e 66 adversários fixos nas fases 4, 5 e 6.

| Fase | Z das fileiras | Centro X das passagens, na mesma ordem |
|---|---|---|
| 4 | 20,64; 13,68; 6,96 | +4; −3,5; +4,5 |
| 5 | 16,80; 8,40 | −6,5; −6 |
| 6 | 21,60; 16,80; 10,80; 5,28 | +4; −4; +3,5; −4,5 |

Os adversários móveis percorrem somente X, com Z fixo. Trilhos no chão mostram seus limites, e o uniforme laranja os diferencia dos fixos.

| Fase | Centro X / Z | Amplitude |
|---|---|---|
| 4 | −0,031 / 10,56 | 2,2 |
| 5 | −6,58 / 13,68; −4,63 / 4,32 | 2,2; 2,5 |
| 6 | −0,058 / 18,72; −0,620 / 13,44; −1,320 / 7,68 | 2,2; 2,5; 2,8 |

## Relógio, movimento e prévia

```text
X_adversário(t) = centroX + amplitude * sen(2*pi*t/4 + fase)
fase = −2*pi*((24 − Z_adversário)/8)/4
```

`t` é o tempo da cena. Avança também durante edição, espera e resultado. Preparar outra tentativa não reinicia o ciclo; nova fase/reinício de campanha começa em zero. O HUD mostra o ciclo, que permite reproduzir a janela sem depender de reflexos aleatórios. Esperar não consome tentativa.

A prévia continua mostrando a posição exata da bola e corta nos obstáculos **fixos**. Não calcula o futuro das patrulhas ou do goleiro; o jogador interpreta a passagem. A colisão real compara a bola e a patrulha no mesmo intervalo, com subdivisão pela curvatura relativa, inclusive quando os extremos de um movimento não revelam a travessia.

## Fluxo e continuidade

Um gol permite avançar após o retorno do goleiro. Vitória só na sexta. Três erros em qualquer fase causam derrota e reinício pela primeira; não há checkpoint após o tutorial. Modelos são provisórios e altura segue automática. Alterar a altura futuramente exigirá reavaliar os corredores, pois isso pode permitir passar por cima.

Para jogar: `./run.ps1` na raiz, ou `./CG_Reinicio/run.ps1` na pasta externa. Use V para ler os corredores na vista XZ. [Verificações e capturas Windows](evidencias/VERIFICACAO_AVANCADAS_V06.md). Código e documentos atuais somente locais.
