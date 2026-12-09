# Verificação da primeira fase — v0.3

Data: 04/12/2026, contexto de Fortaleza. Máquina Windows local, PowerShell, pasta original com espaços e acentos. G++ UCRT64 `16.2.0-4`; FreeGLUT `3.8.0-1`.

## Núcleo e regressões

Comando: `./build.ps1 -Test -Smoke`. Compilação com C++17, `-O2 -Wall -Wextra -Wpedantic`, sem avisos no registro.

```text
Build OK: build/kick-function.exe
PASS: 65 verificacoes de matematica, entrada, colisoes e fluxo.
SAVE_SAMPLE amplitude=2.8 frequency=1.5
PASS: 66 verificacoes de IA, colisao movel e equilibrio.
PASS: 66 verificacoes de fase, tentativas, vitoria e derrota.
```

Total: **197 verificações passaram**. A nova suíte cobre início com três tentativas; entrada inválida; disparo duplicado; tentativa de cancelar o voo; resultado único; três erros/derrota; proibição da quarta tentativa; gol na primeira e na última chance; defesa e bola fora; preservação da recuperação do goleiro; reinício após vitória/derrota; regras em 30/60/144 atualizações por segundo; rejeição de catálogo inválido.

A arquitetura de progressão também foi exercitada com duas fases fictícias somente nos testes: um gol avança, a fase seguinte recebe três tentativas e a derrota posterior reinicia pela primeira. O catálogo entregue ao jogador continua com uma única fase frontal.

## Janela real e controles

Teste gráfico com `./build.ps1 -Test -Smoke`; após explicitar o objetivo na interface e acrescentar a verificação por clique, o teste gráfico foi repetido com `./build.ps1 -Smoke`.

```text
GL_VENDOR=Intel
GL_RENDERER=Intel(R) UHD Graphics
GL_VERSION=4.6.0 - Build 26.20.100.6911
SMOKE_PHASE_WIN=PASS
SMOKE_PHASE_DEFEAT=PASS
SMOKE_NO_FOURTH_SHOT=PASS
SMOKE_CAMPAIGN_RESTART=PASS
SMOKE_INPUT_AND_RESIZE=PASS
```

O fluxo roteirizado chama os mesmos callbacks de teclado/mouse da aplicação e percorre:

1. Preparação com 3/3 e objetivo; três vistas; R sem renovação de tentativas.
2. Gol na primeira tentativa, tela de conclusão e bloqueio de cobrança/edição após o resultado.
3. Retorno do goleiro e reinício pelo botão central.
4. Campo `-` incompleto sem consumir tentativa; completar `-2` atualiza a curva sem Enter.
5. Troca de funções, redimensionamento para 1050×650 e primeira cobrança bloqueada por adversário.
6. Clique em “Próxima tentativa”, cobrança de seno com frequência 1,5 defendida pelo goleiro e última tentativa bloqueada por adversário.
7. Tela de derrota com 0/3, proibição da quarta cobrança e reinício por R, restaurando contador, parâmetros e preparação.

Nenhum erro foi relatado por `glGetError()` nos quadros verificados. As capturas de framebuffer foram convertidas de PPM para PNG sem alteração do conteúdo e inspecionadas.

| Evidência | Arquivo |
|---|---|
| Preparação, objetivo e contador | [fase01-v03-inicio.png](fase01-v03-inicio.png) |
| Entrada incompleta mantém 3/3 | [fase01-v03-entrada-invalida.png](fase01-v03-entrada-invalida.png) |
| Conclusão por gol | [fase01-v03-vitoria.png](fase01-v03-vitoria.png) |
| Derrota ao esgotar tentativas | [fase01-v03-derrota.png](fase01-v03-derrota.png) |
| Reinício restaura a preparação | [fase01-v03-reinicio.png](fase01-v03-reinicio.png) |

## Limites

Uma fase disponível, quatro planejadas. Dificuldade e geometria mantidas da v0.2. Uma máquina Windows verificada; avaliação manual da diversão, teclado/mouse físico, DPI/minimização e PC de Gustavo permanecem pendentes. Personagens/design são provisórios. Menu, seleção de cobradores e relatório final ainda não foram implementados. Nenhum arquivo enviado ao GitHub.
