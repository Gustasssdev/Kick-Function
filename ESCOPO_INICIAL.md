# Escopo inicial — registro de planejamento

O projeto foi reiniciado com uma implementação própria em C++17/OpenGL/FreeGLUT, preservando os requisitos do professor e a ideia de um jogo 3D de cobrança de faltas. A etapa inicial reuniu os materiais, definiu as regras e estabeleceu o modelo matemático antes da implementação.

As fontes de partida foram `docs/REQUISITOS_PROFESSOR.md`, `docs/CONTEXTO_DO_JOGO.md`, `docs/ROTEIRO_DO_PLANEJAMENTO.md` e os materiais originais indexados em `docs/MATERIAIS.md`.

## Entregas do planejamento

1. Separação entre requisitos obrigatórios e escolhas de design.
2. Definição de regras, modelo matemático, fases, personagens e fluxo de desenvolvimento.
3. Organização de cópias locais e colaboração pelo repositório GitHub.
4. `PLANEJAMENTO.md` com decisões, pendências, matriz de requisitos, arquitetura, etapas, critérios de aceite, testes Windows e organização do relatório SBC.

## Evolução do escopo

A ideia original era ajustar A/B/C de um arco quadrático de altura, com mira horizontal, prévia em tempo real e sem potência. O modelo evoluiu para separar função lateral e altura: reta, quadrática ou seno no desvio lateral; arco automático na maior parte da campanha e A/B verticais ajustáveis na terceira fase. C permanece igual ao raio, mantendo a bola inicialmente no chão.

O catálogo atual tem cinco fases. A implementação não reaproveita automaticamente o código dos protótipos anteriores. Regras, estado de desenvolvimento e validações atuais estão no [planejamento](PLANEJAMENTO.md); este arquivo registra somente o escopo de partida.
