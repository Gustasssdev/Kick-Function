# Painel esportivo e comemoração — v0.9

Implementação autorizada pela dupla após aprovação da prévia visual neste chat. Incremento de apresentação sobre a v0.8: cinco fases, trajetórias, dificuldades, limites da prévia e regras da campanha preservados. Não foram acrescentadas fases ou modelos.

## Experiência do jogador

- HUD superior: identificação do jogo, fase e tentativas restantes.
- Campo usa toda a largura; a preparação fica na faixa inferior grafite com destaque verde-lima.
- Aba **Trajetória**: seleção de reta/quadrática/seno, parâmetros da família escolhida e mira.
- Aba **Altura**: disponível somente na terceira fase, com curva vertical A, subida inicial B e mira. Os dois coeficientes afetam conjuntamente pico e chegada. Altura automática nas demais fases.
- Deslizantes, valores digitáveis e pequenos botões +/− ajustam os mesmos parâmetros. Mira também aceita digitação. Ponto e vírgula decimais continuam aceitos; valor incompleto/inválido mantém a última prévia e bloqueia o disparo.
- Fórmulas e dados internos da IA saíram do painel principal. A matemática continua em `MECANICA_V01.md` e `FASE_03_ALTURA_V07.md`; volumes/diagnóstico continuam disponíveis por D.
- O painel pode ser recolhido na preparação e recolhe automaticamente no voo/resultado. Reabre na próxima tentativa/fase. Alterar a apresentação não altera o relógio das patrulhas.
- Prévia amarela e percurso anterior azul conservam as regras da v0.8. A ficha **Última tentativa** abre sob consulta, com resultado e parâmetros originais; inclui ciclo somente com patrulhas. H ou o botão da ficha oculta o rastro sem apagar o registro. Esc fecha a ficha.
- O rodapé usa uma ação contextual: cobrar, próxima tentativa, próxima fase ou reiniciar. Espaço/R continuam disponíveis fora dos campos. Câmeras V e controles de mira por setas foram preservados.

## Faixa de gol

Uma transição real de `BolaEmVoo` para `FaseConcluida`/`Vitoria`, com `ResultadoCobranca::Gol`, inicia **GOOOOOOOL!!!**. A faixa horizontal entra no centro do campo, tem pequeno impacto de escala, permanece e sai em aproximadamente dois segundos. Campo e jogadores continuam visíveis ao redor.

Durante esse intervalo, R e os botões de continuidade não mudam a fase nem reiniciam a campanha. O goleiro continua sua recuperação real. Depois da faixa aparece o resultado habitual, com botão/R para continuar; a última fase mostra a vitória. A passagem de fase continua explícita, como na base anterior.

Prévia, chute em voo, defesa, bloqueio, trave e erro não iniciam a comemoração. O resultado/contador permanece sob responsabilidade de `Partida`; a camada de apresentação não marca gols nem concede tentativas. Atualizar/desenhar o mesmo gol não repete a faixa. Reinício/troca de fase limpa a apresentação antiga.

## Integração técnica

| Parte | Integração real |
|---|---|
| `apresentacao.hpp/.cpp` | Disposição compartilhada entre desenho/cliques, transformação lógico/pixel, temporizador e bloqueio visual de continuidade |
| `desenho_interface.hpp/.cpp` | Primitivas 2D e atlas de texto em memória gerado a partir da fonte Helvetica do FreeGLUT; suporta acentos portugueses sem distribuir fontes externas |
| `painel.cpp` | Desenha HUD, abas, campos/deslizantes, ficha, resultado e faixa; lê `Partida`, parâmetros e estado da interface |
| `principal.cpp` | Callbacks de teclado/mouse/arraste, validação existente, avanço real da partida e notificação da transição de gol |
| `compilar.ps1` | Compila a apresentação; executa a suíte pura `apresentacao` junto às sete anteriores; `build.ps1` permanece como atalho |

O viewport 3D fica entre HUD e faixa inferior, sem lateral reservada. A geometria lógica usa a mesma escala nos desenhos e cliques. Recolher aumenta o viewport, sem alterar câmeras por atalho ou dados de trajetória; a vista lateral adapta o enquadramento ao novo aspecto para preservar a leitura do arco. OpenGL/FreeGLUT e MSYS2 existentes foram mantidos. A prévia em HTML aprovada é referência visual; não há navegador, JavaScript, novo motor ou instalação de skills necessários para executar o jogo.

## Referências utilizadas

As orientações abaixo serviram para organização visual e legibilidade, adaptadas à implementação própria; os exemplos de Godot/Unity não foram incorporados:

- [game-ui-ux](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/blob/main/skills/disciplines/game-ui-ux/SKILL.md): layout por regiões, escala consistente, foco e separação entre interface e regras.
- [create-game-assets](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/blob/main/skills/disciplines/create-game-assets/SKILL.md), [direção visual](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/blob/main/skills/disciplines/create-game-assets/references/art-direction.md): paleta com funções estáveis, geometria/ícones coerentes e avaliação em contexto.
- [Integração com tecnologias próprias](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/blob/main/router/references/custom-engines.md): preservar a tecnologia existente e usar APIs comprovadas no projeto.

Nenhum pacote de personagens, imagem gerada ou fonte externa foi acrescentado. A modelagem do colega continua independente desta etapa.

## Aceite e verificação

Aceite: controles visíveis sem sobreposição, edição e arraste atualizando prévia, rascunho bloqueando chute, histórico original preservado, cinco gols comemorados uma vez, avanço/reinício bloqueado durante a faixa, vitória posterior ao quinto gol e reinício sem faixa antiga. Verificar também teclado, botão e resize no Windows.

Reprodução: `./build.ps1 -Test -Smoke`. Evidências e limites em [VERIFICACAO_PAINEL_V09.md](evidencias/VERIFICACAO_PAINEL_V09.md). A execução de teste pode usar janela oculta: o modo `--smoke-test` desenha explicitamente no framebuffer real sem depender da exposição da janela pelo Windows.

Para o relatório SBC, descrever viewport/camada 2D, atlas de texto, ciclo de entrada/validação, registro da última cobrança e comemoração orientada ao evento real. Incluir capturas atuais e citar as orientações utilizadas. A faixa e o novo layout são decisões da dupla, não requisitos específicos do professor.
