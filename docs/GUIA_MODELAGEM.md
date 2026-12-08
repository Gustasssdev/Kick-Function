# Guia de modelagem da dupla — Kick Function

08/12/2026 — referência da mecânica v0.7. Destinado ao integrante que começará no **Blender**, conforme confirmação da dupla. Este documento permite iniciar a produção; formatos e metas abaixo são propostas de integração, não exigências do professor.

> Atualização v0.8: prévia gradual, rastro real da última cobrança e quinta com 24 adversários fixos dispersos. Contratos de modelos, dimensões, altura/salto e animações deste guia preservados. [Guia da atualização](PREVIA_E_RASTRO_V08.md).

**Primeira entrega: um único jogador simples, parado, com cores e escala correta.** Entregar o `.blend` e uma exportação `.obj`/`.mtl` de teste. Lucas valida a importação antes de produzir três personagens e todos os movimentos. O jogo ainda desenha personagens com primitivas e **não tem carregador de modelos externos ou animações pronto**; colocar um arquivo em uma pasta não o faz aparecer automaticamente.

## 1. O que já existe no jogo

É um jogo 3D de cobrança de faltas em C++17/OpenGL/FreeGLUT. A bola percorre uma função matemática configurada pelo jogador; não há controle de potência. Prévia, voo, colisões, goleiro e campanha já funcionam.

| Fase | Situação | O que o artista precisa representar |
|---|---|---|
| 1 | Introdução à função seno | Cobrador, adversários parados e goleiro |
| 2 | Cobrança lateral esquerda | Cobrador, barreira e goleiro |
| 3 | Cobrança ao ângulo com altura ajustável | Barreira, marcador externo e goleiro que salta |
| 4 | Zigue-zague | Adversários fixos e um em patrulha lateral |
| 5 | Percurso combinado | Vários fixos e três em patrulha |

São três tentativas por fase. Gol permite avançar; a quinta encerra a campanha. O goleiro observa a bola e reage, sem conhecer a função escolhida. Na terceira, ele salta até **0,65 m**, em um movimento de **0,85 s**, e depois aterrissa/retorna ao centro.

Hoje a bola sai imediatamente ao cobrar. A futura animação do chute precisará sincronizar a saída com o contato do pé; essa sincronização será feita no código. Os modelos atuais, o gramado e o gol permitem testar a mecânica enquanto a arte é feita.

![Aspecto atual da terceira fase](evidencias/fase03-v07-curve.png)

![Salto provisório do goleiro](evidencias/fase03-v07-jump.png)

## 2. O que modelar, em ordem de prioridade

| Prioridade | Entrega | Reaproveitamento |
|---|---|---|
| 1 | Um humanoide simples em pé, com braços e pernas identificáveis | Base para testar escala, material e importação |
| 2 | Um cobrador com espera e chute | Pode ser a mesma base com uniforme próprio |
| 3 | Um goleiro com luvas, espera, deslocamento lateral, salto e retorno | Mesma base corporal, aparência e poses próprias |
| 4 | Um adversário de barreira e patrulha | Repetir o mesmo modelo nas várias posições |
| 5 | Três cobradores visualmente diferentes | Compartilhar proporções, esqueleto e animações |
| Depois | Melhorias da bola, gol, campo, comemoração e cenário | Acabamento; não bloqueia a primeira integração |

Começar com formas simples e próprias: cabeça, tronco, braços, pernas e chuteiras. Diferenciar cobradores por cabelo, uniforme, rosto ou detalhes simples. Os três terão **a mesma jogabilidade**, sem bônus de alcance ou velocidade. Nomes e aparência final ainda serão escolhidos pela dupla.

Como referência provisória de cores: cobrador verde, adversário vermelho, patrulha laranja e goleiro amarelo com luvas. A decisão estética pode mudar depois.

## 3. Termos que aparecem no processo

| Termo | Significado prático |
|---|---|
| Malha / mesh | Forma do personagem, feita de vértices e faces |
| Material | Cor e aparência de uma superfície |
| UV / textura | Mapeamento de uma imagem sobre a malha; opcional na primeira entrega |
| Rig / armature | Esqueleto usado para movimentar partes do personagem |
| Keyframe | Pose ou valor marcado em um instante da animação |
| Ação / clip | Um movimento separado, por exemplo `chute` ou `salto` |
| Exportação | Cópia em um formato que o jogo poderá ler; não substitui o `.blend` editável |

Não é preciso dominar tudo antes de fazer o primeiro jogador parado. O rig vem depois de validar o modelo básico.

## 4. Escala, direção e origem

O mundo do jogo usa **1 unidade = 1 metro**. Meta inicial de altura do personagem em pé: aproximadamente **1,85 m**. É referência de integração, não medida obrigatória do professor.

| Convenção no arquivo entregue ao jogo | Regra proposta |
|---|---|
| Vertical | +Y para cima |
| Lateral | X, com direita/esquerda no campo |
| Frente do personagem de referência | −Z |
| Origem / pivô | No chão, entre os pés, em (0,0,0) |
| Posição | Personagem perto da origem, não no lugar definitivo do campo |
| Transformação do objeto | Escala e orientação preparadas antes do rig; evitar correções acumuladas |

**O Blender trabalha com Z para cima.** Pode modelar assim normalmente; na exportação, converter a saída para Y para cima. O resultado exportado é o que deve obedecer ao contrato. Uma referência comum do exportador OBJ é `Forward -Z / Up Y`; conferir a frente e a altura após reimportar uma cópia, pois a orientação do personagem também depende de como ele foi construído. As opções de conversão são descritas no [manual OBJ do Blender](https://docs.blender.org/manual/en/4.4/files/import_export/obj.html).

No jogo, o gol está em Z=0 e a bola começa em Z=24, avançando em direção a −Z. O cobrador olha para −Z; o goleiro olha para o cobrador, em +Z. Entregar a mesma convenção de frente para os modelos; a rotação de cada papel no campo fica com o código.

Não modelar cobrador, bola, barreira e gol como uma cena única inseparável. O código posiciona cada instância. Entregar um personagem centrado, sem câmera, luzes ou campo na exportação de teste.

### Dimensões de colisão atuais

| Elemento | Volume atual |
|---|---|
| Adversário | Caixa: 0,96 m de largura × 1,88 m de altura × 0,56 m de profundidade |
| Goleiro em pé | Caixa: 1,10 × 1,90 × 0,56 m, incluindo o alcance lateral das luvas |
| Bola | Esfera de raio 0,14 m |

Essas caixas são aproximações da mecânica, não moldes para deixar o humano quadrado. Servem para evitar um personagem visualmente muito maior ou menor que seu alcance real. Hoje o jogo **não calcula colisão pela malha ou pelos ossos**. Lucas precisará conferir silhueta, luvas e volumes após a importação. As variantes de cobradores não devem mudar a dificuldade.

## 5. Primeiro modelo, passo a passo

1. Criar um arquivo Blender e salvar como `personagem_base.blend`. Usar unidades métricas e uma referência de altura de 1,85 m.
2. Construir um humanoide simples com cabeça, tronco, braços, mãos, pernas e pés. Pode começar com cubos e formas simples; manter cópia editável.
3. Deixar os pés sobre o chão do Blender, isto é, Z=0 no arquivo de trabalho. Colocar a origem entre os pés, no centro do personagem. Não aplicar a convenção Y vertical manualmente e depois converter de novo na exportação.
4. Criar poucos materiais opacos: pele, camisa, calção, chuteira e cabelo. Usar cores simples primeiro. Texturas não são necessárias para validar a primeira entrega.
5. Conferir altura, frente, simetria e normais voltadas para fora. Ajustar escala/rotação antes do rig. Evitar aplicar transformações indiscriminadamente depois de animar um esqueleto pronto.
6. Exportar somente o personagem parado para OBJ, com materiais MTL, normais e faces trianguladas. Preservar a versão editável no `.blend`. Desativar exportação de animação nesse primeiro teste.
7. Reimportar a cópia OBJ em uma cena de conferência para verificar tamanho, direção e materiais. Esse teste ajuda a conferir a exportação; a validação definitiva será no jogo.
8. Entregar `.blend`, `.obj`, `.mtl`, uma imagem da frente/lado e um pequeno `LEIA-ME_MODELO.md` com versão do Blender, altura, eixos e arquivos necessários.

Referência inicial de custo: tentar **500–1500 triângulos por personagem** simples. É uma meta provisória, não limite rígido. A quarta usa 50 fixos e uma patrulha; na v0.8, a quinta passou a 24 fixos e três patrulhas, além de cobrador/goleiro. Efeitos de subdivisão e muitos materiais aumentam o custo quando repetidos. Começar simples e medir no Windows antes de detalhar todos.

## 6. Animações a preparar depois do teste estático

O `.blend` deve preservar as ações separadas, com nomes claros e o mesmo personagem/esqueleto. Não é necessário produzir um rig novo para cada uniforme.

| Ação proposta | Loop? | Observações para a integração |
|---|---|---|
| `cobrador_espera` | Sim | Pequeno movimento de espera, sem andar pelo campo |
| `cobrador_chute` | Não | Preparação, contato e finalização; informar o quadro exato de contato com a bola |
| `goleiro_espera` | Sim | Pose de atenção |
| `goleiro_lateral_esquerda` | Sim | Passos laterais no lugar |
| `goleiro_lateral_direita` | Sim | Mesma base; pode partir do espelhamento revisado |
| `goleiro_salto` | Não | Braços erguidos, pose aérea e aterrissagem; referência atual de 0,85 s |
| `adversario_espera` | Sim | Opcional no primeiro teste; uma pose parada já funciona |
| `adversario_lateral` | Sim | Pode reutilizar o movimento básico de passos |

Uma comemoração, mergulho ou animação de derrota pode vir depois. Para começar, não é preciso salto diferente para cada direção: o código já combina deslocamento lateral com elevação.

**Separar pose de deslocamento:**

- O jogo decide onde o personagem está no campo e quanto sobe. A animação movimenta membros e mostra a ação.
- Usar ações *in place*: não animar o deslocamento global do personagem atravessando o campo. Na patrulha, o código já move em X.
- No salto, o jogo já aplica a elevação de 0 a 0,65 m e de volta ao chão. Não gravar essa mesma subida global de novo nos objetos, na raiz ou no quadril da animação; isso duplicaria o salto. Dobrar joelhos e erguer braços são poses locais que podem acompanhar o movimento.
- Não animar a trajetória da bola no arquivo do cobrador. Depois do contato do pé, ela segue a função calculada pelo jogo.
- Não criar animação que marque gol ou defesa por conta própria. O resultado continua vindo da colisão.

Informar FPS, primeiro/último quadro, loop e eventos importantes. Exemplo de ficha **ilustrativa**, não cronograma obrigatório:

```text
ação: cobrador_chute
fps: 24
quadros: 1 a 24
contato_do_pe: quadro 12
loop: não
deslocamento_global: nenhum
```

Na integração do chute, Lucas adicionará o tempo de preparação e alinhará o disparo ao contato do pé. As patrulhas continuam em movimento: o instante efetivo da cobrança será o contato, então será necessário reavaliar as janelas das fases. No salto, a animação deverá acompanhar subida/descida da simulação e não liberar outra cobrança antes do pouso.

## 7. Formatos: caminho inicial e decisões pendentes

**Caminho proposto para este trabalho: Blender → teste estático OBJ/MTL → sequência de quadros OBJ para movimentos**, acompanhando a abordagem da aula 24. Não há carregador implementado ainda; essa escolha será validada com um arquivo pequeno antes de exportar todos os movimentos.

Um OBJ individual guarda geometria e materiais básicos; não transporta o rig do Blender. A opção de exportar animação gera quadros de geometria, que precisam ser reproduzidos pelo código. Por isso, preservar as ações/esqueleto no `.blend` é essencial. O suporte básico e as limitações do formato estão no [manual OBJ](https://docs.blender.org/manual/en/4.4/files/import_export/obj.html).

Depois do teste estático, exportar **um movimento curto** como sequência, com nomes numerados (`chute_0001.obj`, etc.). Entregar também materiais/texturas e a ficha de quadros. A taxa de exportação e eventual interpolação serão combinadas após esse teste; não gerar centenas de arquivos por ação antes da validação. Reutilizar materiais/recursos quando possível.

Se a dupla preferir animação por esqueleto em tempo real, glTF/GLB é uma alternativa a avaliar: o formato permite animações de objetos/ossos, mas exigirá carregador e reprodução adequados no nosso jogo. Isso **não está escolhido ou disponível atualmente**. [Referência de animações glTF no Blender](https://docs.blender.org/manual/en/4.4/addons/import_export/scene_gltf2.html).

Para materiais/texturas, usar cores difusas opacas no início. Se houver imagens, manter PNGs originais e caminhos relativos. Conversão para PPM e eventual inversão vertical dependem do carregador adotado; **renomear a extensão não converte uma imagem**. Shaders complexos do Blender não serão reproduzidos automaticamente pelo renderizador atual.

## 8. Organização sugerida para entregar

Pastas abaixo são uma proposta para quando os arquivos existirem; não são modelos já incluídos neste checkpoint.

```text
artwork/
  personagem_base/
    personagem_base.blend
    LEIA-ME_MODELO.md
    preview.png
assets/models/
  personagem_base/
    personagem_base.obj
    personagem_base.mtl
    textures/                 (se houver)
    animations/               (depois do teste estático)
      chute/chute_0001.obj
```

Manter nomes simples, caminhos relativos e arquivos que abram no outro computador. Registrar autoria e origem de referências/texturas para o relatório SBC. Cada entrega deve explicar o que já funciona, o que é teste e o que falta.

Guardar as exportações OBJ em `assets/models/`, como no exemplo: o `.gitignore` permite modelos nessa pasta e continua ignorando objetos de compilação fora dela. A regra distingue os dois usos da mesma extensão `.obj`.

## 9. Quem faz o quê e quando a entrega está pronta

**Colega/modelagem:** criar e preservar o arquivo editável; conferir escala, malha e materiais; preparar ações e informar eventos; exportar um teste pequeno. Não precisa alterar a matemática ou a IA.

**Lucas/mecânica:** implementar importação/reprodução, posicionar/rotacionar os atores, sincronizar o pé e a bola, ligar estados da IA às poses, alinhar volumes e testar desempenho/campanha no Windows. Câmera, iluminação e posicionamento já vêm do jogo.

Primeiro aceite conjunto:

- O modelo abre no Blender e a exportação vem com todos os recursos necessários.
- Ao integrar, aparece na escala correta, com pés no chão, frente correta e cores visíveis.
- Um mesmo modelo pode ser repetido como barreira sem precisar modelar uma fileira inteira.
- Um primeiro movimento funciona no jogo antes de produzir todas as variantes.
- Chute, salto e patrulha não duplicam o deslocamento da mecânica; colisão e imagem permanecem coerentes.

**Próxima entrega concreta para começar:** `personagem_base.blend` + `personagem_base.obj` + `personagem_base.mtl` + imagem de referência + `LEIA-ME_MODELO.md`. Primeiro validar isso; depois avançar para os movimentos.

## 10. Onde conferir o projeto

Repositório compartilhado: [Gustasssdev/Kick-Function](https://github.com/Gustasssdev/Kick-Function), branch `main`. Para apenas consultar o guia e as capturas, basta abrir o GitHub. Para obter os arquivos, usar **Code → Download ZIP** ou clonar o repositório. Compilar o jogo no outro PC exige configurar as bibliotecas do README; isso é separado de começar a modelar no Blender.

Ao entregar pelo Git, preferir uma branch de arte, por exemplo `arte/personagem-base`, com os modelos e sua ficha. Combinar a integração com Lucas e evitar editar os arquivos da mecânica ao mesmo tempo. Na primeira troca, uma pasta completa com os arquivos indicados também permite validar o modelo.

- [README: execução no Windows e controles](../README.md).
- [Planejamento e pendências](../PLANEJAMENTO.md).
- [Terceira fase, altura e salto](FASE_03_ALTURA_V07.md).
- [Capturas e verificações da v0.7](evidencias/VERIFICACAO_ALTURA_V07.md).
- [Materiais do professor](MATERIAIS.md): aula 24, páginas 12–13/slides 45–49, exportação de quadros OBJ e texturas; aula 23, exemplo de sincronizar esfera com movimento do personagem. Originais ficam no pacote local da dupla.

As convenções de escala, eixos, nomes e custo deste guia são propostas específicas para a nossa integração. A abordagem de quadros OBJ vem dos materiais da disciplina; links oficiais acima esclarecem formatos, sem exigir uma versão específica de Blender. A ferramenta confirmada é Blender, mas sua versão ainda deve ser informada na primeira entrega.
