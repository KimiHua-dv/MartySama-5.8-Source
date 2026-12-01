# MEMORIA_PROJETO.md — Metin2 MartySama 5.8

Memória viva do projeto. A IA deve **ler este arquivo no início de cada sessão** e **atualizá-lo ao final**.
Mantenha curto: só o que muda decisões futuras. Detalhe de código fica no repositório.

Última atualização: 2026-11-30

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

### Auto Hunt 100% server-side — EM DESENVOLVIMENTO
- Etapa de combate concluída conforme teste do usuário: alvo mais próximo, perseguição e ataques nativos com colisão/combo.
- Implementado localmente: ações por pacote nativo, seleção de até seis skills ofensivas aprendidas e slot de poção comum HP/SP. A interface V2 adaptada usa preferências; busca e alvo seguem no servidor.
- Scripts reais do cliente estão em `root/` (nomes `interfacemodule.py` e `game.py`); janela, atalho F6 e callback de status foram integrados nesses arquivos. A interface é criada em Python, sem layout em `uiscript/`.
- Poções automáticas HP/SP continuam nos affects nativos 534/535 e em `AutoRecoveryItemProcess()`; não duplicar.
- Compilação e teste da integração ainda pendentes. F5 permanece reservado ao Festival; Auto Hunt abre/fecha por F6. O log `Unknown window flag animate` não corresponde a uma flag encontrada nos arquivos `root/` ou `uiscript/` atuais; verificar se o cliente está usando estes arquivos ao empacotar.

### Festival de Guildas — CONCLUÍDO ATÉ O MOMENTO
- Pronto: distribuição de missões, hooks (Metin, monstro, PvP, coleta), progresso individual, expiração, pontuação coletiva, comando GM, `ProcessCycle()`, histórico, `FinalizeFestivalEvent()`, interface com mensagem de evento encerrado, banco para sequências e resgates em lote, cálculo de recompensas pendentes e sorteio persistente.
- Em espera (só retomar se o usuário pedir): entrega segura de recompensas (inventário cheio), protocolo do resgate em lote, indicador do baú superior e estado visual, finalização do resgate dos baús, painel histórico (futuro).

### Sistema de reinos
- (preencher status)

### Fila de Metins
- (preencher status)

## 3. Pendências globais (ordem de prioridade)

1. Aplicar a integração nos scripts root empacotados, compilar cliente/servidor e testar a janela, seis skills e poção HP/SP.
2. Implementar buffs e mais opções de itens com validação server-side.
3. Não importar busca, alvo, movimento, alcance ou timers do controlador V2.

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

### 2026-11-30 — Auto Hunt (combate concluído; skills e poção)
- Concluído conforme retorno do usuário: o personagem persegue o mob, troca para o mais próximo e realiza ataques nativos com colisão/combo.
- Alterado nesta cópia: pacote GC Auto Hunt com ações de skill/item, cliente roteia as ações pelos pacotes CG nativos, servidor permite configurar uma skill ofensiva aprendida e uma poção HP comum via comando temporário.
- Poções auto HP/SP não entram na automação periódica: permanecem no `AutoRecoveryItemProcess()` nativo.
- Compilação/teste desta cópia: não realizados. O usuário confirmou a etapa de combate em teste anterior.
- Próximo passo: compilar/testar na VM; depois ligar as preferências à interface e implementar seleção de buffs/mais itens.

### 2026-11-30 — Auto Hunt (interface V2 adaptada)
- Feito: janela com seis slots de skill, seleção arrastando skill/poção HP/SP, comandos de configuração, estados start/stop e integração documentada para scripts root.
- Adaptado: removidos VNUMs fixos dos itens, busca/alcance client-side, opções de farm e auto-login do pacote V2; servidor permanece responsável pelo alvo.
- Compilação/teste: não realizados. Os scripts `interfaceModule.py` e `game.py` do cliente não estão neste checkout; trechos de integração foram entregues em `Client/Root/AUTOHUNT_ROOT_INTEGRATION.txt`.
- Próximo passo: empacotar os arquivos atualizados do root, compilar/testar no cliente e validar slots/configuração.

### 2026-11-30 — Auto Hunt (integração do root)
- Integrado `root/uiAutoHunt.py` e assets em `root/auto_hunt/`; a janela não usa flag `animate` (não existe ocorrência dessa flag no `root/` nem em `uiscript/` deste checkout).
- `root/interfacemodule.py`: criação lazy, abertura/fechamento, callback AutoHuntStatus e limpeza no encerramento.
- `root/game.py`: F6 abre/fecha a janela; F5 continua abrindo o Festival. Callback do comando AutoHuntStatus conectado.
- O layout é construído pelo próprio módulo Python; `uiscript/` não requer alteração. A integração ainda precisa ser empacotada e testada no client; compilação não realizada.

### 2026-11-30 — Auto Hunt (slots sem receber arraste)
- Corrigido `root/uiAutoHunt.py`: o SlotWindow das skills agora tem dimensão explícita (6 slots x 35 por 32), necessária para receber eventos do mouse.
- Poção usa o VNUM anexado ao cursor e mantém a célula de inventário para enviar a preferência. A interface informa seleção, tipo de arraste inválido ou necessidade de parar antes de editar.
- Ainda não testado no cliente. Próximo teste: arrastar primeiro uma skill com Auto Hunt parado e depois uma poção de inventário; confirmar as mensagens e o ícone.
