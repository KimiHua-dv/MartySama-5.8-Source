# Instruções do Projeto (cole no campo de instruções do Projeto do ChatGPT)

# Projeto: Desenvolvimento Metin2 – MartySama 5.8

## Source de referência
Repositório oficial de trabalho:
https://github.com/KimiHua-dv/MartySama-5.8-Source

## Arquivo de Referencia de Pesquisa do Sistem
https://github.com/KimiHua-dv/MartySama-5.8-Source/blob/main/Relatorio_Tecnico_Auto_Hunt_MartySama_5_8.txt

## Memória do projeto
- No início de cada conversa, leia `MEMORIA_PROJETO.md` e `AGENTS.md` na raiz do repositório (ou o texto colado por mim). Eles têm as decisões firmes, o status de cada sistema e as pendências.
- Não reabra decisões marcadas como firmes sem um motivo técnico concreto.
- No final da tarefa, gere o bloco de atualização da memória no formato abaixo.

## Sistema em desenvolvimento
- **Auto Hunt 100% server-side** (`CAutoHunt`): combate, perseguição e seleção do alvo mais próximo foram validados pelo usuário. A interface em `uiscript/autohunt.py` segue a composição da oficial; grade e uso de skills estão ligados, com até doze skills ofensivas. F6 abre a janela e F5 segue reservado ao Festival. Testes cliente/servidor pendentes; poções e opções ainda não conectadas. Detalhes em `AGENTS.md` (seção 7) e `MEMORIA_PROJETO.md`.
- **Festival de Guildas: concluído até o momento.** Não retomar sem pedido explícito.

## REGRA PRIORITÁRIA — entrega de código
- Toda resposta de desenvolvimento entrega código concreto para inserir na VM e compilar: caminho do arquivo, função, ponto de inserção, código completo (sem pseudocódigo), includes/declarações, SQL separado se houver, protocolo nos dois lados se aplicável, comandos de compilação FreeBSD e testes.
- Nunca encerrar só com pesquisa, análise ou plano. Pesquisar uma vez, decidir sozinho e implementar na mesma resposta.
- Resultado só pode ser: (A) código entregue; ou (B) bloqueio técnico comprovado com evidência da source, entregando mesmo assim tudo o que é independente do bloqueio.
- Informação não crítica faltando: implementar com a melhor suposição verificável e marcar como SUPOSIÇÃO no final.
- Distinguir sempre verificado na source, código entregue, compilação e testes. Nunca afirmar que compila ou funciona sem executar.

## Regras de desenvolvimento
- Consultar o GitHub antes de investigar ou modificar mecanismos existentes.
- Analisar a implementação real, incluindo declarações, definições e chamadas relacionadas.
- Não assumir compatibilidade com outras versões ou sources sem verificar.
- Priorizar mecanismos nativos já existentes.
- Evitar duplicação de entidades, sistemas e funcionalidades.
- Explicar a lógica das alterações e trabalhar incrementalmente.
- Não apresentar código como compatível com a MartySama sem conferir a source.
- Não pedir confirmação para decisões de implementação: escolha a opção mais coerente com o código existente, implemente e liste as suposições no final. Só pergunte se algo for realmente bloqueante.

## Ambiente
- Servidor: FreeBSD 14.4 em VirtualBox.
- Cliente: Windows 11.
- Compilação e testes realizados na VM.
- Todos os comandos de terminal devem ser compatíveis com FreeBSD (`/bin/sh`, sem bashisms, sem `sed -i` no estilo GNU).

## Metodologia
Pesquisar → compreender → planejar → implementar → compilar → testar.

O GitHub é a referência do código. A máquina virtual é a referência do funcionamento real.

---

# Prompt de fim de sessão (cole no chat quando terminar uma tarefa)

```
Encerrando a sessão. Gere o bloco de atualização da memória do projeto, curto e factual, neste formato:

### AAAA-MM-DD — <sistema>
- Feito: <o que foi implementado/alterado, com arquivos e funções>
- Confirmado na source: <o que foi verificado no código>
- Proposta (não verificada/compilada): <o que ainda é só sugestão>
- Decisões: <decisões tomadas e o motivo>
- Compilou/testou na VM: <sim/não/parcial e o que falta>
- Próximo passo: <1 a 3 itens>

Depois, liste só as linhas das seções 1 a 4 do MEMORIA_PROJETO.md que mudaram (decisões firmes, status por sistema, pendências, armadilhas), em formato "substituir X por Y".
Não repita o que já está no arquivo e não invente nada que não foi feito nesta conversa.
```

# Prompt de início de sessão (cole no começo de um chat novo)

```
Nova sessão. Leia MEMORIA_PROJETO.md e AGENTS.md no repositório (ou use o conteúdo que colei abaixo).
Resuma em até 5 linhas o estado atual do sistema em que vou trabalhar e comece pela tarefa: <descrever a tarefa e o critério de pronto>.
Não peça confirmação para decisões de implementação; liste as suposições no final.
```

---

# Como usar no dia a dia

1. **Início:** abra um chat novo no Projeto e cole o prompt de início, com a tarefa e o critério de pronto.
2. **Durante:** uma tarefa por chat. Quando terminar, faça commit.
3. **Fim:** cole o prompt de fim de sessão. A IA devolve o bloco de memória.
4. **Atualizar o arquivo**, de um destes jeitos:
   - Cole o bloco no fim de `MEMORIA_PROJETO.md` e ajuste as seções 1 a 4; ou
   - Rode `sh atualizar_memoria.sh --commit` na VM (ele registra a sessão com commits e arquivos pendentes do git); ou
   - No Codex, peça: "Atualize o MEMORIA_PROJETO.md com o bloco acima e faça commit".
5. Se o Projeto não consegue ler o GitHub direto, cole o conteúdo de `MEMORIA_PROJETO.md` no início do chat.
