# MEMORIA_PROJETO.md — Metin2 MartySama 5.8

Memória viva do projeto. A IA deve **ler este arquivo no início de cada sessão** e **atualizá-lo ao final**.
Mantenha curto: só o que muda decisões futuras. Detalhe de código fica no repositório.

Última atualização: 2026-12-02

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
- Implementado localmente: ações por pacote nativo e UI de 249x485 no formato oficial. Grades 2x6 de skills e itens ligadas a arraste; o servidor usa até 12 skills e até 12 itens. Cura comum atua quando HP/SP <= 50%; buffs aguardam o affect correspondente; especiais são enviados uma vez por sessão. Itens exigem `account.premium` com expiração futura; blends consultam `AFFECT_BLEND` e os sockets do item.
- Scripts reais do cliente estão em `root/` (nomes `interfacemodule.py` e `game.py`); janela, atalho F6 e callback de status foram integrados. O layout Auto Hunt fica em `uiscript/autohunt.py`.
- Poções automáticas HP/SP continuam nos affects nativos 534/535 e em `AutoRecoveryItemProcess()`; não duplicar.
- Compilação e teste no client/servidor pendentes. F5 permanece reservado ao Festival; Auto Hunt abre/fecha por F6. Botões Habilidades e Poções controlam o envio das seleções. A coluna datetime `account.premium` valida o acesso aos itens Auto Hunt.

### Festival de Guildas — CONCLUÍDO ATÉ O MOMENTO
- Pronto: distribuição de missões, hooks (Metin, monstro, PvP, coleta), progresso individual, expiração, pontuação coletiva, comando GM, `ProcessCycle()`, histórico, `FinalizeFestivalEvent()`, interface com mensagem de evento encerrado, banco para sequências e resgates em lote, cálculo de recompensas pendentes e sorteio persistente.
- Em espera (só retomar se o usuário pedir): entrega segura de recompensas (inventário cheio), protocolo do resgate em lote, indicador do baú superior e estado visual, finalização do resgate dos baús, painel histórico (futuro).

### Sistema de reinos
- (preencher status)

### Fila de Metins
- (preencher status)

## 3. Pendências globais (ordem de prioridade)

1. Empacotar root/uiscript, compilar cliente/servidor e testar arraste, limite 50%, buffs, especiais, assinatura premium ativa/expirada, blends e as doze posições.
2. Validar o VNUM e o tipo local do Medal of the Dragon; a source atual confirma as capas da coragem (70038, 70057 e 76007), mas não contém referência ao medal.
3. Não importar busca, alvo, movimento, alcance ou timers do controlador V2.

## 4. Problemas conhecidos / armadilhas

- Struct de pacote deve ser idêntica no servidor e no cliente (tamanho e ordem).
- `Goto()` não é pathfinding e não envia pacote sozinho; `Sync()` não verifica colisão no trajeto.
- `Attack()` chama `IS_SPEED_HACK`: respeitar `GET_ATTACK_SPEED()` para evitar falso positivo.
- `GetMobBattleType()` retorna melee para jogador: ataque à distância exige `FlyTarget()` + `Shoot(bType)` com `bType` confirmado no cliente.
- A data `srv1_account.account.premium` é carregada no login e enviada no pacote interno DB→game; Auto Hunt também atualiza o prazo ao ativar. A expiração é comparada com o relógio atual.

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
- O slot de skills recebeu dimensão explícita e foram adicionadas mensagens de feedback. Em teste do usuário, porém, a skill não acionava ataque e a poção não era exibida; essas funções ficam suspensas enquanto a interface é refeita.
- A tentativa de callback anterior foi substituída por uma etapa visual limpa baseada na UI oficial; reconectar arraste/configuração depois de validar visualmente o layout.

### 2026-11-30 — Auto Hunt (layout baseado no oficial)
- Pesquisada a página oficial da Wiki Gameforge e conferida a imagem da janela Auto-Hunt (249x485): grades de skills e poções em duas linhas de seis, valor sob cada slot, cinco opções e botões inferiores Save/Start/Stop.
- Criado `uiscript/autohunt.py` nesse arranjo, com controles traduzidos para português; `root/uiAutoHunt.py` agora carrega esse layout pelo `PythonScriptLoader` do cliente.
- Na etapa inicial, slots/opções/botões eram apenas visuais; a etapa seguinte começou a conectar skills e corrigir a base gráfica dos slots.

### 2026-12-01 — Auto Hunt (slots e skills)
- Causa dos slots invisíveis confirmada no `ui.PythonScriptLoader`: `type: slot` não desenha base sem a chave `image`; adicionada a imagem padrão `Slot_Base.sub` nas grades.
- `root/uiAutoHunt.py`: arraste de skills, desenho dos ícones/tooltips, remoção de seleção, toggle Habilidades e envio dos VNUMs por `/auto_hunt skill` ao iniciar.
- O limite server-side foi ampliado de 6 para 12 skills ofensivas para corresponder à grade oficial 2x6. Ataques continuam usando pacote de skill nativo do client.
- Build e teste pendentes; validar visibilidade, configuração, toggle e uso em combate. Poções permanecem pendentes.

### 2026-12-01 — Auto Hunt (itens e assinatura temporária)
- Feito: `root/uiAutoHunt.py` conecta a grade de 12 itens ao arraste da mochila, mostra 50 para cura e a duração do item para buffs; o toggle Poções controla o envio da configuração. `PythonItemModule.cpp` exporta `USE_POTION_CONTINUE`.
- Servidor: `CAutoHunt` armazena 12 células, usa cura abaixo de 50% de HP/SP, aguarda affect ausente para buffs e despacha especiais uma vez por sessão via caminho nativo `SendItemUsePacket` do cliente. Itens automáticos exigem item 30182 no inventário; ele não é consumido.
- Verificado na source: tipos/subtipos de itens, affects de recuperação contínua, rotina de capas da coragem 70038/70057/76007 e fluxo cliente `SendItemUsePacket`. A source pesquisada não cita Medal of the Dragon.
- Compilação/teste: não realizados; precisam ocorrer na VM e no client. Confirmar o tipo/VNUM local do Medal of the Dragon antes de validar esse item específico.
- Próximo passo: compilar cliente e servidor, testar assinatura, slots, curas, poção verde e capa da coragem; então confirmar o Medal of the Dragon pelo item_proto local.

### 2026-12-01 — Auto Hunt (ITEM_BLEND e assinatura premium)
- Feito: Auto Hunt aceita `ITEM_BLEND`; UI mostra a duração dos sockets, servidor evita reutilizar enquanto `AFFECT_BLEND` (ou o bloqueio nativo de resistência mágica) estiver ativo e aciona o uso pelo fluxo nativo.
- Assinatura: trocada a verificação do item temporário 30182 pelo `account.premium` datetime; game consulta `UNIX_TIMESTAMP(premium)` no login, transmite a expiração no pacote interno game↔db e `CAutoHunt` exige data futura para configurar e usar itens. Sem mudanças no protocolo do client ou no schema.
- Suposição: `account.premium` armazena o instante de expiração; `NULL`/data passada significa sem assinatura. Mudanças antecipadas na coluna serão observadas após novo login; a expiração é respeitada sem relog.
- Compilação/teste: não realizados; recompilar game e db server e validar blends e estados de assinatura.

### 2026-12-02 — Auto Hunt (filtro de nível dos monstros)
- Implementado filtro relativo ao nível do personagem: padrão de −15/+15; limites ajustáveis de −100 a 0 e de 0 a +100 em passos de 5.
- Interface: seta ao lado de **Atacar** abre painel com os botões para ajustar os níveis mínimo e máximo.
- Cliente envia as opções ao iniciar via `/auto_hunt levels <filtro> <somenteMetins> <mínimo> <máximo>`; os dois primeiros valores são 0/1.
- Busca e validação: **Atacar On** aplica a faixa aos mobs e Metins; **Atacar Off** aceita qualquer nível. **Somente Metins On** exclui mobs comuns, mesmo com o filtro de nível desligado.
- Compilação e teste no jogo não realizados. Testar On e Off; com On, validar personagem nível 75 contra mobs e Metins nos limites 60–90 e fora deles; com Off, validar qualquer nível.
- A fila de Metins existente fica no cliente (CPythonPlayer e root/metinqueue.py), enquanto o Auto Hunt seleciona alvos no servidor; a integração futura deve priorizar o VID da fila existente, sem duplicar a fila.
- Corrigido o bloqueio de ataques manuais durante Auto Hunt: filtros restringem apenas a seleção automática; o pacote de ataque normal do jogador segue a validação nativa do servidor. Ataque manual fora do alvo automático passa a ser prioridade até o alvo morrer ou ficar inválido, e então a busca filtrada retoma. Compilação e teste ainda pendentes.
- Foco (concluído e validado no client): alcance configurável de 3 a 30 metros (100 unidades de coordenada por metro); Off preserva o raio automático anterior de 30 m. Busca, alvos manuais e perseguição são limitados ao raio enquanto Focus está On. O cliente desenha uma faixa azul ciano pulsante sobre o terreno durante o foco e por três segundos ao alterar o valor. Renderização confirmada no jogo; a posição 3D usa Y invertido em relação à coordenada lógica do personagem. Logs temporários de diagnóstico removidos após a validação.
- Premium Auto Hunt (implementação local, compilação pendente): ao iniciar, consulta `UNIX_TIMESTAMP(premium)` pelo ID da conta e atualiza o prazo na sessão; configurar/executar skills e configurar/usar itens exige premium ativo. Ataque automático básico segue disponível sem premium.
- Ressurreição Auto Hunt (implementação local, compilação pendente): opção premium envia o comando nativo `restart_here` quando o limite do servidor permite; o personagem revive no mesmo local e o evento Auto Hunt continua ativo.

### 2026-12-02 — Auto Hunt (premium para skills e atualização ao ativar)
- Feito: `CAutoHunt::RefreshSubscription()` consulta `srv1_account.account.premium` ao ativar; configurar/executar skills, assim como configurar/usar itens, exige assinatura ativa. `/auto_hunt start` informa no chat o estado premium atualizado.
- Confirmado na source: `DBManager` conecta ao banco configurado em `db_db[0]`; o ItemShop já consulta `srv1_account.account` com nome totalmente qualificado. O login carrega `UNIX_TIMESTAMP(premium)` e envia a expiração à sessão.
- Decisões: manter ataque básico Auto Hunt disponível sem premium; restringir a camada premium às skills e itens; falha na consulta limpa o prazo em memória, bloqueando recursos premium, sem impedir o ataque básico.
- Compilou/testou na VM: não; aguarda compilação do game e testes com assinatura ativa/expirada e compra durante sessão.
- Próximo passo: compilar o game; ativar após compra sem relogar; repetir sem premium e confirmar bloqueio de skills/itens e continuidade do ataque básico.

### 2026-12-02 — Auto Hunt (correção do schema premium)
- Feito: corrigida a consulta de atualização ao ativar para ler `srv1_account.account`; o log agora inclui o código de erro SQL se a consulta falhar.
- Causa identificada: `DBManager` usa `db_db[0]`, configurado para o banco de jogadores, portanto `FROM account` sem schema consultava o banco incorreto.
- Compilou/testou: não; validar na VM ativação com `premium` futuro e NULL/passado.

### 2026-12-02 — Auto Hunt (renascimento automático)
- Feito: opção **Reviver** ligada ao servidor; habilitação exige premium, e a execução usa o comando nativo `restart_here` após o limite nativo de 10 segundos. Sem opção ou premium, a morte encerra o Auto Hunt como antes.
- Confirmado na source: `do_restart` aplica as regras de mapa/dungeon/penalidade e `SetPosition(POS_STANDING)` cancela `m_pkDeadEvent`; evento Auto Hunt pode continuar durante morte e retomar após renascimento.
- Compilou/testou: não; validar com premium ativo/inativo, morte comum e mapa com regras especiais.

### 2026-12-03 — Auto Hunt (preparação de buffs ao iniciar e após reviver)
- Feito: `CAutoHunt::PrepareConfiguredEffects()` verifica as skills configuradas com `SKILL_FLAG_TOGGLE` e itens `ITEM_BLEND` com efeito ativo. Se algum efeito estiver ausente, despacha pela rota normal do client e mantém a caça suspensa até o servidor observar os affects.
- A verificação ocorre no começo do Auto Hunt e em cada ciclo após ressuscitar; a limpeza nativa de affects na morte faz os buffs/blends ausentes serem reaplicados antes do próximo ataque. Skills usam o cooldown configurado, e cada blend enviado fica em espera por 5 segundos antes de nova tentativa para evitar consumo repetido.
- Diagnóstico após o teste: o cliente não limpava o alvo/ataque automático quando recebia ações de skill/item com VID zero; a animação/ação pendente podia impedir o uso. `RecvAutoHuntAttackPacket()` agora limpa o alvo antes de tratar VID zero. Pedidos de skill/item ficam enfileirados no cliente até o ator poder agir; para skills toggle, o servidor espera o intervalo configurado e verifica o affect antes de reenviar, evitando desligar um buff ativo.
- Arquivos: `Binary & S-Source/Server/game/src/autohunt.cpp/.h` e `Binary & S-Source/Client/UserInterface/PythonNetworkStreamPhaseGameActor.cpp`. Sem mudança de formato do pacote.
- Compilação e teste: não realizados. Recompilar game e client. Validar início com Lamina/Defesa Superior/Armadura do Shura desligadas, início com efeitos já ativos, blend configurado com/sem efeito, e morte/renascimento com **Reviver**. Confirmar que não há ataques durante a preparação e que primeiro ataque só ocorre após os efeitos aplicáveis aparecerem.

### 2026-12-03 — Auto Hunt (fila de ações e persistência)
- Ajustado o cliente para enfileirar pedidos de skill/item recebidos enquanto o ator não pode agir (`CanAct()` falso ou skill em execução); o `Update()` tenta novamente a cada 250 ms e não perde skills diferentes que cheguem enquanto a primeira espera. Os pedidos duplicados são consolidados e expiram após 10 s sem renovação.
- Novo identificador de pacote `AUTO_HUNT_ACTION_STOP` limpa a fila em parada, morte, stun ou durante warp sem encerrar o ciclo server-side; alvo vazio continua sendo distinto de parar o Auto Hunt. Isso impede o descarte silencioso de item quando `SendItemUsePacket` retorna sucesso mesmo sem enviar por ator ocupado.
- Botão **Salvar** grava settings, skills, itens e estado de retomar usando quest flags do personagem. Iniciar também grava a configuração com retomada ligada; **Parar** desliga só a retomada. No login, a configuração é carregada depois da posição de entrada, e o ciclo recomeça se estava ligado. Durante warp o evento fica pausado e retoma ao concluir.
- O client mantém logs de diagnóstico para pacote recebido, ação enfileirada, enviada e expirada. O vídeo compartilhado não abriu neste ambiente; as mudanças foram orientadas pelo relato e pela inspeção das rotas de pacote e uso nativo.
- Compilação e teste no jogo: pendentes. Recompilar cliente e game; validar skills em espera de movimento/animação, blends e poções, botão Salvar após relogar, Auto Hunt ativo após relogar, e teleport no mesmo mapa/entre mapas. Conferir `syserr` do game e `syserr`/log do cliente para as mensagens `AutoHunt`.

### 2026-12-03 — Auto Hunt (recarga de skills editável)
- O valor abaixo de cada skill passou a ser um campo numérico editável em segundos. Ao arrastar uma skill, o padrão continua vindo do cálculo nativo da skill e da velocidade de lançamento; o jogador pode ajustar de 1 a 3600 segundos.
- UI envia VNUM e recarga ao servidor por slot; servidor usa o valor informado para `m_skillCooldowns`, tanto no ciclo normal quanto ao preparar/religar buffs toggle, e utiliza o cálculo nativo quando o comando antigo não informa recarga. O affect segue impedindo que um buff toggle seja ativado novamente enquanto está ligado. A recarga personalizada também é salva em quest flags e enviada ao cliente na restauração das configurações.
- Compilação/teste não realizados. Validar Lamina (padrão observado de 57s) e Fúria (106s), mudar valores para intervalos curtos, salvar/relogar e confirmar que os valores permanecem e que os usos seguem o intervalo ajustado.

### 2026-12-03 — Auto Hunt (diagnóstico de skills e ressincronização após teleport)
- Adicionados logs no cliente para associação VNUM/slot, nível e grau local, bloqueio `NOT_YET_LEARN`, validação nativa, jogador ocupado, resultado do envio e ações que aguardam `CanAct()`. Tentativas da fila agora ocorrem a cada 1 segundo para manter os logs legíveis.
- Adicionados logs no servidor ao salvar/carregar configuração e ao solicitar uma skill, incluindo VNUM, alvo, nível e resultado do `CHARACTER::UseSkill`. Isso permite distinguir ausência de pedido, rejeição local do client e rejeição pelo servidor.
- Ao completar o teleport, `WarpEnd()` chama `CAutoHunt::SyncClientState()` e reenvia `AutoHuntConfig` e `AutoHuntStatus 1`; a saída do estado pausado também tem uma ressincronização de segurança. Isso recompõe os slots mesmo quando a limpeza de estado do client ocorre entre pulsos, sem depender da janela Auto Hunt estar aberta.
- Compilação e teste não realizados. Ao testar, observar `AutoHunt skill rejected/attempt/blocked/result` no log do client e `AUTO_HUNT skill request/skill packet/save/load/resume` no log do game. Confirmar primeiro o caso da Lâmina configurada com 1 segundo; depois salvar, teleportar e conferir se os slots/cooldowns reaparecem.
- Retorno posterior identificou duas causas antes da execução: o client em uso reportou `Unknown Server Command AutoHuntConfig` (o `root/game.py` deste checkout já possui o handler, então o root empacotado no client precisa ser atualizado) e o game registrou `skills=0`. A interface envia `/auto_hunt skill` antes de `/auto_hunt start`, mas esses comandos consultavam `GetAutoHunt()` e não criavam estado quando ainda não existia. O handler passou a chamar `CreateAutoHunt()` nos comandos de configuração e salvar, e registra cada comando de skill recebido.
- No retorno seguinte, o servidor registrou o comando de skill com premium ativo, mas ainda não havia confirmação se `SetSkill` aceitou o VNUM; agora `SetSkill` registra aceitação ou motivo detalhado da rejeição. No client, a restauração após teleport podia descartar skills e cooldowns se `GetSkillSlotIndex()` falhasse enquanto a tabela local ainda era reconstruída. `uiAutoHunt.py` agora mantém os VNUMs/cooldowns recebidos e tenta associá-los novamente via `game.py` até os slots nativos estarem disponíveis. Reempacotar também `root/uiAutoHunt.py` e `root/game.py`.
- O log da tentativa `vnum=4 flags=8` revelou `SKILL_FLAG_SELFONLY` (bit 3) no `skill.h`; a lista permitida reconhecia apenas ataque ou toggle. A elegibilidade agora inclui skills self-only que apliquem affects, e o preparador/controle anti-repetição também as trata como buffs. Assim Blade/Aura de Espada pode ser acionada antes do combate e não será reaplicada enquanto o affect existir. Validar com vnum 4 e outras skills self-only de buff após compilar `autohunt.cpp`.

### 2026-12-03 — Auto Hunt (perfis de configuração)
- Implementados cinco perfis por personagem para salvar e alternar a configuração do Auto Hunt. Cada perfil armazena opções de ataque/filtro, foco, reviver, habilitação e slots de skills com cooldown editável, além da habilitação e slots de poções/itens.
- Os perfis usam quest flags com prefixos compactos `ah.pN.*`, sem alteração no schema do banco. O botão Salvar grava o perfil selecionado; o ComboBox lista perfis vazios/salvos e Carregar aplica o perfil selecionado com o Auto Hunt parado. Os comandos internos recebem índices visíveis de 1 a 5.
- A compilação e o teste em jogo não foram executados. Validar salvar dois perfis diferentes, relogar, carregar cada um e conferir skills/cooldowns, itens, opções e retomada da configuração selecionada.
- Arquivos desta etapa: `Server/game/src/autohunt.cpp`, `Server/game/src/autohunt.h`, `Server/game/src/cmd_gm.cpp`, `root/uiAutoHunt.py`, `root/interfacemodule.py`, `root/game.py` e `uiscript/autohunt.py`. Sem alterações em C++ do client.

### 2026-12-03 — Auto Hunt (nomes, lista dinâmica e valores de itens)
- Perfis agora aceitam nome editável de até 16 bytes e a lista suspensa exibe somente os perfis salvos, além de uma ação para criar novo. Ao selecionar um perfil ele é carregado; Salvar atualiza/renomeia o selecionado ou grava no primeiro espaço livre. Limite por personagem ampliado para 10 perfis.
- Campo de cada slot de item tornou-se editável. Poções de HP/SP usam o valor como percentual de disparo (1–100); blends e itens de efeito usam o valor em segundos (1–3600), aplicado como intervalo mínimo entre usos quando o efeito não está ativo. Valores e nomes são persistidos no perfil e enviados na sincronização `AutoHuntConfig`/`AutoHuntProfiles`.
- Compilação e teste em jogo pendentes. Validar nome com espaços/caracteres locais, criar vários perfis, selecionar para carregar, renomear/atualizar, relogar e verificar os valores dos itens. Testar poção HP/SP com limiares diferentes e blend/efeito com intervalo curto.
- Arquivos: `Server/game/src/autohunt.cpp`, `Server/game/src/autohunt.h`, `Server/game/src/cmd_gm.cpp`, `root/uiAutoHunt.py`, `root/interfacemodule.py`, `uiscript/autohunt.py`. Sem alterações em C++ do cliente nesta etapa.

### 2026-12-03 — Auto Hunt (runtime sem codec hexadecimal)
- O runtime Python do client não fornece o codec `hex`; removidas as chamadas `.decode("hex")` e `.encode("hex")` do fluxo de nomes de perfis. Codificação/decodificação hexadecimal agora é feita manualmente, mantendo o protocolo com `AutoHuntProfiles` e `profile save`.
- Validado por busca estática que não restam chamadas ao codec no `root/uiAutoHunt.py`; compilação/teste no client pendentes. Reempacotar o root e testar receber a lista e salvar um perfil com nome.
- Arquivo: `root/uiAutoHunt.py`.

### 2026-12-03 — Auto Hunt (perfil visível e slots de item esgotados)
- O ComboBox dos perfis agora recebe `Show()` na criação e ao reconstruir a lista, para não ficar apenas com o texto padrão escondendo os perfis recebidos.
- O client atualiza ícone e quantidade dos slots de item periodicamente. Ao esgotar um stack, remove a associação local e envia `item_clear`; o game também remove células inválidas, atualiza a configuração persistida e sincroniza o client. Valor numérico zero no campo também remove o item; slots vazios exibem 0.
- Migração versão 2 recalcula valores antigos genéricos de 50 segundos para a duração real do item no proto/socket; cura HP/SP permanece configurada em percentual. Valores explicitamente salvos depois desta versão são preservados.
- `git diff --check` sem erros de espaço. Compilação e teste de jogo pendentes. Recompilar game e empacotar root/uiscript; validar exibição da lista, atualização de stack, remoção ao zerar, duração de blend/efeitos e limiar de cura.
- Arquivos: `Server/game/src/autohunt.cpp`, `Server/game/src/autohunt.h`, `Server/game/src/cmd_gm.cpp`, `root/uiAutoHunt.py`.

### 2026-12-03 — Auto Hunt (intervalo da capa da coragem)
- `UNIQUE_ITEM_CAPE_OF_COURAGE` (VNUM 70038) agora repete o uso conforme o campo editável do slot, com padrão de 5 segundos. O servidor não a marca como item `USE_SPECIAL` de uso único; os outros itens especiais mantêm a regra anterior.
- Configurações antigas com o padrão anterior de 1 segundo são migradas para 5 segundos. O comando sem intervalo também aplica 5 segundos somente à capa e preserva 50 para os demais itens.
- Arquivos: `Server/game/src/autohunt.cpp`, `Server/game/src/autohunt.h`, `Server/game/src/cmd_gm.cpp`, `root/uiAutoHunt.py`. Compilação e teste ainda pendentes.
- Buffs: a implementação existente já detecta skills de buff toggle/self-only, usa `CanUseSkill()` para validar a classe e reaplica affects ausentes ao iniciar/ressuscitar. O escopo pedido para buffs de outras classes precisa ser esclarecido antes de alterar essa regra.
### 2026-12-03 — Auto Hunt (buffs Dragon Shaman)
- Adicionadas opções separadas para Bênção (SKILL_HOSIN/94), Poder Reflectivo (SKILL_REFLECT/95) e Ajuda do Dragão (SKILL_GICHEON/96), salvas na configuração geral e em cada perfil por máscara de bits.
- Para personagens exceto Shaman Dragão (JOB_SHAMAN, skill group 1), o servidor aplica as skills nativas em Perfect Master (nível 40) com a lógica/cooldown calculados pelo `skill_proto`; após morrer/expirar o affect, a preparação tenta religar antes de retomar ataques. A skill level temporária é restaurada imediatamente após o cast e não altera a árvore salva do personagem. Shaman Dragão é bloqueado para evitar duplicar a própria camada de buffs.
- Interface acrescenta três botões e sincroniza a máscara no `AutoHuntConfig`; o painel cresceu verticalmente para acomodá-los.
- Arquivos: `Server/game/src/autohunt.cpp`, `Server/game/src/autohunt.h`, `Server/game/src/char_skill.cpp`, `Server/game/src/cmd_gm.cpp`, `root/uiAutoHunt.py`, `uiscript/autohunt.py`. Compilação e teste em jogo pendentes.