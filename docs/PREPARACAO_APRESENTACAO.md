# Preparação para a apresentação

Material de estudo para responder às perguntas do professor sobre o Kick Function. A primeira parte explica o projeto como um todo; a segunda detalha as partes que mais devem gerar perguntas (matemática, colisões, IA e requisitos de Computação Gráfica); a terceira traz perguntas prováveis com respostas curtas. Números e nomes de funções conferidos no código da branch `modelos-blender`.

---

## Parte 1 — Visão geral

### 1.1 O jogo em um minuto

Kick Function é um jogo 3D de cobrança de faltas em C++17 com OpenGL e FreeGLUT. O jogador não controla força: ele escolhe uma **função matemática** (reta, quadrática ou seno), ajusta os parâmetros dela e a mira, e a bola percorre exatamente essa curva até o gol. O desafio é escolher a função certa para contornar barreiras, patrulhas e um goleiro com inteligência artificial.

- Cinco fases: introdução ao seno, lateral esquerda, cobrança ao ângulo (altura ajustável e goleiro que salta), zigue-zague e percurso combinado (com patrulhas).
- Três tentativas por fase; um gol avança; o terceiro erro reinicia a campanha.
- Prévia amarela mostra a trajetória antes do chute (completa nas primeiras fases, cada vez mais curta nas últimas); rastro azul mostra o último chute.
- Modelos e animações feitos no Blender, com comemorações e derrotas; sons com a biblioteca miniaudio.

**Diferencial (requisito de criatividade):** a jogabilidade ensina funções. Em vez de "mirar e chutar", o jogador raciocina sobre o formato da curva: o seno alterna os lados, a quadrática desvia cada vez mais, a mira gira a reta base.

### 1.2 Divisão do trabalho

- **Lucas Assunção:** jogabilidade, matemática, colisões, IA, interface e integração.
- **Gustavo:** modelagem e animação no Blender (jogadores, goleiro, arquibancada), sons e integração dos modelos.

### 1.3 Arquitetura

O código separa **núcleo** (regras e matemática, sem OpenGL) de **apresentação** (desenho e entrada). Isso permite testar o núcleo sem abrir janela.

| Arquivo | Responsabilidade |
|---|---|
| `src/mecanica.hpp/.cpp` | Trajetória, prévia, colisões e a simulação da cobrança (`Cobranca`) |
| `src/goleiro.cpp` | Máquina de estados e salto do goleiro (`Goleiro`) e colisão com volume móvel |
| `src/partida.hpp/.cpp` | Catálogo das cinco fases, tentativas e estados da partida (`Partida`) |
| `src/encenacao.hpp/.cpp` | Lógica das animações (corrida do chute, comemoração, derrota, goleiro), sem OpenGL |
| `src/apresentacao.hpp/.cpp` | Geometria da interface (posição dos botões) e faixa de gol |
| `src/principal.cpp` | `main`, callbacks GLUT, relógio, câmeras e desenho da cena 3D |
| `src/painel.cpp`, `desenho_interface.*`, `tela_inicial.*` | HUD 2D e tela inicial |
| `src/obj_model.*`, `src/game_models.*` | Carregador OBJ/MTL e desenho dos modelos do Blender |
| `src/audio.*` | Som com miniaudio |
| `testes/` | Oito suítes de testes do núcleo e da apresentação |

**Regra de ouro:** a interface só consulta as regras. Quem conta gols e tentativas é `Partida`; quem decide colisões é `Cobranca`. O desenho nunca altera o resultado.

### 1.4 Laço principal

1. `main` cria a janela GLUT (buffer duplo e de profundidade), configura luz e material, gera a textura e registra os callbacks.
2. `glutTimerFunc(16, atualizarTempo)` chama a atualização a cada ~16 ms (~60 quadros/s).
3. `atualizarTempo` mede o tempo real (limitado a 50 ms, para uma pausa da janela não "teleportar" a bola) e chama `partida.avancar(passo)`.
4. Dentro da `Cobranca`, o tempo é acumulado e a simulação roda em **passos fixos de 1/120 s**, independentes da taxa de desenho.
5. `exibir` desenha a cena 3D (`desenharMundo`) e depois o HUD 2D, e troca os buffers (`glutSwapBuffers`).

### 1.5 Estados da partida

`Preparacao` → (chute) → `BolaEmVoo` → um destes:
- `TentativaEncerrada` (errou e ainda tem tentativas) → R → `Preparacao`
- `FaseConcluida` (gol) → R → próxima fase
- `Vitoria` (gol na quinta fase) → R → reinicia
- `Derrota` (terceiro erro) → R → reinicia na fase 1

Só em `Preparacao` é possível editar e chutar. Esperar ou editar não gasta tentativa; a tentativa é contada no lançamento válido.

---

## Parte 2 — Explicações específicas

### 2.1 A trajetória (a parte mais importante)

Eixos: **X** lateral, **Y** altura, **Z** avanço (a bola sai em Z = D e o gol fica em Z = 0).

A bola é descrita por um parâmetro **u** de progresso, de 0 (saída) a 1 (linha do gol):

```
u = vZ * t / D          vZ = 8 m/s fixo; D = 24 m na maioria das fases
X(u) = x0 + D * u * tan(mira) + L(u)
Y(u) = r + A*u² + B*u
Z(u) = D * (1 - u)
```

Implementado em `calcularPosicao` (`mecanica.cpp`).

- **Por que u em vez de t?** O avanço em Z é uniforme, então u mede "quanto do caminho foi feito" e é o mesmo para qualquer função. O voo até o gol dura D/vZ = 24/8 = 3 s em todas as cobranças. A velocidade total varia com a curva (uma curva com mais desvio lateral anda mais rápido), mas a velocidade em Z é fixa. Por isso **não há controle de potência**.
- **Mira:** `D * u * tan(mira)` gira a linha reta base. Com mira 0 a bola vai reto; com mira θ, ao chegar ao gol (u = 1) ela se deslocou D·tan θ para o lado.
- **Desvio lateral L(u)**, que é a função escolhida:
  - Reta: L = 0 (só a mira).
  - Quadrática: L = a·u² — começa reta e desvia cada vez mais (efeito "por fora" da barreira).
  - Seno: L = amplitude·sen(2π·f·u) — alterna esquerda e direita; f controla quantas ondas cabem no percurso.
- **Altura:**
  - Fases 1, 2, 4 e 5: arco automático Y = r + 4u(1,2 − u). Altura máxima ≈ 1,58 m em u = 0,6; chega ao gol (u = 1) a ≈ 0,94 m; tocaria o chão só em u = 1,2, depois do gol.
  - Fase 3: o jogador ajusta A ∈ [−12; −1] e B ∈ [1; 12]. A < 0 garante a parábola para baixo (concavidade). C = r = 0,14 m fixo, então a bola começa no chão (centro na altura do raio). A bola toca o chão em u = −B/A (raiz da parábola além de zero).
- **Validação de entrada:** `parametrosValidos` limita os valores (mira ±20°, amplitude do seno ±5, frequência 0,25–2,5, quadrática ±8). Campo incompleto ("−" ou "2.") não altera a prévia e bloqueia o chute.

**Uma única função para tudo:** a prévia, o voo, o rastro e as colisões chamam a mesma `calcularPosicao`. Não existe uma "física" separada que possa divergir da prévia.

### 2.2 Detecção de colisões (requisito R05)

Volumes:
- **Bola:** esfera de raio r = 0,14 m.
- **Adversários, goleiro e traves:** caixas alinhadas aos eixos (AABB, `CaixaAlinhada`). Adversário: 0,96 × 1,88 × 0,56 m. Goleiro: 1,10 × 1,90 × 0,56 m. Traves com 0,16 m de espessura.

**Problema a resolver:** se testássemos só as posições a cada passo, uma bola rápida poderia atravessar um objeto fino entre dois testes (*tunneling*), e a curva entre duas amostras poderia "cortar caminho".

**Solução em três partes:**

1. **Passo seguro pela curvatura** (`passoSeguroProgresso`). A curva é aproximada por segmentos retos (cordas). O erro máximo entre o arco e a corda é `max|P''| · Δu² / 8`. O passo Δu é escolhido para esse erro ficar abaixo de 1 mm (`toleranciaColisao = 0,001`): `Δu = min(0,01; √(8·tol / max|P''|))`. Quanto mais curva a função (seno de frequência alta), menor o passo.
2. **Esfera contra caixa no segmento inteiro** (`contatoEsferaCaixa`). Em vez de testar pontos, calcula o **primeiro instante** em que a esfera encosta na caixa ao longo do segmento:
   - divide o segmento nos instantes em que ele cruza os planos das faces da caixa;
   - em cada trecho, a distância ao quadrado até a caixa é um polinômio de 2º grau em t;
   - resolve `distância² = r²` pela fórmula de Bhaskara e pega a menor raiz.
   O raio usado é `r + tolerância`, conservador: na dúvida, conta como contato.
3. **Primeiro evento cronológico** (`primeiroEvento`). Todos os contatos possíveis (adversário, trave, chão, linha do gol) são calculados e vence o de **menor u**. Em empate numérico, contato vence gol (é consultado primeiro). Gol só conta quando a bola **inteira** passou do plano do gol: em u = 1 + r/D, com |x| + r < largura/2, y − r > 0 e y + r < altura.

**Objetos que se movem (goleiro e patrulhas):** usa-se o **referencial relativo**. Em vez de mover a caixa, subtrai-se da bola o deslocamento do objeto naquele intervalo; a caixa fica parada e o mesmo teste esfera-caixa serve. Para as patrulhas (movimento senoidal), o passo seguro soma a curvatura da bola **e** a da patrulha, para não perder um contato mesmo se a patrulha fizer um ciclo inteiro entre duas amostras.

### 2.3 Inteligência artificial do goleiro (requisito R06)

Algoritmo: **máquina de estados finitos** (`Goleiro::avancar`, `goleiro.cpp`).

| Estado | O que faz | Sai quando |
|---|---|---|
| Pronto | Parado no centro | Começa uma cobrança |
| Observando | Espera a bola se aproximar | A bola entra na região de percepção (8 m) |
| Reagindo | Tempo de reação humano | Passam 0,28 s |
| Defendendo | Move-se até o ponto estimado | A cobrança termina |
| Recuperando | Volta ao centro a 1,7 m/s, pausa 0,25 s | Chega ao centro e pousa → Pronto |

**Como ele decide para onde ir:** a cada passo recebe apenas a **posição e a velocidade observadas** da bola (`ObservacaoBola`). Estima o alvo por extrapolação linear curta: `alvo = x_bola + vx_bola · 0,14 s`, limitado à largura do gol. Move-se até lá com velocidade máxima limitada por fase: 2,6 / 2,6 / 2,8 / 3,4 / 4,2 m/s.

**Ponto importante (pergunta provável): o goleiro não trapaceia.** A classe `Goleiro` não recebe os parâmetros da função nem pode calcular posições futuras. Ele reage como um goleiro real: vê onde a bola está e para onde está indo agora. Por isso uma curva em seno ou quadrática pode enganá-lo (a bola muda de direção depois que ele já se comprometeu). Já o **teste de colisão** com o goleiro (`primeiroEventoGoleiro`) conhece a trajetória — mas isso é a simulação física decidindo se houve contato, não a IA decidindo o movimento.

**Salto (só na fase 3):** se a bola observada estiver a até 3,2 m e a altura prevista (`y + vy · 0,14`) passar da altura do goleiro (1,9 m), ele salta uma vez por chute. A elevação segue uma parábola `4 · h · s(1 − s)` com h = 0,65 m em 0,85 s. A caixa de colisão sobe junto com o corpo.

**Patrulhas (fases 4 e 5):** não são IA, são movimento determinístico periódico: `x = centro + amplitude · sen(2πt/4 + fase)`. O relógio não para enquanto o jogador edita: escolher o momento do chute faz parte do desafio. A prévia não mostra as patrulhas nem o goleiro, para não entregar a resposta.

### 2.4 Iluminação (requisito R07)

Modelo de iluminação do pipeline fixo do OpenGL (Phong por vértice), configurado em `main`:

- **Uma luz direcional** (`GL_LIGHT0`, posição com w = 0 → luz no infinito, como o sol): direção (−8, 18, 16). A posição é reenviada depois do `gluLookAt` a cada quadro, para a luz ficar fixa no mundo e não andar com a câmera.
- Componentes: ambiente 0,28–0,32 (cena não fica preta no lado sem luz), difusa 0,85 (cor principal dependente do ângulo com a normal), especular 0,25 (brilho).
- **Material:** especular 0,25 e brilho (`GL_SHININESS`) 24. `GL_COLOR_MATERIAL` faz a cor de `glColor` virar a componente ambiente e difusa do material — assim cada modelo usa a cor do `.mtl` (ou a cor por papel: cobrador verde, adversário vermelho, patrulha laranja) e continua iluminado.
- Linhas da prévia, marcadores e HUD são desenhados com a iluminação desligada, porque são informação, não objetos do mundo.

### 2.5 Sombreamento (requisito R08)

Sombreamento aqui é *shading*: como a cor varia sobre a superfície.

- `glShadeModel(GL_SMOOTH)` → **sombreamento de Gouraud**: a iluminação é calculada nos vértices e interpolada pelo triângulo.
- As **normais** vêm do arquivo OBJ (`vn`) ou, se não houver, são calculadas pela face (produto vetorial). O gramado recebe normal (0, 1, 0); esferas e cubos do GLUT trazem as suas.
- `GL_NORMALIZE` está ligado porque usamos `glScaled` (inclusive com −1 para espelhar o goleiro): a escala distorce o tamanho das normais, e o OpenGL as renormaliza antes do cálculo de luz.
- Não há sombras projetadas (silhuetas no chão). Se perguntarem: "sombreamento" foi atendido pelo shading de Gouraud com normais; sombras projetadas seriam um trabalho futuro (matriz de projeção planar ou shadow map).

### 2.6 Texturas (requisito R09)

`prepararTextura` gera a textura do gramado **proceduralmente**, sem arquivo de imagem:
- Imagem 64 × 64 RGB criada em memória com um gerador congruente linear (`semente = semente · 1664525 + 1013904223`) para ruído, e faixas alternadas a cada 16 pixels (listras do gramado).
- Enviada com `glTexImage2D`; filtros `GL_LINEAR`; repetição `GL_REPEAT` para cobrir o campo inteiro com coordenadas maiores que 1.
- `GL_MODULATE` multiplica a textura pela cor iluminada, então o gramado também recebe luz e sombreamento.

### 2.7 Visibilidade (requisito R10)

- **Z-buffer:** a janela pede `GLUT_DEPTH`, `glEnable(GL_DEPTH_TEST)` e `glClear(GL_DEPTH_BUFFER_BIT)` a cada quadro. Cada pixel guarda a profundidade do objeto mais próximo; superfícies ocultas são descartadas automaticamente, na ordem em que forem desenhadas.
- **Transparência:** a prévia é semitransparente (`GL_BLEND`). Ela é desenhada com `glDepthMask(GL_FALSE)` (testa a profundidade mas não escreve), para não esconder objetos desenhados depois.
- **Planos de corte:** `gluPerspective` com near/far (0,05–0,1 a 120 m) define o volume de visão.
- **Visibilidade de desenho:** arquibancadas são omitidas nas vistas de cima e de lado (cobririam o campo). Na câmera automática da comemoração, adversários entre a câmera e o jogador não são desenhados. Ambos só afetam o desenho, não as colisões.
- Não usamos *back-face culling* (`GL_CULL_FACE`); a visibilidade é resolvida pelo Z-buffer.

### 2.8 Câmeras e projeções

Tecla V alterna quatro vistas; a quinta é automática.

| Vista | Projeção | Câmera |
|---|---|---|
| Cobrador (inicial) | `gluPerspective(55°)` | Atrás do cobrador; acompanha a corrida e depois segue a bola com suavização |
| 3D | `gluPerspective(47°)` | Alta e fixa, vendo o campo inteiro |
| De cima | `glOrtho` | Olhando para baixo (plano XZ) — mostra o desvio lateral |
| De lado | `glOrtho` | Olhando de lado (plano YZ) — mostra a altura |
| Automática | `gluPerspective(55°)` | Comemoração e derrota |

- `gluLookAt(olho, alvo, cima)` posiciona cada câmera.
- **Suavização da câmera de perseguição:** a cada passo, `posição += (desejada − posição) · min(1; 4 · passo)`. É um filtro exponencial: a câmera persegue o alvo sem trancos.
- **HUD 2D:** depois da cena 3D, troca-se para `glOrtho` em coordenadas de tela, sem luz e sem profundidade (`prepararDesenho2D`).
- **Círculo de mira:** `gluProject` converte a posição 3D da bola em coordenadas de tela, para desenhar o anel 2D exatamente em volta dela.

### 2.9 Modelos 3D e animações

- **Carregador próprio** (`obj_model.cpp`): lê do OBJ os vértices (`v`), normais (`vn`), faces (`f`) e materiais (`usemtl`), e do MTL a cor difusa (`Kd`). Faces com mais de três vértices são trianguladas em leque. Cada arquivo vira uma **display list** (`glNewList`/`glCallList`): os comandos são compilados uma vez e reexecutados rápido a cada quadro.
- **Animação por sequência de quadros:** cada animação é uma sequência de OBJs (`chute0001.obj`, `chute0002.obj`…), exportados do Blender a 24 quadros/s. Tocar a animação é escolher qual display list chamar conforme o tempo: `quadro = tempo · 24`. Em laço (parado, corrida), o último quadro é pulado porque repete o primeiro.
- São 15 animações (cerca de 760 quadros); carregam em ~0,4 s, com "Carregando..." na tela inicial.
- **Um modelo, várias cores:** o mesmo jogador é usado como cobrador, adversário e patrulha trocando o `Kd` dos materiais camisa/meião/shorts na carga.
- **`trajeto.txt`:** para cada quadro, a posição do quadril. Serve para a câmera seguir o jogador quando a animação o desloca (corrida, comemorações).
- **Espelhamento:** o passo lateral do goleiro foi animado só para a direita; para a esquerda usa-se `glScaled(−1, 1, 1)`.
- **Se os modelos não carregarem**, o jogo desenha bonecos com primitivas (`glutSolidCube`, `glutSolidSphere`).
- Os modelos e animações foram gerados por scripts Python no Blender 3.6 (`tools/blender/`), exportados como OBJ/MTL estáticos.

### 2.10 Sincronia do chute com a animação

A bola não sai ao apertar Espaço: o cobrador corre e a bola sai quando o pé toca nela, no **quadro 31** da animação, ou seja, (31 − 1)/24 = **1,25 s** depois. Para a saída ser exata, o passo de tempo em que o contato acontece é **dividido em dois**: avança-se até o contato, lança-se a bola, e avança-se o resto. Durante a corrida, editar e chutar de novo ficam bloqueados. A contagem de tentativas acontece no lançamento, não no Espaço.

### 2.11 Comemoração, derrota e goleiro animado

Toda essa parte (`encenacao.cpp`) só **lê** o estado da partida; não muda regras nem IA.
- **Gol:** sorteia a comemoração (Pelé 40%; mortal, siu, joelhos e braços 15% cada). O jogador corre na diagonal até a lateral mais próxima, com uma câmera automática a 4 m que segue o quadril. A faixa GOOOOOOOL!!! dura o mesmo tempo da comemoração (~2,3 a 2,5 s) e bloqueia o avanço.
- **Erro:** agachado ou cabisbaixo (50% cada); no terceiro erro, deitado. Câmera fixa de frente a 3,5 m.
- **Goleiro:** salto se estiver no ar; passo lateral se a velocidade passar de 0,3 m/s (espelhado para a esquerda); senão, parado.
- Sorteio com `std::mt19937` (Mersenne Twister) e distribuição uniforme em [0; 1).

### 2.12 Interface

- Tela inicial (JOGAR, COMO JOGAR, SAIR) e tela de cobrança em tela cheia, com barra de chips no topo. Cada chip abre um painel com valor digitável, botões −/+, deslizante e dica.
- A mesma geometria (`DisposicaoInterface`) é usada para desenhar e para testar cliques, em coordenadas lógicas de 1280 × 720 escaladas para a janela. Assim o clique sempre bate com o botão, em qualquer tamanho.
- Texto: atlas de fonte gerado em memória a partir da fonte do FreeGLUT; título com letras vetoriais (`glutStrokeCharacter`).

### 2.13 Áudio (biblioteca complementar)

- **miniaudio**: biblioteca em um único cabeçalho (`third_party/miniaudio.h`), domínio público. Decodifica MP3 sem dependências.
- Hino da Champions na tela inicial (com fade ao entrar), torcida de fundo, som do chute no contato, vinheta da Fox no gol e vaia no erro. M liga/desliga.
- Falha de áudio nunca derruba o jogo: só um aviso no terminal.

### 2.14 Testes

- **Oito suítes, 734 checagens** (`./build.sh --test`): matemática, colisões, IA do goleiro, regras da partida, fases, altura/salto, prévia/rastro e apresentação. Possível porque o núcleo não depende de OpenGL.
- **Teste gráfico** (`--smoke-test`, 22 etapas): abre a janela, simula teclas e cliques, joga a campanha inteira (cinco gols, erros, derrota e reinício) e salva capturas de tela.

---

## Parte 3 — Perguntas prováveis e respostas curtas

**Por que a bola não segue a física real (gravidade, efeito Magnus)?**
Escolha de design: o objetivo é que o jogador raciocine sobre funções. A bola segue literalmente a função escolhida, e a prévia mostra exatamente o que vai acontecer. A altura usa uma parábola, que é o formato de um lançamento real sem resistência do ar.

**O goleiro sabe para onde a bola vai?**
Não. Ele só recebe a posição e a velocidade atuais da bola, depois que ela entra na região de 8 m, e ainda espera 0,28 s de reação. Estima o alvo extrapolando 0,14 s à frente. Curvas que mudam de direção o enganam.

**Que algoritmo de IA vocês usaram?**
Máquina de estados finitos (pronto, observando, reagindo, defendendo, recuperando) com perseguição de alvo estimado por extrapolação linear e velocidade limitada. O salto é uma regra de decisão dentro do estado "defendendo".

**Como vocês evitam que a bola atravesse um objeto entre dois quadros?**
Três medidas: simulação em passo fixo de 1/120 s; subdivisão da curva com passo calculado pela curvatura (erro máximo de 1 mm); e teste contínuo esfera-caixa no segmento inteiro, que acha o instante exato do primeiro contato resolvendo uma equação de 2º grau.

**Por que esfera contra caixa e não caixa contra caixa?**
A bola é redonda: uma caixa em volta dela daria contatos falsos nos cantos. Os jogadores são aproximados por caixas porque são aproximadamente retangulares e o teste é barato.

**E se dois objetos forem atingidos no mesmo passo?**
Calculamos todos os contatos do intervalo e vale o de menor u (o primeiro no tempo).

**Como funciona a colisão com o goleiro, que se move?**
Referencial relativo: subtraímos da posição da bola o deslocamento do goleiro naquele intervalo (interpolado linearmente, inclusive a altura do salto). Com o goleiro "parado" no referencial, usamos o mesmo teste esfera-caixa.

**Por que passo fixo de 1/120 s?**
Para o resultado não depender da velocidade do computador. O desenho roda a ~60 quadros/s, mas a simulação acumula o tempo e executa quantos passos de 1/120 s couberem. Dois computadores diferentes dão o mesmo resultado para o mesmo chute.

**O que acontece se o jogo travar por um momento?**
O tempo de cada atualização é limitado a 50 ms, então a bola não salta para frente depois de uma pausa da janela.

**Por que a velocidade em Z é fixa?**
Para não haver potência e para o tempo de voo ser previsível (3 s). Isso também simplifica a IA e as patrulhas: o momento em que a bola passa por cada linha é conhecido, o que permite projetar as fases com patrulhas.

**Por que display lists e não VBOs?**
Usamos o pipeline fixo (OpenGL legado), que é o conteúdo da disciplina e combina com FreeGLUT. Display lists compilam a geometria uma vez e são rápidas o bastante para os ~800 quadros de animação.

**As animações usam esqueleto no jogo?**
Não. O esqueleto existe no Blender; no jogo cada quadro é uma malha já deformada, exportada como OBJ. É mais simples de carregar e desenhar, ao custo de mais memória.

**Onde está a iluminação no código?**
Em `main` (`principal.cpp`): `GL_LIGHT0` com ambiente, difusa e especular; material com especular e brilho; `GL_COLOR_MATERIAL`. A posição da luz é reenviada em `desenharMundo` depois do `gluLookAt`.

**Qual a diferença entre iluminação e sombreamento no projeto?**
Iluminação é o cálculo da cor pela luz e pela normal em cada vértice (modelo de Phong do OpenGL). Sombreamento é como essa cor se espalha pelo triângulo: usamos Gouraud (`GL_SMOOTH`), que interpola as cores dos vértices.

**Por que `GL_NORMALIZE`?**
Porque usamos `glScaled` (inclusive −1 para espelhar o goleiro). A escala altera o comprimento das normais e a luz ficaria errada sem renormalizar.

**A textura vem de uma imagem?**
Não, é procedural: gerada em código (ruído com gerador congruente linear e listras), enviada com `glTexImage2D` e repetida com `GL_REPEAT`.

**Como a prévia não entrega a resposta nas fases difíceis?**
`PoliticaPrevia` limita o trecho desenhado: completa nas fases 1–2; some entre u = 0,28 e 0,72 na terceira; entre 0,10 e 0,46 na quarta; entre 0,06 e 0,30 na quinta. A prévia também não mostra goleiro nem patrulhas, e não diz se seria gol (`primeiroEvento` com `contabilizarGols = false`).

**Por que o gol só conta com a bola inteira dentro?**
Regra do futebol: a bola precisa cruzar totalmente a linha. Testamos em u = 1 + r/D, quando o centro já passou o raio além do plano, e exigimos folga do raio em relação às traves, ao travessão e ao chão.

**Como a altura da terceira fase funciona?**
Y = r + A·u² + B·u. A negativo dá a parábola para baixo; B positivo faz a bola subir no início. O pico fica em u = −B/(2A) e o pouso em u = −B/A. O desafio é passar por cima da barreira e descer antes do travessão.

**Como a interface sabe em que botão o jogador clicou?**
Desenho e clique usam a mesma estrutura de geometria (`DisposicaoInterface`), em coordenadas lógicas. O clique é convertido para essas coordenadas e testado com `contem(x, y)`.

**Que bibliotecas complementares vocês usaram?**
FreeGLUT (janela e entrada), GLU (`gluPerspective`, `gluLookAt`, `gluProject`), miniaudio (som) e o Blender como ferramenta de modelagem. O carregador OBJ é próprio.

**O que vocês fariam se tivessem mais tempo?**
Sombras projetadas no chão, mergulho do goleiro (a animação existe), desvio dos adversários na comemoração, teste no Windows de outros computadores e mais fases.

---

## Limitações conhecidas (ser honesto se perguntarem)

- Sem sombras projetadas e sem back-face culling.
- O goleiro não mergulha (a animação `defesa` existe, mas não é usada).
- Nas fases 4 e 5, o jogador comemorando atravessa os adversários fixos.
- Teste completo no Windows e em outros computadores ainda pendente; os sons não estão no GitHub público (vão no pacote de entrega).

## Roteiro sugerido de demonstração (3–5 minutos)

1. Tela inicial com o hino; abrir COMO JOGAR.
2. Fase 1: mostrar a prévia, mudar amplitude e frequência do seno e ver a curva mudar na hora; chutar e marcar (comemoração, vinheta).
3. Tecla V: mostrar as vistas de cima (desvio) e de lado (altura).
4. Tecla D: mostrar os volumes de colisão e o estado da IA do goleiro.
5. Fase 2 ou 3: errar de propósito (vaia, animação de derrota), mostrar o rastro azul e a ficha da última tentativa.
6. Se houver tempo, fase 4: esperar o ciclo das patrulhas e chutar no momento certo.
