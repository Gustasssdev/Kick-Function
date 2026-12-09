# Código em português — mapa para estudo e integração

Refatoração feita inicialmente em `refatoracao/codigo-portugues`, commit `eed0aa60c26570976eb0842f4b8fefcd1f2ce12f`, a partir de `8fa4e8fa44d29c8355895cf541f390ef34f4c15e` (v0.9). Posteriormente, a dupla autorizou integrá-la à `main` porque o colega ainda iniciará a modelagem. **O código em português é agora a base da `main` e da pasta local `CG_Reinicio`.** A branch de refatoração permanece como referência; os nomes antigos estão preservados no histórico Git.

O objetivo é facilitar o estudo e a apresentação. Foram traduzidos os identificadores próprios, arquivos C++, testes e referências da documentação. Comentários explicam os pontos centrais. Regras, fórmulas, coeficientes, ordem dos eventos, passos de tempo e aparência do jogo permanecem os mesmos.

## Arquivos para acompanhar no VS Code

| Antes | Agora | Responsabilidade |
|---|---|---|
| `src/main.cpp` | `src/principal.cpp` | Inicialização GLUT, entrada, tempo e desenho 3D |
| `src/mechanics.hpp/.cpp` | `src/mecanica.hpp/.cpp` | Dados da cena, matemática, colisões e simulação da cobrança |
| `src/goalkeeper.cpp` | `src/goleiro.cpp` | Máquina de estados e contato com o goleiro |
| `src/match.hpp/.cpp` | `src/partida.hpp/.cpp` | Fases, tentativas, histórico e resultados |
| `src/presentation.hpp/.cpp` | `src/apresentacao.hpp/.cpp` | Geometria da interface e temporizador do gol |
| `src/ui_draw.hpp/.cpp` | `src/desenho_interface.hpp/.cpp` | Texto, cores e primitivas 2D |
| `src/hud.cpp` | `src/painel.cpp` | Painel, histórico e comemoração |
| `tests/*_tests.cpp` | `testes/testes_*.cpp` | As mesmas oito suítes de regressão |

Os arquivos de teste são `testes_mecanica`, `testes_goleiro`, `testes_partida`, `testes_disposicao_fases`, `testes_fases_avancadas`, `testes_altura`, `testes_previa_rastro` e `testes_apresentacao`, todos com extensão `.cpp` na pasta `testes/`.

## Vocabulário principal

| Antes | Agora |
|---|---|
| `Match` | `Partida` |
| `Flight` | `Cobranca` |
| `Goalkeeper` | `Goleiro` |
| `ShotParameters` | `ParametrosCobranca` |
| `World` / `Scene` | `Mundo` / `Cenario` |
| `Vec3` / `Aabb` | `Vetor3` / `CaixaAlinhada` |
| `Curve` | `TipoCurva` |
| `Outcome` / `Event` | `ResultadoCobranca` / `Evento` |
| `BallObservation` | `ObservacaoBola` |
| `GoalkeeperSettings` | `ConfiguracaoGoleiro` |
| `MatchState` / `KeeperState` | `EstadoPartida` / `EstadoGoleiro` |
| `PhaseDefinition` | `DefinicaoFase` |
| `PreviewPolicy` / `ShotRecord` | `PoliticaPrevia` / `RegistroCobranca` |
| `GoalBanner` | `FaixaGol` |
| `falta::ui` | `falta::tela` |
| `position()` | `calcularPosicao()` |
| `preview()` | `gerarPrevia()` |
| `validParameters()` | `parametrosValidos()` |
| `parseNumber()` | `interpretarNumero()` |
| `initialCampaign()` | `criarCampanhaInicial()` |
| `launch()` / `advance()` | `iniciarCobranca()` / `avancar()` |
| `nextAttempt()` / `nextPhase()` | `proximaTentativa()` / `proximaFase()` |
| `restartCampaign()` | `reiniciarCampanha()` |
| `lastShot()` / `path()` | `ultimaCobranca()` / `percurso()` |
| `sweptSphereBox()` | `contatoEsferaCaixa()` |
| `firstEvent()` | `primeiroEvento()` |
| `firstGoalkeeperEvent()` | `primeiroEventoGoleiro()` |

`parametroLateral` substitui `first`: representa a amplitude no seno ou o coeficiente lateral na quadrática. `alturaA` e `alturaB` continuam exclusivos do arco vertical ajustável da terceira fase. Os estados também foram traduzidos: `EstadoPartida::Preparacao`, `BolaEmVoo`, `TentativaEncerrada`, `FaseConcluida`, `Vitoria`, `Derrota`; `EstadoGoleiro::Pronto`, `Observando`, `Reagindo`, `Defendendo`, `Recuperando`.

## Mapa da lógica

```mermaid
flowchart TD
    J[Teclado e mouse] --> P[principal.cpp]
    P --> M[Partida: fases e tentativas]
    M --> C[Cobranca: simulação em passos fixos]
    C --> F[calcularPosicao e colisões]
    C --> G[Goleiro: percepção e decisões]
    P -->|Prévia| F
    P --> T[Painel, texto e FaixaGol]
```

Comece por `partida.hpp` e `Partida::iniciarCobranca()`/`Partida::avancar()` em `partida.cpp`. Em seguida, acompanhe `Cobranca::avancar()` em `mecanica.cpp` e `Goleiro::avancar()` em `goleiro.cpp`.

O primeiro consome uma tentativa somente após o lançamento aceito; o segundo simula o avanço e decide o primeiro evento; o terceiro reage apenas à bola observada. A função `primeiroEventoGoleiro()` faz o cálculo de colisão, separado da decisão da IA. Essas responsabilidades não mudaram com a tradução.

## Nomes que permanecem como estão

- Palavras do C++ e da biblioteca padrão: `class`, `return`, `std::vector`, `std::optional`, `std::clamp`, `size()`, `reset()` de `std::optional` etc.
- APIs e constantes OpenGL/FreeGLUT, como `glEnable`, `GL_DEPTH_TEST` e `glutMainLoop`; `main` continua sendo a entrada exigida pelo C++.
- Símbolos matemáticos, como X/Y/Z, u, a/b e pi. Identificadores próprios em português não têm acentos; textos/comentários podem ter acentuação.
- Nome do jogo, executável `build/kick-function.exe`, IDs das fases, `--smoke-test` e marcadores `SMOKE_*`/`PASS`/`FAIL`. Preservam contratos de execução e os registros anteriores; não são nomes da lógica que o aluno precisa traduzir.
- Originais das aulas, saídas históricas dos testes e capturas já publicadas.

## Compilar e executar

Na raiz `CG_Reinicio`:

```powershell
.\compilar.ps1 -Testar
.\executar.ps1
```

Para incluir a campanha gráfica:

```powershell
.\compilar.ps1 -Testar -TesteGrafico
```

`-RaizMsys` escolhe a instalação MSYS2. `build.ps1` e `run.ps1` continuam como atalhos; as opções antigas `-MsysRoot`, `-Test`, `-Smoke` e `-Run` são aceitas como aliases. Portanto, comandos e instruções antigos da dupla continuam utilizáveis. Não é preciso instalar bibliotecas novamente.

## Integração com a modelagem

Arquivos de Blender, modelos, `assets/`, formato e convenções do guia de modelagem não foram alterados. O colega pode começar a desenvolver a partir da `main` atual, usando os novos nomes descritos neste mapa. A integração da refatoração foi expressamente autorizada após a informação de que a modelagem ainda não havia começado; não houve conflitos nem alterações de jogabilidade.

## Verificação

As oito suítes mantiveram **622 checagens aprovadas**. A transformação foi conferida nos 19 arquivos C++: números, operadores, textos de execução e fluxo permaneceram iguais, com diferenças de identificadores, includes próprios e comentários. O registro final da campanha nativa, comparação de capturas e confirmação da branch estão em [VERIFICACAO_TRADUCAO.md](evidencias/VERIFICACAO_TRADUCAO.md).
