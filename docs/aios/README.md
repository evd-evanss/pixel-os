# AIOS: primeira base executável

O Pixel OS começa a ganhar ferramentas reutilizáveis e tarefas com permissões. **Esta versão usa um executor determinístico de demonstração, não um modelo de IA.** Não tem chave de API, inferência local, cobrança ou envio de dados a provedores. A integração de um modelo continua pendente de escolha do usuário.

## O que foi implementado

Na home e na bandeja há uma entrada **AIOS**. Cada tarefa mostra suas permissões antes de executar:

- **Consultar bateria:** lê apenas o percentual oferecido pelo driver.
- **Listar documentos:** obtém até 50 nomes no primeiro nível; não recebe o conteúdo dos arquivos. A interface mostra a quantidade encontrada nesta versão.
- **Aplicar brilho 35%:** consulta bateria e permite exatamente esse alvo de brilho. Não concede controle geral do sistema.
- **Arquivo → Ações → AIOS:** lê somente o texto escolhido e cria uma cópia identificada como demonstração em `Documentos/AIOS`. Não produz um resumo de IA. O texto precisa ser UTF-8 e pequeno; o limite de leitura é 4095 bytes e o cabeçalho da cópia precisa caber nesse mesmo buffer.

A interface mostra preparação, execução, conclusão ou falha e oferece **Parar tarefa**. Parar não desfaz ações que já ocorreram. Fechar a tela da tarefa permite continuar usando a interface manual. Ainda não há gerenciador de múltiplas tarefas simultâneas nem uma lista de histórico na GUI.

## Separação de responsabilidades

```text
GUI: usuário escolhe tarefa e autoriza permissões
    → aios-run: mediador local com política fixa por tarefa
        ↔ canal IPC privado, herdado pelo executor
            → executor determinístico isolado
        → ferramentas: bateria, brilho, documentos e notas
```

Arquivos principais:

- [`aios_tools.h`](../../src/aios_tools.h): contrato C, validação de permissões e implementação das cinco ferramentas.
- [`aios_runtime.c`](../../src/aios_runtime.c): políticas, IPC, auditoria, prazo e supervisão.
- [`aios_sandbox.h`](../../src/aios_sandbox.h): redução de privilégios, limites e filtro de syscalls.
- [`aios_ui.h`](../../src/aios_ui.h): confirmação, estado e cancelamento na GUI.
- [`tools.json`](tools.json): catálogo legível dos contratos e limites.

O transporte atual é `AF_UNIX/SOCK_SEQPACKET`, com structs C de tamanho fixo. É uma ABI privada entre processos do mesmo build. **Ainda não é uma API JSON, HTTP, MCP ou um serviço exposto na rede.** O arquivo JSON descreve o catálogo; não é um parser de pedidos de modelos.

O executor não chama um shell. Para fazer algo, escreve uma solicitação no único canal herdado; o mediador confere versão, tamanho, capacidade concedida, escopo e quantidade de chamadas. O nome de um arquivo ou conteúdo lido não pode conceder novas permissões.

## O que o sandbox faz e o que não faz

No Linux ARM64/x86-64, o executor:

1. Fecha os descritores herdados, preservando somente o IPC.
2. Limita espaço de endereçamento a 32 MiB, CPU a 2 segundos, descritores a 16 e desabilita core dumps.
3. Se iniciou como root, faz `chroot` em uma pasta vazia, remove grupos suplementares e muda UID/GID para 65534.
4. Ativa `no_new_privs` e seccomp com arquitetura verificada. Permite somente leitura/escrita em descritores já abertos, fechamento, relógio, retorno de sinal e saída.
5. Testa no próprio processo se abrir arquivos e criar sockets retorna `EPERM`.
6. Só depois envia a mensagem de prontidão ao mediador. Antes dela nenhuma ferramenta é executada.

O mediador aceita até oito chamadas e supervisiona o processo com prazo de 15 segundos. Operações de armazenamento são síncronas: esse prazo não é uma garantia de interromper uma espera de I/O dentro do kernel.

Se qualquer etapa de isolamento falhar, a tarefa termina com **“Sandbox indisponível: nenhuma ferramenta executada”**. Não existe fallback que execute o agente como root sem filtro. No macOS, o sandbox desta implementação não é suportado; os testes das ferramentas e da UI funcionam, mas a execução isolada exige Linux.

**O mediador continua privilegiado** para usar sysfs e arquivos. O sandbox protege a fronteira do executor, não transforma todo o Pixel OS em um sistema com isolamento completo. O console USB continua administrativo. Não há instalação de plugins arbitrários ou execução de apps Android nesta versão. O suporte efetivo no kernel Samsung precisa ser confirmado no telefone antes de declarar validação de hardware.

## Escopo dos arquivos e registros

- Documentos são abertos a partir de um diretório fixado por descritor, com `openat` e `O_NOFOLLOW` em cada componente.
- Caminhos absolutos, `..`, componentes vazios e symlinks são recusados.
- A leitura de conteúdo exige correspondência exata com o caminho autorizado, além de arquivo regular e UTF-8 válido. FIFOs/dispositivos não são lidos como documentos.
- Notas são novas, publicadas sem sobrescrever arquivos existentes, dentro de `Documentos/AIOS`. O texto original permanece intacto.
- Cada tarefa tem uma pasta privada nova em `/persist/aios/task-*`, ou `/tmp/aios/task-*` quando não há persistência.
- `status.txt` registra o estado e `audit.jsonl` registra ferramenta, sucesso/falha e número da chamada. Não registra conteúdo de documentos, senha, chave ou prompt.
- A retenção e exclusão desses diretórios ainda precisam de uma interface; não há limpeza automática nesta versão.

O mediador é a autoridade das permissões. Por exemplo, o plano de brilho recebe o alvo 35; mesmo um pedido de 100, que cabe no limite geral da ferramenta, é negado nessa tarefa.

## Como compilar e testar

**No computador, dentro do clone:**

```sh
make check
make preview
make build-core
```

O preview novo está em `build/preview/aios.png`. Clicar em executar em um build `LAB_PREVIEW` apenas informa que é uma prévia; não executa ferramentas nem simula uma conclusão real.

Os testes de ferramentas usam arquivos temporários para verificar escopo, symlinks, UTF-8, limite de chamadas, alvo de brilho e criação sem sobrescrita. O teste de integração Linux compila `aios-run`, exercita o sandbox real e o fluxo leitura → nota pelo IPC, e verifica recusa de symlink.

**Exemplo no host Linux com pastas temporárias, sem hardware:**

```sh
mkdir -p build/tests
cc -O1 src/aios_runtime.c -o build/tests/aios-run
AIOS_DEMO_ROOT=$(mktemp -d)
mkdir -m 700 "$AIOS_DEMO_ROOT/documents" "$AIOS_DEMO_ROOT/job"
printf 'Uma anotação para testar.\n' > "$AIOS_DEMO_ROOT/documents/texto.txt"
build/tests/aios-run document "$AIOS_DEMO_ROOT/documents" \\
  "$AIOS_DEMO_ROOT/job" texto.txt
cat "$AIOS_DEMO_ROOT/job/status.txt"
cat "$AIOS_DEMO_ROOT/job/audit.jsonl"
```

O helper compilado para ARM64 entra no ramdisk por `make prepare-rootfs`, junto com a GUI. Compilar ou montar o ramdisk **não instala** no telefone. Esta etapa não prepara nem grava uma nova RECOVERY final. Consulte o [build do sistema](../build.md).

## Próximas etapas

1. Testar o sandbox e a interação visual em RAM no Flip, verificando os caminhos de falha e cancelamento.
2. Definir com o usuário provedor, custos e política de envio de documentos. Não configurar cobrança automaticamente.
3. Criar um adaptador de modelo fora do executor sem rede, com validação de respostas e limites; o texto produzido pelo modelo deve continuar sujeito ao mediador.
4. Substituir a demonstração de cópia por uma tarefa de resumo real, identificando claramente o processamento remoto.
5. Evoluir catálogo, persistência, histórico e concessões por documento.
6. Investigar no futuro um ambiente Android e uma ponte controlada para Grok, ChatGPT, Gemini e outros apps, conforme as [decisões registradas](decisions.md).
