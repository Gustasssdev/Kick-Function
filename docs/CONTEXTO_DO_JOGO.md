# Contexto do jogo — Kick Function

## Objetivo

Jogo 3D de cobrança de faltas em C++17/OpenGL/FreeGLUT. O jogador escolhe uma função predefinida, ajusta seus parâmetros e a mira para superar adversários e marcar o gol. A bola segue literalmente a trajetória matemática; desvios irreais fazem parte do desafio. Não há controle de potência.

A referência visual é `materiais/Referencia_Chute_Livre.mp4`: campo, cobrador, barreira e goleiro. O diferencial do projeto está na composição das funções, na leitura dos parâmetros e, nas fases finais, no instante da cobrança.

## Mecânica atual

| Tema | Definição |
|---|---|
| Eixos | X lateral, Y altura, Z avanço |
| Progresso | u=vZ*t/D; avanço em Z uniforme, velocidade total variável |
| Função lateral | Reta, quadrática ou seno, somada à direção-base da mira |
| Altura | Arco automático nas fases 1/2/4/5; quadrática A/B ajustável na terceira |
| Ancoragem | Centro da bola inicia na altura do raio r; C=r fixo |
| Entrada | Valores válidos atualizam a prévia imediatamente; rascunhos preservam a última curva e bloqueiam o chute |
| Prévia | Completa nas fases 1–2; parcial e gradualmente menor nas três seguintes; sem antecipar defesa ou patrulhas |
| Histórico | Último percurso realmente realizado em azul, com resultado e parâmetros preservados entre tentativas |
| Regras | Três tentativas por fase; um gol permite avançar; vitória na quinta; derrota reinicia a campanha |
| Goleiro | Máquina de estados reativa, percepção e velocidade limitadas; salto somente na terceira |
| Personagens | Três cobradores previstos, com diferenças visuais e jogabilidade equivalente; seleção e importação pendentes |

As vistas 3D, XZ e YZ projetam a mesma curva. Prévia e simulação usam o mesmo avaliador; colisões encerram a cobrança no primeiro evento. A/B verticais afetam conjuntamente o pico e a chegada, enquanto a mira e os parâmetros laterais controlam o contorno da barreira.

## Campanha

1. Introdução ao seno: aprender amplitude, frequência e mira, com prévia completa.
2. Lateral esquerda: contornar uma barreira compacta com uma curva quadrática.
3. Cobrança ao ângulo: combinar desvio lateral e altura para superar a cobertura e entrar sob o travessão.
4. Zigue-zague: atravessar corredores e uma patrulha, ajustando função e momento do chute.
5. Percurso combinado: superar 24 adversários fixos dispersos e três patrulhas, com prévia mais curta.

A lateral direita simétrica foi retirada por repetir o aprendizado da segunda. Não estão previstas novas fases neste incremento. Nomes, dimensões, soluções de referência e critérios de aceite estão em `../PLANEJAMENTO.md` e nos guias de cada versão.

## Desenvolvimento e arte

Lucas Assunção trabalha na jogabilidade e integração; Gustavo, na modelagem pelo Blender. Primeiro será validado um modelo estático simples em OBJ/MTL; depois, os demais personagens e animações. O jogo ainda usa primitivas procedurais e não possui importador ou reprodutor de animações externos. O contrato de escala, eixos, origem e movimentos está em `GUIA_MODELAGEM.md`.

A interface v0.9 tem painel inferior recolhível, HUD, abas, valores digitáveis, deslizantes, consulta à última tentativa e faixa de gol. Relatório SBC, menu/seleção, integração dos modelos e testes finais nos dois computadores permanecem pendentes.

## Histórico e cuidados técnicos

A proposta inicial priorizava A/B/C da altura e quatro fases. A composição lateral/vertical e o catálogo de cinco fases substituem essa proposta. Constantes e código dos protótipos anteriores não definem a implementação atual.

As entradas aceitam ponto ou vírgula decimal e dispensam a digitação de símbolos como ². Campos vazios ou incompletos têm comportamento explícito. Dimensões visuais e volumes de colisão precisam continuar compatíveis após a integração dos modelos.

O ambiente validado usa Windows, PowerShell, MSYS2 UCRT64, G++ e FreeGLUT. O computador de Gustavo ainda precisa de validação própria; clonar o repositório não instala as dependências. Fontes e documentação são compartilhados em `https://github.com/Gustasssdev/Kick-Function`.
