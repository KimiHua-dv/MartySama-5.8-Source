# MEMORIA_PROJETO.md — Metin2 MartySama 5.8

Memória viva do projeto. A IA deve **ler este arquivo no início de cada sessão** e **atualizá-lo ao final**.
Mantenha curto: só o que muda decisões futuras. Detalhe de código fica no repositório.

Última atualização: 2026-11-29

---

## 1. Decisões firmes (não reabrir sem motivo)

- Base: MartySama 5.8. Repositório: https://github.com/KimiHua-dv/MartySama-5.8-Source
- Ambiente: servidor FreeBSD 14.4 (VirtualBox), cliente Windows 11, MariaDB. Comandos de terminal sempre compatíveis com FreeBSD.
- Festival de Guildas: evento único (`FESTIVAL_EVENT_ID = 1`), sem gerenciador de múltiplas edições.
- Festival: dados operacionais preservados no encerramento; limpeza só na abertura da próxima edição; histórico em `festival_guild_history` (`UNIQUE(edition_key, guild_id)`).
- Festival: não reiniciar `AUTO_INCREMENT` de `festival_guild_mission`.
- Auto Hunt: 100% server-side. O servidor decide alvos, movimento, combate, skills e itens; o cliente é só interface e envia apenas preferências (nunca VID de alvo nem coordenadas).
- Auto Hunt: classe `CAutoHunt` em `autohunt.h/.cpp` (adicionar ao `CPPFILE` do Makefile), um evento por personagem cancelado em `Stop()` e `Destroy()`, guardar VID e não ponteiro cru, usar `Attack()`, `UseSkill()`, `UseItem()`, `Goto()` + `SendMovePacket()` nativos.
- Auto Hunt: não duplicar o auto HP/SP nativo (affects 534/535); do pacote AutoHunt V2 aproveitar só a interface visual; não importar affects 830/831.
- Sistema de reinos: todos começam neutros; máximo de 3 reinos por jogador; imperador é quem derrota o Boss do reino sozinho.

## 2. Status por sistema

### Auto Hunt 100% server-side — EM DESENVOLVIMENTO (prioridade máxima)
- Investigação concluída em 29/11/2026 (relatório técnico). Nenhum arquivo da source alterado, nenhum código escrito, nada compilado nem testado na VM.
- Próximo passo: **Etapa 1** — fundação `CAutoHunt`, evento e ciclo de vida (sem combate); depois teste isolado de movimentação em área aberta.
- Etapas seguintes: busca, movimento, navegação (A* limitado), corpo a corpo, distância, skills, itens, protocolo/UI, testes de carga. Detalhes em `AGENTS.md` seção 7.

### Festival de Guildas — CONCLUÍDO ATÉ O MOMENTO
- Pronto: distribuição de missões, hooks (Metin, monstro, PvP, coleta), progresso individual, expiração, pontuação coletiva, comando GM, `ProcessCycle()`, histórico, `FinalizeFestivalEvent()`, interface com mensagem de evento encerrado, banco para sequências e resgates em lote, cálculo de recompensas pendentes e sorteio persistente.
- Em espera (só retomar se o usuário pedir): entrega segura de recompensas (inventário cheio), protocolo do resgate em lote, indicador do baú superior e estado visual, finalização do resgate dos baús, painel histórico (futuro).

### Sistema de reinos
- (preencher status)

### Fila de Metins
- (preencher status)

## 3. Pendências globais (ordem de prioridade)

1. Auto Hunt, Etapa 1: fundação `CAutoHunt`, evento e ciclo de vida.
2. Auto Hunt: teste isolado de movimentação em área aberta (o pacote iniciado pelo servidor anima o próprio personagem?).
3. (adicionar)

## 4. Problemas conhecidos / armadilhas

- Struct de pacote deve ser idêntica no servidor e no cliente (tamanho e ordem).
- `Goto()` não é pathfinding e não envia pacote sozinho; `Sync()` não verifica colisão no trajeto.
- `Attack()` chama `IS_SPEED_HACK`: respeitar `GET_ATTACK_SPEED()` para evitar falso positivo.
- `GetMobBattleType()` retorna melee para jogador: ataque à distância exige `FlyTarget()` + `Shoot(bType)` com `bType` confirmado no cliente.
- (adicionar o que já deu errado e a causa)

---

## Diário de sessões

(Entradas novas são adicionadas no fim deste arquivo pelo `atualizar_memoria.sh` ou pela IA no final da sessão.)

### 2026-11-29 — Auto Hunt (investigação)
- Feito: relatório técnico do Auto Hunt server-side (movimentação, eventos, busca, combate, skills, itens, protocolo, riscos, etapas) e auditoria do pacote AutoHunt V2.
- Decisões: ver seção 1. Festival de Guildas marcado como "concluído até o momento".
- Compilou/testou na VM: não (nenhum código foi escrito).
- Próximo passo: Etapa 1 (fundação `CAutoHunt`, evento e ciclo de vida).

### 2026-11-29 — Auto Hunt (Etapa 1, proposta)
- Feito: proposta de fundação CAutoHunt com evento periódico, estados iniciais e comando GM de start/stop; arquivos ainda não alterados no repositório.
- Confirmado na source: padrão de eventos por personagem com DynamicCharacterPtr, pontos de integração de CHARACTER e lista CPPFILE do Makefile.
- Proposta (não verificada/compilada): código da Etapa 1 entregue nesta conversa.
- Decisões: sem busca, movimento ou combate nesta etapa.
- Compilou/testou na VM: não.
- Próximo passo: aplicar à source, compilar na VM e validar start/stop e ciclo de vida.