# Verificação da mecânica v0.1

Data: 04/12/2026, contexto de Fortaleza. Execução local no Windows, pelo PowerShell, na pasta com espaços e acentos do projeto. Código escrito do zero; sem reaproveitamento dos protótipos.

## Compilação e núcleo

G++ UCRT64 `16.2.0-4`; FreeGLUT `3.8.0-1`. Compilação C++17 com `-O2 -Wall -Wextra -Wpedantic`, sem avisos na execução registrada.

Comando: `./build.ps1 -Test`.

Resultado: **65 verificações passaram**. Cobertura: ponto/vírgula, números incompletos e overflow; faixas; seno/quadrática, eixos e altura; colisão varrida e tangência; falso contato em quina de caixa; obstáculo dentro de um ciclo inteiro; prévia interrompida no contato; esfera inteira no gol; bloqueio/trave/fora; parâmetros congelados; voo a 30/60/144 atualizações por segundo; reinício e resultado único.

## Janela e cenários gráficos

Comando: `./build.ps1 -Smoke`. O modo abre a janela real, renderiza, executa callbacks roteirizados e fecha. Não exige interação manual.

```text
Build OK: build/kick-function.exe
GL_VENDOR=Intel
GL_RENDERER=Intel(R) UHD Graphics
GL_VERSION=4.6.0 - Build 26.20.100.6911
SMOKE_RESULT=GOL!
SMOKE_BLOCKED=Bola bloqueada por adversario
SMOKE_INPUT_AND_RESIZE=PASS
```

Verificado: três vistas; percurso inicial com seno produz gol; campo substituído por `-` mantém a prévia, avisa e bloqueia chute; completar `-2` atualiza sem Enter; troca para quadrática e reta; redimensionamento para 1050×650; cobrança reta bloqueada por adversário. Não foram relatados erros por `glGetError()` nos quadros capturados.

As capturas foram lidas do framebuffer OpenGL em PPM, convertidas sem alterar conteúdo para PNG e inspecionadas. Após a primeira inspeção, o enquadramento foi ajustado para mostrar o cobrador inteiro e a vista YZ passou a ser uma projeção lateral exata.

| Evidência | Arquivo |
|---|---|
| Cena 3D e prévia | [mecanica-v01-3d.png](mecanica-v01-3d.png) |
| Caminho de cima, XZ | [mecanica-v01-xz.png](mecanica-v01-xz.png) |
| Arco de lado, YZ | [mecanica-v01-yz.png](mecanica-v01-yz.png) |
| Entrada incompleta | [mecanica-v01-invalid.png](mecanica-v01-invalid.png) |
| Gol | [mecanica-v01-result.png](mecanica-v01-result.png) |
| Redimensionamento | [mecanica-v01-resize.png](mecanica-v01-resize.png) |
| Colisão com adversário | [mecanica-v01-blocked.png](mecanica-v01-blocked.png) |

## Limites da comprovação

Uma máquina Windows verificada; o PC de Gustavo permanece pendente. Os controles foram exercitados por chamadas aos mesmos callbacks da aplicação, sem ensaio manual de teclado/mouse físico ou de variações de DPI/minimização. Ainda não há goleiro/IA, campanha, seleção de personagens, carregador de modelos ou relatório SBC. Os requisitos gráficos aparecem nesta versão, mas precisam de auditoria e documentação na versão final. Não houve commit, push ou upload ao GitHub.
