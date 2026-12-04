# Planejamento do trabalho final de Computação Gráfica

Atualização: 04/12/2026, horário de Fortaleza. Versão 8: checkpoint de pausa solicitado pela dupla; v0.4 com duas fases e etapas de retomada registradas.

**Estado: desenvolvimento pausado por solicitação da dupla. Checkpoint v0.4 com fase frontal e fase lateral esquerda. Na segunda, barreira compacta favorece contorno quadrático externo. Três tentativas por fase, um gol avança/conclui e derrota reinicia pela primeira. Arco automático e dificuldade do goleiro preservados. Compilação, 253 verificações e campanha gráfica real passaram nesta máquina Windows. Fases 3 e 4 pendentes.** Nenhum código dos protótipos foi importado. O grupo passou a priorizar diversão e percursos definidos literalmente por funções, incluindo oscilações laterais. Propostas técnicas e parâmetros de calibração abaixo não devem ser confundidos com decisões já aprovadas ou funcionalidades prontas.

## 1. Identificação, pasta e ambiente conferido

| Item | Registro |
|---|---|
| Projeto | Jogo 3D de cobrança de faltas com trajetórias por funções predefinidas, incluindo desvios laterais; título definitivo pendente. “Falta Matemática” é provisório |
| Integrante 1 | Lucas Assunção; nome completo para autoria e matrícula a confirmar |
| Integrante 2 | Nome completo e matrícula pendentes |
| Professor / instituição | Laurindo de Sousa Britto Neto / UFPI |
| Diretório aberto no chat | `C:\Users\Acer\Desktop\Lucas\4 período\CG\CG_Falta_Matematica` |
| Raiz efetiva do projeto | `C:\Users\Acer\Desktop\Lucas\4 período\CG\CG_Falta_Matematica\CG_Reinicio` (contém `AGENTS.md`) |
| Acesso utilizado | Leitura dos materiais e escrita local autorizada; comandos no Windows, via PowerShell |
| Git | `git version 2.45.1.windows.1`; raiz efetiva inicializada na branch `main`, com `origin` apontando para o repositório da dupla; histórico inicial preservado |
| Remoto indicado pela dupla | [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function); leitura pelo conector GitHub confirmada; conexão informa permissões de leitura e escrita |
| Estado remoto conferido | Visibilidade **pública**, branch `main`, commit `959e06d2f2c153d46e03ce56950ed0c6171fbe3d`; arquivo inicial `main.cpp` vazio (0 bytes), a ser substituído pela estrutura `src/` no checkpoint autorizado |
| Compilador encontrado | `C:\msys64\ucrt64\bin\g++.exe`; versão 16.2.0, Rev4 MSYS2; alvo `x86_64-w64-mingw32` |
| FreeGLUT encontrado | Cabeçalho `ucrt64/include/GL/freeglut.h`, biblioteca `ucrt64/lib/libfreeglut.dll.a` e DLL `ucrt64/bin/libfreeglut.dll` |
| Registro local dos pacotes | GCC `16.2.0-4`, FreeGLUT `3.8.0-1`, segundo os arquivos `desc` do banco local do pacman |
| Ferramentas auxiliares | Python 3.13.7 e Node disponíveis; não são dependências de execução propostas para o jogo |
| Limitação observada | Bash/MSYS2 falhou com `NtCreateDirectoryObject ... 0xC0000022` neste ambiente restrito. Isso não prova defeito no terminal usado pela dupla. A versão dos pacotes foi lida diretamente no banco local |
| Execução gráfica verificada | Janela FreeGLUT; Intel UHD Graphics, OpenGL 4.6.0, driver 26.20.100.6911; três vistas e redimensionamento; ver `docs/evidencias/VERIFICACAO_MECANICA_V01.md` |
| Ainda não verificado | PC do colega, ensaio com teclado/mouse físico, DPI/minimização, campanha e requisitos da versão final |

O funcionamento foi verificado agora por compilação e janela OpenGL reais, além da inspeção inicial das dependências. Nenhuma instalação foi alterada. A subpasta acima será a raiz documental; eventual mudança para um clone deve preservar os originais e deixar apenas uma cópia de trabalho principal claramente identificada.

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
- Relatório: template SBC, 2–6 páginas, nomes e matrículas e oito itens mínimos da seção 12 deste plano.
- Apresentações: **09/12/2026 e 14/12/2026**. A ausência em qualquer dia reduz a nota; não apresentar ou não entregar relatório implica zero.
- O PDF também informa zero para cópia, possibilidade de notas individuais diferentes e não aceitação de atraso. Manter autoria, fontes e explicações compreensíveis para ambos.
- Datas conferidas nos arquivos recebidos; nenhuma consulta à turma atual no SIGAA foi realizada.

### 2.3 Preferências e decisões de design da dupla

São decisões do projeto: cobrança de faltas, funções e seus parâmetros, mira horizontal, ausência de potência, prévia em tempo real, quatro fases, três cobradores, câmera e regras de tentativas. Elas não vêm do professor. A restrição inicial a arco quadrático foi revista: o grupo quer funções capazes de desviar lateralmente de adversários estáticos. A dupla escolheu começar com função lateral ajustável e arco de altura automático.

## 3. Decisões confirmadas nesta conversa

| ID | Decisão aprovada pela dupla em 04/12/2026 |
|---|---|
| D01 | Reiniciar do zero. A tarefa inicial foi planejamento; o grupo agora solicitou avançar na mecânica, com revisão matemática antes da trajetória |
| D02 | Jogo e objetos em 3D, usando OpenGL/GLUT; objetivo de acertar o gol por cobrança de falta |
| D03 | Bola inicialmente no chão: centro na altura do raio r. A decisão anterior de C=r pertence à fórmula vertical quadrática; a escolha de funções laterais não implica aplicar esse C à coordenada lateral |
| D04 | Sem controle de potência. Convenção técnica implementada e comunicada: progresso pelo avanço uniforme em Z; velocidade total variável com a curva. Substitui o antigo domínio por distância horizontal. Restrição A<0 só descreve concavidade do arco vertical |
| D05 | Selecionar funções predefinidas pela dupla e ajustar seus parâmetros; sem editor livre de expressões. Valores válidos atualizam a prévia sem Enter. Campo incompleto mantém última prévia com aviso e bloqueia chute |
| D06 | Mira horizontal independente; a bola percorre a mesma trajetória matemática da prévia até um evento de colisão |
| D07 | Três tentativas por fase; um gol avança; quatro fases: frontal, lateral esquerda, lateral direita e mais distante |
| D08 | Ao esgotar as tentativas, derrota; a ação de reiniciar começa a campanha pela fase 1 |
| D09 | Ao menos três cobradores selecionáveis, modelos simples próprios, diferenças apenas visuais e estrutura para novos cadastros |
| D10 | Câmera atrás e acima do cobrador; prévia até primeiro obstáculo fixo, sem previsão da defesa |
| D11 | Goleiro reage somente após o chute e a entrada da bola na região de percepção; estima alvo por posição/velocidade observadas, com tempo de reação e velocidade limitados |
| D12 | Link fornecido: [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function). Fluxo desejado: cópias locais com repositório compartilhado. Acesso pelo conector confirmado; remoto atualmente público, diferente da proposta privada. Adequação da visibilidade e integração local pendentes |
| D13 | Priorizar diversão: a bola segue literalmente a curva configurada, sem exigir trajetória balística realista; seno foi apresentado como exemplo de desvio alternado para esquerda/direita |
| D14 | Adversários distribuídos pelo campo como obstáculos; inicialmente ficam parados. Isso não substitui a IA do goleiro |
| D15 | Escolha expressa da dupla: começar com função lateral ajustável e arco de altura automático; altura editável fica para evolução posterior |
| D16 | IA reativa aprovada: esperando → observando → reagindo → defendendo → recuperando; sem acesso antecipado aos parâmetros/futuro da curva; defesa por colisão e retorno ao centro antes de nova cobrança |
| D17 | Incremento v0.3: primeira fase fechada com as regras D07/D08; design/personagens e equilíbrio final continuam adiados |
| D18 | Pedido da dupla para a lateral: barreira que favoreça a quadrática por fora. Implementado na v0.4 com bola à esquerda, quatro defensores compactos/inclinados e corredor externo; outras funções continuam disponíveis |

## 4. Perguntas e pendências para fechar o planejamento

As duas rodadas iniciais de perguntas definiram matemática, regras, fases, personagens, câmera, prévia, goleiro e direção do fluxo de trabalho. Não é necessário repetir essas escolhas na implementação.

| ID | Informação ou decisão restante | Responsável / momento |
|---|---|---|
| P01 | Nomes completos, matrículas, nome do jogo, disponibilidade e divisão efetiva de trabalho | Dupla, antes da identificação final e cronograma firme |
| P02 | Sincronização concluída na `main` do repositório público, conforme envio expressamente autorizado pelo usuário. O conector recusou escrita (403); Git do Windows autenticado realizou o push. CLI `gh` sem login é independente dessa autenticação | Concluído para este checkpoint; visibilidade não alterada |
| P03 | Raiz Git definida em `CG_Reinicio`, ligada a `origin/main`; `AGENTS.md`, `src/`, scripts e documentação diretamente na raiz remota | Concluído; manter essa cópia ativa |
| P04 | Sistema e versões instaladas no computador do colega | Colega, antes de considerar o ambiente validado nos dois PCs |
| P05 | Avaliar diversão/dificuldade e calibrar os valores iniciais de `World` e catálogo documentados em `docs/MECANICA_V01.md`; definir dados das quatro fases | Dupla após experimentar a bancada; os valores atuais não são requisitos do professor |
| P06 | Nomes/aparências dos três personagens, controles finais e interface | Dupla durante revisão; modelos próprios e igualdade de jogabilidade já aprovados |
| P07 | Respostas atuais implementadas: contatos encerram a tentativa; gol conclui, três falhas causam derrota. Avaliar clareza das mensagens e experiência manual | Dupla ao experimentar a v0.3 |
| P08 | Verificar template SBC e escolher edição LaTeX ou Word; material do template ainda não incluído | Dupla, iniciar cedo na documentação |
| P09 | Resolvido para o primeiro incremento: função lateral ajustável e arco automático escolhidos; avanço em Z documentado; bancada implementada. Próxima validação: experiência manual da dupla | Escolha registrada nesta conversa; sem nova confirmação para tarefas rotineiras da etapa autorizada |

Escolha vertical resolvida: função lateral ajustável e arco automático. Experimentar a bancada e relatar ajustes de jogabilidade. A divisão sugerida pelo grupo é Lucas na mecânica e o colega na modelagem; horas, dados de autoria e contrato de importação dos modelos continuam pendentes.

## 5. Regras, telas e controles

Na v0.4, a campanha começa na fase frontal, com objetivo e contador 3/3. Um gol libera a lateral esquerda; R/botão “Próxima fase” avança depois da recuperação do goleiro. A segunda fase também começa com três tentativas; um gol nela conclui as duas fases disponíveis. Terceiro erro em qualquer uma causa derrota; R/botão reinicia pela primeira. Sem quarta tentativa, renovação por edição ou cancelamento em voo; resultado contado uma vez. São duas das quatro fases finais. Ver `docs/FASE_02_BARREIRA.md`.

Fluxo final ainda proposto: **menu → seleção de cobrador → preparação da fase → animação de cobrança → bola em voo → resultado**. Um gol leva à fase seguinte; gol na quarta fase leva à vitória. Erro com tentativas restantes volta à preparação da mesma fase; terceiro erro leva à derrota. Da derrota, reiniciar retorna à fase 1 com três tentativas, mantendo o cobrador selecionado (detalhe proposto). Menu permite trocar de cobrador antes de nova campanha.

Implementado: consumir uma tentativa apenas quando um chute válido for disparado; escolha de função, edição dos parâmetros, ajuste da mira e prévia não consomem tentativas. Congelar função/parâmetros/mira durante a cobrança; contar resultado uma única vez. Gol, defesa, adversário, barreira, trave, chão antes do gol e saída/limite de tempo precisam de mensagens distintas.

Controles candidatos: seletor de função; Tab/click alterna seus parâmetros; números, sinal e separador decimal editam o campo; setas horizontais ajustam a mira quando o foco não estiver editando; botão “Cobrar” ou Espaço dispara fora do campo; R reinicia após derrota/vitória; Esc retorna ao menu. Exibir nomes e significado dos parâmetros. Não exigir digitar `²`. Ponto e vírgula decimais devem ser tratados explicitamente; proposta: aceitar ambos e normalizar internamente. Não usar Enter como requisito de atualização.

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

**Esta é a convenção técnica adotada e comunicada para o primeiro incremento:** o modelo anterior normalizava a distância horizontal percorrida. Aqui normalizamos o avanço em Z. A velocidade em Z fica constante e a velocidade total varia conforme os desvios e a altura. Isso simplifica o controle literal das funções, mas não deve ser anunciado como velocidade constante ao longo da curva. Não usar as antigas fórmulas `u_gol=1/cos(θ)` com esta proposta. Para velocidade constante ao longo do percurso seria necessário parametrizar pelo comprimento de arco, alternativa mais trabalhosa a discutir apenas se desejada. Não haverá controle de potência.

### 6.3 Catálogo implementado e altura automática

Decidido: funções predefinidas com parâmetros; sem expressões livres. Catálogo inicial implementado, sujeito a calibração:

| Tipo | L(u) candidata | Parâmetros / efeito |
|---|---|---|
| Sem desvio | 0 | Referência para aprender a mira |
| Quadrática | a*u² | Coeficiente lateral a; não é automaticamente o coeficiente de altura |
| Seno | amplitude*sin(2*pi*frequencia*u) | Amplitude: largura da oscilação; frequência: ciclos por unidade de progresso |

A frequência pode ser não inteira; a chegada depende dela, além da mira. Se os ciclos forem inteiros, o desvio do seno se anula em u=1. Isso não evita obstáculos nem garante gol. Restringir inicialmente amplitude/frequência para manter a curva legível e colisões verificáveis. Fase do seno não é necessária para a primeira versão candidata; se adicionada, subtrair seu valor inicial para manter L(0)=0.

A dupla escolheu H(u) automático no primeiro incremento. Foi implementado `H(u)=4*u*(1,2-u)`, com altura total `y=r+H(u)`. O jogador ajusta apenas a função lateral e a mira; não há controles de altura nesta versão. Ajuste vertical e movimento rolando são possibilidades futuras, não funcionalidades presentes.

Se H(u) for quadrática, usar `H(u)=A_v*u²+B_v*u`, portanto altura total `y=A_v*u²+B_v*u+r`. C=r continua significando apoio inicial nessa fórmula. A_v<0 e B_v>0 produzem decolagem e arco; pico `u=-B_v/(2*A_v)` e novo contato em `u=-B_v/A_v`. O pico depende dos dois coeficientes. Não aplicar A_v<0 a coeficientes laterais por engano.

O arco automático implementado pertence à família `H(u)=k*u*(q-u)`, com k=4 e q=1,2 nesta calibração. O chão seguinte ocorre depois do plano do gol, em u=q, e a altura nesse plano é k*(q-1). Evitar arco que aterrissa exatamente em u=1, pois a bola inteira ainda precisa atravessar a linha. Não ajustar a altura para tornar todo chute um gol: obstáculos, abertura e goleiro continuam sendo verificados. Este movimento é geométrico, não uma simulação de gravidade realista.

### 6.4 Exemplo ilustrativo da proposta, não configuração aprovada

Somente para explicar a combinação: mira frontal, x0=0, `L(u)=sin(2*pi*u)`, `H(u)=4*u*(1,2-u)` e r=0,11 m.

| Progresso u | X lateral (m) | Altura Y do centro (m) |
|---|---|---|
| 0 | 0 | 0,11 |
| 0,25 | +1 | 1,06 |
| 0,50 | 0 | 1,51 |
| 0,75 | -1 | 1,46 |
| 1 | 0 | 0,91 |

De cima, a bola vai para um lado, cruza o centro, vai para o outro e retorna. De lado, ela sobe e desce num arco; não é preciso usar seno na altura também. O raio, coeficientes e amplitude do exemplo não são constantes finais. Conferir amostras e eventos da proposta antes da implementação. Esses exemplos não equivalem a teste do jogo.

### 6.5 Entradas, prévia e simulação

Atualizar a prévia a cada conjunto completo e válido de parâmetros. Separar validade numérica de qualidade da jogada: acertar obstáculo é consequência do chute. Rejeitar NaN, infinito, overflow e valores fora da faixa. Campo vazio, sinal isolado e separador ainda incompleto preservam a última curva válida com aviso e bloqueiam o chute. Limites pertencem a cada família de funções; as antigas faixas quadráticas não são uma regra geral para o catálogo novo. Limites, passos e padrão inicial são P05.

Uma única avaliação de posição 3D atende prévia e voo. A IA recebe apenas observações de posições já ocorridas e velocidade medida desse voo, sem consultas à trajetória futura. Congelar tipo de função, parâmetros e mira ao chutar. A prévia para no primeiro obstáculo estático, incluindo adversários espalhados, estrutura do gol e chão conforme a regra vertical escolhida. Não antecipa defesa futura; indicar isso. O gol é evento de regra, não obstáculo.

Simulação candidata com passo fixo e renderização independente. Evitar atravessar adversários nas oscilações: subdividir considerando curvatura e deslocamento; um segmento entre extremos de um ciclo inteiro pode esconder toda a oscilação. Usar o mesmo avaliador e geometria de colisão na prévia e no voo. Definir tolerâncias antes de verificar; candidata de erro de aproximação menor que 10% do raio. Limites de cena e tempo encerram trajetórias sem resultado. Funções e colisões desta bancada foram implementadas e testadas; resultados e limites em `docs/evidencias/VERIFICACAO_MECANICA_V01.md`.

## 7. Quatro fases e progressão

As quatro situações estão aprovadas; coordenadas e dificuldades abaixo são propostas para calibração. Usar o mesmo campo e carregar dados de fase, em vez de duplicar telas ou motores.

| Fase | Situação aprovada | Proposta de dificuldade | Critério antes de concluir |
|---|---|---|---|
| 1 | Frontal | Poucos adversários estáticos, goleiro com maior atraso; ensinar função e mira | Iniciante consegue compreender a curva e concluir |
| 2 | Lateral esquerda | Adversários bloqueiam rota direta; exige combinar função lateral e mira | Exige ajuste além dos valores iniciais da fase 1 |
| 3 | Lateral direita | Alterar arranjo dos adversários e reação do goleiro para não ser só espelho | Solução possível; desafio diferente da fase 2 |
| 4 | Mais distante | Combinar percurso entre adversários e goleiro mais rápido, dentro de alcance justo | Solução possível sem defesa inevitável |

Fase lateral esquerda implementada: origem X=-6, Z=24; defensores (-4,50;14,00), (-3,55;14,24), (-2,60;14,48), (-1,65;14,72). Solução verificada: quadrática a=8 e mira=-11,5°. A reta para o mesmo alvo é bloqueada; desenho e explicação em `docs/FASE_02_BARREIRA.md`. Dificuldade do goleiro mantida.

Para cada fase: registrar posição inicial, orientação/mira inicial, família de função e parâmetros válidos, adversários estáticos e seus volumes, barreira se usada, parâmetros do goleiro e limites da cena. Aceite comum: pelo menos uma solução reproduzível chega ao gol, outra falha na barreira e outra falha por altura/direção; soluções de teste da IA usam estado e semente definidos. A dificuldade crescente deve ser confirmada por jogadores; distância sozinha não garante dificuldade com domínio normalizado.

## 8. Colisões, gol e IA propostos

### 8.1 Volumes e respostas

| Elemento | Aproximação proposta | Resposta base proposta |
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

Máquina de estados finitos, conforme ideia da aula 21 e comportamento aprovado pela dupla: **esperando → observando → reagindo → defendendo → recuperando**. Antes do chute, não responde às edições da função ou à mira. Após o lançamento, observa a bola; ao entrar na região de percepção, aguarda o tempo de reação e estima `alvo_x = bola.x + velocidade_x_observada * antecipacao`. Limita o alvo ao gol e o deslocamento à velocidade máxima. Não lê coeficientes, prévia ou posição futura da função e não calcula uma interceptação perfeita no plano do gol.

Configuração inicial: Z=0,7 m; percepção a 8 m à frente (bola em Z≤8,7 m); reação de 0,28 s; velocidade máxima 2,6 m/s; antecipação de 0,14 s. Usa uma AABB de 1,10×1,90×0,56 m. A colisão relativa considera bola e goleiro no mesmo intervalo, mantendo a tolerância conservadora de 0,001 m. Depois do resultado, volta ao centro a 1,7 m/s, com breve pausa de recuperação; não pode iniciar nova cobrança antes de ficar pronto. Alterar campos ou reiniciar a bola não teletransporta o goleiro nem reinicia o relógio da recuperação.

Dificuldade futura por fase: percepção, reação, velocidade e antecipação. Não há defesa sorteada nem teletransporte. O modelo é provisório, sem saltos/mergulhos ou colisão anatômica detalhada. D exibe estados, alvo, posição, velocidade e volumes. Casos reais da cena inicial: seno com amplitude 2,8 e frequência 0,75 resulta em gol; com frequência 1,5, em defesa. Ambos com mira 0. Os testes da IA e da simulação passaram, incluindo taxas de atualização distintas. Documentação em `docs/GOLEIRO_IA.md` e evidências em `docs/evidencias/VERIFICACAO_GOLEIRO_V02.md`.

## 9. Arquitetura técnica proposta

C++17 com OpenGL compatível com as técnicas dos slides, FreeGLUT para janela/eventos e GLU se as utilidades de câmera/primitivas forem usadas. Preferir uma aplicação pequena que ambos consigam explicar. Não introduzir motor de física ou pipeline de shaders como dependência do escopo base. Confirmar contexto compatível e suporte gráfico no Windows na primeira etapa.

| Módulo / pasta futura | Responsabilidade e fronteira |
|---|---|
| `src/main.cpp` e `src/app/` | Inicialização, callbacks FreeGLUT, relógio e ligação entre módulos |
| `src/game/` | Estados/telas, tentativas, resultado, progressão e seleção de cobrador |
| `src/math/` | Vetores, trajetória pura, pico, chão e interseções; independente de OpenGL |
| `src/simulation/` | Chute imutável, avanço temporal e eventos de colisão |
| `src/collision/` | Esfera/AABB/planos, busca de contato e prioridade de eventos |
| `src/ai/` | Máquina de estados e movimento limitado do goleiro |
| `src/render/` | Cena, câmera, luzes, materiais, malhas, texturas e prévia; não muda regras |
| `src/ui/` | Campos numéricos, foco, validação, botões, mensagens e HUD |
| `src/data/` | Definições/configurações de fases e personagens, inicialmente tabelas C++ simples |
| `assets/` | Somente recursos necessários, com origem e caminhos relativos |
| `tests/` | Casos matemáticos e de regras/colisões, sem depender de janela para o núcleo |
| `docs/evidencias/` e `docs/relatorio/` | Registros de execução, capturas, fontes e relatório SBC |
| `build/` | Saída de compilação, fora do histórico |

Estruturas candidatas: `PhaseDefinition`, `CharacterDefinition`, `GameState`, `ShotParameters`, `ShotState`, `CollisionEvent` e `GoalkeeperState`. Campo/fase têm geometria única compartilhada entre render e colisões. Interface entrega parâmetros validados, simulação entrega estado para desenhar. Usar namespace `falta` e nomes como `ShotTrajectory`; evitar identificador global `Arc`, que já conflitou com a WinAPI. A estrutura detalhada é uma proposta para evolução. Na versão atual existem `src/main.cpp`, `src/mechanics.hpp/.cpp`, `src/goalkeeper.cpp`, `src/match.hpp/.cpp` e três suítes de testes. `PhaseDefinition` reúne cena, parâmetros iniciais e tentativas; `Match` controla resultados e campanha. O núcleo já é separado de OpenGL.

### 9.1 Cena, iluminação, sombreamento e texturas

- Campo proporcional, marcações e gol coerentes entre si; câmera com perspectiva e ajuste de aspecto no redimensionamento. Separar marcação desenhada de volume de colisão. Escala final é P05; não herdar largura da grande área dos protótipos.
- Luz ambiente discreta e uma luz direcional/posicional com componentes difusa e especular; materiais distintos para gramado, bola, uniformes e metal. Normais corretas e normalização após escalas.
- Gouraud com normais por vértice e `GL_SMOOTH`; modo flat opcional para comparação. **Sombreamento não significa necessariamente sombra projetada**; não afirmar que Gouraud implementa sombreamento Phong por pixel.
- Textura real aplicada ao gramado e/ou bola, com UV, filtros e modulação pela iluminação. Proposta inicial: padrão próprio gerado em memória e enviado com `glTexImage2D`; cores de vértices sozinhas não demonstram textura. Consultar limite real por `GL_MAX_TEXTURE_SIZE` em vez de assumir valor universal do slide.
- Visibilidade: alocar e limpar buffer de profundidade, habilitar `GL_DEPTH_TEST`, conferir near/far; back-face culling apenas em malhas fechadas com ordem de vértices consistente. HUD com projeção e estados restaurados após desenhar. Rede pode começar opaca/geométrica para evitar dependência de ordenação de transparência.

### 9.2 Personagens e recursos

Já aprovado: três personagens próprios simples, visualmente diferentes, sem vantagem mecânica. Proposta inicial: modelagem hierárquica por primitivas ou malhas próprias, com poses compartilhadas de espera, chute e comemoração, acionadas por tempo. Três cores isoladas podem ser insuficientes visualmente; diferenciar também cabelo, uniforme ou proporções preservando colisões equivalentes.

Caso a dupla queira evoluir depois, usar Blender e OBJ/MTL estático ou sequência de OBJ para animação, conforme materiais. Um arquivo OBJ isolado não transporta animação esquelética. FBX/rigging/Assimp ampliam o escopo e dependências; não estão escolhidos. As referências Messi, Cristiano Ronaldo, Neymar e Pirlo não são personagens confirmados.

Registrar origem, autoria, licença/créditos e transformações de qualquer recurso externo efetivamente usado, incluindo bibliotecas. Não baixar modelos nesta etapa. Áudio, replay, estádio detalhado, efeitos avançados e sombras projetadas ficam como expansão posterior, após os requisitos e o relatório estarem cobertos.

## 10. Pasta local e GitHub: escolha e fluxo da dupla

| Alternativa | Benefício | Custo / cuidado | Situação |
|---|---|---|---|
| Somente pasta local | Configuração inicial simples; execução direta | Troca de arquivos e integração manuais; cópias divergentes e perda de histórico se não houver Git/backup | Alternativa de contingência |
| Git local sem remoto | Histórico e reversão no PC | Ainda exige transferência de mudanças/backup para colaboração | Possível transição |
| Cópias locais + GitHub privado | Histórico comum e integração de mudanças nos dois PCs | Requer contas, convite, sincronização e configuração de bibliotecas em cada máquina | Link recebido; acesso pelo conector confirmado; remoto público, adequação da visibilidade pendente |

Recomendação mantida: executar OpenGL localmente e compartilhar fontes/documentação por GitHub privado. A documentação do GitHub confirma colaboradores em repositórios privados no plano Free: [acesso e colaboração](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/repository-access-and-collaboration). Um link privado sozinho não concede acesso; o convite precisa ser aceito. O remoto não instala FreeGLUT e não sincroniza os arquivos a cada edição automaticamente.

Repositório da dupla: [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function), `origin=https://github.com/Gustasssdev/Kick-Function.git`. Em 04/12/2026, a leitura confirmou visibilidade pública, branch `main` e acesso `pull/push` pelo conector GitHub. O usuário autorizou explicitamente a publicação do código ao solicitar este checkpoint de pausa; a visibilidade permanece como está.

A pasta `CG_Reinicio` é a raiz Git, vinculada a `origin/main`. O commit inicial `959e06d2f2c153d46e03ce56950ed0c6171fbe3d` foi preservado como ancestral. O checkpoint [09bcd92](https://github.com/Gustasssdev/Kick-Function/commit/09bcd92) publicou 53 arquivos de projeto, substituindo o `main.cpp` vazio pela estrutura real `src/main.cpp` e scripts, sem force push. O conector leu o remoto, mas a integração recusou escrita com erro 403; o push foi concluído pelo Git do Windows com sua autenticação já configurada, sem novo login. A CLI `gh` não autenticada é independente do gerenciador de credenciais usado pelo Git.

Escopo do envio: fontes, testes, scripts, planejamento, documentação, desenhos e capturas. `build/`, executáveis e temporários são ignorados. Os PDFs, vídeo, print e extrações dos materiais originais das aulas ficam preservados localmente em `docs/materiais/`, fora da publicação; somente seu `MANIFESTO.json` é versionado para registrar origem e hashes. Esses materiais não são dependências de execução do jogo. Nenhum modelo/áudio externo é necessário na v0.4.

Fluxo proposto após configuração: `main` com versões testadas; branches curtas por etapa; commits pequenos; atualização antes de trabalhar; revisão pela dupla antes de integrar. Não depender de proteção de branch paga para praticar revisão. Evitar edição simultânea do mesmo arquivo; integrar matemática/interfaces cedo. Ignorar `build/`, objetos, executáveis e arquivos temporários; manter fontes, recursos necessários, instruções e evidências. Não incluir credenciais ou caminhos pessoais como configuração obrigatória do jogo.

Divisão sugerida pelo grupo: Lucas cuida da mecânica e o colega estuda/modela os personagens. Combinar formato, escala, orientação, origem nos pés, materiais e animações antes de produzir três modelos finais; integrar primeiro um modelo simples. A mecânica pode usar formas provisórias. Cena/UI/IA/progressão e preparação do relatório precisam de responsáveis; ambos testam e revisam a integração. Disponibilidade e identificação completa ainda são P01.

## 11. Etapas pequenas, dependências e critérios de aceite

O primeiro incremento está implementado; a tabela abaixo mantém os critérios para as etapas completas. Situação real em 04/12: E1 verificada localmente, PC do colega pendente; E2 e E3 implementadas e verificadas; E4 implementada para uma cena com adversários estáticos; E6 tem recursos gráficos iniciais, com auditoria final pendente. E5 está implementada e verificada nesta cena Windows; dificuldade por fase e PC do colega pendentes. E7 está parcialmente implementada: fases 1 e 2 completas com progressão real; fases 3 e 4 pendentes. E8–E10 não estão concluídas. Documentação/evidências acompanham a bancada.

| Etapa | Situação na pausa | Entrega / comprovação | O que falta |
|---|---|---|---|
| E0 | Definição técnica concluída; identificação pendente | Requisitos rastreados, modelo revisto, regras e decisões documentadas | Nomes completos, matrículas, título definitivo e disponibilidade da dupla |
| E1 | Implementada e verificada neste Windows | Janela FreeGLUT/OpenGL, scripts e capturas reais | Repetir configuração/execução no PC do colega |
| E2 | Concluída para a v0.4 | Núcleo independente de OpenGL, funções, domínio, origem por fase e testes matemáticos | Revalidar ao adicionar novos tipos de função ou alterar o modelo |
| E3 | Concluída para a v0.4 | Reta/quadrática/seno, parâmetros, mira, prévia imediata e voo; sem potência | Avaliação manual dos controles e da diversão |
| E4 | Concluída para as cenas atuais | Colisões estáticas, gol completo e eventos; contorno externo da barreira verificado | Revalidar os novos obstáculos das fases 3–4 |
| E5 | Concluída para a configuração atual | IA reativa, atraso/velocidade, colisão móvel, recuperação e testes | Calibrar dificuldade por fase após concluir os desenhos |
| E6 | Implementada; auditoria final pendente | Iluminação, Gouraud, textura procedural, Z-buffer e evidências iniciais | Conferência visual sistemática e descrição definitiva no relatório |
| E7 | Parcial: duas de quatro fases jogáveis | Frontal e lateral esquerda; três tentativas, avanço e reinício; campanha real testada | Projetar/implementar lateral direita e fase mais distante; calibrar progressão |
| E8 | Não iniciada | Figuras provisórias permitem testar a mecânica | Seleção de três cobradores, modelos/poses, importação e contrato de recursos com o colega |
| E9 | Parcial: validação local concluída | 253 verificações e cenários gráficos no Windows desta máquina | Campanha final completa, teclado/mouse físico, DPI/minimização e PC do colega |
| E10 | Planejada; não concluída | Documentação técnica e capturas já organizadas | Template SBC, autoria, PDF 2–6 páginas, revisão visual, ZIP limpo e entrega |


Primeiro incremento realizado: janela/cena Windows, avaliador matemático, funções laterais com altura automática, interface/prévia, cobrança e colisões estáticas. Ver `docs/MECANICA_V01.md` para executar. Não construir todas as telas na primeira etapa. O calendário abaixo é uma proposta sujeita às horas disponíveis, não promessa de conclusão:

- 04/12: fechar plano, autoria, acesso e preparação do relatório.
- 05/12: E1–E3; obter uma cobrança verificável.
- 06/12: E4–E6; garantir colisões, IA e técnicas obrigatórias.
- 07/12: E7–E8, testes da campanha e redação com capturas reais.
- 08/12: E9–E10, reserva para correções e envio antecipado ao limite de 23h59.
- Antes de 09/12 e 14/12: ensaiar demonstração e explicação individual de matemática, IA e técnicas gráficas; comparecer às duas datas conforme orientação.

Se o calendário apertar, reduzir acabamento, animações complexas e efeitos extras primeiro. Quatro fases e três cobradores simples continuam no escopo da dupla; qualquer redução dessas escolhas deve ser discutida. Relatório e requisitos obrigatórios não podem virar tarefas opcionais de última hora.

## 12. Matriz de requisitos e relatório SBC

### 12.1 Rastreabilidade do professor

R01/R02 têm execução local demonstrada; R04/R05 têm implementação e testes da bancada; R07–R10 aparecem com evidências iniciais. A matriz lista o atendimento final previsto, que não deve ser considerado concluído antes da integração. R06/IA tem implementação e evidência local; duas fases têm fluxo completo e progressão real. Campanha de quatro fases, modelos finais, relatório e apresentação continuam pendentes. Fonte R01–R10: aula 21, página 1, slide 2; relatório/entrega: slides 3–4.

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
| Quatro fases com progressão | E7 | Todas acessíveis, solucionáveis e com dificuldade avaliada |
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

### 13.1 Preparação de compilação futura

Implementados `build.ps1` e `run.ps1`, com caminho MSYS2 configurável, fontes explícitos, C++17, avisos e ligação FreeGLUT/OpenGL/GLU. Comandos verificados: `./build.ps1 -Test` e `./build.ps1 -Smoke`. O primeiro compila o núcleo e executa os testes; o segundo abre a janela, exercita cenários e grava capturas em `build/`. Execução interativa por `./run.ps1`. Instruções completas em `docs/MECANICA_V01.md`.

Usar ferramentas e bibliotecas do mesmo ambiente UCRT64, conforme [documentação MSYS2](https://www.msys2.org/docs/environments/). Para executar no PowerShell, o script futuro poderá acrescentar `C:\msys64\ucrt64\bin` ao PATH apenas do processo para localizar DLLs, sem alterar configuração global. Caminho do MSYS2 será configurável no PC do colega. Recursos relativos à raiz de execução definida; mensagem clara se estiverem ausentes. Testar pasta com espaços e acentos, como a atual.

No PC sem dependências, registrar instalação necessária e instruções verificadas do MSYS2; não copiar DLLs de instalações distintas nem presumir que clonar o GitHub configura tudo. Em E1 confirmar `GL_VENDOR`, `GL_RENDERER` e `GL_VERSION`, buffer de profundidade e suporte às técnicas escolhidas. Base técnica adicional: [API oficial FreeGLUT](https://github.com/freeglut/freeglut/blob/master/doc/api.md).

### 13.2 Casos de aceite planejados

| Grupo / ID | Casos essenciais | Resultado esperado |
|---|---|---|
| Matemática T01 | Amostras da seção 6, amplitudes/frequências e demais parâmetros nos limites; mira | Posição inicial fixa; eixos coerentes; chegada/chão corretos para domínio escolhido; sem NaN |
| Matemática T02 | Curva que toca chão antes do gol e caso que toca no plano | Encerrar em contato; não validar gol só pela extensão da equação |
| Entrada T03 | Trocar família de função; digitar/apagar parâmetros, sinal e separador; valor fora da faixa | Controles da família correta; prévia imediata; aviso e chute bloqueado em rascunhos |
| Prévia T04 | Registrar posições da bola e curva com goleiro desativado em diagnóstico | Mesma fórmula/parâmetros, tolerância acordada; corte estático igual |
| Colisão T05 | Centro/quinas de AABB, tangência, adversário fino, ciclo completo entre amostras e goleiro móvel | Contato detectado no percurso curvo; ordem dos eventos e tolerâncias registradas |
| Gol T06 | Centro cruza sem esfera inteira; tangência em poste/travessão; chute lateral/alto; cruzamento completo livre | Somente esfera inteira na abertura conta; resultado emitido uma vez |
| IA T07 | Editar parâmetros antes de chutar; chute em lados opostos; bola fora do alcance | Sem reação antecipada; atraso/velocidade respeitados; defesa e gol possíveis |
| Fluxo T08 | Três erros; gol após erro; completar quatro fases; reiniciar após derrota/vitória; troca de cobrador | Tentativas corretas; avanço único; reinício da campanha e seleção coerentes |
| Fases T09 | Solução conhecida para cada uma; comparar fases 2 e 3 | Quatro solucionáveis; diferenças de dificuldade registradas |
| Gráfico T10 | Luz e materiais; flat/smooth em diagnóstico; textura próxima/distante; objetos sobrepostos | Volume, normais, UV e oclusão corretos, sem depender da ordem de desenho |
| Windows T11 | Build limpo e execução em ambos PCs; redimensionar, minimizar, foco, DPI e fechar janela | Sem erro de DLL, distorção de aspecto, salto indevido após pausa ou travamento |
| Tempo T12 | Comparar taxas de renderização distintas e pausa longa | Duração/colisões equivalentes; política de pausa respeitada |
| Pacote T13 | Extrair ZIP em outra pasta e recompilar; recursos ausentes em cópia de teste | Pacote completo; falha ausente explicada; relatório PDF acessível |

Testar o núcleo com casos determinísticos pequenos; usar execução manual para aparência e interação GLUT. Linux não comprova o aceite Windows. Cada teste ganha estado “não executado”, “passou” ou “falhou”, com plataforma e evidência. Foram executadas 65 verificações da mecânica, 66 da IA, 66 da partida e 56 do layout/campanha real (253 no total). Há 201 direções retas amostradas contra a barreira em uma verificação agregada. Cenários OpenGL exercitam progressão real 1→2, reta bloqueada, configuração da quadrática pelos controles, vista XZ, gol lateral, defesa, recuperação, três erros/derrota, proibição de quarta tentativa e reinício pela primeira. As regressões isoladas de uma fase continuam nos testes. Campanha final, modelos, DPI, ensaio manual e segundo PC pendentes. Evidências em `docs/evidencias/VERIFICACAO_FASE02_V04.md`.

## 14. Estado atual e próximo passo

- Implementado: duas fases jogáveis, funções laterais predefinidas, parâmetros, mira, altura automática, prévia em tempo real, colisões, goleiro reativo, três tentativas por fase, progressão e reinício. Na lateral, quadrática a=8 e mira=-11,5° contorna a barreira e marca; outras funções permanecem livres.
- Verificado: última execução de código passou em 253 verificações (65 mecânica + 66 IA + 66 partida + 56 layout/campanha); amostragem agregada de 201 retas bloqueadas. Compilação sem avisos e campanha gráfica real 1→2 no Windows, com capturas inspecionadas. Não houve mudança no código após esses testes; este checkpoint altera documentação/controle de versão.
- Documentado: `docs/FASE_02_BARREIRA.md`, `docs/evidencias/VERIFICACAO_FASE02_V04.md`, PNG/SVG e históricos. Requisitos e relatório estão rastreados neste plano.
- Sincronização concluída: checkpoint de código `09bcd92` publicado na `main` de `Gustasssdev/Kick-Function`, com histórico inicial preservado. Fontes, testes, scripts, docs, manifesto e evidências incluídos; compilados e originais das aulas permanecem locais. Uma confirmação documental acompanha o checkpoint.
- Pendente: fases 3–4, equilíbrio final, menu/seleção/modelos/animações dos cobradores, avaliação manual, PC do colega, relatório SBC, pacote e apresentação. Dados de autoria e formato de integração dos modelos ainda precisam ser fornecidos.

## 15. Pausa e roteiro de retomada

**Pausa solicitada em 04/12/2026.** Encerrar o trabalho de desenvolvimento após salvar este estado e sincronizar o checkpoint autorizado. Não iniciar outra fase, refazer design ou produzir modelos durante a pausa. Retomar somente quando o usuário pedir.

Estado de referência: **v0.4, duas fases jogáveis**, scripts `build.ps1`/`run.ps1`, dados em `src/match.cpp`, matemática em `src/mechanics.cpp`, IA em `src/goalkeeper.cpp` e regras em `src/match.cpp`. `World.startX` precisa continuar sendo considerado na bola, prévia, cobrador e câmera. O projeto foi escrito do zero.

Na retomada, seguir incrementos pequenos:

1. **Conferir a cópia local/remota e experimentar a fase 2.** Validar controles e a sensação de contorno externo; registrar ajustes desejados. Não sobrescrever mudanças do colega.
2. **Desenhar a fase 3, lateral direita.** Definir bola, barreira/adversários e uma solução reproduzível; criar diferença de desafio, além de espelhar posições. Reutilizar `PhaseDefinition`/`Match` e testar avanço 2→3 e reinício.
3. **Desenhar a fase 4, mais distante.** Verificar domínio normalizado, câmera, arco automático, colisões e pelo menos uma solução possível. Testar campanha completa e vitória somente depois da quarta.
4. **Calibrar dificuldade entre as quatro fases.** Ajustar percepção/reação/velocidade/antecipação do goleiro e geometria, mantendo possibilidade de gol e sem controles de potência.
5. **Integrar interface e personagens.** Menu e seleção de pelo menos três cobradores; combinar com o colega formato, escala, eixos, origem nos pés, materiais e animações. Integrar primeiro um modelo simples. Diferenças de personagens apenas visuais.
6. **Validar o jogo final nos dois PCs Windows.** Build limpo, fluxo completo, teclado/mouse, DPI/minimização, tempo, recursos relativos e cenas gráficas. Registrar plataforma e evidência.
7. **Concluir relatório SBC e entrega.** Nomes/matrículas, template oficial, PDF de 2–6 páginas, métodos realmente implementados, capturas e referências. Inspecionar todas as páginas e testar ZIP extraído em pasta limpa. Preservar datas do enunciado da seção 2 e preparar explicação individual da dupla.

Para executar dentro da raiz do projeto: `./build.ps1 -Test` e `./run.ps1`. Na pasta externa atual, o atalho é `./CG_Reinicio/run.ps1`. O colega deve configurar MSYS2 UCRT64/FreeGLUT no próprio Windows; GitHub compartilha arquivos, não instala bibliotecas.

### Confirmação do salvamento da pausa

O Git confirmou o push `959e06d..09bcd92` e a branch remota foi consultada após o envio. `main` local acompanha `origin/main`. Código não alterado nesta etapa; os 253 testes/verificações anteriores continuam sendo a última validação de execução. A confirmação documental é salva em um commit posterior ao checkpoint de código, sem desenvolvimento novo. O repositório permanece público; os materiais originais das aulas e os compilados não foram publicados.
