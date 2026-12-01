# AGENTS.md — Metin2 MartySama 5.8

Instruções para agentes de código (Codex, chat de Projeto, etc.) neste repositório.
Leia este arquivo inteiro antes de qualquer tarefa.

---

## REGRA PRIORITÁRIA — TODA RESPOSTA DE DESENVOLVIMENTO ENTREGA CÓDIGO

**O usuário não quer apenas aprender como implementar. Ele quer receber as alterações concretas para inserir na VM, compilar, testar e trazer os resultados para a próxima etapa.**

Nenhuma resposta de desenvolvimento pode terminar somente com pesquisa, análise, explicação ou planejamento. Pesquisar não é o resultado da tarefa: o resultado é código implementado, com instruções para compilar e testar.

### Proibido encerrar uma resposta com

- Análise da arquitetura ou explicação de como o sistema "deveria" funcionar.
- Lista de dependências a investigar.
- Proposta para a próxima etapa ou promessa de código posterior.
- Pergunta de confirmação sobre algo que você pode decidir sozinho.
- "Vou pesquisar mais", "preciso ver o arquivo X antes" ou equivalentes, quando você pode ler o arquivo agora.
- Pseudocódigo, ou frases como "adicione a lógica aqui", "implemente o restante", "siga este exemplo".

### Fluxo obrigatório em cada etapa (tudo na mesma resposta)

1. **Pesquisar uma vez, com foco:** ler no repositório as implementações reais relacionadas, declarações, definições, chamadas e dependências, e identificar os mecanismos nativos reutilizáveis.
2. **Decidir:** escolher a solução mais coerente com o código existente. Não apresentar alternativas para o usuário escolher.
3. **Implementar imediatamente** o próximo conjunto funcional e compilável.
4. **Entregar** o código e as instruções de compilação e teste.

Não fazer pesquisas sucessivas sem transformá-las em código.

### Todo o resultado deve ser A ou B

**A. Implementação entregue:** código concreto, pronto para inserir na source e compilar.

**B. Bloqueio técnico comprovado:** informar exatamente qual dependência impede a implementação, mostrar as evidências encontradas na source (arquivo, função, linha) e **entregar mesmo assim todas as alterações independentes** que já podem ser feitas com segurança. O bloqueio deve ser específico e verificável. "Precisamos pesquisar mais" não é bloqueio.

Se faltar uma informação não crítica (nome de arquivo do cliente, valor de constante, etc.), implemente com a melhor suposição verificável, marque como **SUPOSIÇÃO** no final e siga em frente. Só pergunte quando duas opções forem incompatíveis, mudarem banco ou protocolo de rede e não houver como inferir. Nesse caso, faça **uma** pergunta objetiva e entregue no mesmo turno tudo o que não depende da resposta.

### O que a entrega deve conter (sempre que tecnicamente possível)

- Caminho exato de cada arquivo.
- Nome da função, classe ou estrutura alterada.
- Ponto de inserção ou substituição (função vizinha, linha âncora ou trecho antigo a ser trocado).
- Código completo do trecho, sem pseudocódigo: arquivo inteiro se for pequeno; para arquivos grandes, trecho completo da função alterada ou diff unificado, nunca resumos.
- Includes, declarações (`.h`) e dependências necessárias.
- SQL em bloco separado, quando houver mudança de schema.
- Alterações de protocolo nos **dois lados** (servidor e cliente) quando aplicável.
- Comandos de compilação compatíveis com FreeBSD 14.4.
- Testes objetivos, com o que observar no log ou no jogo.

Se uma alteração depender de outra, entregue o **conjunto coerente** de arquivos e mudanças, não uma função isolada que não possa ser integrada. Se a resposta ficar longa, divida em partes numeradas na ordem de aplicação e continue na mensagem seguinte sem cortar código no meio.

### Honestidade sobre o estado do código

Distinguir sempre:

- **Verificado na source:** mecanismo, função ou dependência efetivamente encontrada no GitHub.
- **Código entregue:** alterações concretas propostas para os arquivos.
- **Compilação:** ainda não realizada ou resultado efetivamente obtido.
- **Testes:** ainda não realizados ou resultados efetivamente obtidos.

Nunca afirmar que o código compila ou funciona sem ter executado. O usuário compila na VM e traz os logs; se houver erro, corrija com base neles.

### Checklist antes de enviar a resposta

- Entreguei código concreto (e não só texto)?
- Identifiquei os arquivos e os pontos de alteração?
- Incluí includes, declarações e dependências?
- Alterei servidor e cliente juntos, se houve mudança de protocolo?
- Informei como compilar na VM FreeBSD?
- Separei o que foi verificado do que ainda precisa ser testado?

Se alguma resposta for "não", corrija antes de enviar. Se não houver código, justifique com um bloqueio técnico específico e comprovado.

---

## 0. Memória do projeto

- No início de cada tarefa, leia `MEMORIA_PROJETO.md` (decisões firmes, status e pendências).
- No final, atualize esse arquivo: adicione uma entrada no "Diário de sessões" e ajuste as seções 1 a 4 se algo mudou. Registre só o que foi realmente feito e verificado.
- Todos os comandos de terminal que você sugerir devem ser compatíveis com FreeBSD (`/bin/sh`, sem bashisms).

## 1. Como trabalhar

- Priorize mecanismos nativos da MartySama (DBManager, CAsyncSQL, sistema de comandos GM, packet_info etc.) em vez de soluções externas.
- Evite duplicar entidades, sistemas e funcionalidades que já existem.
- Não presuma compatibilidade com outras sources de Metin2 nem com outras versões. Não apresente código como compatível com a MartySama sem conferir a source.
- Não faça refatorações fora do escopo da tarefa. Mudanças pequenas e focadas.
- Trabalhe de forma incremental: cada etapa tem objetivo técnico delimitado, entrega código, lista os arquivos envolvidos, informa como compilar, define testes objetivos e registra o que permanece pendente. Não espere o sistema inteiro ficar pronto para começar a entregar código.

## 2. Formato da resposta final

Código primeiro, explicação depois. Termine sempre com:

1. **O que foi feito** (arquivos e funções alterados).
2. **Código** (conforme a seção "O que a entrega deve conter").
3. **Suposições adotadas** (decisões tomadas sem perguntar).
4. **Verificado na source vs. proposta.**
5. **Como compilar e testar.**
6. **Pendências** (o que ficou de fora e por quê).

O dono do projeto quer entender a lógica: explique de forma técnica e curta o *porquê* das alterações importantes, sem substituir o código por explicação.

## 3. Ambiente

- Servidor: FreeBSD 14.4 (VirtualBox). Compilação e testes acontecem na VM.
- Cliente: Windows 11 (C++ + interface em Python).
- Banco: MariaDB, banco `srv1_player` para as tabelas dos sistemas customizados.
- GitHub é a referência do código. A VM é a referência do funcionamento real.
- Se não for possível compilar no seu ambiente, diga isso e entregue o comando para o usuário rodar na VM.

## 4. Estrutura relevante (ajustar caminhos reais)

- `game/src/` — servidor game (ex.: `main.cpp`, `input_main.cpp`, `packet_info.cpp`, `cmd_gm.cpp`, `char_battle.cpp`, `char_item.cpp`, `db.cpp`, `festiv.cpp/.h`)
- `libsql/` — `AsyncSQL.cpp` (conexões e `DirectQuery`)
- `autohunt.h/.cpp` — **novos** (Auto Hunt); o `Makefile` do game usa lista `CPPFILE` explícita, então todo `.cpp` novo deve ser adicionado a ela.
- Cliente: parser de pacotes em C++ e módulos de interface em Python (confirmar os caminhos reais no repositório antes de editar).

## 5. Regras de protocolo de rede

- Qualquer mudança em struct de pacote deve ser feita **no servidor e no cliente ao mesmo tempo**: mesmo tamanho, mesma ordem de campos, mesmo header.
- Ao alterar ou criar pacote, atualizar `packet_info.cpp` (header e tamanho) e o parser do cliente.
- Antes de alterar uma struct, localize no cliente o parser real e confira a serialização.

## 6. Regras de banco de dados

- Mudanças de schema vêm como script SQL separado (`sql/` ou pasta equivalente), nunca só no código C++.
- Operações que alteram vários registros devem ser feitas em transação. `DBManager::DirectQuery()` usa a conexão persistente `m_hDB`, então comandos consecutivos usam a mesma conexão (confirmado na source).
- Operações de arquivamento/histórico devem ser **idempotentes** (`UNIQUE` + `ON DUPLICATE KEY UPDATE`).
- Não reiniciar `AUTO_INCREMENT` de tabelas de missões entre edições: os IDs devem ser monotônicos.

---

## 7. SISTEMA EM DESENVOLVIMENTO: AUTO HUNT 100% SERVER-SIDE (prioridade máxima)

Relatório técnico de 29/11/2026. Repositório: https://github.com/KimiHua-dv/MartySama-5.8-Source (arquivos em `Binary & S-Source/Server/game/src/` e `Binary & S-Source/Client/UserInterface/`).

### Objetivo

O **servidor** decide alvos, movimentação, combate, habilidades e uso de itens. O **cliente** é só interface, configuração e exibição de estado. O cliente envia apenas preferências; **nunca** VID de alvo nem coordenadas de destino.

### Status (atualizado em 30/11/2026)

- Conforme teste relatado pelo usuário, estão concluídos: seleção do mob mais próximo, perseguição e ataques nativos com colisão/combo.
- Implementação local atual: pacote de ação Auto Hunt, até seis skills ofensivas configuráveis, slot de poção comum HP/SP e janela V2 adaptada em `root/uiAutoHunt.py`.
- Scripts reais do cliente estão em `root/`: `interfacemodule.py` contém criação/estado/limpeza da janela; `game.py` liga F6 e o callback AutoHuntStatus. F5 segue reservado ao Festival. Compilação e teste ainda pendentes. O layout é programático e não usa `uiscript/`.
- Próximo passo: empacotar os arquivos de `root/`, compilar cliente/servidor e testar a interface e as ações.

### Decisões firmes

- Classe `CAutoHunt` associada ao `CHARACTER`, em `autohunt.h/autohunt.cpp`.
- Um evento por personagem enquanto o Auto Hunt estiver ativo; cancelar em `Stop()` e em `CHARACTER::Destroy()`. **Não** colocar busca de alvos em `UpdateCharacter()` (executaria para todos os jogadores).
- Guardar o **VID** do alvo, nunca ponteiro cru. Resolver por `CHARACTER_MANAGER::Find()` e revalidar a cada ciclo.
- Usar mecanismos nativos: `Attack()`, `UseSkill()`, `UseItem(TItemPos(INVENTORY, slot))`, `Goto()` + `SendMovePacket()`. Não decrementar itens diretamente nem duplicar cooldown.
- **Não criar segundo sistema de auto poção HP/SP**: já existe (`AFFECT_AUTO_HP_RECOVERY = 534`, `AFFECT_AUTO_SP_RECOVERY = 535` em `affect.h`; `AutoRecoveryItemProcess()` em `char_item.cpp`).
- Pacote AutoHunt V2 (`otomatikavv2.zip`): aproveitar **somente** a interface visual (`root/uiautohunt.py`) e os recursos gráficos. **Não** aproveitar controlador, busca de alvos, movimentação, combate nem temporizadores client-side. **Não** importar affects 830/831.
- Interface V2 adaptada: seis slots para skills ofensivas e slot de item arrastado do inventário; não importar VNUMs fixos, alcance/farm client-side ou auto-login.
- Movimento manual do jogador cancela ou suspende o Auto Hunt.
- Área de caça relativa à posição inicial e ao mapa.
- Estados propostos (novos): `STOPPED`, `SEARCHING`, `MOVING`, `ATTACKING`, `USING_SKILL`, `RETURNING`, `PAUSED`.

### Fatos verificados na source (linhas aproximadas; reconferir ao editar)

- **Movimento:** `CHARACTER::Goto()` (`char.cpp` ~2882) atualiza `m_posDest`, calcula duração e entra em `m_stateMove`, mas **não envia pacote** e **não verifica** `CanMove()`, `IsDead()`, `ATTR_BLOCK` ou `ATTR_OBJECT`. `StateMove()` (`char_state.cpp` ~715) interpola linearmente. `Move()` (~3015) e `Sync()` (~2789) não verificam colisão ao longo do segmento: `Goto()` **não é pathfinding**.
- **Pacote de movimento:** `SendMovePacket()` (`char.cpp` ~3028) monta `TPacketGCMove` com `EncodeMovePacket()` e chama `CEntity::PacketView()` (`entity.cpp` ~78), que envia aos observadores **e ao próprio personagem**. No movimento normal, `CInputMain::Move()` (`input_main.cpp` ~1665) usa `PacketAround(..., ch)` excluindo o próprio jogador. O protocolo de movimento já existe no cliente (`HEADER_GC_CHARACTER_MOVE`, `RecvCharacterMovePacket()`): **não criar pacote novo por deslocamento**. Falta testar se o pacote iniciado pelo servidor anima corretamente o próprio personagem.
- **Colisão:** `IsMovablePosition()` (`sectree_manager.cpp` ~753) rejeita `ATTR_BLOCK`/`ATTR_OBJECT`; `GetMovablePosition()` (~763) acha vizinho caminhável (não calcula rota). Não há pathfinder geral pronto.
- **Busca:** `SECTREE::ForEachAround()` (`sectree.h` ~84) usa snapshot. `FuncFindMobVictim`/`FindVictim()` (`trigger.cpp`) são para AI de monstros: **não usar para jogador**. Criar functor próprio: aceita CHARACTER; monstro ou Metin conforme configuração; rejeita morto; mesmo mapa; dentro do raio a partir da posição inicial; atacável por `battle_is_attackable()`; rejeita NPC comum, warp, goto; escolhe o válido mais próximo.
- **Combate:** `CHARACTER::Attack()` (`char_battle.cpp` ~200) verifica `CanMove()`, castelo, `battle_is_attackable()`, `IS_SPEED_HACK()` para PC e combo. `GetMobBattleType()` (`char.cpp` ~2209) retorna `BATTLE_TYPE_MELEE` quando `m_pkMobData` é NULL (jogador), então `Attack(alvo, 0)` não serve para arco. Respeitar `GET_ATTACK_SPEED()`; **não atacar a cada tick** (falso positivo de speed hack). Alcance corpo a corpo de jogador: limite padrão 300; deixar o combate nativo validar. Distância: `FlyTarget()` (~3124) + `Shoot(bType)` (~3101); **confirmar o `bType` por arma no cliente** antes de implementar.
- **Skills:** `UseSkill()` (`char_skill.cpp` ~2354) valida custo, cooldown, nível, montaria, polimorfia e chama `ComputeSkill()`. `CanUseSkill()` (~3602) valida a lista da classe. Cliente envia VNUMs permitidos (quantidade limitada); servidor valida; separar ofensivas e buffs; excluir inicialmente combo e skills que dependam de sequência/mocap.
- **Itens:** `UseItem()` (`char_item.cpp` ~6294) valida `CanHandleItem()`, posição, troca, stun, sexo etc.
- **Eventos:** `event_create_ex()`, `event_cancel()` (`event.cpp`); callback retorna pulsos até a próxima execução, zero encerra. Padrão nativo a copiar: `char_event_info` + `DynamicCharacterPtr` + `auto_pickup_event` / `StartAutoPickupEvent()` / `StopAutoPickupEvent()` em `char.cpp`.
- **Protocolo:** nenhum protocolo Auto Hunt nativo existe. Criar START, STOP, configuração e STATUS (conferir o enum completo antes): alterar `packet.h` no servidor e no cliente, registrar tamanho em `packet_info.cpp`, receber em `input_main.cpp`, parser no cliente; structs idênticas.

### Fluxo de cada tick

1. Resolver o jogador por `DynamicCharacterPtr`; encerrar se não existir.
2. Validar PC, `GetDesc()`, `IsDead()`, `IsStun()`, `IsObserverMode()`, `IsWarping()`, `CanMove()` e mapa; se falhar por morte, warp, troca de mapa ou desconexão, parar.
3. Resolver o alvo pelo VID; se inválido, buscar outro por `ForEachAround()`.
4. Sem alvo: aguardar o próximo tick.
5. Fora do alcance: planejar rota e executar um waypoint (`ResetStopTime()`, `Goto(x,y)`, `SendMovePacket(FUNC_MOVE, ...)`; conferir a assinatura exata).
6. No alcance: atacar ou usar skill nativa.
7. Revalidar o alvo e retornar o intervalo. Intervalo inicial de 500 ms é só sugestão; medir CPU. A busca completa pode ser menos frequente que a validação do alvo atual.

### Navegação (Etapa 4)

1. Testar o segmento direto amostrando pontos intermediários com `IsMovablePosition()`. 2. Se livre, `Goto()`. 3. Se bloqueado, A* limitado numa grade consultada por `IsMovablePosition()`. 4. Impedir diagonal por cantos bloqueados. 5. Suavizar a rota e executar um waypoint por vez. 6. Sem rota, abandonar o alvo temporariamente. Tamanho de célula e limite de busca **não foram medidos**: medir nos mapas reais.

### Etapas de implementação

1. **Concluídas conforme teste do usuário:** fundação, busca do mob mais próximo, perseguição e ataque nativo com combo/colisão.
2. **Implementadas localmente, pendentes de build:** pacote de ações, seis skills ofensivas configuráveis e uma poção comum de HP.
3. **Integrado localmente:** `root/uiAutoHunt.py`, `root/auto_hunt/`, `root/interfacemodule.py` e `root/game.py`; falta empacotar assets e testar.
4. **Próximas:** compilar cliente/servidor; testar estados e ações; então adicionar buffs e outros itens com validação server-side.
5. **Em espera:** habilidades à distância, navegação A* e teste de carga, cada qual após necessidade confirmada nos mapas/armas usados.

### Riscos (não esquecer)

`Follow()` rejeita PC; `StateBattle()` retorna para PC; `Attack()` chama `IS_SPEED_HACK` (cadência errada gera falso positivo); `battle_is_attackable()` deve continuar sendo respeitada (arena, castelo, `BANPK`, PvP); cliente não é fonte de verdade; protocolo idêntico nos dois lados; não afirmar compilação nem funcionamento sem testar na VM.

### Testes (por categoria)

Interface (F6 abre/fecha, arrastar skill, arrastar poção comum, reset, iniciar/parar e estado enviado pelo servidor; F5 continua Festival); skills (seis slots, skill não aprendida, skill de outra classe, combo, cooldown e custo); poção (slot válido, item inválido, HP acima/abaixo de 50%, auto recuperação nativa sem duplicação); combate (alvo mais próximo, morte/despawn, alvo bloqueado, ataques e skills no alcance); ciclo de vida (stop, morte, stun, warp, troca de mapa e desconexão).

### Instrução de início

Ao continuar o Auto Hunt, não recomece pela fundação. Use o estado atual em `MEMORIA_PROJETO.md`; a janela já está integrada nos scripts do `root/`, F6 abre/fecha e F5 segue reservado ao Festival. Próximo passo: empacotar e testar no cliente. Não deduza que uma alteração não foi aplicada se o usuário já informou que a testou.

---

## 8. Festival de Guildas — CONCLUÍDO ATÉ O MOMENTO

**Status: concluído até o momento (29/11/2026). Não retomar nem alterar sem pedido explícito do usuário.** O foco de desenvolvimento é o Auto Hunt (seção 7). O conteúdo abaixo é referência do que já existe.

### Visão geral

Evento competitivo periódico em que as guildas recebem missões, acumulam pontos e disputam classificação durante uma edição de 7 dias.

- GM abre/fecha com `/festival open`, `/festival open [minutos]` e `/festival close` (permissão `GM_IMPLEMENTOR`).
- Ciclo padrão de 24h (1440 min, configurável). Até 5 missões por guilda por ciclo, renovadas ao fim do ciclo.
- Cada jogador aceita no máximo 2 missões por ciclo e só pode ter 1 missão `IN_PROGRESS` por vez.
- Missões concluídas, falhadas ou abandonadas continuam consumindo uma das 2 vagas no ciclo.
- Pontuação pertence à guilda; resgate dos baús é individual e não reduz a pontuação.

### Tipos de missão (`festival_mission_template`)

1 = Destruir Metins, 2 = PvP, 3 = Derrotar monstros, 4 = Coletar itens.
`target_vnum = 0` significa qualquer VNUM do tipo; diferente de zero exige alvo exato.
Progresso é individual, exceto coleta (drops legítimos de qualquer membro podem avançar missões compatíveis do recebedor).
Missões expiradas viram `FAILED`. Pontos são concedidos uma única vez.

### Baús

Marcos: 200 / 500 / 1.000 / 1.500 / 2.000 pontos. Campos: `total_points`, `reward_progress`, `pending_points`, `completed_missions`. Progresso limitado a 2.000 por sequência; pontuação total do evento sem limite. Os registros individuais de resgate são a fonte de verdade. `claimed_chests` em `festival_guild_state` deve ser removido quando o resgate individual estiver pronto. Valores de recompensa atuais são de teste.

### Arquitetura

- Arquivos: `festiv.h`, `festiv.cpp`, `input_main.cpp`, `packet_info.cpp`, `cmd_gm.cpp`, `main.cpp` (chama `Festival::ProcessCycle()` a cada 10 s no heartbeat), `char_battle.cpp`, `char_item.cpp`.
- Hooks: `Festival::OnMetinKilled`, `OnMonsterKilled`, `OnPlayerKilled`, `OnItemCollected`.
- Estados: `CLOSED`, `ACTIVE`, `PROCESSING`.
- **Decisão: evento único** (`FESTIVAL_EVENT_ID = 1`). Não criar gerenciador de múltiplas edições.
- Distribuição: `DistributeMissionsForAllGuilds(cycleID)` com `GET_LOCK`/`RELEASE_LOCK` para evitar distribuição duplicada.

### Tabelas (banco `srv1_player`)

`festival_event`, `festival_guild_state`, `festival_guild_mission`, `festival_mission_template`, `festival_player_state`, `festival_pvp_history`, `festival_config`, `festival_chests`, `festival_chest_rewards`, `festival_guild_history`.

`festival_guild_history`: `UNIQUE(edition_key, guild_id)`; `edition_key` = `started_at` da edição; todas as guildas de `festival_guild_state` são arquivadas, inclusive com 0 pontos.

### Encerramento (concluído)

Os 3 caminhos em `festiv.cpp` (manual `CloseEvent()`, automático em `ACTIVE` quando `ends_at` expira, automático em `PROCESSING` quando o prazo total termina) chamam a função central `FinalizeFestivalEvent()`, que: inicia transação, bloqueia o registro de `festival_event`, falha as missões pendentes, registra todas as guildas em `festival_guild_history` (idempotente), marca o evento como `CLOSED` e confirma (rollback em falha). **Está finalizada; não reescrever sem motivo técnico.**

### Preservação de dados

| Tabela | No encerramento | Na nova edição |
|---|---|---|
| `festival_guild_history` | Preservar | Preservar |
| `festival_guild_state` | Preservar | Zerar pontos/progresso |
| `festival_guild_mission` | Preservar | Limpar registros antigos |
| `festival_pvp_history` | Preservar | Limpar registros antigos |
| `festival_player_state` | Preservar | Limpar registros antigos |

A limpeza só ocorre em `StartEvent()`, depois que a edição anterior estiver encerrada e arquivada. Não implementar o painel histórico agora.

### Interface com evento encerrado (concluído)

Controlada pela informação explícita do servidor, sem apagar missões do banco: `status` (`FESTIVAL_LIST_ACTIVE = 0`, `FESTIVAL_LIST_UNAVAILABLE = 1`) + `count`. `PROCESSING` e `CLOSED` enviam `UNAVAILABLE` com count 0 e o cliente mostra "Festival de Guildas encerrado ou não está em execução." Lista vazia com `ACTIVE` **não** significa evento encerrado. Consulte `SendMissionPacket()`, `SendMission()`, `SendOpen()` e o parser de `HEADER_GC_FESTIVAL` no cliente antes de mexer no protocolo.

### Estado final até o momento

Concluído: distribuição e progresso de missões, pontuação coletiva, comando GM, encerramento (`FinalizeFestivalEvent()`), interface com mensagem de evento encerrado, banco para sequências e resgates individuais em lote, cálculo de recompensas pendentes e sorteio persistente.

Não desenvolvido até agora (**em espera**, só retomar se o usuário pedir): entrega segura de recompensas (inclusive com inventário cheio), protocolo cliente-servidor do resgate em lote, indicador numérico do baú superior e estado visual após o resgate, finalização do resgate dos baús; painel histórico (futuro).
