# Terceira fase: lateral direita — v0.5

> Histórico da v0.5. Esta lateral direita foi retirada da campanha na v0.7 por repetir a esquerda. A terceira atual é a [cobrança ao ângulo com altura e salto](FASE_03_ALTURA_V07.md); são cinco fases. Este arquivo preserva o desenho anterior.

A v0.5 acrescentou a lateral direita como simetria da segunda fase, após a revisão da barreira esquerda. Geometria e sinal dos parâmetros foram espelhados para preservar o comportamento. Esta fase foi retirada na reorganização v0.7 por repetir o mesmo aprendizado.

## Geometria e matemática

A fase é refletida no plano YZ: `X → −X`. Altura Y e avanço Z permanecem iguais. `criarCampanhaInicial()` copia a definição da lateral esquerda e inverte a origem lateral, as posições X dos adversários e a mira inicial. Distância, três tentativas, arco vertical e parâmetros da IA são preservados.

| Elemento | Fase 2: X / Z | Fase 3: X / Z |
|---|---|---|
| Bola | −6 / 24 | +6 / 24 |
| Adversário 1, externo | −4,50 / 14,00 | +4,50 / 14,00 |
| Adversário 2 | −3,55 / 14,24 | +3,55 / 14,24 |
| Adversário 3 | −2,60 / 14,48 | +2,60 / 14,48 |
| Adversário 4 | −1,65 / 14,72 | +1,65 / 14,72 |
| Goleiro inicial | 0 / 0,70 | 0 / 0,70 |

A reta inicial aponta para dentro, com mira −14°, e encontra a barreira. A solução quadrática correspondente à da esquerda usa **a=−8 e mira=+11,5°**: começa abrindo para a direita e retorna ao gol.

```text
u = 8*t/24
X(u) = 6 + 24*u*tan(11,5°) − 8*u²
Y(u) = 0,14 + 4*u*(1,2−u)
Z(u) = 24*(1−u)
```

Em `u=1`, X≈+2,883. A bola inteira cruza a linha do gol em `u≈1,005833`, X≈+2,81773. Uma reta para o mesmo ponto no plano do gol é bloqueada. O goleiro continua observando somente posição/velocidade da bola; não recebe a função nem a trajetória futura.

As três famílias continuam disponíveis. O contorno é favorecido pela geometria, sem regra que force a quadrática. Para espelhar uma trajetória da esquerda, invertem-se a mira e o coeficiente quadrático ou a amplitude do seno; a frequência permanece igual.

## Como experimentar

1. Executar `./run.ps1` na raiz do projeto ou `./CG_Reinicio/run.ps1` na pasta externa.
2. Marcar na primeira fase com o seno inicial. Aguardar o retorno do goleiro e usar R/“Próxima fase”.
3. Na segunda, usar Quadrática, a=8 e mira=−11,5°. Marcar e avançar novamente.
4. Na terceira, observar a reta bloqueada. Escolher Quadrática, digitar **−8**, sair do campo com Enter e ajustar a mira para **+11,5°** com setas/botões. A prévia já se atualiza durante a edição válida.
5. Conferir a passagem externa com V na vista XZ e cobrar.

Gol na fase 2 agora libera a fase 3. Gol na terceira encerra as três fases disponíveis. Três erros em qualquer fase causam derrota; reiniciar retorna à fase frontal. A quarta fase ainda está pendente.

Evidências da implementação: [verificação Windows v0.5](evidencias/VERIFICACAO_FASE03_V05.md). Na etapa v0.5, a fase 2 já tinha revisão manual; a lateral direita ainda precisava de avaliação de jogabilidade.
