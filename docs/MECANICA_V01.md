# Mecânica v0.1 — funções laterais e altura automática

> Histórico da mecânica inicial. Na v0.7, há cinco fases, altura A/B ajustável somente na terceira, pouso pela raiz, salto reativo e patrulhas nas duas finais. A prévia não prevê móveis/goleiro. Ver [guia atual](FASE_03_ALTURA_V07.md).

> Na v0.4, X(u) inclui `Mundo.xInicial` por fase: X=0 na frontal e X=-6 na lateral. O formato das funções, altura e domínio permanecem iguais. Ver [FASE_02_BARREIRA.md](FASE_02_BARREIRA.md).

> Atualização v0.3: há uma primeira fase com três tentativas, conclusão/derrota e R contextual; ver [FASE_01.md](FASE_01.md). As regras atuais da partida prevalecem sobre os controles de bancada ilimitada descritos nas versões anteriores.

> Base histórica da bancada. A evolução v0.2 incluiu goleiro com IA, retorno ao centro e diagnóstico; ver [GOLEIRO_IA.md](GOLEIRO_IA.md). Os controles de função/mira e o modelo matemático abaixo continuam válidos.

Implementação local iniciada do zero em 04/12/2026. Esta é uma bancada jogável para validar a mecânica, ainda sem campanha, goleiro/IA ou modelos finais.

## Executar no Windows

Na raiz `CG_Reinicio`, pelo PowerShell:

```powershell
.\build.ps1 -Test
.\run.ps1
```

O executável é `build/kick-function.exe`. Os scripts acrescentam o diretório UCRT64 ao PATH somente durante a execução e restauram o valor anterior. O padrão é MSYS2 em `C:\msys64`; outro local pode ser informado:

```powershell
.\build.ps1 -MsysRoot 'D:\msys64' -Test
.\run.ps1 -MsysRoot 'D:\msys64'
```

Dependências: G++ UCRT64, FreeGLUT, OpenGL e GLU. Não são necessários Python, Blender ou modelos externos para jogar. Python foi usado apenas para converter capturas de teste. Clonar o repositório não instala as bibliotecas. Esta máquina já tinha as dependências; instalação no PC de Gustavo ainda não foi verificada.

Teste gráfico automatizado que abre uma janela, executa cenários e fecha:

```powershell
.\build.ps1 -Test -Smoke
```

Se a política do PowerShell impedir scripts, a invocação pontual pode ser feita com `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 -Test` e, depois, o mesmo formato para `run.ps1`. Isso não modifica a política global. Todos os comandos devem ser executados na raiz do projeto ou usando o caminho completo do script.

## Como jogar

- Selecione **Reta**, **Quadrática** ou **Seno** pelos botões ou pelas teclas 1, 2 e 3, fora de um campo de edição.
- Clique no parâmetro para substituir seu valor e digite. Tab alterna campos; Enter apenas sai da edição, sem ser necessário para atualizar a curva. Ponto e vírgula decimais são aceitos.
- Os botões + e - mudam os parâmetros em 0,25. No seno, amplitude negativa inverte o lado inicial da oscilação.
- Use as setas esquerda/direita ou os botões de mira para ajustar a direção-base em passos de 0,5 grau.
- Clique em **Cobrar** ou pressione Espaço fora de um campo. Os parâmetros ficam congelados durante o voo.
- Após gol, bloqueio ou bola fora, pressione R ou **Nova tentativa**. Esta bancada não limita tentativas.
- V ou o botão de vista alterna perspectiva 3D, vista de cima XZ e vista de lado YZ. D mostra/esconde os volumes de colisão. Os atalhos de letras requerem sair do campo de edição com Enter ou clique fora.
- Esc fecha a aplicação. Não há menu nesta versão.

Campo vazio, sinal isolado, decimal ainda incompleto ou valor fora da faixa mantém a última prévia válida, muda sua cor e bloqueia a cobrança. Não existe controle de potência. O cobrador e os adversários são figuras provisórias feitas por primitivas, substituíveis pelos modelos de Gustavo.

## Eixos e trajetória

X é a direção lateral, Y é altura e Z é distância à linha do gol. As vistas representam:

| Plano | Vista | Leitura |
|---|---|---|
| XZ | De cima | Caminho lateral entre os adversários |
| YZ | De lado | Arco de altura ao longo do avanço |
| XY | De frente para o gol | Posição lateral e altura na abertura; não há câmera específica nesta versão |

Decisão do grupo: função lateral ajustável e arco vertical automático no primeiro incremento. Convenção técnica adotada nesta versão: **avanço uniforme em Z**. A velocidade total varia com a curva. Isso substitui a antiga normalização por distância horizontal percorrida; as antigas fórmulas de chegada diagonal não se aplicam.

```text
u = v_frente * tempo / D
Z(u) = D * (1-u)
X(u) = D * u * tan(mira) + L(u)
Y(u) = r + 4 * u * (1,2-u)
```

As funções laterais são relativas à direção-base da mira:

| Família | L(u) | Ajustes |
|---|---|---|
| Reta | 0 | Somente mira |
| Quadrática | a*u² | a entre -8 e 8 |
| Seno | amplitude*sen(2*pi*frequência*u) | Amplitude entre -5 e 5 m; frequência entre 0,25 e 2,5 |

Todos os percursos começam em X=0, Y=r, Z=D. O termo C=r é somente a ancoragem vertical, não um parâmetro lateral. Mira: -20 a +20 graus. Constantes iniciais de calibração em `Mundo`, no arquivo `src/mecanica.hpp`: D=24 m, r=0,14 m, avanço=8 m/s, abertura de 7,2×2,4 m. São valores de jogo, sem pretensão de reprodução física ou dimensões regulamentares.

O arco alcança Y=1,58 m em u=0,6; o centro chega ao plano do gol em u=1, com Y=0,94 m. O novo contato com o chão ocorre em u=1,2. A altura continua automaticamente ao trocar a função lateral.

## Prévia, colisões e resultado

`calcularPosicao()` é compartilhada pela prévia e pelo voo. A linha amarela mostra o percurso 3D; a linha discreta no gramado é sua projeção. A prévia para em adversário, estrutura do gol ou chão; ela pode atravessar a abertura do gol e continuar até o chão. No voo, marcar gol encerra a tentativa antes desse contato posterior.

Os adversários ficam estáticos e têm caixas de colisão; a bola usa esfera. As caixas do gol são também sua geometria visual. As figuras humanas cabem dentro de caixas envolventes, que podem ser vistas com D; uma caixa não reproduz cada espaço entre braços/pernas.

O percurso é subdividido por limite de curvatura; cada corda usa detecção contínua esfera–AABB, com distância aos cantos. A corda tem erro máximo limitado a 0,001 m e o raio é aumentado por essa tolerância na colisão, tornando a aproximação conservadora. Um ciclo de seno não pode ser reduzido a um segmento entre seus extremos e ignorar obstáculos intermediários. Contato com trave ou adversário encerra a cobrança; não há rebote.

Gol exige esfera inteira após o plano, dentro da abertura e sem contato anterior. Centro sozinho na linha não conta. A simulação avança com passo fixo de 1/120 s. A interface descarta tempo de quadros acima de 50 ms para evitar saltos após pausas; em travamentos longos, o jogo fica mais lento em relação ao relógio real.

## Organização e integração futura

- `src/mecanica.hpp/.cpp`: trajetória, parser, volumes, eventos e voo; sem OpenGL.
- `src/principal.cpp`: FreeGLUT, interface, câmera, figuras provisórias, luz e gramado procedural.
- `testes/testes_mecanica.cpp`: casos determinísticos independentes da janela.
- `build.ps1` / `run.ps1`: compilação e execução local.
- `docs/evidencias/`: capturas reais e registro de verificação.

Iluminação, Gouraud, gramado texturizado e Z-buffer já aparecem na bancada, mas sua comprovação final deve acompanhar o jogo completo. Continuam pendentes goleiro/IA, quatro fases, regras de tentativas/campanha, seleção de cobradores, modelos/animações finais e relatório SBC. Não confundir os adversários estáticos com atendimento do requisito de IA.

Para os personagens: combinar escala, eixos, origem nos pés, formato e materiais, e integrar primeiro um modelo simples. O carregador de modelos ainda não foi implementado. Nenhum arquivo desta etapa foi enviado ao GitHub.
