# Modelos do Blender integrados ao jogo (v1.0)

08/12/2026. Primeira integração dos modelos low-poly feitos no Blender. A lógica de partida, a IA e os testes não foram alterados: os modelos só substituem o desenho com primitivas.

## O que entrou

| Elemento | Arquivos | Animação no jogo |
|---|---|---|
| Cobrador (verde) | `assets/models/atacante/parado`, `chute` | Respiração em loop; ao cobrar, chute a partir do quadro de contato (13) |
| Adversário parado (vermelho) | `assets/models/atacante/parado` | Respiração em loop, com tempo desencontrado entre jogadores |
| Patrulha (laranja) | `assets/models/atacante/corrida` | Corrida em loop, virada para o lado em que anda |
| Goleiro (amarelo, luvas verdes) | `assets/models/goleiro/parado` | Posição de defesa em loop; o salto da terceira fase continua pela `elevacao()` |
| Arquibancadas com torcida | `assets/models/arquibancada` | Três setores (fundo e laterais); a torcida pula durante a faixa de gol |

O mesmo modelo de jogador recebe cores diferentes no carregamento, pela troca do `Kd` dos materiais `camisa`, `meiao` e `shorts`. Os arquivos `goleiro/defesa` (mergulho lateral) estão no repositório, mas ainda não são usados: o goleiro do jogo se desloca e salta na vertical, sem mergulho.

## Código

- `src/obj_model.hpp/.cpp`: carregador OBJ/MTL (v, vn, f, usemtl, Kd) compilado em display lists; `Animation` para sequências `nome0001.obj`, `nome0002.obj`...
- `src/game_models.hpp/.cpp`: carrega os recursos e desenha cada papel. Cada função retorna `false` se o modelo não carregou; nesse caso `principal.cpp` usa o boneco de primitivas antigo.
- `src/principal.cpp`: chama `loadGameModels()` depois de criar a janela; relógios `relogioAnimacao` e `relogioChute` em `atualizarTempo`; o cobrador animado fica em `xInicial - 0,25` e `distancia + 0,75`, mais perto da bola, para o pé alcançá-la.
- `assets/models` é procurado na pasta atual e em até duas pastas acima. Rode o jogo a partir da raiz do repositório.

## Adaptação ao código em português

Os patches foram escritos sobre a v0.9 com nomes em inglês. Na integração à `main` traduzida, as mudanças de `main.cpp` foram levadas para `principal.cpp`, `build.ps1` continuou como atalho de `compilar.ps1`, `build.sh` passou a usar os fontes e as suítes em português e `obj_model.hpp` recebeu os cabeçalhos por sistema operacional. Os arquivos novos `obj_model.*` e `game_models.*` mantêm por enquanto seus nomes originais.

## Verificado

Linux (Ubuntu 24.04, Mesa llvmpipe, Xvfb): compilação sem avisos com `-Wall -Wextra -Wpedantic`, oito suítes de testes OK e `--smoke-test` com todas as etapas `PASS` e os modelos carregados. Capturas conferidas: fase 1 parada e durante o chute. **Não testado no Windows**: o `compilar.ps1` (chamado também pelo atalho `build.ps1`) recebeu os dois arquivos novos, mas falta compilar no MSYS2.

## Pendências

- A bola ainda sai no instante do disparo. Hoje a animação começa no contato; sincronizar a saída da bola com o pé exige mexer em `Partida`/`Cobranca`.
- Após o chute, o cobrador segura o último quadro, que está 0,30 m à frente da posição parada, e volta à posição na próxima tentativa.
- Mergulho do goleiro não usado (ver acima).
- Origem dos modelos: gerados por script Python no Blender (`jogador.py` e `arquibancada.py`), com auxílio de IA. Declarar no relatório.
