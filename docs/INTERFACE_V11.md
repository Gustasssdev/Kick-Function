# Interface v1.1 — tela inicial e tela de cobrança

09/12/2026. Nova interface, baseada na prévia aprovada pela dupla: três imagens de referência com a tela inicial, a cobrança com os menus fechados e o menu Amplitude aberto. Mecânica, IA, fases e regras não mudaram. A interface só consulta a `Partida`; tentativas, gols e o relógio das patrulhas continuam no núcleo.

Paleta: grafite `#1B2227`, borda `#2E3840` e verde-lima `#C6F35A`. Os títulos grandes usam as letras vetoriais do FreeGLUT, condensadas na horizontal. Os demais textos usam o atlas da fonte Helvetica do FreeGLUT, que já existia. Não há fontes nem imagens externas.

## Telas

`principal.cpp` guarda o estado `TelaJogo { Inicial, Jogo }`. O jogo abre na tela inicial. Depois que a campanha começa, a partida segue como antes: preparação, voo, tentativa encerrada, fase concluída, vitória ou derrota.

### Tela inicial

![Tela inicial](evidencias/interface-v11-tela-inicial.png)

- **Fundo:** a cena 3D do estádio na vista aberta (câmera 0), na janela inteira, escurecida por um retângulo preto com 55% de opacidade.
- **Título:** painel grafite preso ao topo, com borda e só os cantos de baixo arredondados, mostrando **KICK FUNCTION** ("FUNCTION" em verde-lima) e o subtítulo `f(x) · COBRANÇA DE FALTAS`.
- **Placar e campo:** faixas no estilo placar, `FASES | 5` e `3 | TENTATIVAS`, com pontas em chevron, e um campo em miniatura, um trapézio com faixas de grama e as linhas.
- **Botões e rodapé:** botões **JOGAR** (verde-lima), **COMO JOGAR** e **SAIR**; no rodapé, as teclas desenhadas `ENTER para começar · ESC para sair`.
- **ENTER ou JOGAR:** inicia a campanha na primeira fase, na vista do cobrador. Nessa tela, Espaço, números e R não fazem nada, e nenhuma tentativa é consumida.
- **COMO JOGAR:** abre uma janela com os controles. VOLTAR, Esc ou um clique fora da janela a fecham. Enquanto ela está aberta, os botões de baixo ficam bloqueados.
- **ESC ou SAIR:** fecha o jogo. Se a janela de controles estiver aberta, o Esc só a fecha.

![Como jogar](evidencias/interface-v11-como-jogar.png)

### Tela de cobrança

![Cobrança na vista do cobrador](evidencias/interface-v11-cobranca.png)

O painel inferior grande foi removido, e a cena 3D ocupa a janela inteira. A cobrança começa na **Vista do cobrador** (câmera 3). V alterna as quatro vistas: cobrador → 3D → de cima → de lado. Nas vistas de cima e de lado, que são ortográficas, as arquibancadas não são desenhadas, porque a lateral cobria o campo.

| Região | Conteúdo |
|---|---|
| Canto superior esquerdo | Mini-placar com "KICK FUNCTION", "FASE 01 / 5", o nome da fase e um tracinho por tentativa (verde-lima = restante, cinza = usada). Abaixo: prévia completa/parcial, o ciclo das patrulhas (fases 4–5) e a dica da fase. A tecla D acrescenta o diagnóstico da IA. |
| Topo, ao centro | Barra de chips com rótulo e valor atual: FUNÇÃO, AMPLITUDE (vira "CURVA a" na quadrática; some na reta), FREQUÊNCIA (só no seno), MIRA e, só na fase 3, ALTURA A e ALTURA B. Um valor inválido deixa o chip com borda vermelha. |
| Canto superior direito | "Vista do cobrador [V]" (ou a vista atual), "Rastro [H]" e, embaixo, "Última tentativa", que abre a ficha. |
| Bola | Círculo de mira: anel branco, um arco verde-lima que gira com a mira e o ângulo escrito ao lado (`0,0°`, `+2,5°`). Aparece só durante a preparação. |
| Rodapé | Resumo da função (`SENO · A 2,8`) e a barra de teclas `← → Mira · F Funções · V Câmera · R Reiniciar · ESPAÇO Chutar`. O trecho ESPAÇO pode ser clicado e fica apagado quando o chute está bloqueado. |

### Painéis dos chips

![Menu aberto](evidencias/interface-v11-menu-aberto.png)

Clicar em um chip abre, logo abaixo dele, um painel de 330 px:

- **Campos numéricos:** nome do valor e o valor grande em verde-lima, botões − e +, a barra deslizante e uma dica de uma linha. Um clique no valor o torna editável: o texto digitado aparece com cursor, e ponto ou vírgula servem como separador.
- **FUNÇÃO:** os três botões (Reta, Quadrática, Seno) e a fórmula da função escolhida, `X(u) = x0 + D·u·tg(mira) + L(u)` com `L(u) = 0`, `a·u²` ou `A·sen(2·pi·f·u)`. É o pedido explícito desta versão; antes as fórmulas ficavam só na documentação.
- **Só um painel por vez.** Clicar de novo no mesmo chip, apertar Esc, chutar ou clicar fora dos controles fecha o painel. Trocar de função fecha o painel de um valor que deixou de existir, como FREQUÊNCIA ao passar para a reta.
- **Regras de edição mantidas.** Validação, limites e passos são os mesmos (`faixaCampo()` agora centraliza os valores que antes estavam repetidos). Um valor válido atualiza a prévia na hora. Um campo incompleto mantém a última prévia, mostra o aviso vermelho abaixo da barra e bloqueia o chute.

![Entrada inválida](evidencias/interface-v11-entrada-invalida.png)

### Resultados

- **Tentativa encerrada sem gol:** um cartão acima da barra de teclas mostra o resultado (NA BARREIRA, DEFESA DO GOLEIRO…), as tentativas restantes e o botão **Próxima tentativa [R]**, que fica bloqueado enquanto o goleiro volta.
- **Faixa GOOOOOOOL!!!, ficha da última tentativa e cartões de fase concluída, vitória e derrota:** continuam com o mesmo comportamento, agora posicionados sobre a janela inteira.

![Tentativa encerrada](evidencias/interface-v11-tentativa-encerrada.png)

![Ficha da última tentativa na vista de cima](evidencias/interface-v11-ficha-vista-cima.png)

![Altura na vista de lado](evidencias/interface-v11-altura-vista-lado.png)

## Controles

| Ação | Controle |
|---|---|
| Começar / sair (tela inicial) | ENTER ou JOGAR / ESC ou SAIR |
| Abrir o painel de um valor | Clique no chip; clicar de novo fecha |
| Escolher reta/quadrática/seno | 1/2/3, ou F (menu de funções) e o botão |
| Editar um valor | Clique no valor do painel e digite; −/+, deslizante ou setas cima/baixo |
| Percorrer valores / sair da edição | Tab (abre o painel do próximo valor) / Enter |
| Altura A e B (terceira fase) | Chips ALTURA A/B ou T |
| Mira horizontal | Setas esquerda/direita, chip MIRA |
| Chutar | Espaço ou ESPAÇO na barra de teclas; fecha o painel aberto |
| Próxima tentativa/fase ou reinício | R ou o botão do cartão |
| Vista cobrador / 3D / de cima / de lado | V ou o botão de vista |
| Rastro real / volumes e diagnóstico | H ou o botão Rastro / D |
| Última tentativa | Botão no canto superior direito |
| Fechar ficha / painel / jogo | Esc, nessa ordem de prioridade |

## Código

- `src/apresentacao.hpp/.cpp`: geometria compartilhada entre desenho e cliques. `DisposicaoTelaInicial` cobre a tela inicial. `DisposicaoInterface` cobre placar, chips, painéis, botões, barra de teclas e cartões. `chipsVisiveis()` e `faixaCampo()` não dependem de OpenGL. A escala toma 1280 × 720 como referência, então a área lógica nunca fica menor que isso.
- `src/tela_inicial.hpp/.cpp`: desenho da tela inicial e lista do "Como jogar".
- `src/painel.cpp`: desenho da tela de cobrança.
- `src/desenho_interface.hpp/.cpp`: novas primitivas, como texto vetorial condensado, texto espaçado, cantos arredondados seletivos, polígonos, teclas desenhadas e setas.
- `src/principal.cpp`: estado de tela e de menu (`menuAberto`), projeção da bola na tela para o círculo de mira (`gluProject`), teclado e mouse.

## Verificação (Linux, Mesa Intel Iris Xe)

- **`./build.sh --test`:** oito suítes, **690 checagens**. A suíte de apresentação subiu de 56 para 124: a geometria da tela inicial entrou e a do painel inferior antigo foi trocada pela da nova tela.
- **`./build.sh --smoke`:** **18 etapas PASS**, incluindo as novas `SMOKE_TITLE_SCREEN` e `SMOKE_CHIP_MENUS`, com a campanha completa, cinco comemorações, derrota e reinício.
- **Ajustes no smoke test:** etapas que clicavam no painel antigo agora abrem o chip correspondente. As verificações de regra continuam as mesmas. O detalhe está no commit `73053ec`.
- **Ajustes no ambiente de teste:** o `build.sh --smoke` desativa o vsync, porque com a janela encoberta o teste travava. No modo de teste, teclas e cliques reais na janela são ignorados, e a janela fechada antes do fim passa a contar como falha.
- **Não testado:** Windows (o `compilar.ps1` recebeu o arquivo novo), avaliação manual completa e DPI alto.
