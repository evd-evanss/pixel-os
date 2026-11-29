# Pixel OS

Um sistema Linux experimental para aprender, na prática, como um celular inicia, controla hardware e executa uma interface própria.

O laboratório nasceu em um **Samsung Galaxy Z Flip3, SM-F711B**, com base de firmware **F711BXXU2CVF1**. O sistema inicia pela partição **RECOVERY**, usa o kernel Linux original do aparelho e substitui o ambiente de inicialização por um `initramfs`, um PID 1 e uma interface escritos em C. A interface desenha diretamente por DRM/KMS; o Android Framework não é iniciado nesse caminho de boot.

Este repositório publica o **código do projeto, testes, ferramentas e explicações**. Kernel binário do fabricante, módulos `.ko`, firmware dos periféricos, imagens completas de partições, dados do telefone e chaves privadas ficam fora dele.

<p align="center">
  <img src="docs/images/pixel-home.png" alt="Home limpa do Pixel OS" width="230" />
  <img src="docs/images/pixel-apps.png" alt="Bandeja de aplicativos" width="230" />
</p>

*Prévias renderizadas pela interface real, com dados de demonstração. A animação está em [Pixel OS boot](docs/images/pixel-boot.gif).*

## Por onde começar

| Quero entender… | Leia |
|---|---|
| O que criamos e o que reutilizamos | [Arquitetura e camadas](docs/architecture.md) |
| Como o Wi-Fi passou a funcionar | [Wi-Fi, do rádio à interface](docs/wifi.md) |
| Quais comandos e códigos fizeram boot, tela e toque funcionar | [Passo a passo do laboratório](docs/hardware.md) |
| Como notas, arquivos e atualizações persistem | [Dados e atualizador](docs/storage-and-updates.md) |
| Por que o navegador precisou de serviços externos à GUI | [Navegador e runtime](docs/browser.md) |
| Como chegamos até aqui, incluindo os erros | [Diário de engenharia](docs/journey.md) |
| Para que o aparelho já pode servir | [Usos e limites](docs/uses.md) |
| Compilar e testar sem celular | [Guia de desenvolvimento](docs/build.md) |
| Ajudar no projeto | [CONTRIBUTING](CONTRIBUTING.md) e [roadmap](docs/roadmap.md) |

## Evolução para AIOS

A primeira base de tarefas, ferramentas e permissões está em desenvolvimento: [arquitetura, comandos, testes e limites](docs/aios/README.md). Esta etapa usa demonstrações locais determinísticas, sem modelo remoto nem cobrança. A integração futura de apps Android de IA está registrada em [decisões](docs/aios/decisions.md).

## Visão geral

```mermaid
flowchart TD
    A[Bootloader Samsung] --> B[Imagem RECOVERY]
    B --> C[Kernel Linux original + DTB/DTBO]
    C --> D[Nosso initramfs]
    D --> E[init próprio — PID 1]
    E --> F[Montagens e nós de dispositivos]
    E --> G[Console USB de desenvolvimento]
    F --> H[Drivers e firmware do aparelho]
    H --> I[GUI em C: DRM/KMS + evdev + sysfs]
    I --> J[Home, apps, notas, arquivos e configurações]
    F --> K[Serviços: Wi-Fi, DHCP, navegador e atualização]
    K --> I
```

Nosso código coordena essas peças. O agendamento de processos, a memória virtual, os sistemas de arquivos e a pilha de rede vêm do Linux; os drivers específicos são reaproveitados da base do aparelho. [O mapa de responsabilidades](docs/architecture.md) explica cada parte com links para o código.

## O que foi implementado

- Home limpa, bandeja de apps, navegação por `<` e `×`, boot com pixels formando **Pixel OS**.
- Fonte pixelada e fonte suave, importação de TTF/OTF, temas, papel de parede e tamanho de texto.
- Toque, botão lateral, navegação em arquivos por Volume ±, brilho e economia de energia.
- Bloqueio por gesto; sensor de dobra e tela externa com relógio, bateria e carregamento.
- Wi-Fi WPA2-PSK, DHCP/DNS e estado de conexão na interface.
- Notas, arquivos, cópia/movimentação/renomeação, Lixeira e transferência USB.
- Leitor HTML/HTTPS e integração experimental com Dillo/Xvfb.
- Estatísticas observadas de bateria e atualizador com assinatura, backup e conferência da RECOVERY.

As confirmações de hardware e o que ainda está pendente estão em [Estado de validação](docs/status.md). Não há suporte validado a chamadas, SMS, câmera, áudio, Bluetooth ou aplicativos Android. Suspensão profunda e o navegador gráfico ainda exigem trabalho. O relógio precisa ser acertado após certos boots para HTTPS funcionar; a sincronização automática está no roadmap.

## Experimente sem gravar um aparelho

```sh
python3 -m pip install -r requirements-dev.txt
make check
make preview
```

As imagens são geradas em `build/preview/`. Esses comandos não abrem o USB do telefone nem gravam partições. Para compilar os executáveis ARM64:

```sh
# Zig 0.17.1 foi a versão usada no laboratório.
make build-core
```

O build para hardware exige componentes locais obtidos da base correta do dispositivo. [O guia](docs/build.md) separa compilação, montagem do ramdisk, criação de candidato e instalação; nenhum alvo do Makefile grava automaticamente um celular.

## Dá para usar para alguma coisa?

**Sim: como laboratório de Linux embarcado e como aparelho de funções simples.** Já temos notas locais, arquivos, relógio, leitura web básica e instrumentação de bateria. Um painel local de rede, um quiosque para conteúdo simples ou um terminal de automação são evoluções possíveis, com as adaptações descritas em [Usos](docs/uses.md). O caminho atual é experimental: privilégios de root, armazenamento em cache e ausência de isolamento entre apps precisam ser considerados antes de guardar dados importantes ou expor serviços.

## Contribua

Issues, perguntas técnicas e PRs são bem-vindos. É possível contribuir com documentação, testes, acessibilidade e interface sem possuir o Flip3. Portes de hardware devem trazer um perfil separado e evidências de teste, sem imagens nem dados do fabricante. Veja [CONTRIBUTING](CONTRIBUTING.md), [SECURITY](SECURITY.md) e [licenças](THIRD_PARTY.md).

O código original é MIT; componentes de terceiros mantêm seus avisos e licenças. O projeto é independente e não tem vínculo com Samsung, Google ou outros projetos que usem nomes semelhantes.
