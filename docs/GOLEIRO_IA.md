# Goleiro com IA reativa — v0.2

> Histórico da configuração inicial. Na v0.7, há velocidades por fase e salto reativo somente na terceira, com colisão em X/Y e recuperação após pouso. Configuração atual em [FASE_03_ALTURA_V07.md](FASE_03_ALTURA_V07.md).

> Atualização v0.3: há uma primeira fase com três tentativas, conclusão/derrota e R contextual; ver [FASE_01.md](FASE_01.md). As regras atuais da partida prevalecem sobre os controles de bancada ilimitada descritos nas versões anteriores.

Implementado na bancada local em 04/12/2026, após aprovação da dupla. O design e os modelos continuam provisórios; esta etapa acrescenta comportamento e colisão ao goleiro.

## Executar e experimentar

Na raiz `CG_Reinicio`, pelo PowerShell:

```powershell
.\build.ps1 -Test
.\run.ps1
```

Controles da bancada continuam descritos em [MECANICA_V01.md](MECANICA_V01.md). Pressione **D**, fora de um campo de edição, para ver estado, posição, alvo, velocidade, caixa de colisão e linha de percepção do goleiro. A interface também informa quando ele está retornando ao centro; aguardar esse retorno e usar R/“Nova tentativa” antes de cobrar novamente.

Casos reproduzíveis na cena atual, com mira em 0 grau e amplitude 2,8:

| Função / frequência | Resultado verificado |
|---|---|
| Seno, frequência 0,75 | Gol: a bola passa pelos adversários e escapa do alcance do goleiro |
| Seno, frequência 1,5 | Defesa: goleiro corrige seu deslocamento e toca a bola antes da linha |
| Reta, sem ajuste de mira | Bloqueio por adversário antes de alcançar o goleiro |

São exemplos da calibração atual, não garantias para outras posições/fases ou parâmetros. A prévia continua considerando somente obstáculos fixos; ela não anuncia gol ou defesa do goleiro.

## Percepção, decisão e ação

O algoritmo é uma máquina de estados finitos reativa, compatível com o exemplo da aula 21. A classe `Goleiro` recebe apenas uma observação da **posição atual e velocidade medida da bola**. Não recebe família da função, coeficientes, parâmetros da mira nem pontos da prévia; não consulta posições futuras da trajetória.

| Estado | Comportamento / transição |
|---|---|
| Esperando (`Pronto`) | No centro, pronto. Edição dos parâmetros não altera seu estado ou posição |
| Observando (`Observando`) | Começa após o disparo; espera a bola entrar na distância de percepção |
| Reagindo (`Reagindo`) | Conta o tempo de reação, mantendo posição; depois passa a defender |
| Defendendo (`Defendendo`) | Atualiza alvo com antecipação curta e desloca lateralmente com velocidade limitada |
| Recuperando (`Recuperando`) | Após qualquer resultado, volta ao centro com velocidade limitada; fica pronto após uma breve pausa |

A cada passo fixo de 1/120 s, a simulação observa a posição da bola e mede a velocidade pela diferença entre duas posições já ocorridas. A estimativa lateral é:

```text
alvo = bola.x + bola.velocidade.x * antecipacao
alvo = limitar(alvo, limite_esquerdo_do_goleiro, limite_direito_do_goleiro)
deslocamento = limitar(alvo - goleiro.x, -velocidade_maxima * dt, +velocidade_maxima * dt)
```

A estimativa muda quando a bola inverte a direção. Isso permite erro de posicionamento e correção, em vez de uma previsão perfeita do ponto de chegada. O corpo permanece dentro do gol, considerando a própria largura. Não há sorteio de defesa nem resultado decidido por proximidade.

## Configuração inicial

Valores em `ConfiguracaoGoleiro`, no arquivo `src/mecanica.hpp`; são calibração de jogabilidade:

| Parâmetro | Valor inicial | Finalidade |
|---|---|---|
| Z do goleiro | 0,7 m | Posicioná-lo à frente da linha do gol |
| Distância de percepção | 8 m à frente do goleiro | Inicia reação quando a bola chega a Z ≤ 8,7 m |
| Tempo de reação | 0,28 s | Espera antes de movimentar; transições discretizadas pelo passo fixo |
| Velocidade lateral máxima | 2,6 m/s | Limita alcance antes da bola chegar |
| Antecipação | 0,14 s | Projeta brevemente a velocidade observada |
| Caixa de colisão | 1,10 m de largura × 1,90 m de altura × 0,56 m de profundidade | Volume envolvente da figura provisória |
| Velocidade de recuperação | 1,7 m/s | Retorno visível ao centro |
| Pausa de recuperação | Aproximadamente 0,25 s | Intervalo final antes de nova cobrança |

Após a percepção, o movimento só começa depois do atraso, no limite de um passo. Parâmetros de fases diferentes poderão mudar percepção, reação, velocidade e antecipação. Não foram adicionados controles de dificuldade ao jogador nesta etapa.

## Colisão móvel e resultado

O goleiro usa uma AABB que acompanha sua posição lateral. Para cada trecho de avanço da bola, subtrai-se o deslocamento do goleiro das posições da esfera e faz-se o teste contínuo no referencial da caixa. Assim, um goleiro que cruza o caminho entre dois quadros também pode defender, sem depender de sobreposição apenas nos extremos.

A subdivisão por curvatura e a tolerância conservadora de 0,001 m usadas nos obstáculos estáticos também se aplicam ao contato com o goleiro. A primeira colisão encerra a tentativa como `Defesa` (“Defesa do goleiro!”). Colisões e passagem do gol são comparadas pelo instante: um bloqueio anterior por adversário não vira defesa; uma defesa anterior ao gol impede a pontuação. A posição do goleiro é interpolada até o instante do contato antes da recuperação.

Durante a recuperação, a bola pode ser reiniciada e os parâmetros podem ser editados, mas o goleiro não é teletransportado. Nova cobrança só começa quando ele está pronto. O relógio da recuperação continua mesmo que o jogador edite campos ou reinicie repetidamente a bola.

## Código e verificação

- `src/goleiro.cpp`: estados, percepção, decisão, movimento, volume e contato móvel.
- `src/mecanica.hpp`: configurações e interfaces de observação, estado e eventos.
- `src/mecanica.cpp`: liga a IA ao passo fixo de voo, observa a bola e resolve o primeiro evento.
- `src/principal.cpp`: figura provisória amarela, estado na interface e diagnóstico com D.
- `testes/testes_goleiro.cpp`: testes de comportamento, limites, colisão móvel, recuperação e equilíbrio.

O requisito R06 tem implementação e evidências nesta bancada, junto com o contato móvel de R05. Para o relatório SBC, explicar percepção → estimativa → ação, apresentar a tabela de estados e incluir uma captura de defesa e outra de gol. Ver [registro de verificação v0.2](evidencias/VERIFICACAO_GOLEIRO_V02.md).

Ainda pendentes: campanha/quatro fases, modelos/animações finais, saltos/mergulhos, testes no computador de Gustavo e relatório final. A defesa atual é por deslocamento lateral com caixa envolvente; não reproduz a anatomia detalhada das mãos/pernas. Nenhum recurso foi publicado no GitHub por esta etapa.
