# Primeira fase completa — v0.3

> Histórico do primeiro incremento. Na versão atual v0.4, gol na primeira fase libera a lateral esquerda; a campanha só termina após a segunda fase disponível. Ver [FASE_02_BARREIRA.md](FASE_02_BARREIRA.md) para o catálogo e fluxo atuais.

A versão atual oferece uma fase jogável, **Cobrança frontal**, com objetivo, três tentativas, conclusão por gol, derrota e reinício. A cena, as funções, a altura automática e a dificuldade do goleiro foram mantidas da v0.2. O visual e os personagens continuam provisórios.

As quatro fases continuam no planejamento; somente a primeira está no catálogo disponível. A conclusão desta fase encerra a campanha de uma fase desta versão, exibindo “FASE CONCLUÍDA”. Não indica que as quatro fases finais já estejam prontas.

## Executar

Se o terminal estiver na pasta externa do projeto, `CG_Falta_Matematica`, execute:

```powershell
.\CG_Reinicio\run.ps1
```

Dentro de `CG_Reinicio`, os comandos são:

```powershell
.\build.ps1 -Test
.\run.ps1
```

## Regras e controles

1. A fase começa com três tentativas. Escolha função, parâmetros e mira; a prévia atualiza imediatamente.
2. Uma tentativa é consumida **somente quando um chute válido começa**. Editar, observar, trocar de câmera ou informar número incompleto não consome tentativa.
3. Durante o voo, os controles da cobrança ficam bloqueados. Câmeras e diagnóstico continuam disponíveis.
4. Gol conclui a fase, inclusive quando acontece na terceira tentativa.
5. Defesa, adversário, trave, chão ou bola fora são erros. Se ainda houver tentativas, R ou **Próxima tentativa** volta à preparação, preservando os parâmetros para ajuste.
6. O terceiro erro causa derrota. Não existe quarta cobrança; editar parâmetros não apaga o resultado nem renova o contador.
7. Na conclusão ou derrota, R e o botão central iniciam uma nova campanha pela primeira fase, restaurando três tentativas e os parâmetros iniciais.

O goleiro continua retornando ao centro após cada resultado. Pode-se preparar a próxima tentativa enquanto ele retorna, mas a cobrança só é liberada quando estiver pronto. Reiniciar a campanha também aguarda essa recuperação, evitando reposicionamento instantâneo.

R não cancela uma bola em voo nem renova tentativas durante a preparação. Após gol/derrota, o ajuste de funções e mira só volta a ser permitido ao reiniciar. Ao editar um campo, Enter sai da edição; a prévia não depende de Enter. Esc fecha a aplicação; menu e seleção de cobrador ainda não existem.

O contador mostra **tentativas restantes para novos disparos**, portanto diminui no início da cobrança atual. Por exemplo, durante o primeiro chute aparece 2/3.

## Organização do código

| Componente | Responsabilidade |
|---|---|
| `DefinicaoFase` em `src/partida.hpp` | Identificador, título, cena, parâmetros iniciais e limite de tentativas |
| `criarCampanhaInicial()` em `src/partida.cpp` | Catálogo atual com uma fase frontal |
| `Partida` | Estado da partida, consumo de tentativas, tratamento único do resultado, avanço e reinício |
| `Cobranca` / `Goleiro` | Trajetória, movimento e colisões, sem controle dos contadores da campanha |
| `src/principal.cpp` | Apresenta os estados e chama ações permitidas, sem alterar diretamente a simulação |

Estados: preparação → voo → resultado da tentativa, fase concluída, vitória ou derrota. O resultado só é processado ao sair do estado de voo; continuar a atualização para recuperar o goleiro não conta a mesma cobrança novamente.

A estrutura aceita um catálogo com mais fases. Um gol numa fase intermediária produz `FaseConcluida`; a ação de avançar carrega os novos dados e três tentativas. Um gol na última fase produz `Vitoria`; derrota em qualquer fase reinicia desde a primeira. Essa progressão foi testada com um catálogo fictício de duas fases nos testes, sem disponibilizar uma segunda fase no jogo.

## Verificação

Os testes da mecânica e da IA foram mantidos; uma terceira suíte verifica as regras da partida. O teste gráfico agora percorre vitória, reinício, três erros (incluindo uma defesa), derrota, bloqueio da quarta cobrança e novo reinício, usando teclado e cliques nos botões da aplicação.

Registro: [VERIFICACAO_FASE01_V03.md](evidencias/VERIFICACAO_FASE01_V03.md).

Ainda pendentes: fases 2–4, equilíbrio de dificuldade por fase, modelos/animações e seleção dos cobradores, menu, testes no PC de Gustavo, relatório SBC e pacote final. Nenhum arquivo foi enviado ao GitHub nesta etapa.
