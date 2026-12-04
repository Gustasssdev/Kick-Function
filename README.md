# Kick Function — trabalho final de Computação Gráfica

Versão v0.4 em C++17, OpenGL e FreeGLUT, com fase frontal e lateral esquerda completas. Escolha uma função lateral, ajuste parâmetros e mira e acompanhe a bola percorrendo a curva com altura automática. Adversários estáticos e um goleiro com IA reativa dificultam a chegada ao gol.

Implementação iniciada do zero, sem código dos protótipos anteriores. Esta versão ainda não é o jogo final: há duas fases disponíveis e faltam as fases 3 e 4, seleção dos cobradores, modelos/animações finais, menu e relatório SBC.

## Começar no Windows

Se o PowerShell estiver em `CG_Falta_Matematica`, execute `./CG_Reinicio/run.ps1`.

Dentro desta pasta (`CG_Reinicio`):

```powershell
.\build.ps1 -Test
.\run.ps1
```

Requer MSYS2 UCRT64 com G++ e FreeGLUT, por padrão em `C:\msys64`. Os scripts aceitam `-MsysRoot` para outro caminho, configuram o PATH somente para o processo e compilam em `build/`. OpenGL/GLU são ligados no build. O computador do colega ainda precisa de verificação própria.

[Desenho e instruções da segunda fase](docs/FASE_02_BARREIRA.md). [Base de regras da primeira fase](docs/FASE_01.md). [Matemática da base](docs/MECANICA_V01.md). [IA do goleiro](docs/GOLEIRO_IA.md).

## Controles

| Ação | Controle |
|---|---|
| Escolher reta, quadrática ou seno | Botões ou teclas 1 / 2 / 3 fora dos campos |
| Editar parâmetro | Clique e digite; + / - para passos; ponto ou vírgula decimal |
| Sair da edição / alternar campo | Enter / Tab; curva atualiza sem Enter |
| Mira | Setas esquerda/direita fora dos campos ou botões |
| Cobrar | Botão ou Espaço fora dos campos |
| Próxima tentativa após erro | R ou botão; preserva tentativas restantes |
| Avançar depois do gol na primeira fase | R ou botão “Próxima fase” após retorno do goleiro |
| Reiniciar após vitória da campanha/derrota | R ou botão; retorna à primeira fase com três tentativas |
| Alternar vista 3D / cima XZ / lado YZ | V ou botão |
| Mostrar caixas, estado e alvo da IA | D fora dos campos |
| Fechar | Esc |

Funções laterais: reta, `a*u²` e `amplitude*sen(2*pi*frequência*u)`. Altura automática, sem potência. Entradas incompletas mantêm a última prévia válida com aviso e bloqueiam o chute. O goleiro reage somente após o disparo e a entrada da bola na região de percepção; move-se com atraso e velocidade limitados. Nova cobrança aguarda seu retorno ao centro. A prévia não antecipa a defesa.

Objetivo: **um gol em até três tentativas**. Uma tentativa é consumida somente no disparo válido. Gol na primeira libera a segunda; gol na segunda conclui a campanha disponível. Terceiro erro em qualquer fase causa derrota. R não cancela voo nem renova tentativas na preparação. Após erro, continuar antes de editar/chutar; após gol intermediário, avançar; após vitória da campanha/derrota, reiniciar. Os parâmetros iniciais são restaurados ao reiniciar a campanha.

Na lateral esquerda, uma barreira de quatro adversários bloqueia a rota direta. Exemplo verificado para contornar por fora: **Quadrática, a=8 e mira=-11,5°**. Use V para conferir na vista XZ. A origem lateral desloca a função inteira sem mudar seu formato; outras funções continuam permitidas.

## Verificação e documentação

`./build.ps1 -Test -Smoke` recompila, executa os testes do núcleo, abre a janela real, exercita cenários e fecha automaticamente. Verificação local: 65 verificações da mecânica + 66 da IA + 66 da partida + 56 do layout/campanha real (253 no total) passaram; cenas com conclusão por gol, derrota, bloqueio da quarta cobrança, reinício, defesa, recuperação, entrada inválida e redimensionamento passaram em Intel UHD Graphics / OpenGL 4.6.

- [Registro e capturas da barreira lateral v0.4](docs/evidencias/VERIFICACAO_FASE02_V04.md).
- [Registro histórico da primeira fase v0.3](docs/evidencias/VERIFICACAO_FASE01_V03.md).
- [Registro histórico da IA v0.2](docs/evidencias/VERIFICACAO_GOLEIRO_V02.md).
- [Registro histórico da mecânica v0.1](docs/evidencias/VERIFICACAO_MECANICA_V01.md).
- [Planejamento, decisões, requisitos e etapas](PLANEJAMENTO.md).
- [Orientações para agentes e continuidade](AGENTS.md).

GitHub da dupla: [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function), branch `main`. A pasta `CG_Reinicio` é a raiz Git local, vinculada a `origin`. Checkpoint v0.4 publicado em 04/12/2026 na `main` ([código 09bcd92](https://github.com/Gustasssdev/Kick-Function/commit/09bcd92)); repositório público, sem alteração de visibilidade. O histórico inicial foi preservado. O push usou a autenticação do Git do Windows; `main` acompanha `origin/main`.

**Desenvolvimento pausado por solicitação da dupla.** Etapas concluídas, pendências e roteiro de retomada estão nas seções 11, 14 e 15 do [planejamento](PLANEJAMENTO.md). Fases 3–4 e trabalho visual não devem começar durante a pausa.

Os originais das aulas (PDFs, vídeo, print e extrações) ficam no pacote local, fora do Git; o manifesto de origem/hashes é versionado. Fontes, scripts, documentação, desenhos e capturas fazem parte do checkpoint. Esses originais não são necessários para compilar ou jogar. `build/` e executáveis são saídas locais ignoradas.

## Conteúdo

| Arquivo ou pasta | Finalidade |
|---|---|
| `AGENTS.md` | Contexto durável para os novos chats do projeto |
| `PROMPT_INICIAL.md` | Mensagem pronta para iniciar o novo chat |
| `docs/REQUISITOS_PROFESSOR.md` | Requisitos, entrega e relatório, com fonte identificada |
| `docs/CONTEXTO_DO_JOGO.md` | Ideia, preferências do grupo, pontos a decidir e lições anteriores |
| `docs/ROTEIRO_DO_PLANEJAMENTO.md` | O que a primeira etapa deve esclarecer e produzir |
| `docs/MATERIAIS.md` | Índice dos seis PDFs, print do SIGAA e vídeo |
| `docs/materiais/` | Cópias dos oito materiais originais, com nomes simplificados |
| `docs/materiais/texto/` | Texto extraído dos PDFs para auxiliar a leitura |
| `docs/materiais/MANIFESTO.json` | Origem, tamanho e SHA-256 dos materiais |

Os PDFs e demais materiais foram copiados sem alterar seu conteúdo. O texto extraído não substitui figuras e exemplos visuais do PDF.


## Código e saídas

`src/` contém interface/renderização e núcleo matemático separados. `tests/` contém os testes do núcleo. `build.ps1` e `run.ps1` são os pontos de entrada; `build/` é saída gerada e está no `.gitignore`. As texturas do jogo são procedurais nesta versão; não há modelos externos necessários para executar.

A documentação SBC deve usar capturas da implementação e registrar o que efetivamente foi entregue. Os materiais originais em `docs/materiais/` foram preservados.
