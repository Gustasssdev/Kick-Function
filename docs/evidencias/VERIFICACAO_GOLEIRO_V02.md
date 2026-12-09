# Verificação do goleiro com IA — v0.2

Data: 04/12/2026, contexto de Fortaleza. Execução local no Windows/PowerShell, no caminho original com espaços e acentos. G++ UCRT64 `16.2.0-4`, FreeGLUT `3.8.0-1`.

## Testes automatizados do núcleo

Comando final: `./build.ps1 -Test -Smoke`. Compilação C++17 com `-O2 -Wall -Wextra -Wpedantic`, sem avisos no registro abaixo.

```text
Build OK: build/kick-function.exe
PASS: 65 verificacoes de matematica, entrada, colisoes e fluxo.
SAVE_SAMPLE amplitude=2.8 frequency=1.5
PASS: 66 verificacoes de IA, colisao movel e equilibrio.
```

Total: **131 verificações passaram**, incluindo a regressão da bancada anterior. As verificações de IA cobrem:

- Sem movimento antes do disparo ou fora da região de percepção.
- Tempo de reação, transição para defesa, velocidade e limites do gol considerando largura do corpo.
- Alvo calculado pela posição/velocidade observadas e correção após mudança de direção.
- Retorno ao centro sem teletransporte e nova cobrança bloqueada durante recuperação.
- Edição/reinício da bola não descarta tempo de recuperação.
- Colisão relativa com goleiro em movimento entre dois extremos; ausência de defesa sem contato.
- Defesa central, gol fora do alcance, prioridade de adversário anterior e diagnóstico com IA desativada.
- Prévia independente da defesa futura.
- Posição aos 2,5 s e resultado de voo equivalentes a 30, 60 e 144 atualizações por segundo.
- Exemplos de gol e defesa com os adversários nas posições normais da cena.

## Janela e integração gráfica

Saída da mesma execução:

```text
GL_VENDOR=Intel
GL_RENDERER=Intel(R) UHD Graphics
GL_VERSION=4.6.0 - Build 26.20.100.6911
SMOKE_RESULT=GOL!
SMOKE_BLOCKED=Bola bloqueada por adversario
SMOKE_SAVE=Defesa do goleiro!
SMOKE_KEEPER_RECOVERY=PASS
SMOKE_INPUT_AND_RESIZE=PASS
```

A janela real foi aberta e fechada pelo modo de teste. Foram exercitados os mesmos callbacks da interface: campos incompletos, atualização sem Enter, escolha de funções, mira padrão, nova tentativa e redimensionamento para 1050×650. O fluxo aguarda a recuperação antes de lançar novamente. Nenhum erro foi relatado por `glGetError()` nos quadros verificados.

Casos de jogo: seno com amplitude 2,8, frequência 0,75 e mira 0 produz gol; frequência 1,5 com mesma amplitude/mira produz defesa. A reta é bloqueada por adversário antes de chegar ao goleiro. A configuração inicial permite resultados diferentes sem alterar colisões ou sortear defesa.

Capturas do framebuffer OpenGL convertidas de PPM para PNG sem alteração do conteúdo:

| Evidência | Arquivo |
|---|---|
| Gol apesar da tentativa de defesa | [goleiro-v02-gol.png](goleiro-v02-gol.png) |
| Estado defendendo, alvo, velocidade e volumes | [goleiro-v02-acompanhando.png](goleiro-v02-acompanhando.png) |
| Defesa por contato antes da linha | [goleiro-v02-defesa.png](goleiro-v02-defesa.png) |
| Retorno ao centro e estado pronto | [goleiro-v02-recuperado.png](goleiro-v02-recuperado.png) |

## Alcance da comprovação

E5/R06 têm implementação e verificação local; R05 agora inclui colisão com goleiro móvel. Uma máquina Windows foi verificada. Ainda faltam avaliação manual da diversão, ensaio com teclado/mouse físico, DPI/minimização e execução no computador de Gustavo. Campanha/fases, modelos e animações finais e relatório SBC continuam pendentes.

A defesa usa uma caixa envolvente única acompanhando a figura provisória; não há saltos, mergulhos ou colisão anatômica detalhada. A prévia não inclui movimentos futuros do goleiro. Nenhum arquivo foi enviado ao GitHub nesta etapa.
