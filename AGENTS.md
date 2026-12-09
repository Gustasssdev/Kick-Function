# Diretrizes do projeto — Kick Function

## Objetivo e equipe

Trabalho final de Computação Gráfica da UFPI, professor Laurindo de Sousa Britto Neto. Jogo 3D de cobrança de faltas em C++17/OpenGL/FreeGLUT, com trajetórias parametrizadas por funções matemáticas.

Lucas Assunção é responsável pela jogabilidade e integração; Gustavo, pela modelagem no Blender. Nomes completos e matrículas para o relatório ainda precisam ser preenchidos. Prazo de entrega prorrogado: **09/12/2026 às 14h**, Fortaleza. Relatório SBC de 2–6 páginas e pacote final pendentes.

## Leitura e fontes

1. `docs/REQUISITOS_PROFESSOR.md` e o PDF original da aula 21.
2. `docs/CONTEXTO_DO_JOGO.md` e `PLANEJAMENTO.md`.
3. `docs/ROTEIRO_DO_PLANEJAMENTO.md` e `docs/MATERIAIS.md`.
4. Slides, print do SIGAA e vídeo quando necessários à conferência técnica.

Separar exigências do professor de escolhas de design. Preservar os materiais originais em `docs/materiais/`, as fontes utilizadas e a rastreabilidade dos requisitos. Os arquivos das aulas permanecem locais; seu manifesto é versionado. Não incorporar código dos protótipos anteriores.

## Estrutura e convenções

O código em português está na `main`. A refatoração `eed0aa6`, baseada na v0.9 `8fa4e8f`, foi integrada por avanço direto; `refatoracao/codigo-portugues` permanece como referência. Manter identificadores próprios em português, sem acentos, e comentários técnicos claros. Preservar nomes das APIs C++/OpenGL/FreeGLUT, `main`, notação matemática e contratos de diagnóstico `--smoke-test`/`SMOKE_*`.

- `src/principal.cpp`: inicialização, callbacks, relógio e desenho da cena.
- `src/mecanica.hpp/.cpp`: trajetória, prévia, colisões e simulação de `Cobranca`.
- `src/goleiro.cpp`: máquina de estados de `Goleiro` e colisão móvel.
- `src/partida.hpp/.cpp`: catálogo de fases, `Partida`, tentativas e `RegistroCobranca`.
- `src/apresentacao.hpp/.cpp`: geometria da interface e `FaixaGol`.
- `src/desenho_interface.hpp/.cpp`, `src/painel.cpp` e `src/tela_inicial.hpp/.cpp`: primitivas 2D, texto, tela de cobrança e tela inicial, no namespace `falta::tela`.
- `src/obj_model.*` e `src/game_models.*`: carregador OBJ/MTL (com `trajeto.txt`) e modelos do Blender, com primitivas como reserva.
- `src/audio.hpp/.cpp`: som com miniaudio (`third_party/miniaudio.h`, implementação só em `audio.cpp`); hino na tela inicial, vinheta no gol, M para mudo; falhas só avisam; desligado no `--smoke-test`. Ver `docs/AUDIO_V13.md`.
- `src/encenacao.hpp/.cpp`: animações v1.2 sem OpenGL (`falta::cena`): corrida do chute, comemoração/derrota, goleiro animado, câmeras. Só leem o estado; não decidem regras nem IA.
- `testes/testes_*.cpp`: oito suítes do núcleo e da apresentação.

O núcleo não depende de OpenGL. A interface consulta regras; não conta gols ou tentativas. Não criar aliases dos antigos tipos ingleses para contornar referências desatualizadas. Mapa de símbolos e verificação em `docs/REFATORACAO_PORTUGUES.md` e `docs/evidencias/VERIFICACAO_TRADUCAO.md`.

## Regras e matemática atuais

Cinco fases: introdução ao seno, lateral esquerda, cobrança ao ângulo, zigue-zague e percurso combinado irregular. Não reintroduzir a lateral simétrica nem o antigo catálogo de seis fases. Três tentativas por fase; um gol permite avançar; vitória na quinta; derrota reinicia a campanha. Edição e espera não consomem tentativas. Não cancelar voo nem renovar contadores ao preparar outra bola.

X é lateral, Y é altura e Z é avanço. `u=vZ*t/D`, com velocidade em Z fixa e velocidade total variável. `X=x0+D*u*tan(theta)+L(u)` e `Z=D*(1-u)`. Sem controle de potência. Na terceira, `Y=r+A*u²+B*u`, A em [−12;−1], B em [1;12], C=r=0,14 fixo. Nas demais, `Y=r+4*u*(1,2-u)`. Não confundir A/B verticais com o coeficiente lateral. `Mundo.xInicial` participa da posição, prévia, cobrador e câmera.

Uma única avaliação matemática atende prévia e voo. Valores válidos atualizam imediatamente; campos incompletos preservam a última prévia válida com aviso e bloqueiam o chute. Colisões consideram a esfera inteira, a curvatura entre amostras e o movimento relativo; tolerância conservadora de 0,001 m. Priorizar o primeiro evento cronológico. Simulação em passos de 1/120 s.

## IA, patrulhas e recuperação

O goleiro observa apenas posição e velocidade da bola após o chute e sua entrada na região de percepção. Estados: pronto, observando, reagindo, defendendo e recuperando. Percepção de 8 m, reação de 0,28 s, antecipação local de 0,14 s e velocidades de 2,6/2,6/2,8/3,4/4,2 m/s por fase. Não consultar coeficientes, prévia ou posições futuras da função para decidir o movimento.

Salto somente na terceira: até 0,65 m, duração de 0,85 s, um por chute, gatilho até 3,2 m. Corpo, luvas e volume acompanham o movimento. A próxima cobrança aguarda retorno ao centro e pouso. O cálculo de colisão pode consultar a trajetória; essa consulta não faz parte da decisão da IA.

Patrulhas determinísticas nas fases 4–5. O relógio continua na preparação e entre tentativas; zera ao trocar fase ou reiniciar a campanha. A quarta mantém 50 fixos em corredores e uma patrulha; a quinta, 24 fixos dispersos e três patrulhas. Não impor uma família de função por regra. Posições em `criarCampanhaInicial()`.

## Prévia, histórico e painel

`PoliticaPrevia` limita dados e desenho: fases 1–2 completas até u=1,2; terceira forte→fim em 0,28→0,72; quarta 0,10→0,46; quinta 0,06→0,30. Todas as vistas, projeções e marcadores respeitam a janela. Não antecipar goleiro/patrulhas nem mostrar eventos fora do trecho visível.

`Cobranca.percurso()` registra somente posições percorridas e contato final. `Partida.ultimaCobranca()` preserva parâmetros, instante, tentativa, resultado e percurso; nova preparação mantém, lançamento válido substitui, fase/reinício limpa. Azul indica passado; amarelo indica prévia atual. H/legenda/ficha só alteram visibilidade. Não há persistência entre execuções.

Interface v1.1 (`docs/INTERFACE_V11.md`): o jogo abre na tela inicial (`TelaJogo`); ENTER/JOGAR inicia, COMO JOGAR mostra controles, ESC/SAIR encerra. A cobrança ocupa a janela inteira, começa na vista do cobrador e usa barra de chips no topo; cada chip abre um painel (valor digitável, −/+, deslizante, dica), um por vez; o chip FUNÇÃO mostra as funções e a fórmula escolhida. Mini-placar, botões de vista/rastro/última tentativa, círculo de mira e barra de teclas. Dados internos no diagnóstico D. V alterna quatro vistas; F abre funções; T abre os painéis de altura; Tab percorre valores visíveis abrindo seus painéis; Esc fecha ficha, painel ou encerra, conforme contexto. A geometria de desenho e cliques é compartilhada.

`FaixaGol` exibe GOOOOOOOL!!! por cerca de dois segundos após a transição real `BolaEmVoo`→`FaseConcluida`/`Vitoria` com `ResultadoCobranca::Gol`. Durante a faixa, bloquear R/botões de continuidade; a recuperação do goleiro continua. Depois, mostrar resultado e avanço explícito. Reinício limpa a faixa. Não disparar comemoração pela prévia.

## Ambiente, testes e integração

Raiz de trabalho: `CG_Reinicio`. Windows, PowerShell, MSYS2 UCRT64, G++ e FreeGLUT; caminho padrão `C:/msys64`, configurável por `-RaizMsys`. Conferir as dependências em cada PC. Testes Linux não comprovam execução Windows. Evitar conflitos com símbolos WinAPI, como `Arc`.

Comandos na raiz: `./compilar.ps1 -Testar -TesteGrafico` e `./executar.ps1`. Da pasta externa: `./CG_Reinicio/executar.ps1`. `build.ps1`/`run.ps1` e aliases antigos continuam compatíveis. PATH é configurado somente no processo; saídas em `build/`, fora do Git.

Animações v1.2 (`docs/ANIMACOES_V12.md`): Espaço inicia a corrida e a bola sai no quadro 31 (1,25 s), com edição bloqueada; goleiro parado/lateral (espelhada para −X)/salto; gol sorteia comemoração (pelé 40%, mortal/siu/joelhos/braços 15%) com câmera automática e faixa do mesmo tempo; erro sorteia agachado/cabisbaixo (50%) e a derrota da campanha usa deitado, com câmera fixa. Smoke confere tentativas no contato, com as mesmas condições.

Base verificada: oito suítes e **622 checagens**, campanha gráfica Windows com cinco gols e comemorações. Interface v1.1: **690 checagens** e smoke com 18 etapas no Linux. Animações v1.2: **734 checagens** e smoke com 22 etapas no Linux (`./build.sh --test`/`--smoke`); Windows pendente. A refatoração dos 19 arquivos C++ preservou fluxo, números, operadores e textos de execução; 36 capturas regeneradas coincidiram com as referências. Nove capturas antigas não usadas pela campanha atual ficaram fora da comparação. Distinguir testes automatizados de avaliação manual, segundo PC e DPI/minimização, ainda pendentes.

Gustavo começará no Blender. Seguir `docs/GUIA_MODELAGEM.md`: primeiro `.blend`+OBJ/MTL estático, validar importação antes de todos os modelos/movimentos. Importador e reprodução ainda pendentes. Preservar `assets/` e o contrato de escala, eixos e origem; OBJ em `assets/models/` é recurso permitido, distinto de objeto compilado.

Remoto: `https://github.com/Gustasssdev/Kick-Function`, atualmente público. Manter histórico, visibilidade e branches existentes; não usar force push. Publicar somente no escopo da solicitação vigente. Não incluir credenciais, compilados ou temporários. Registrar mudanças, testes reais e pendências; não apresentar propostas como resultados concluídos.
