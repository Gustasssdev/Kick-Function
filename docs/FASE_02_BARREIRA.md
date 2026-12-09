# Segunda fase: contorno externo da barreira — v0.4

> Geometria lateral preservada na v0.7. O gol agora libera a [cobrança ao ângulo com altura/salto](FASE_03_ALTURA_V07.md), na campanha de cinco fases. A lateral direita simétrica foi retirada. Revisão manual desta barreira confirmada pelo usuário em 08/12/2026.

Objetivo definido pela dupla: construir uma barreira que favoreça a trajetória quadrática por fora, na cobrança lateral esquerda. A fase foi integrada à campanha depois da primeira. Mantém três tentativas, um gol para avançar/concluir e derrota reiniciando pela primeira fase.

## Desenho

![Vista de cima e detalhe do corredor externo](evidencias/fase02-barreira-desenho.png)

Versão vetorial: [desenho em SVG](evidencias/fase02-barreira-desenho.svg). O desenho é uma ilustração matemática da geometria; as capturas reais do jogo estão no [registro de verificação](evidencias/VERIFICACAO_FASE02_V04.md).

A bola começa à esquerda do gol. Quatro adversários formam uma barreira compacta e levemente inclinada; o corredor externo fica à esquerda dessa barreira. A reta para o gol encontra os adversários. Uma quadrática com curvatura positiva e mira inicial para fora pode abrir pela esquerda e retornar para a abertura depois de passar pela extremidade.

Isso favorece a função pela geometria. As três famílias continuam disponíveis, sem regra que obrigue escolher quadrática ou atribua gol pelo tipo de função. Não foi alterada a dificuldade do goleiro nem o arco de altura.

## Coordenadas da fase

Escala de jogo em metros; X lateral, Y altura e Z distância à linha do gol.

| Elemento | X | Z |
|---|---|---|
| Bola | -6,00 | 24,00 |
| Adversário 1, extremidade externa | -4,50 | 14,00 |
| Adversário 2 | -3,55 | 14,24 |
| Adversário 3 | -2,60 | 14,48 |
| Adversário 4 | -1,65 | 14,72 |
| Goleiro, posição inicial | 0,00 | 0,70 |

Cada adversário usa a caixa envolvente já existente, de 0,96 m de largura, 0,56 m de profundidade e 1,88 m de altura. As posições próximas impedem a bola de atravessar entre jogadores. Na região da barreira, o arco automático coloca o centro da bola em torno de 1,4 m, portanto a solução deve contornar lateralmente em vez de depender de passar por cima.

Os valores ficam em `criarCampanhaInicial()` de `src/partida.cpp`. A origem lateral é `Mundo.xInicial`, em `src/mecanica.hpp`; a posição, prévia, bola renderizada e cobrador usam essa mesma origem. A câmera 3D se adapta para enquadrar cobrança e gol. Na primeira fase, `xInicial=0` preserva a cena anterior.

## Exemplo de trajetória verificado

Na segunda fase, escolher **Quadrática**, ajustar **a=+8** e **mira=-11,5°**. Com o domínio já adotado:

```text
u = 8*t/24
X(u) = -6 + 24*u*tan(-11,5°) + 8*u²
Y(u) = 0,14 + 4*u*(1,2-u)
Z(u) = 24*(1-u)
```

O termo `xInicial=-6` desloca o ponto inicial; não altera a forma da função, a altura ou o domínio. A mira e a curvatura atuam juntas: a direção inicial aponta para fora e o termo positivo quadrático faz a bola retornar.

| Progresso | X aproximado | Z | Leitura |
|---|---|---|---|
| 0 | -6,000 | 24,0 | Partida apoiada no chão |
| 0,25 | -6,721 | 18,0 | A bola abre para fora |
| 0,40 | -6,673 | 14,4 | Passa à esquerda da barreira |
| 0,75 | -5,162 | 6,0 | Retorna em direção ao gol |
| 1 | -2,883 | 0,0 | Centro no plano do gol |

A bola inteira cruza em u≈1,005833, com X≈-2,81773; a simulação registra gol com o goleiro ativo. Uma reta mirando o mesmo ponto no plano do gol usa aproximadamente +7,40° e é bloqueada pelo adversário externo. A mira inicial da fase é +14°, com função reta, para a prévia mostrar a rota bloqueada antes de qualquer tentativa.

Uma amostragem de 201 rotas retas voltadas à abertura e dentro dos limites de mira foi bloqueada. Isso é evidência numérica da configuração, não prova de todos os valores contínuos nem de exclusividade da solução quadrática.

## Como experimentar

1. Iniciar normalmente com `./CG_Reinicio/run.ps1` a partir da pasta externa, ou `./run.ps1` dentro da raiz do projeto.
2. Na primeira fase, o seno inicial (amplitude 2,8, frequência 0,75 e mira 0°) permite marcar. Aguardar o goleiro e usar R/“Próxima fase”.
3. Observar a rota reta inicial bloqueada na segunda fase; ajustar os parâmetros antes de disparar não gasta tentativa.
4. Selecionar Quadrática pelo botão ou tecla 2; digitar 8 no coeficiente e sair do campo com Enter. Ajustar a mira até -11,5° com as setas/botões.
5. Usar V para conferir a passagem pela extremidade na vista XZ, depois cobrar.

Não foram adicionados personagens finais, novas animações, controle de potência ou funções novas. Fases 3 e 4 e equilíbrio final da campanha continuam pendentes. A vitória atual encerra as duas fases disponíveis, não as quatro do escopo final. Nenhum conteúdo enviado ao GitHub nesta etapa.
