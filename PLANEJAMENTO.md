# Planejamento do trabalho final de Computação Gráfica

Atualização: 09/12/2026, Fortaleza. Versão 18: decisões D38–D50 (modelos, interface v1.1, animações v1.2 e áudio v1.3). Versão 17: documentação técnica revisada, responsabilidades de Lucas e Gustavo identificadas e código em português na `main`. Jogabilidade v0.9 preservada.

**Refatoração para estudo e modelagem:** identificadores, arquivos, testes e referências em português. Foram mantidos C++/OpenGL/FreeGLUT, fórmulas, ordem de eventos, limites e aparência. Passaram as mesmas 622 verificações e a campanha gráfica Windows; as 36 capturas regeneradas coincidiram integralmente com a referência. A refatoração foi integrada à `main`, que também é a branch da cópia local de estudo. Integração por avanço direto de `8fa4e8f` para o código `eed0aa6`, sem conflitos; oito suítes/622 checagens reconfirmadas. [Mapa de nomes/arquivos](docs/REFATORACAO_PORTUGUES.md) e [verificação](docs/evidencias/VERIFICACAO_TRADUCAO.md).

**Estado: v0.9 implementada e publicada. Painel inferior grafite/verde-lima, HUD superior, abas, deslizantes e mira digitável; fórmulas fora da tela principal e histórico sob consulta. GOOOOOOOL!!! após gol real, por cerca de dois segundos, antes do resultado/continuidade e da vitória final. Cinco fases, dificuldade, prévia gradual, rastro, altura/salto e regras preservados. Passaram 622 verificações automatizadas e campanha gráfica Windows com cinco comemorações. Modelos/menu, avaliação manual e entrega acadêmica pendentes. Base funcional: v0.9 em 2316e64, seguida da refatoração em português e dos registros de verificação. Prazo de entrega: 09/12/2026 às 14h.**

## 1. Identificação, pasta e ambiente conferido

| Item | Registro |
|---|---|
| Projeto | Kick Function — jogo 3D de cobrança de faltas com trajetórias por funções predefinidas |
| Integrante 1 | Lucas Assunção; nome completo para autoria e matrícula a confirmar |
| Integrante 2 | Gustavo; sobrenome e matrícula a preencher |
| Professor / instituição | Laurindo de Sousa Britto Neto / UFPI |
| Diretório de trabalho | `C:\Users\Acer\Desktop\Lucas\4 período\CG\CG_Falta_Matematica` |
| Raiz efetiva do projeto | `C:\Users\Acer\Desktop\Lucas\4 período\CG\CG_Falta_Matematica\CG_Reinicio` (contém `AGENTS.md`) |
| Terminal | PowerShell no Windows |
| Git | `git version 2.45.1.windows.1`; raiz efetiva inicializada na branch `main`, com `origin` apontando para o repositório da dupla; histórico inicial preservado |
| Repositório | [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function), remoto `origin` |
| Base da `main` em 08/12 | Código em português integrado a partir de `eed0aa6`, com documentação em `1f4efb1`; repositório público |
| Compilador encontrado | `C:\msys64\ucrt64\bin\g++.exe`; versão 16.2.0, Rev4 MSYS2; alvo `x86_64-w64-mingw32` |
| FreeGLUT encontrado | Cabeçalho `ucrt64/include/GL/freeglut.h`, biblioteca `ucrt64/lib/libfreeglut.dll.a` e DLL `ucrt64/bin/libfreeglut.dll` |
| Registro local dos pacotes | GCC `16.2.0-4`, FreeGLUT `3.8.0-1`, segundo os arquivos `desc` do banco local do pacman |
| Ferramentas auxiliares | Python 3.13.7 e Node disponíveis; não são dependências de execução propostas para o jogo |
| Verificação de pacotes | Versões conferidas no banco local do pacman e nas ferramentas UCRT64 |
| Execução gráfica verificada | Janela FreeGLUT; Intel UHD Graphics, OpenGL 4.6.0, driver 26.20.100.6911; três vistas e redimensionamento; ver `docs/evidencias/VERIFICACAO_MECANICA_V01.md` |
| Ainda não verificado | Windows de Gustavo, teclado/mouse físicos, DPI/minimização e integração final dos recursos |

O funcionamento foi verificado por compilação e janela OpenGL reais, além da inspeção das dependências. Nenhuma instalação foi alterada. A subpasta acima será a raiz documental; eventual mudança para um clone deve preservar os originais e deixar apenas uma cópia de trabalho principal claramente identificada.

## 2. Fontes conferidas e interpretação do enunciado

Foram lidos `AGENTS.md`, `docs/REQUISITOS_PROFESSOR.md`, `docs/CONTEXTO_DO_JOGO.md`, `docs/ROTEIRO_DO_PLANEJAMENTO.md`, `docs/MATERIAIS.md` e `README.md`. Os resumos foram confrontados com os materiais pertinentes:

| Fonte original em `docs/materiais/` | Conferência e aplicação |
|---|---|
| `CG_a21_Orientacoes_Trabalho_Final.pdf` | Página 1, slides 1–4: enunciado, relatório, entrega e avaliação; páginas 20–22, slides 77–86: primitivas, volumes de colisão e IA por máquina de estados |
| `SIGAA_Orientacoes.png` | Inspeção visual: confirma requisitos, relatório, dupla, prazo e apresentações; observações adicionais estão no PDF |
| `CG_a22_Modelagem_Sombreamento_Animacao.pdf` | Modelagem, produto vetorial, normais por face/vértice e flat/Gouraud; especialmente páginas 3–4 |
| `CG_a23_Iluminacao_Textura_Animacao.pdf` | Luz ambiente/difusa/especular e materiais; textura em memória, envio à GPU, filtros e coordenadas UV; páginas 1–4 |
| `CG_a24_Blender_Modelagem_Animacao.pdf` | Referência para modelos, poses e animação; OBJ/MTL, sequências de quadros e conversão de texturas, especialmente páginas 12–13 |
| `CG_a25_Visibilidade_Iluminacao_Sombreamento.pdf` | Culling e Z-buffer, páginas 1–7; modelos de iluminação e flat/Gouraud/Phong, páginas 9–14 |
| `CG_a26_Texturas.pdf` | Texturas procedurais, UV e filtragem, especialmente páginas 1–8; técnicas avançadas posteriores não são exigências deste jogo |
| `Referencia_Chute_Livre.mp4` | Vídeo de aproximadamente 15,2 s; seis quadros distribuídos pelo vídeo foram inspecionados. Inspiração observável: campo, cobrador, barreira, goleiro e tela de fim. Não permite deduzir regras internas completas |

Os oito arquivos originais tiveram SHA-256 conferido contra `MANIFESTO.json`, sem divergências; as contagens dos seis PDFs também coincidiram. As extrações de texto ajudaram a leitura; páginas pertinentes foram renderizadas e examinadas. Os materiais foram preservados.

### 2.1 Obrigações e incentivos do professor

Obrigatórios: jogo 3D em OpenGL numa janela GLUT (jogabilidade 2D é o mínimo aceito), pesquisa do jogo de referência, contribuição criativa própria, detecção de colisões, algoritmo de IA, iluminação, sombreamento, texturas e visibilidade. Também são obrigatórios o relatório técnico, a entrega e a apresentação.

O slide 2 usa a expressão “pode (e deve)” para integrar bibliotecas complementares e dá áudio e modelos como exemplos. Registrar esse incentivo no relatório e utilizar FreeGLUT como biblioteca de janela. Não concluir que áudio, um carregador específico, Blender, shaders, sombras projetadas ou modelos externos sejam individualmente obrigatórios. Se houver expectativa adicional de outra biblioteca, confirmar com o professor; não atribuí-la ao enunciado sem evidência.

### 2.2 Entrega e avaliação

- Valor: 10,0 pontos; trabalho em dupla.
- Entrega indicada nos originais: **08/12/2026, até 23h59, pelo SIGAA**, em ZIP com código-fonte, recursos necessários e relatório PDF. Executável não é necessário.
- **Prazo vigente: 09/12/2026 às 14h**, após prorrogação acordada com o professor. Os materiais originais mantêm a data anterior como registro.
- Relatório: template SBC, 2–6 páginas, nomes e matrículas e oito itens mínimos da seção 12 deste plano.
- Apresentações: **09/12/2026 e 14/12/2026**. A ausência em qualquer dia reduz a nota; não apresentar ou não entregar relatório implica zero.
- O PDF também informa zero para cópia, possibilidade de notas individuais diferentes e não aceitação de atraso. Manter autoria, fontes e explicações compreensíveis para ambos.
- Datas conferidas nos arquivos recebidos; nenhuma consulta à turma atual no SIGAA foi realizada.

### 2.3 Preferências e decisões de design da dupla

São decisões da dupla: cobrança de faltas, cinco fases, funções e parâmetros, mira, ausência de potência, prévia, três cobradores, câmeras e tentativas. O catálogo passou de quatro para seis e depois cinco fases durante a revisão dos desafios. Nada disso é quantidade exigida pelo professor. Altura inicialmente automática, agora ajustável somente na terceira; patrulhas nas fases 4–5.

## 3. Decisões de projeto

| ID | Definição e histórico técnico |
|---|---|
| D01 | Implementação própria, iniciada pelo planejamento e pela definição do modelo matemático antes da mecânica. |
| D02 | Jogo e objetos em 3D, usando OpenGL/GLUT; objetivo de acertar o gol por cobrança de falta |
| D03 | Bola inicialmente no chão: centro na altura do raio r. A decisão anterior de C=r pertence à fórmula vertical quadrática; a escolha de funções laterais não implica aplicar esse C à coordenada lateral |
| D04 | Sem controle de potência. Convenção técnica implementada e comunicada: progresso pelo avanço uniforme em Z; velocidade total variável com a curva. Substitui o antigo domínio por distância horizontal. Restrição A<0 só descreve concavidade do arco vertical |
| D05 | Selecionar funções predefinidas pela dupla e ajustar seus parâmetros; sem editor livre de expressões. Valores válidos atualizam a prévia sem Enter. Campo incompleto mantém última prévia com aviso e bloqueia chute |
| D06 | Mira horizontal independente; a bola percorre a mesma trajetória matemática da prévia até um evento de colisão |
| D07 | Três tentativas por fase; um gol avança. Campanha atual de cinco fases, conforme D26, substituindo os escopos de quatro/seis |
| D08 | Ao esgotar as tentativas, derrota; a ação de reiniciar começa a campanha pela fase 1 |
| D09 | Ao menos três cobradores selecionáveis, modelos simples próprios, diferenças apenas visuais e estrutura para novos cadastros |
| D10 | Câmera atrás e acima do cobrador; prévia até primeiro obstáculo fixo, sem previsão da defesa |
| D11 | Goleiro reage somente após o chute e a entrada da bola na região de percepção; estima alvo por posição/velocidade observadas, com tempo de reação e velocidade limitados |
| D12 | Cópias locais com Git e repositório compartilhado [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function). O remoto é público; a configuração das bibliotecas permanece local em cada PC. |
| D13 | Priorizar diversão: a bola segue literalmente a curva configurada, sem exigir trajetória balística realista; seno foi apresentado como exemplo de desvio alternado para esquerda/direita |
| D14 | Adversários fixos nas fases 1–3; patrulhas nas fases 4–5. Movimento não substitui a IA reativa do goleiro |
| D15 | Altura automática escolhida inicialmente; na v0.7 evolui para A/B ajustáveis somente na terceira, mantendo automática nas demais |
| D16 | IA reativa: pronto → observando → reagindo → defendendo → recuperando; sem acesso antecipado aos parâmetros/futuro da curva; defesa por colisão e retorno ao centro antes de nova cobrança. |
| D17 | Incremento v0.3: primeira fase fechada com as regras D07/D08; design/personagens e equilíbrio final continuam adiados |
| D18 | Barreira lateral que favorece a quadrática por fora: bola à esquerda, quatro defensores compactos/inclinados e corredor externo, implementados na v0.4. Outras funções continuam disponíveis. |
| D19 | Histórico v0.5: lateral direita espelhada implementada. Retirada na v0.7 por repetir o aprendizado da esquerda, conforme D26. |
| D20 | Revisão manual da fase 2 concluída antes do desenvolvimento da lateral simétrica v0.5. |
| D21 | Prazo prorrogado para 09/12/2026 às 14h; cronograma de desenvolvimento e entrega atualizado em 08/12. |
| D22 | Histórico v0.6: seis fases e três desafios avançados. Catálogo substituído por D26; zigue-zague e percurso combinado preservados. |
| D23 | Movimentos repetitivos e previsíveis; jogador escolhe curva, mira e momento da cobrança. Esperar não gasta tentativa. Prévia mantém a geometria da bola e obstáculos fixos, sem antecipar patrulhas ou goleiro |
| D24 | Priorizar a base da jogabilidade antes do acabamento. Altura e salto incluídos na v0.7; modelos finais e menu continuam para integração posterior. |
| D25 | Sem checkpoint entre fases: derrota em qualquer ponto reinicia a campanha desde a primeira. |
| D26 | Campanha de cinco fases: seno inicial, lateral esquerda, cobrança ao ângulo, zigue-zague e percurso combinado. Lateral simétrica e antigo contorno com duas patrulhas retirados. |
| D27 | Nova terceira: Y(u)=A*u²+B*u+r, A negativo/B positivo editáveis, C=r fixo. Sem potência. Demais fases com arco automático |
| D28 | Salto reativo com altura/duração limitadas, um por cobrança e recuperação após pouso. Bola/mãos/corpo colidem por volume móvel alinhado à pose. |
| D29 | Gustavo produzirá modelos e animações de espera/chute, deslocamento lateral e salto no Blender. Validar formato, escala, eixos, origem e nomes das ações antes da integração final. |
| D30 | Prévia completa nas fases 1–2; desaparecimento antes do gol na terceira, menor na quarta e mais curto na quinta. Mesma regra em todas as câmeras/elementos; trecho mostrado exato |
| D31 | Azul registra só a última cobrança percorrida, com resultado/parâmetros e instante do ciclo nas patrulhas. Persiste durante edição; novo disparo substitui; fase/reinício limpa; H/botão oculta sem apagar |
| D32 | Somente quinta recebe jogadores dispersos em arranjo irregular fixo, sem aleatoriedade entre tentativas. Quarta mantém corredores para transferir aprendizado à quinta |
| D33 | Manter as cinco fases do produto mínimo. Gustavo trabalha na modelagem; o incremento v0.9 concentra a remodelagem do painel. |
| D34 | Painel inferior completo/recolhível, grafite e verde-lima, abas de trajetória/altura, descrição do efeito dos parâmetros, valores editáveis/deslizantes e histórico sob consulta. Equações fora da tela principal. |
| D35 | Comemoração em português: faixa central GOOOOOOOL!!! com entrada/impacto/saída, cerca de dois segundos após gol confirmado. Resultado e continuidade por R/botão; no quinto gol, antecede vitória. Não altera contagem nem antecipa gol. |
| D36 | Código próprio em português para estudo/apresentação, identificadores sem acentos e comentários explicativos; palavras da linguagem e APIs mantidas. Refatoração inicial em `refatoracao/codigo-portugues`, preservando `assets/` e o contrato de modelagem. |
| D37 | Refatoração integrada à `main` por avanço direto. A pasta local `CG_Reinicio` usa essa branch para estudo e integração dos modelos; a branch de refatoração permanece como referência. Jogabilidade preservada. |
| D38 | Modelos do Blender (v1.0) em OBJ/MTL carregados em display lists. Um mesmo jogador recebe cores por papel: cobrador verde, adversário vermelho, patrulha laranja e goleiro amarelo. Sem modelo, o jogo volta às primitivas. Ver `docs/MODELOS_BLENDER_V10.md`. |
| D39 | Arquibancadas atrás do gol e nas laterais, só nas vistas 3D, do cobrador e automáticas; a torcida pula durante a faixa de gol. Ocultas nas vistas de cima e de lado para não cobrir o campo. |
| D40 | Interface v1.1: tela inicial com JOGAR, COMO JOGAR e SAIR. A cobrança ocupa a janela inteira e começa na vista do cobrador. Barra de chips no topo, um painel por vez (valor digitável, −/+, deslizante, dica), mini-placar, círculo de mira e barra de teclas. Ver `docs/INTERFACE_V11.md`. |
| D41 | Chute com corrida (v1.2): o cobrador parado fica em (bola.x − 0,82; bola.z + 2,80). Espaço inicia a animação e a bola sai no contato do pé, no quadro 31 (1,25 s). Durante a corrida, edição e novo chute ficam bloqueados. Tentativas e física não mudam. |
| D42 | Animações só leem o estado da partida; não alteram regras, fases, mecânica da bola nem decisões da IA. A lógica de encenação fica em `encenacao.*`, sem OpenGL e testável. |
| D43 | Goleiro animado: parado em laço; lateral quando \|velocidade\| > 0,3 m/s, espelhada para −X; salto na terceira fase, com altura vinda de `elevacao()`. O mergulho exportado (`defesa`) não é usado, porque o goleiro do jogo não mergulha. |
| D44 | Comemoração sorteada no gol: Pelé 40%; mortal, siu, joelhos e braços 15% cada. O cobrador corre na diagonal até a lateral mais próxima. Câmera automática a 4 m, de frente e na diagonal (atrás no siu). Adversários que tapam a câmera não são desenhados, sem efeito nas colisões. |
| D45 | A faixa GOOOOOOOL!!! e o bloqueio de continuidade duram a comemoração (2,3 a 2,5 s, mínimo de 2 s). A faixa sobe para o terço superior para não cobrir o jogador. Depois, a vista escolhida volta. Substitui a duração fixa de D35. |
| D46 | Derrota: erro sem gol sorteia agachado ou cabisbaixo (50% cada); o terceiro erro da fase usa deitado. Câmera fixa a 3,5 m, de frente e na diagonal, enquanto a animação toca. No deitado, a câmera sobe e acompanha a queda para o corpo ficar acima do cartão final. Ver `docs/ANIMACOES_V12.md`. |
| D47 | No `--smoke-test`, as verificações de tentativas passam a rodar no contato da bola, com as mesmas condições. Os sorteios seguem uma sequência fixa para cobrir todas as animações. |
| D48 | Áudio (v1.3) com miniaudio, cabeçalho único em `third_party/` (domínio público/MIT-0). O SDL2_mixer era a alternativa, mas não foi preciso. Falha de dispositivo ou arquivo só gera aviso; o jogo segue em silêncio. Sem áudio no `--smoke-test`. Ver `docs/AUDIO_V13.md`. |
| D49 | Sons: hino da Champions em laço na tela inicial, com fade de 1 s ao entrar; torcida ao fundo durante a partida, a 35% do volume; chute no contato do pé; vinheta da Fox no início da faixa de gol, com fade de 1,5 s ao avançar; vaia a cada erro, com fade de 1 s ao seguir. A tecla M e o indicador no canto alternam o mudo. |
| D50 | Os MP3 são obras de terceiros: ficam fora do repositório público e vão no pacote de entrega, em `assets/sons/`. A origem é declarada no README e em `docs/AUDIO_V13.md`. |

## 4. Pendências de integração e entrega

Matemática, regras, fases, câmera, prévia, goleiro e fluxo Git estão definidos. As pendências abaixo concentram a integração, avaliação manual e entrega acadêmica.

| ID | Informação ou decisão restante | Responsável / momento |
|---|---|---|
| P01 | Nomes completos, matrículas e disponibilidade final | Lucas e Gustavo, antes do relatório e pacote |
| P02 | Código em português na `main`; histórico de versões preservado | Concluído; manter sincronização antes de integrar modelos |
| P03 | Raiz Git definida em `CG_Reinicio`, ligada a `origin/main`; `AGENTS.md`, `src/`, scripts e documentação diretamente na raiz remota | Concluído; manter essa cópia ativa |
| P04 | Sistema e versões instaladas no computador de Gustavo | Gustavo, antes da validação nos dois PCs |
| P05 | Avaliar redução da prévia, leitura do azul/amarelo, dificuldade da quinta irregular e janelas das patrulhas | Dupla; referências e alternativa de solução verificadas |
| P06 | Nomes/aparências dos três personagens e avaliação dos controles/interface | Dupla; diferenças somente visuais, sem vantagens de jogabilidade |
| P07 | Avaliar clareza das mensagens, fluxo de resultados e experiência manual | Dupla, na versão atual |
| P08 | Verificar template SBC e escolher edição LaTeX ou Word; material do template ainda não incluído | Dupla, iniciar cedo na documentação |
| P09 | Validar integração dos modelos com volumes, poses, instante do chute e salto | Lucas e Gustavo; primeiro um OBJ estático, depois animações |

Responsabilidades: Lucas, mecânica e integração; Gustavo, modelagem no Blender. Horas disponíveis, dados completos de identificação e primeiro teste de importação continuam pendentes.

## 5. Regras, telas e controles

Na v0.7, a campanha segue frontal → lateral esquerda → cobrança ao ângulo → zigue-zague → percurso combinado. Três tentativas por fase; gol permite avançar após a recuperação do goleiro, vitória na quinta e derrota retorna à primeira. A recuperação da terceira inclui aterrissagem. Edição e espera não consomem tentativa; R não cancela voo nem renova contador. Relógio das patrulhas continua entre tentativas e zera ao trocar fase/reiniciar.

Fluxo final proposto: menu → seleção de cobrador → preparação → animação de cobrança → voo → resultado. Gol avança, quinta conclui; erro permite nova tentativa e terceiro erro causa derrota. Menu/seleção/modelos ainda pendentes. Gustavo preparará espera/chute, deslocamento lateral e salto; formato e contrato de integração ainda precisam ser definidos.

Implementado: consumir uma tentativa apenas quando um chute válido for disparado; escolha de função, edição dos parâmetros, ajuste da mira e prévia não consomem tentativas. Congelar função/parâmetros/mira durante a cobrança; contar resultado uma única vez. Gol, defesa, adversário, barreira, trave, chão antes do gol e saída/limite de tempo precisam de mensagens distintas.

Controles da preparação: seletor de função; Tab/click alterna seus parâmetros; números, sinal e separador decimal editam o campo; setas horizontais ajustam a mira quando o foco não estiver editando; botão “Cobrar” ou Espaço dispara fora do campo; R reinicia após derrota/vitória; Esc fecha a ficha, sai da edição ou encerra o jogo, conforme o contexto; o menu ainda não está implementado. Exibir nomes e significado dos parâmetros. Não exigir digitar `²`. Ponto e vírgula decimais são aceitos e normalizados internamente. Não usar Enter como requisito de atualização.

Três personagens terão identificador, nome, cores, proporções/aparência e referência de modelo; nenhum altera funções, parâmetros, velocidade, colisões ou dificuldade. Cobrador não colide com a bola após o lançamento; animação visual dispara o movimento uma única vez no instante de contato do pé.

## 6. Modelo matemático e contrato entre prévia e voo

### 6.1 Eixos e vistas implementados na bancada

Manter X para esquerda/direita, Y para altura e Z para avanço. Chão em Y=0 e plano do gol em Z=0; bola inicialmente em `(x0, r, D)`, com D>0. Para explicar o jogo:

| Vista | Plano | O que mostra |
|---|---|---|
| De cima | XZ | Desvios laterais e obstáculos espalhados |
| De lado | YZ | Altura ao longo do avanço |
| De frente para o gol | XY | Posição lateral e altura na abertura |

O gráfico de altura contra avanço é Y em função de Z, não Y em função do X lateral. Com desvios laterais e altura simultâneos, a curva 3D não precisa pertencer a um único plano vertical. As vistas são projeções da mesma trajetória.

### 6.2 Composição da primeira versão

Implementado: um parâmetro comum de progresso u com Z avançando uniformemente até o plano do gol. Uma função L determina o desvio lateral e outra H determina a elevação do centro acima do raio:

```text
u = v_frente*t / D
z(u) = D*(1-u)
x(u) = x0 + D*u*tan(θ) + L(u)
y(u) = r + H(u)
```

Condições de partida: L(0)=0 e H(0)=0. A mira θ define a direção-base; L adiciona o desvio sobre essa direção. Assim, a curva não muda o ponto inicial nem teletransporta a bola quando se edita um parâmetro. O centro cruza o plano do gol em u=1; continuar além disso o suficiente para verificar a esfera inteira cruzando, sem contato anterior.

**Convenção do modelo:** o modelo anterior normalizava a distância horizontal percorrida. Aqui normalizamos o avanço em Z. A velocidade em Z fica constante e a velocidade total varia conforme os desvios e a altura. Isso simplifica o controle literal das funções, mas não deve ser anunciado como velocidade constante ao longo da curva. Não usar as antigas fórmulas `u_gol=1/cos(θ)` com esta proposta. Para velocidade constante ao longo do percurso seria necessário parametrizar pelo comprimento de arco, alternativa mais trabalhosa a discutir apenas se desejada. Não haverá controle de potência.

### 6.3 Funções e altura por fase

Lateral: reta L=0, quadrática L=a*u² ou seno L=amplitude*sen(2*pi*frequência*u). Mira −20° a +20°, a lateral −8 a +8, amplitude −5 a +5, frequência 0,25 a 2,5. Funções disponíveis em todas as fases, sem regra que force uma família.

Altura automática nas fases 1, 2, 4 e 5: Y=r+4*u*(1,2−u). Na terceira: **Y=r+A*u²+B*u**, A em [−12;−1], B em [1;12]. Valores válidos atualizam a prévia imediatamente; rascunhos mantêm a última curva e bloqueiam chute. A/B são verticais, distintos do coeficiente a lateral. Não são controles de potência; avanço Z permanece fixo.

Pico em u=−B/(2A); pouso quando o centro volta a r, em u=−B/A. Ambos mudam com A/B. O pouso não fica fixo em 1,2 na terceira. Uma curva que cai antes do gol continua sendo entrada numérica válida e perde a tentativa ao tocar o chão. Prévia corta no contato fixo e, para arcos longos, limita o desenho a u=1,2 sem inventar contato no fim.

Solução da terceira: a lateral=8, mira=−12,5°, A=−6, B=8. Pico Y≈2,8067 m em u≈0,6667, acima do travessão antes da chegada; esfera inteira cruza em u≈1,005833, X≈−3,2581 e Y≈2,11646, abaixo do travessão. Detalhes em `docs/FASE_03_ALTURA_V07.md`.

### 6.4 Exemplo matemático ilustrativo

Somente para explicar a combinação: mira frontal, x0=0, `L(u)=sin(2*pi*u)`, `H(u)=4*u*(1,2-u)` e r=0,11 m.

| Progresso u | X lateral (m) | Altura Y do centro (m) |
|---|---|---|
| 0 | 0 | 0,11 |
| 0,25 | +1 | 1,06 |
| 0,50 | 0 | 1,51 |
| 0,75 | -1 | 1,46 |
| 1 | 0 | 0,91 |

De cima, a bola vai para um lado, cruza o centro, vai para o outro e retorna. De lado, ela sobe e desce num arco; não é preciso usar seno na altura também. O raio, coeficientes e amplitude do exemplo não são constantes finais. O exemplo serve à explicação matemática; as configurações reais e seus testes estão nos guias de cada fase.

### 6.5 Entradas, prévia e simulação

Atualizar a prévia a cada conjunto completo e válido de parâmetros. Separar validade numérica de qualidade da jogada: acertar obstáculo é consequência do chute. Rejeitar NaN, infinito, overflow e valores fora da faixa. Campo vazio, sinal isolado e separador ainda incompleto preservam a última curva válida com aviso e bloqueiam o chute. Limites pertencem a cada família de funções; as antigas faixas quadráticas não são uma regra geral para o catálogo novo. Limites e padrões atuais são definidos em `ParametrosCobranca` e no catálogo de fases.

Uma única avaliação de posição 3D atende prévia e voo. A IA recebe apenas observações de posições já ocorridas e velocidade medida desse voo, sem consultas à trajetória futura. Congelar tipo de função, parâmetros e mira ao chutar. A prévia para no primeiro obstáculo estático, incluindo adversários espalhados, estrutura do gol e chão conforme a regra vertical escolhida. Não antecipa defesa futura; indicar isso. O gol é evento de regra, não obstáculo.

Simulação implementada com passo fixo de 1/120 s e renderização independente. Evitar atravessar adversários nas oscilações: subdividir considerando curvatura e deslocamento; um segmento entre extremos de um ciclo inteiro pode esconder toda a oscilação. Usar o mesmo avaliador e geometria de colisão na prévia e no voo. A subdivisão limita o erro da curva; a tolerância conservadora de colisão é de 0,001 m. Limites de cena e tempo encerram trajetórias sem resultado. Funções e colisões desta bancada foram implementadas e testadas; resultados e limites em `docs/evidencias/VERIFICACAO_MECANICA_V01.md`.

### 6.6 Visibilidade da prévia e feedback v0.8

`u` mede avanço até o plano do gol. Fases 1–2 têm prévia até obstáculo fixo/chão, com horizonte 1,2. Fase 3 é forte até 0,28 e desaparece em 0,72; fase 4 em 0,10→0,46; fase 5 em 0,06→0,30. São limites de calibração, independentes de sucesso. Após o trecho forte, tracejado e opacidade decrescente. Projeção, pontos e marcadores obedecem à mesma janela, com dados limitados antes do render. Prévia continua sem prever móveis/goleiro.

`Cobranca` registra pontos somente após avanço real e inclui contato final. `RegistroCobranca` guarda uma tentativa com parâmetros congelados, instante, resultado e percurso. `Partida` preserva durante nova preparação, não apaga por entrada inválida, substitui ao lançar e limpa ao avançar/reiniciar. Azul fino e marcador final distinguem passado do amarelo atual. H/botão só altera visibilidade; ficha mostra ciclo apenas quando há patrulhas. Não há acúmulo de tentativas ou gravação entre execuções. Ver `docs/PREVIA_E_RASTRO_V08.md`.

## 7. Cinco fases e progressão

A campanha atual substitui o antigo catálogo de seis fases. Altura ajustável somente na terceira e patrulhas nas duas finais. Esquerda mantida para evitar repetir a simetria.

| Fase | Desafio | Solução de referência | Goleiro |
|---|---|---|---|
| 1 | Introdução ao seno | amplitude 2,8; frequência 0,75; mira 0° | 2,6 m/s |
| 2 | Lateral esquerda | a=8; mira −11,5° | 2,6 m/s |
| 3 | Cobrança ao ângulo | a=8; mira −12,5°; A=−6; B=8 | 2,8 m/s e salto |
| 4 | Zigue-zague, uma patrulha | amplitude 4; frequência 1,75; mira +2°; ciclo 1 s | 3,4 m/s |
| 5 | Percurso combinado irregular, três patrulhas | amplitude 4; frequência 2,25; mira −2°; ciclo 1 s | 4,2 m/s |

Fases 1–2 e geometria das senoides preservadas. A terceira tem bola X=−6/Z=24, barreira em Z=14 com cinco jogadores X=−6,−5,−4,−3,−2 e cobertura externa em X=−6,9/Z=16. A solução contorna a barreira principal pela esquerda e supera a cobertura em altura. Qualquer gol válido conta; canto superior é uma solução favorecida, sem filtro de alvo ou tipo de função.

Nas fases 4–5, mesma curva em t=0 encontra patrulha e em t=1 marca; ciclo repete a cada 4 s. Dados em `criarCampanhaInicial()`. Exemplos/contrato atual em `docs/FASE_03_ALTURA_V07.md`; `docs/FASES_AVANCADAS_V06.md` permanece histórico da geometria anterior. Dificuldade/diversão precisam da avaliação da dupla.

A partir da v0.8, a quinta troca quatro fileiras por 24 posições X/Z dispersas e fixas, mantendo as três patrulhas e o goleiro. Quarta permanece com 50 fixos nos corredores anteriores. Referência da quinta preservada (amplitude4/frequência2,25/mira−2°, t=1), com alternativa amplitude3,5/frequência2,25/mira−4°, t=1. Não se força uma família por regra nem se afirma viabilidade de todas elas.

## 8. Colisões, gol e IA

### 8.1 Volumes e respostas

| Elemento | Aproximação implementada | Resposta |
|---|---|---|
| Bola | Esfera de centro da trajetória e raio r | Objeto móvel único |
| Adversários estáticos e barreira, se usada | AABBs por jogador ou partes principais, em posições de fase | Encerrar como bloqueio no primeiro contato |
| Goleiro | AABB móvel acompanhando a figura provisória; movimento relativo à esfera | Encerrar como defesa no primeiro contato; caixa única implementada |
| Traves e travessão | Caixas alinhadas aos eixos, com dimensões documentadas | Encerrar como trave; rebote fora do escopo base |
| Chão | Plano Y=0 com raio considerado | Encerrar ao tocar após decolagem; sem quique no escopo base |
| Gol | Região atravessável entre postes e sob travessão | Contar só quando a esfera inteira cruza a linha no sentido correto |
| Limites/tempo | Volume máximo e tempo máximo configuráveis | Encerrar como fora, sem travar a partida |

Teste estático esfera–AABB: achar o ponto da caixa mais próximo do centro e comparar a distância ao quadrado com r². Não basta testar somente os extremos do deslocamento de um quadro: bola pode atravessar obstáculos finos. Usar subdivisão controlada pelo erro da curva/deslocamento e refino do primeiro contato; para goleiro móvel considerar deslocamento relativo no mesmo intervalo. Uma caixa expandida por r pode ajudar na busca ampla, mas seus cantos não devem ser tratados como teste exato de esfera–caixa.

Priorizar o evento cronologicamente mais cedo; refinar contatos próximos. Proposta para empates dentro da tolerância: colisão com estrutura/defensor precede gol. Dimensões visuais e volumes devem usar dados compatíveis e poder ser exibidos em modo de depuração.

Se W e H forem largura e altura internas do gol, uma condição conservadora no cruzamento completo é `|x|+r < W/2`, `y-r > 0`, `y+r < H` e `z+r < 0`, para gol centrado em X=0. Verificar todo o intervalo de travessia e contatos antes desse instante. Tocar poste/travessão é colisão; cruzar só com o centro não é gol. Margens e tolerâncias precisam ser documentadas. A primeira versão pode usar caixas para traves, sem afirmar precisão cilíndrica.

### 8.2 IA do goleiro implementada na v0.2

Máquina de estados finitos, baseada na aula 21: **pronto → observando → reagindo → defendendo → recuperando**. Antes do chute, não responde às edições da função ou à mira. Após o lançamento, observa a bola; ao entrar na região de percepção, aguarda o tempo de reação e estima `alvo_x = bola.x + velocidade_x_observada * antecipacao`. Limita o alvo ao gol e o deslocamento à velocidade máxima. Não lê coeficientes, prévia ou posição futura da função e não calcula uma interceptação perfeita no plano do gol.

Configuração inicial: Z=0,7 m; percepção a 8 m à frente (bola em Z≤8,7 m); reação de 0,28 s; velocidade máxima 2,6 m/s; antecipação de 0,14 s. Usa uma AABB de 1,10×1,90×0,56 m. A colisão relativa considera bola e goleiro no mesmo intervalo, mantendo a tolerância conservadora de 0,001 m. Depois do resultado, volta ao centro a 1,7 m/s, com breve pausa de recuperação; não pode iniciar nova cobrança antes de ficar pronto. Alterar campos ou reiniciar a bola não teletransporta o goleiro nem reinicia o relógio da recuperação.

Configuração v0.7: goleiro a 2,6 m/s nas fases 1–2, 2,8 na terceira, 3,4 na quarta e 4,2 na quinta. Percepção de 8 m, reação 0,28 s e antecipação 0,14 s. Salto habilitado somente na terceira. Nenhuma leitura de parâmetros/futuro da função; decisão por observação da bola.

### 8.3 Patrulhas implementadas na v0.6

`AdversarioMovel` define centro X/Z, amplitude, período e fase. O movimento é lateral e senoidal no tempo da cena. `Cobranca.tempoCenario()` avança em passos de 1/120 s também na preparação e resultados; nova tentativa preserva o relógio. Nova fase ou reinício começa em zero. Editar parâmetros não congela patrulhas; esperar não gasta tentativa.

Render e colisão consultam `posicaoAdversarioMovel()` com o mesmo relógio. Colisão usa esfera/AABB no referencial relativo, subdivisão pela curvatura combinada e tolerância conservadora de 0,001 m. Compara contatos móveis com fixos, defesa e gol. Prévia não prevê patrulhas; HUD mostra laranja/trilhos/ciclo. Nas fases 4–5 a altura permanece automática.

### 8.4 Salto implementado na v0.7

Habilitado na terceira: elevação máxima 0,65 m, duração 0,85 s, gatilho até 3,2 m à frente. Após reação, usa altura e velocidade vertical observadas com antecipação de 0,14 s; não recebe A/B ou posição futura da função. Um salto por chute. Elevação normalizada 4*L*s*(1−s); movimento entre passos de 1/120 s é linear para a colisão relativa em X/Y.

Corpo/luvas provisórios e AABB sobem juntos; braços se erguem. Após resultado, pousa e retorna ao centro antes de ficar pronto. Nova tentativa pode ser preparada durante recuperação, sem cancelar salto ou permitir chute antecipado. Modelos/animações finais de Gustavo ainda não foram importados.

## 9. Arquitetura técnica

C++17 com OpenGL compatível com as técnicas dos slides, FreeGLUT para janela/eventos e GLU se as utilidades de câmera/primitivas forem usadas. Preferir uma aplicação pequena que ambos consigam explicar. Não introduzir motor de física ou pipeline de shaders como dependência do escopo base. Confirmar contexto compatível e suporte gráfico no Windows na primeira etapa.

| Módulo / pasta | Responsabilidade e fronteira |
|---|---|
| `src/principal.cpp` | Inicialização, callbacks FreeGLUT, relógio, cena 3D, câmera e ligação dos módulos |
| `src/mecanica.hpp/.cpp` | Vetores, funções, prévia, colisões e simulação de `Cobranca`; núcleo independente de OpenGL |
| `src/goleiro.cpp` | Máquina de estados, movimento limitado, salto e teste de colisão móvel |
| `src/partida.hpp/.cpp` | Catálogo de fases, tentativas, resultados, progressão e registro da última cobrança |
| `src/apresentacao.hpp/.cpp` | Layout lógico/pixel compartilhado e temporização de `FaixaGol` |
| `src/desenho_interface.hpp/.cpp` e `src/painel.cpp` | Primitivas 2D, atlas de texto, HUD, controles e ficha; não alteram as regras |
| `assets/` | Recursos do jogo com origem registrada; importação dos modelos ainda pendente |
| `testes/` | Oito suítes do núcleo e da apresentação, sem exigir janela para os testes unitários |
| `docs/evidencias/` e `docs/relatorio/` | Registros, capturas, fontes e relatório SBC; relatório final pendente |
| `build/` | Saída de compilação e arquivos auxiliares, fora do histórico |

Estruturas centrais: `DefinicaoFase`, `PoliticaPrevia`, `Partida`, `RegistroCobranca`, `Cenario`, `AdversarioMovel`, `ParametrosCobranca`, `Cobranca` e `Goleiro`. `Cobranca.percurso()` grava somente intervalos percorridos; `Partida.ultimaCobranca()` preserva uma cópia até o próximo chute/fase/reinício; `gerarPrevia(...,progressoMaximo)` limita os dados antes do desenho. O namespace da interface é `falta::tela`.

### 9.1 Cena, iluminação, sombreamento e texturas

- Campo proporcional, marcações e gol coerentes entre si; câmera com perspectiva e ajuste de aspecto no redimensionamento. Separar marcação desenhada de volume de colisão. Escala final é P05; não herdar largura da grande área dos protótipos.
- Luz ambiente discreta e uma luz direcional/posicional com componentes difusa e especular; materiais distintos para gramado, bola, uniformes e metal. Normais corretas e normalização após escalas.
- Gouraud com normais por vértice e `GL_SMOOTH`; modo flat opcional para comparação. **Sombreamento não significa necessariamente sombra projetada**; não afirmar que Gouraud implementa sombreamento Phong por pixel.
- Textura real aplicada ao gramado e/ou bola, com UV, filtros e modulação pela iluminação. Proposta inicial: padrão próprio gerado em memória e enviado com `glTexImage2D`; cores de vértices sozinhas não demonstram textura. Consultar limite real por `GL_MAX_TEXTURE_SIZE` em vez de assumir valor universal do slide.
- Visibilidade: alocar e limpar buffer de profundidade, habilitar `GL_DEPTH_TEST`, conferir near/far; back-face culling apenas em malhas fechadas com ordem de vértices consistente. HUD com projeção e estados restaurados após desenhar. Rede pode começar opaca/geométrica para evitar dependência de ordenação de transparência.

### 9.2 Personagens e recursos

Estão previstos três personagens próprios simples, visualmente diferentes, sem vantagem mecânica. Proposta inicial: modelagem hierárquica por primitivas ou malhas próprias, com poses compartilhadas de espera, chute e comemoração, acionadas por tempo. Três cores isoladas podem ser insuficientes visualmente; diferenciar também cabelo, uniforme ou proporções preservando colisões equivalentes.

Gustavo iniciará a modelagem no Blender. A primeira integração usa OBJ/MTL estático; sequências de OBJ são uma opção para animação, conforme os materiais. Um arquivo OBJ isolado não transporta animação esquelética. FBX/rigging/Assimp ampliam o escopo e dependências; não estão escolhidos. As referências Messi, Cristiano Ronaldo, Neymar e Pirlo não são personagens confirmados.

Registrar origem, autoria, licença/créditos e transformações de qualquer recurso externo efetivamente usado, incluindo bibliotecas. Não baixar modelos nesta etapa. Áudio, replay, estádio detalhado, efeitos avançados e sombras projetadas ficam como expansão posterior, após os requisitos e o relatório estarem cobertos.

## 10. Pasta local e GitHub: escolha e fluxo da dupla

A dupla utiliza cópias locais com Git e o repositório [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function), `origin=https://github.com/Gustasssdev/Kick-Function.git`. A raiz é `CG_Reinicio`; a `main` contém o código em português e é a base da modelagem. A visibilidade atual é pública.

O OpenGL executa localmente. Cada computador precisa de seu compilador e FreeGLUT; o GitHub compartilha fontes, recursos e documentação, mas não instala dependências nem envia cada edição automaticamente. Uma cópia apenas local fica como contingência e exige backup e integração manual.

O commit inicial `959e06d2f2c153d46e03ce56950ed0c6171fbe3d` permanece no histórico. Os incrementos foram integrados sem force push. A branch `refatoracao/codigo-portugues` conserva a etapa de tradução; a integração à `main` foi por avanço direto.

Escopo do envio: fontes, testes, scripts, planejamento, documentação, desenhos e capturas. `build/`, executáveis e temporários são ignorados. Os PDFs, vídeo, print e extrações dos materiais originais das aulas ficam preservados localmente em `docs/materiais/`, fora da publicação; somente seu `MANIFESTO.json` é versionado para registrar origem e hashes. Esses materiais não são dependências de execução do jogo. Nenhum modelo/áudio externo é necessário na versão atual.

Fluxo de trabalho: `main` com versões testadas; branches curtas por etapa; commits pequenos; atualização antes de trabalhar; revisão pela dupla antes de integrar. Não depender de proteção de branch paga para praticar revisão. Evitar edição simultânea do mesmo arquivo; integrar matemática/interfaces cedo. Ignorar `build/`, objetos, executáveis e arquivos temporários; manter fontes, recursos necessários, instruções e evidências. Não incluir credenciais ou caminhos pessoais como configuração obrigatória do jogo.

Divisão de trabalho: Lucas cuida da mecânica e integração; Gustavo modela os personagens no Blender. Validar primeiro um modelo simples, com formato, escala, orientação, origem nos pés e materiais definidos. Depois integrar as animações. Ambos testam e revisam a campanha e participam do relatório; disponibilidade e identificação completa ainda são P01.

## 11. Etapas pequenas, dependências e critérios de aceite

Situação em 08/12: v0.9 implementada e verificada, com painel e comemoração. E3 inclui prévia gradual e rastro; E7 inclui quinta irregular e quarta preservada. Código em português integrado à `main`. Avaliação manual, modelos, segundo PC e relatório pendentes.

| Etapa | Situação atual | Entrega / comprovação | O que falta |
|---|---|---|---|
| E0 | Definição técnica concluída; identificação pendente | Requisitos rastreados, modelo revisto, regras e decisões documentadas | Nomes completos, matrículas e disponibilidade da dupla |
| E1 | Implementada e verificada neste Windows | Janela FreeGLUT/OpenGL, scripts e capturas reais | Repetir configuração/execução no PC de Gustavo |
| E2 | Base v0.7 preservada | Funções laterais/verticais, raiz do chão e relógio | Revalidar ao alterar modelo matemático |
| E3 | Implementada/verificada na v0.8 | Prévia gradual em todas as vistas, rastro/ficha da última cobrança, H/botão | Avaliar clareza, intensidade e limites da prévia |
| E4 | Concluída para cenas atuais | Esfera/AABB, salto em X/Y, gol completo, chão e travessão | Revalidar volumes após integrar modelos |
| E5 | Base implementada | IA reativa, um salto por chute, aterrissagem/recuperação e patrulhas | Avaliação manual da dificuldade e animações finais |
| E6 | Implementada; auditoria final pendente | Iluminação, Gouraud, textura procedural, Z-buffer e evidências iniciais | Conferência visual sistemática e descrição definitiva no relatório |
| E7 | Cinco fases implementadas/verificadas | Quinta irregular fixa, três patrulhas, solução e alternativa validadas; quarta preservada | Avaliar dificuldade e diversão |
| E8 | Parcial: poses procedurais e guia de produção | `docs/GUIA_MODELAGEM.md`: Blender confirmado, primeira entrega estática, eixos/escala, ações e responsabilidades | Validar um modelo, implementar importação/reprodução, depois modelos/animações finais, menu e seleção |
| E9 | Parcial: validação local | 622 checagens e campanha gráfica Windows com cinco gols, painel, histórico e redimensionamento | Segundo PC, entrada física/DPI/minimização e integração final |
| E10 | Planejada; não concluída | Documentação técnica e capturas já organizadas | Template SBC, autoria, PDF 2–6 páginas, revisão visual, ZIP limpo e entrega |


Primeiro incremento realizado: janela/cena Windows, avaliador matemático, funções laterais com altura automática, interface/prévia, cobrança e colisões estáticas. Ver `docs/MECANICA_V01.md`. Cronograma revisto após a prorrogação, sujeito às horas disponíveis:

- 08/12: v0.9 implementada, com painel esportivo e comemoração, sobre a prévia gradual/último rastro e quinta irregular da v0.8. Avaliar experiência e integrar primeiro modelo conforme guia. Preparar relatório com capturas atuais.
- Até 09/12 às 14h: finalizar testes Windows, relatório SBC e ZIP; reservar tempo para corrigir e testar uma extração limpa antes do envio.
- Apresentações em 09/12 e 14/12: ensaiar demonstração e explicação individual de matemática, IA e técnicas gráficas; nenhuma alteração nessas datas foi informada.

Se o calendário apertar, reduzir acabamento, animações complexas e efeitos extras primeiro. Cinco fases e três cobradores simples continuam no escopo da dupla; qualquer redução dessas escolhas deve ser discutida. Relatório e requisitos obrigatórios não podem virar tarefas opcionais de última hora.

## 12. Matriz de requisitos e relatório SBC

### 12.1 Rastreabilidade do professor

R01/R02 têm execução Windows; R04/R05 têm funções e colisões contínuas fixas/móveis em X/Y; R06 tem goleiro reativo com salto e patrulhas. Cinco fases têm fluxo completo, vitória somente na quinta. R07–R10 têm evidências iniciais; auditoria, modelos/menu, relatório e apresentação continuam pendentes. Requisitos da aula 21 preservados; prazo prorrogado para 09/12/2026 às 14h.

| ID | Exigência | Atendimento previsto | Etapa | Prova / seção do relatório |
|---|---|---|---|---|
| R01 | Jogo 3D em OpenGL | Cena com campo, bola, gol e personagens volumétricos | E1, E6 | Captura em perspectiva, execução e materiais/métodos |
| R02 | Janela GLUT; mínimo 3D com jogabilidade 2D | FreeGLUT e callbacks de entrada/render | E1 | Compilação Windows, janela ativa e identificação da biblioteca |
| R03 | Pesquisar funcionamento do jogo de referência | Analisar vídeo e regras de cobrança; registrar o que inspira e o que foi adaptado | E0, E10 | Introdução e referência; análise inicial do vídeo já registrada, identificação externa do jogo ainda não estabelecida |
| R04 | Criatividade própria | Percursos por funções predefinidas e parâmetros, com prévia e mira | E3 | Demonstração de desvios laterais para superar adversários; método explicado |
| R05 | Detecção de colisões | Esfera, AABBs, chão e travessia do gol | E4, E5 | Casos reproduzíveis, volumes em depuração e métodos |
| R06 | Algoritmo de IA | Máquina de estados do goleiro com percepção, reação e deslocamento | E5 | Estados/limites observáveis e algoritmo explicado |
| R07 | Iluminação | Luz e materiais com ambiente/difusa/especular | E6 | Comparação visual e configuração descrita |
| R08 | Sombreamento | Normais por vértice e Gouraud | E6 | Detalhe de bola/personagem, opcional comparação flat |
| R09 | Texturas | Gramado/bola com textura, UV e filtros | E6 | Recurso/origem, captura e descrição do mapeamento |
| R10 | Visibilidade | Z-buffer, profundidade e culling apropriado | E1, E6 | Oclusão correta entre bola, barreira e gol; teste de ordem de desenho |
| R11 | Relatório PDF SBC 2–6 páginas com identificação e seções | Texto, figuras e referências no template | E10, redação contínua | PDF final inspecionado e contagem de páginas |
| R12 | ZIP com fontes e todos os recursos; prazo SIGAA | Pacote extraído e recompilado em pasta limpa | E10 | Lista de arquivos, teste de extração e registro do envio pela dupla |
| R13 | Apresentação e participação da dupla | Demonstração e ensaio de explicações individuais | Após E10 | Roteiro de apresentação; comparecimento nas datas |

### 12.2 Rastreabilidade das escolhas da dupla

| Escolha | Etapa | Aceite |
|---|---|---|
| Funções predefinidas e parâmetros próprios | E2–E3 | Sem editor livre; funções ancoradas na posição inicial; composição com altura explicitada |
| Prévia em tempo real e mesma curva no voo | E3–E4 | Percursos laterais e altura coincidem com a prévia; contato interrompe corretamente |
| Sem potência | E3 | Nenhum controle altera v; velocidade não depende do cobrador |
| Mira horizontal independente | E3 | Alterar θ muda direção-base e chegada, compondo com função lateral |
| Cinco fases com progressão | E7 | Todas acessíveis, solucionáveis e com dificuldade avaliada |
| Três cobradores e extensão por cadastro | E8 | Três selecionáveis; adicionar entrada sem mudar motor de regras |
| Três tentativas, um gol avança e derrota reinicia campanha | E7 | Fluxos completos e tentativas sem contagem duplicada |

### 12.3 Documento SBC e coleta de evidências

Template indicado pelo professor: [modelos de artigos SBC](https://www.sbc.org.br/wp-content/uploads/2024/07/modelosparapublicaodeartigos.zip). Endereço preservado do material; download e conteúdo do template ainda não verificados. Escolher Word ou LaTeX e usar o template oficial sem inventar diagramação equivalente.

| Item mínimo do relatório | Conteúdo a construir durante as etapas |
|---|---|
| Título e autores | Nome definitivo, nomes completos e matrículas da dupla |
| Resumo | Objetivo, trajetórias por funções, recursos gráficos e resultado efetivamente entregue |
| Introdução | Inspiração, regras, motivação e diferencial matemático |
| Materiais | C++, OpenGL, FreeGLUT, compilador, Windows e ferramentas realmente utilizadas, com finalidade e versões |
| Métodos | Movimento/equações e unidades, colisões, IA, visibilidade, iluminação, sombreamento, texturas e arquitetura resumida |
| Resultados e Discussão | Capturas reais da versão final, seleção/fases e exemplos de gol/defesa; limites observados e resultados dos testes |
| Conclusão | Desafios e soluções concretas, limitações e melhorias futuras |
| Referências | Slides do professor, referência de jogo identificável, bibliotecas e recursos consultados/utilizados |

Meta editorial candidata: 4–5 páginas, sempre dentro de 2–6; confirmar como o template acomoda resumo e títulos. Reservar aproximadamente 1 página para introdução/materiais, 1–2 para métodos e 1–2 para resultados/conclusão/referências, ajustando com o documento real. Não descrever propostas como resultados.

Guardar futuramente em `docs/evidencias/`: identificador do teste/requisito, data, PC/Windows, versões, commit quando houver, entradas/posição, resultado esperado e observado, captura/log. Capturas prioritárias: cena completa; edição/curva; colisão; goleiro; textura/sombreamento/oclusão; seleção e fases. Registrar bugs e correções relevantes para a conclusão. Guardar fontes editáveis e PDF final em `docs/relatorio/`.

Antes de entregar: verificar autores/matrículas, oito itens mínimos, referências, legibilidade das figuras, equações consistentes com o código, páginas renderizadas e limite de páginas. Não substituir prova de execução por imagens de referência ou renders do planejamento.

## 13. Plano de testes e execução no Windows

### 13.1 Compilação e execução

Os comandos principais são `./compilar.ps1 -Testar`, `./compilar.ps1 -Testar -TesteGrafico` e `./executar.ps1`. Os scripts usam caminho MSYS2 configurável, fontes explícitos, C++17, avisos e ligação FreeGLUT/OpenGL/GLU. O teste gráfico abre uma janela nativa e grava capturas em `build/`. `build.ps1`/`run.ps1` e opções antigas permanecem como atalhos compatíveis. Instruções em `docs/MECANICA_V01.md`.

Usar ferramentas e bibliotecas do mesmo ambiente UCRT64, conforme [documentação MSYS2](https://www.msys2.org/docs/environments/). O script acrescenta a pasta UCRT64 ao PATH somente do processo para localizar DLLs, sem alterar configuração global. `-RaizMsys` permite ajustar o caminho no PC de Gustavo. Testar recursos relativos e pasta com espaços e acentos, como a atual.

No PC sem dependências, registrar instalação necessária e instruções verificadas do MSYS2; não copiar DLLs de instalações distintas nem presumir que clonar o GitHub configura tudo. Em E1 confirmar `GL_VENDOR`, `GL_RENDERER` e `GL_VERSION`, buffer de profundidade e suporte às técnicas escolhidas. Base técnica adicional: [API oficial FreeGLUT](https://github.com/freeglut/freeglut/blob/master/doc/api.md).

### 13.2 Casos de aceite planejados

| Grupo / ID | Casos essenciais | Resultado esperado |
|---|---|---|
| Matemática T01 | Amostras da seção 6, amplitudes/frequências e demais parâmetros nos limites; mira | Posição inicial fixa; eixos coerentes; chegada/chão corretos para domínio escolhido; sem NaN |
| Matemática T02 | Curva que toca chão antes do gol e caso que toca no plano | Encerrar em contato; não validar gol só pela extensão da equação |
| Entrada T03 | Trocar família de função; digitar/apagar parâmetros, sinal e separador; valor fora da faixa | Controles da família correta; prévia imediata; aviso e chute bloqueado em rascunhos |
| Prévia T04 | Limites graduais nas vistas/projeção/pontos/marcadores; rastro real e ficha independente dos ajustes | Sem chegada futura nas finais; histórico termina no contato observado |
| Colisão T05 | Centro/quinas de AABB, tangência, adversário fino, ciclo completo entre amostras e goleiro móvel | Contato detectado no percurso curvo; ordem dos eventos e tolerâncias registradas |
| Gol T06 | Centro cruza sem esfera inteira; tangência em poste/travessão; chute lateral/alto; cruzamento completo livre | Somente esfera inteira na abertura conta; resultado emitido uma vez |
| IA T07 | Editar parâmetros antes de chutar; chute em lados opostos; bola fora do alcance | Sem reação antecipada; atraso/velocidade respeitados; defesa e gol possíveis |
| Fluxo T08 | Completar cinco fases; gol na última tentativa; derrotas/reinícios; aguardar aterrissagem | Avanço único, contadores e bloqueios coerentes |
| Fases T09 | Altura na terceira, quarta preservada, quinta irregular fixa e duas configurações verificadas | Cinco fases viáveis e momento da cobrança relevante |
| Gráfico T10 | Luz e materiais; flat/smooth em diagnóstico; textura próxima/distante; objetos sobrepostos | Volume, normais, UV e oclusão corretos, sem depender da ordem de desenho |
| Windows T11 | Build limpo e execução em ambos PCs; redimensionar, minimizar, foco, DPI e fechar janela | Sem erro de DLL, distorção de aspecto, salto indevido após pausa ou travamento |
| Tempo T12 | Comparar taxas de renderização distintas e pausa longa | Duração/colisões equivalentes; política de pausa respeitada |
| Pacote T13 | Extrair ZIP em outra pasta e recompilar; recursos ausentes em cópia de teste | Pacote completo; falha ausente explicada; relatório PDF acessível |

Na v0.8 passaram 566 checagens: 65 mecânica + 66 IA + 66 partida + 59 barreira + 181 patrulhas/campanha + 73 altura/salto + 56 prévia/rastro/quinta. Amostragem de 201 retas integra uma checagem agregada. Nova cobertura: limites visuais, ausência de marcador futuro, percurso incremental/contato final, dados congelados e ciclo, preservação/substituição/limpeza do último registro, taxas distintas e quinta fixa/irregular com alternativa. Campanha real a 30/60/144 atualizações/s e janela OpenGL com H/botão/resize passaram. Evidências em `docs/evidencias/VERIFICACAO_FEEDBACK_V08.md`. Históricos e limitações de plataforma preservados.

## 14. Estado atual e próximo passo

- Implementado e publicado: v0.9, painel esportivo inferior, abas, deslizantes, mira digitável, ficha sob consulta e faixa de gol. A base v0.8 foi preservada: cinco fases, prévia gradual, rastro, altura/salto, regras/IA/fórmulas.
- Verificado: 622 checagens (566 anteriores + 56 apresentação); campanha gráfica Windows, com uma comemoração por gol nas cinco fases, bloqueio de continuidade durante a faixa e reinício limpo. Capturas/registros v0.9 em `docs/evidencias/VERIFICACAO_PAINEL_V09.md`; histórico v0.8 preservado.
- Documentado: `docs/PAINEL_E_COMEMORACAO_V09.md`, `docs/PREVIA_E_RASTRO_V08.md`, guia da terceira e guia de modelagem. Referências de interface e mapa da integração com OpenGL registrados no guia v0.9.
- Sincronização: código em português na `main` a partir de `eed0aa6`, documentação de integração em `1f4efb1` e branch de refatoração preservada. Compilados e materiais originais fora do Git.
- Pendente: avaliação manual dos limites/opacidade e dificuldade da quinta; importação/animações/menu/seleção; segundo PC, relatório SBC, autoria e pacote. Prazo informado 09/12 às 14h.

## 15. Próximos incrementos

1. **Concluído:** campanha de cinco, altura/salto e guia de modelagem na base v0.7.
2. **Concluído:** prévia gradual 1–5, registro real da última cobrança e quinta irregular na v0.8. Quarta preservada.
3. **Concluído e publicado:** painel esportivo e faixa de gol v0.9, baseados em estudo visual e nas referências `game-ui-ux`/`create-game-assets`. Avaliar com a dupla leitura, deslizantes, teclado, ficha e duração da comemoração; manter matemática, dificuldade e cinco fases.
4. **Integrar primeiro modelo:** seguir `docs/GUIA_MODELAGEM.md`, validar Blender/OBJ estático antes de todos os movimentos. Importador/reprodução ainda pendentes; sincronizar pé/bola e corpo/volume do salto.
5. **Validar integração final nos dois Windows:** controles físicos, DPI/minimização, campanha, recursos relativos, tempo e desempenho.
6. **Relatório/entrega até 09/12 às 14h:** template SBC, nomes/matrículas, PDF 2–6 páginas, capturas atuais e métodos reais, referências, inspeção de páginas e ZIP recompilado após extração. Ensaiar apresentação individual.

Rodar na raiz `./build.ps1 -Test -Smoke` ou `./run.ps1`; da pasta externa, `./CG_Reinicio/run.ps1`.

### Histórico de sincronização

| Versão / etapa | Commits de referência | Validação registrada |
|---|---|---|
| Base inicial | `09bcd92` / `63aab02` | Código e documentação iniciais |
| v0.7 e guia de modelagem | `821231b` / `d4c7ddc` | 510 checagens |
| v0.8: prévia, rastro e quinta irregular | `83fbae6` | 566 checagens e campanha gráfica |
| v0.9: painel e comemoração | `2316e64` / `8fa4e8f` | 622 checagens e cinco comemorações |
| Código em português | `eed0aa6` / `1f4efb1` | 622 checagens; 36 capturas regeneradas idênticas |

Histórico e visibilidade pública preservados. Exportações OBJ em `assets/models/` são permitidas; compilados, temporários e materiais originais das aulas ficam fora do Git.
