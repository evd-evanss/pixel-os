# Boot, tela, toque, botões e dobra

## Uma imagem compatível antes de uma interface

Começamos preservando kernel, DTB e DTBO da recovery original. O `initramfs` é um arquivo CPIO comprimido que fornece `/init`, programas, bibliotecas e arquivos iniciais ao kernel. Ele não é uma instalação convencional em uma partição raiz Linux.

[build_recovery_candidate.py](../tools/build_recovery_candidate.py) remonta um candidato com as ferramentas AOSP e compara os componentes preservados. O perfil observado usa cabeçalho de boot v2 e RECOVERY com 100663296 bytes. AVB e o estado de desbloqueio precisam ser compatíveis; a experiência original já dependia de desbloqueio e VBMETA experimental. Esses arquivos não são publicados aqui.

## Vídeo: DRM é uma API de display

Neste contexto, **DRM** significa *Direct Rendering Manager*. KMS significa *Kernel Mode Setting*. A GUI consulta conectores, modos, CRTCs e planos; cria um dumb buffer, mapeia memória e escreve pixels em software. Depois faz um commit atômico para o controlador apresentar o buffer.

Um conector virtual com resolução grande apareceu antes do painel verdadeiro. Foi necessário escolher o DSI correto. A tela interna observada é 1080 × 2640; a externa, 260 × 512. Uma sequência inicial de desligar o painel e apresentar novamente foi importante para a tela interna funcionar após boot limpo.

Código: [gui.c](../src/gui.c), [drm_atomic.h](../src/drm_atomic.h) e [fold_display.h](../src/fold_display.h). A referência geral é a [UAPI DRM/KMS](https://docs.kernel.org/gpu/drm-uapi.html). O desenho do Pixel OS não depende de Android SurfaceFlinger.

## Toque e botões

O controlador de toque precisava dos módulos originais `sec_*` e `stm_ts`, mais o arquivo `fts9cu80f_b2.bin`. A versão de firmware observada já correspondia à do controlador; o objetivo era disponibilizar o arquivo e iniciar o driver, não forçar uma atualização do chip.

Depois disso surgem eventos em `/dev/input/event*`. A GUI usa evdev: acompanha slots multitouch, coordenadas e `SYN_REPORT`, converte a faixa informada pelo driver para coordenadas da interface e ignora eventos de touchpad/proximidade na tela principal.

Os códigos de power e volume são tratados em userspace. O lateral liga/apaga a tela e abre Energia ao segurar; Volume ± permanece navegação em Arquivos e não controla brilho. Isso não altera a lógica dos botões de emergência do PMIC/bootloader.

## Brilho e bateria

O caminho funcional da tela interna é `/sys/class/backlight/panel0-backlight/brightness`, com máximo observado de 510. Outros nós existiam, mas não eram controles válidos para aquele painel. `actual_brightness=0` não correspondia necessariamente a uma tela apagada; usamos observação e o controle efetivamente funcional.

A bateria fornece `capacity`, `status`, `temp`, `voltage_now` e `health`. A UI traduz `Charging`, `Full` e outros estados, distingue carregando de carga completa e consulta a alimentação USB/AC/sem fio. Não deduzimos saúde percentual só porque capacidade nominal e de projeto coincidem. `current_now` da base apresentou uma convenção diferente da unidade usual; não o mostramos como se fosse uma leitura validada de corrente.

## Dobra e tela externa

O input `flip` oferece `SW_LID`; na base testada, o sysfs `hall_ic/flip_status` retorna **1 para aberto**. Confirmamos esse sentido com o usuário, em vez de presumir a polaridade.

Ao fechar, apagamos a tela grande e apresentamos uma composição própria na externa. O display externo usa outro contexto de modo/buffer, compartilhando o descritor DRM; a composição é rotacionada para a orientação física. O relógio/bateria acende por 30 segundos e o lateral permite acender novamente. Ao abrir, a tela interna retorna ao bloqueio por gesto.

A fonte é parte da renderização em software. A variante pixelada permanece padrão; a suave usa um atlas Manrope com cobertura de pixels; fontes importadas são rasterizadas por FreeType em um processo limitado. A troca de fonte não reconfigura o painel.

## Recuperação e suspensão

O console USB ACM continua disponível em paralelo à GUI. Encontramos um caso de `hangup` em que manter o descritor antigo impedia novas leituras após reconectar; o PID 1 agora reabre `ttyGS0`. Filhos que não precisam do console recebem `/dev/null` em stdin.

O experimento de suspensão usa `freeze` e um alarme de reserva de 8 segundos. Não foi comprovado como sono profundo estável. A tela apagada, o processo dormindo e a plataforma entrando em baixo consumo são estados distintos; não os tratamos como equivalentes.

Referência de eventos: [Linux input event codes](https://docs.kernel.org/input/event-codes.html).
