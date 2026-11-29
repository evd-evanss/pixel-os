# Arquitetura: o que significa criar este sistema

## Camadas e autoria

Um celular depende de várias camadas antes de mostrar a primeira janela. Neste projeto criamos um ambiente Linux próprio para uma placa que já tinha suporte no kernel do fabricante. Isso permite aprender sobre um sistema real sem primeiro implementar do zero memória virtual, escalonador, USB e um driver de tela Qualcomm.

| Camada | Papel | Origem neste projeto |
|---|---|---|
| Boot ROM e bootloader | Inicializar a plataforma e selecionar o que carregar | Hardware/Samsung; não os reescrevemos |
| Imagem de recovery | Transportar kernel, ramdisk e metadados de boot | Formato existente; ferramentas AOSP remontam o candidato |
| Kernel Linux | Processos, memória, chamadas de sistema, arquivos e rede | Kernel original da base F711BXXU2CVF1 |
| DTB/DTBO | Descrever os dispositivos da placa ao kernel | Preservados da recovery original |
| Módulos `.ko` | Adicionar drivers ao kernel em execução | Módulos originais compatíveis com aquele kernel |
| Firmware de periféricos | Executar funções dentro de controladores, como rádio e toque | Arquivos específicos do fabricante, mantidos locais |
| PID 1 | Montar o ambiente, iniciar serviços e manter um canal de recuperação | [init_usb.c](../src/init_usb.c), [init.c](../src/init.c) e [ui_bootstrap.h](../src/ui_bootstrap.h) |
| Serviços | Associar ao Wi-Fi, obter IP, carregar páginas, atualizar | Programas Linux existentes e nossa integração em C/shell |
| Interface | Desenhar pixels, receber toque e organizar as telas | [gui.c](../src/gui.c) e os cabeçalhos de UI |

Um **driver** executa no kernel e conhece os registradores/protocolos do dispositivo. Um **firmware de periférico** é carregado para um controlador. Um **serviço em userspace** é um processo comum, como `wpa_supplicant`. São coisas diferentes, embora precisem cooperar.

## O caminho do boot

O builder lê uma recovery original fornecida localmente, mantém seu kernel/DTB/DTBO e troca o ramdisk. A linha de comando inclui `rdinit=/init`. Depois de iniciar o kernel, o Linux executa nosso `/init` como **PID 1**.

O PID 1 prepara `/dev`, `/proc`, `/sys` e configfs; configura um gadget USB ACM; inicia a GUI e oferece um console simples. Ele também recolhe processos filhos encerrados com `waitpid`, evitando acumular zombies. O console reabre `ttyGS0` depois de uma queda da conexão USB.

O kernel observado não oferecia o `devtmpfs` esperado. Por isso criamos nós de dispositivos a partir dos números major/minor publicados em sysfs. Um caminho como `/dev/input/event6` é uma porta para um driver; criar o nó não cria o hardware nem substitui o driver.

## Como os processos conversam

A GUI mantém o estado da tela e processa eventos de entrada. Tarefas lentas usam processos filhos: rede, leitura web, renderização de fonte e atualização. Pequenos arquivos em `/tmp` comunicam progresso; dados duráveis ficam em `/persist`.

Exemplos: `/tmp/wifi.state` contém uma mensagem de conexão; `/tmp/wifi.link` informa o estado associado/IP; `/tmp/update.state` descreve a gravação. O frontend consulta esses estados sem implementar uma segunda pilha de rede.

A ponte gráfica do navegador é uma exceção maior: compartilha um framebuffer de software com a GUI por `mmap` e recebe comandos por FIFO. O trabalho de tela do Pixel OS continua em DRM/KMS; Xvfb é usado apenas dentro do navegador gráfico.

## Limites arquiteturais atuais

A GUI é um processo com várias páginas, não um gerenciador genérico de janelas. Os “apps” nativos são módulos desse processo; o navegador e outros serviços podem executar fora dele. Não existe ainda um modelo de permissões ou sandbox de aplicações: os processos de sistema executam como root.

A base está ligada ao SM-F711B e ao layout observado. Alguns índices de partição ainda são específicos dessa base em `platform_mount.c`; portar exige revisar esses pontos. O projeto não implementa uma camada universal de suporte a celulares.

A evolução natural é tornar os perfis de placa explícitos, separar melhor serviços e interface e adicionar isolamento e supervisão. Uma experiência de escrever um kernel do zero pode existir em um laboratório separado, usando um emulador; não é a origem do kernel que está rodando no Flip3.
