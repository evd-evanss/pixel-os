# Como fizemos o boot, a tela, o toque, os botões e a dobra

Este capítulo é um roteiro de laboratório: **o que executei no computador, o que executei no telefone, qual código escrevi, o que observei e o que mudou depois**. Os comandos usam os caminhos atuais deste repositório.

Não temos uma transcrição completa de todos os terminais originais. O roteiro foi reconstruído a partir dos fontes, scripts de build, probes e registros do laboratório. Quando um comando abaixo é um equivalente didático ou uma ferramenta nova, isso está indicado. Não significa que cada linha foi executada literalmente nessa ordem no passado.

## 0. Em qual terminal cada coisa roda?

Usamos três ambientes diferentes. Misturá-los produz comandos que parecem certos, mas não funcionam:

| Rótulo neste capítulo | Onde roda | Exemplo |
|---|---|---|
| **Computador** | Terminal do macOS, dentro do clone do projeto | `zig cc ...` compila um programa ARM64 |
| **Console Pixel OS** | Terminal administrativo próprio do telefone, via USB | `info`, `cat /proc/version`, `run /tmp/probe` |
| **Shell do telefone** | BusyBox `/bin/sh`, iniciado por `run /bin/sh /tmp/script.sh` | `for`, pipes e redirecionamentos de um script |

O console `flip>` **não é um shell**. Ele é o laço C em [init.c](../src/init.c): reconhece comandos específicos, divide os argumentos de `run` por espaços e usa `execv`. Digitar `echo 200 > /sys/...` diretamente nele não funciona. `run` executa em segundo plano e grava stdout/stderr em `/tmp/run.log`; por isso precisamos consultar esse arquivo depois. O stdin dos filhos é `/dev/null` para não roubar os comandos do console.

O USB aqui é **serial ACM**, não ADB. `adb shell` não se conecta a este init. As instruções de USB pressupõem Pixel OS já inicializado; não conseguem conversar com um telefone em Download Mode.

### Preparar o computador

**Computador:**

```sh
git clone https://github.com/evd-evanss/pixel-os.git
cd pixel-os
python3 -m venv .venv
. .venv/bin/activate
pip install -r requirements-dev.txt
make check
make preview
```

`make preview` compila a GUI para o computador com `LAB_PREVIEW`. Ela desenha em memória e salva imagens em `build/preview`; ainda não está controlando uma tela de celular. `make check` executa os testes da interface com dados sintéticos.

Para usar os exemplos ARM64 seguintes, instale Zig e tenha `zig` no PATH. O laboratório usou a versão indicada no [guia de build](build.md).

### Como enviávamos programas pelo cabo

No macOS, com o USB do Pixel OS disponível:

```sh
ls /dev/cu.usbmodem*
```

Escolha a porta que apareceu para o telefone. Substitua o exemplo abaixo pela porta real:

```sh
export PIXEL_PORT=/dev/cu.usbmodemXXXX
python3 tools/serial_lab.py --port "$PIXEL_PORT" command info
```

O resultado deve conter Linux, arquitetura `aarch64`, versão do kernel e PID 1. Se não aparecer, pare nesta etapa: o transporte ainda não está pronto. Feche outros clientes que estejam usando a mesma porta.

Publicamos agora [serial_lab.py](../tools/serial_lab.py), **adaptado do script que usávamos no laboratório**, com a porta configurável. Ele abre a porta com `os.open`, envia texto com `os.write`, espera respostas com `select` e recebe com `os.read`. No envio de um arquivo, transforma blocos de 1024 bytes em hexadecimal e usa o comando `puthex` do nosso init:

```text
puthex /tmp/programa-novo OFFSET BYTES_EM_HEXADECIMAL
PUT_OK OFFSET QUANTIDADE
```

O init transforma o hexadecimal de volta em bytes e chama `pwrite`. Isso nos permitiu transferir um executável sem Android, MTP ou servidor SSH.

**Importante para repetir:** `puthex` não trunca um arquivo antigo. Use um nome novo a cada build, como `/tmp/input-trace-v1`, depois `v2`; não sobrescreva um binário maior com outro menor. `/tmp` é RAM e desaparece ao reiniciar. Esse protocolo administrativo também não oferece autenticação: ele é uma ferramenta de desenvolvimento local.

## 1. Fazer o kernel executar nosso primeiro programa

### O que precisávamos obter

O bootloader não executa um script Python do computador. Ele carrega uma imagem de boot; o kernel dessa imagem descompacta um ramdisk e executa `/init`. Portanto escrevemos um **programa C para ser PID 1**, compilamos para ARM64 e o colocamos no ramdisk.

Reutilizamos o kernel original, DTB e recovery DTBO. Não escrevemos um kernel novo. A base específica foi SM-F711B/F711BXXU2CVF1, com kernel `5.4.147-qgki-24218971-abF711BXXU2CVF1`.

### O código que escrevemos

[init_usb.c](../src/init_usb.c), que inclui [init.c](../src/init.c), faz no início algo equivalente a este trecho reduzido:

```c
mkdir("/dev", 0755);
mount("tmpfs", "/dev", "tmpfs", 0, "mode=0755");
mknod("/dev/null", S_IFCHR | 0666, makedev(1, 3));
mknod("/dev/urandom", S_IFCHR | 0666, makedev(1, 9));
mount("proc", "/proc", "proc", 0, NULL);
mount("sysfs", "/sys", "sysfs", 0, NULL);
mount("configfs", "/config", "configfs", 0, NULL);
```

**Por que escrevemos isso:** o kernel dessa base não tinha `CONFIG_DEVTMPFS` disponível. Esperar que `/dev` fosse preenchido automaticamente deixava os programas sem dispositivos. Criamos os nós básicos e passamos a ler o arquivo `dev` do sysfs para descobrir major/minor dos demais; esses números podem ser dinâmicos.

Em seguida, o init cria um gadget em `/config/usb_gadget/flip`, configura `functions/acm.usb0`, liga essa função à configuração USB e escreve o controlador `a600000.dwc3` em `UDC`. Isso faz o telefone se apresentar ao computador como uma porta serial. Não copiamos esses nomes para outros aparelhos sem verificar.

O init lê `/sys/class/tty/ttyGS0/dev`, cria `/dev/ttyGS0`, abre a porta e usa `dup2` para conectar stdin/stdout/stderr ao USB. O prompt `flip>` vem do nosso C.

### Comando de compilação

**Computador — comando equivalente ao usado no build, com os caminhos públicos atuais:**

```sh
mkdir -p build/arm64
zig cc -target aarch64-linux-musl -static -Os -Wall -Wextra -Werror \
  src/init_usb.c -o build/arm64/init
```

`-target aarch64-linux-musl` escolhe a arquitetura/ABI do telefone; `-static` inclui a biblioteca C no executável, para o PID 1 não depender de um loader ainda ausente. O Makefile faz esse comando, mais os outros helpers, com `make build-core`.

### Colocar o executável no ramdisk

Depois de compilar os helpers e fornecer os arquivos locais exigidos, executamos hoje:

```sh
make prepare-rootfs
make pack-ramdisk
```

O primeiro chama [prepare-rootfs.py](../scripts/prepare-rootfs.py) e coloca nosso binário em `build/rootfs/init`. O segundo chama [pack_tree.py](../tools/pack_tree.py): percorre a árvore, escreve cabeçalhos CPIO `newc`, conteúdo e symlinks, termina com `TRAILER!!!` e comprime com gzip. O resultado é `build/initramfs.cpio.gz`. Veja [as entradas e dependências](build.md) antes de rodar; os comandos não baixam firmware Samsung.

Se a entrada for o ZIP do firmware original obtido por você, o extrator Python chama `lz4` para descomprimir os membros de boot selecionados:

```sh
# Computador; exige o programa lz4 instalado.
python3 tools/extract_stock.py local/firmware.zip local/stock
```

`firmware.zip` é um nome de exemplo. Esse script extrai imagens de boot e seus metadados; não extrai automaticamente os módulos de toque de vendor/super. A obtenção desses módulos é uma entrada local separada, e o repositório ainda não automatiza essa parte. Não confunda essa lacuna com um passo já implementado.

Para entender a remontagem, com sua recovery original já extraída localmente:

```sh
python3 tools/build_recovery_candidate.py \
  --stock local/stock/recovery.img \
  --ramdisk build/initramfs.cpio.gz \
  --out build/pixel-os-UNSIGNED-UNTESTED.img
```

Esse Python chama `unpack_bootimg.py`, reaproveita os argumentos de boot, substitui o ramdisk, acrescenta `rdinit=/init` e chama `mkbootimg.py`. Depois extrai novamente o candidato e compara kernel, DTB e recovery DTBO byte a byte. **É um candidato sem finalização AVB/tamanho final; este comando não é a instalação que foi feita no telefone.**

A passagem do candidato ao flash dependeu do desbloqueio e da configuração experimental de VBMETA da base. O fluxo público ainda não reproduz toda essa finalização. Não há aqui um comando universal de gravação; [o guia de build](build.md) explicita essa lacuna. Uma RECOVERY final usada pelo atualizador tem 100663296 bytes, mas preencher um arquivo até esse tamanho não o torna uma imagem válida.

### Como sabíamos que o primeiro estágio funcionou

No telefone já inicializado, consultávamos pelo console:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  info 'cat /proc/version' 'ls /sys/class' 'ls /dev'
```

O sinal útil era o init responder via USB e reportar PID 1. Isso demonstrava kernel + ramdisk + programa próprio funcionando, **mesmo antes de existir interface gráfica**.

## 2. Descobrir a tela verdadeira antes de desenhar a home

### Consultas no telefone

Estas consultas são a forma atual de repetir a inspeção, não uma transcrição integral da sessão original:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  'ls /sys/class/drm' 'ls /dev/dri' 'ls /sys/class/backlight'
```

`/sys/class/drm` mostra objetos expostos pelo driver; `/dev/dri/card0` é o dispositivo que abrimos para fazer ioctls. Se o kernel tiver o objeto no sysfs, mas não existir o nó em `/dev`, isso pode ser a falta de `mknod`, não a falta do driver.

Nosso [ui_bootstrap.h](../src/ui_bootstrap.h) usa `create_class_nodes`: lê, por exemplo, `/sys/class/drm/card0/dev`, interpreta `major:minor` e chama `mknod` para criar `/dev/dri/card0`. Fizemos o mesmo para input e framebuffer.

### O que o C precisou fazer

Não bastava mandar `echo` para um arquivo de brilho. A tela precisa de um framebuffer e de uma configuração de exibição. Em [gui.c](../src/gui.c), a função `open_display`:

1. Abre `/dev/dri/cardN` e tenta obter DRM master.
2. Chama `DRM_IOCTL_MODE_GETRESOURCES` para obter conectores e CRTCs.
3. Chama `DRM_IOCTL_MODE_GETCONNECTOR` duas vezes: primeiro para os tamanhos das listas, depois com memória para receber modos, propriedades e encoders.
4. Filtra conectores **DSI**. Havia um conector virtual com resolução grande; pegar simplesmente o primeiro conector levava ao destino errado.
5. Escolhe um modo, dando preferência a 60 Hz. Nesta base, distingue principal de externa pela largura: principal >= 600, externa < 600. É uma heurística específica do protótipo.
6. Obtém um CRTC compatível através do encoder e sua máscara `possible_crtcs`.
7. Cria um buffer de 32 bits por pixel e o mapeia na memória do processo.

Este é o núcleo do código real, com verificações de erro omitidas **apenas nesta explicação**:

```c
struct drm_mode_create_dumb buffer = {
    .width = width, .height = height, .bpp = 32
};
ioctl(drmfd, DRM_IOCTL_MODE_CREATE_DUMB, &buffer);

struct drm_mode_fb_cmd fb = {
    .width = width, .height = height,
    .pitch = buffer.pitch, .bpp = 32, .depth = 24,
    .handle = buffer.handle
};
ioctl(drmfd, DRM_IOCTL_MODE_ADDFB, &fb);

struct drm_mode_map_dumb map = {.handle = buffer.handle};
ioctl(drmfd, DRM_IOCTL_MODE_MAP_DUMB, &map);
pixels = mmap(NULL, buffer.size, PROT_READ | PROT_WRITE,
              MAP_SHARED, drmfd, map.offset);
stride = buffer.pitch / 4;
```

`pixels` é a memória onde escrevemos as cores. O passo entre linhas é `stride`, que vem de `pitch`; não podemos presumir que seja sempre igual à largura visível. Retângulos, letras e ícones são desenhados nessa memória pelo nosso código. Ainda falta mandar o controlador mostrar esse buffer.

### Compilar e testar sem instalar outra RECOVERY

**Computador:**

```sh
zig cc -target aarch64-linux-musl -static -Os -Wall -Wextra -Werror \
  -D__user= -Isrc/include src/gui.c -o build/arm64/gui
```

Os headers DRM UAPI estão em `src/include`, com proveniência. `-D__user=` permite usar esses headers no programa de userspace; não recompila o driver.

Durante o desenvolvimento, enviávamos builds para RAM e iniciávamos pelo console. O equivalente atual é:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" upload \
  build/arm64/gui /tmp/gui-teste-v1
```

**Não inicie uma segunda GUI por cima da atual.** Primeiro consulte os processos:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command 'run /bin/busybox ps'
# Aguarde a consulta terminar; run retorna antes do processo filho.
python3 tools/serial_lab.py --port "$PIXEL_PORT" command 'cat /tmp/run.log'
```

Depois de identificar o PID da GUI, e somente com atualização/transferência parada, use o PID real no lugar de `1234`:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  'run /bin/busybox kill -TERM 1234'
```

A GUI atual trata SIGTERM e tenta salvar notas e estado antes de sair; se não conseguir salvar, pode continuar rodando. Consulte `ps` novamente e confirme a saída. Só então:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command 'run /tmp/gui-teste-v1'
# Aguarde alguns segundos antes de ler o log.
python3 tools/serial_lab.py --port "$PIXEL_PORT" command 'cat /tmp/run.log'
```

A tela pode ficar apagada entre os dois processos. O console é outro processo e continua disponível. Executar `/tmp/gui-teste-v1` modifica o estado da tela, mas **não grava a partição RECOVERY**. Precisa das montagens, drivers e runtime já preparados pelo init do Pixel OS.

### A correção que fez a tela acender

A GUI conseguia criar o buffer, mas o painel continuava preto em boot limpo. A correção em [drm_atomic.h](../src/drm_atomic.h) foi configurar a exibição pela API atômica e fazer um ciclo inicial de desligamento:

```c
if (!reset_done) {
    atomic_power_off();
    usleep(500000);
    reset_done = 1;
}
```

`atomic_power_off` coloca `CRTC_ID`, `ACTIVE`, `MODE_ID` e os vínculos do plano em zero. Depois `atomic_present` configura conector → CRTC → plano → framebuffer. Consulta os IDs das propriedades pelos nomes, encontra o plano primário compatível e cria um blob com o modo. Tamanhos de origem usam formato 16.16, por isso `width << 16`.

Antes de aplicar, executa `DRM_MODE_ATOMIC_TEST_ONLY | DRM_MODE_ATOMIC_ALLOW_MODESET`. Só se o teste passar faz o commit efetivo. O log útil é:

```text
ATOMIC PANEL OFF OK
ATOMIC COMMIT OK plane=... crtc=... connector=...
```

Os IDs variam. O log também mostra `GUI DRM: ... 1080x2640` para o painel interno. Esses retornos demonstram aceitação pelo driver; a confirmação visual do usuário foi necessária para saber que estávamos olhando o painel certo. Foi assim que saímos de “a GUI executa” para “a imagem apareceu”.

DRM significa Direct Rendering Manager; KMS é a parte de configurar a exibição. Usamos a API do kernel, sem SurfaceFlinger ou compositor Android. Referência: [DRM UAPI](https://docs.kernel.org/gpu/drm-uapi.html).

## 3. A imagem apareceu, mas os botões não respondiam ao toque

### Descobrir se havia um dispositivo de entrada

Pelo console:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  'cat /proc/bus/input/devices' 'ls /sys/class/input' 'ls /dev/input'
```

Se o touch não aparece, mudar as coordenadas dos botões na GUI não resolve: ainda não há eventos chegando ao programa. No laboratório investigamos o driver `stm_ts`, a família `sec_*` e o firmware que ele pede ao kernel.

### Disponibilizar firmware e carregar os módulos corretos

Os arquivos de entrada locais do build são:

```text
local/device/firmware/fts9cu80f_b2.bin
local/device/modules/sec_tsp_log.ko
local/device/modules/sec_common_fn.ko
local/device/modules/sec_cmd.ko
local/device/modules/sec_secure_touch.ko
local/device/modules/sec_tsp_dumpkey.ko
local/device/modules/sec_tclm_v2.ko
local/device/modules/stm_ts.ko
```

Eles vêm da base compatível do aparelho; não são arquivos C que escrevemos. Os módulos precisaram corresponder ao kernel **qgki**. Um módulo de outra configuração GKI não vira compatível só por ter o mesmo nome. Não há download desses binários no repositório.

O montador copia o firmware para `/lib/firmware` e módulos para `/lib/modules`. No telefone, [ui_bootstrap.h](../src/ui_bootstrap.h) escreve `/lib/firmware` em `/sys/module/firmware_class/parameters/path` e executa este laço real em um filho separado:

```c
const char *modules[] = {
    "sec_tsp_log", "sec_common_fn", "sec_cmd", "sec_secure_touch",
    "sec_tsp_dumpkey", "sec_tclm_v2", "stm_ts"
};
/* Para cada nome: montar /lib/modules/NOME.ko e abrir o arquivo. */
int fd = open(path, O_RDONLY | O_CLOEXEC);
if (fd >= 0) {
    if (syscall(SYS_finit_module, fd, "", 0) < 0 && errno != EEXIST)
        perror(path);
    close(fd);
}
```

`finit_module` pede ao kernel para carregar o `.ko`. O driver carregado identifica o controlador e solicita o firmware. Isso é diferente de nosso código implementar o protocolo de toque do zero.

Houve também um probe de recuperação do touch que escrevia `36-0049` em `/sys/bus/i2c/drivers/stm_ts/bind` depois de disponibilizar o firmware. Esse endereço foi observado **nessa placa**; o probe era uma tentativa de refazer o bind durante o diagnóstico, não uma etapa obrigatória em todos os boots. O fluxo final usa a carga dos módulos pelo bootstrap. Não vamos reproduzir um bind manual em um driver já ativo.

A versão de firmware observada já correspondia ao controlador. Não pretendíamos atualizar a memória do chip: precisávamos disponibilizar o arquivo e iniciar corretamente o driver.

### Ver o evento antes de tentar transformá-lo em clique

Para tornar essa etapa reproduzível, adicionamos agora [input_trace.c](../tools/input_trace.c). É um diagnóstico novo, baseado nas mesmas APIs usadas na investigação; não é apresentado como o arquivo original. Ele lê eventos por 15 segundos, não faz `EVIOCGRAB` e não escreve no dispositivo.

**Computador:**

```sh
zig cc -target aarch64-linux-musl -static -Os -Wall -Wextra -Werror \
  tools/input_trace.c -o build/arm64/input-trace
python3 tools/serial_lab.py --port "$PIXEL_PORT" upload \
  build/arm64/input-trace /tmp/input-trace-v1
```

Use os nomes em `/proc/bus/input/devices` para escolher o `eventN` do touch, em vez de presumir um número:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  'run /tmp/input-trace-v1 /dev/input/eventN'
```

Toque/arraste na tela durante os 15 segundos. Evite acionar funções destrutivas, pois a GUI também recebe o toque. Depois leia:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command 'cat /tmp/run.log'
```

Exemplo **ilustrativo**, com coordenadas inventadas:

```text
type=3 code=47 value=0       # EV_ABS, ABS_MT_SLOT
type=3 code=57 value=12      # ABS_MT_TRACKING_ID: contato começou
type=3 code=53 value=540     # ABS_MT_POSITION_X
type=3 code=54 value=1320    # ABS_MT_POSITION_Y
type=0 code=0 value=0        # EV_SYN, SYN_REPORT: fim desse conjunto
...
type=3 code=57 value=-1      # contato terminou
```

Se o evento aparece, o caminho controlador → driver → evdev existe. Se a GUI ainda não clica, investigamos a leitura e a conversão de eventos no nosso código.

### O código que converteu eventos em botões

A GUI abre os `event*` em modo não bloqueante, usa `poll` e lê `struct input_event`. Consulta as faixas com `EVIOCGABS`, acompanha o slot 0, tracking ID e `BTN_TOUCH`; só fecha o conjunto de coordenadas em `SYN_REPORT`.

Trecho real de [gui.c](../src/gui.c):

```c
if (e.code == ABS_MT_POSITION_X || e.code == ABS_X)
    tx[i] = e.value * width / (maxx[i] + 1);
if (e.code == ABS_MT_POSITION_Y || e.code == ABS_Y)
    ty[i] = e.value * height / (maxy[i] + 1);
```

Depois `gesture_start/move/end` convertem para a grade lógica da GUI. Com largura 1080, `x * 360 / width` transforma um toque em `x=540` em `x=180` na interface de 360 unidades. O layout usa essa grade para verificar em qual retângulo o dedo caiu e chamar a ação correspondente.

Esse cálculo atual presume origem zero da faixa do driver e usa a largura também na escala vertical do layout. Funciona para o perfil observado; um porte precisa rever origem, rotação e proporção. A GUI ignora dispositivos com nomes `touchpad` e `touchproximity` para não confundir eventos auxiliares com o painel principal. Refaz a procura de dispositivos a cada segundo, pois o driver pode aparecer depois que o processo gráfico já iniciou.

Foi necessário corrigir **tanto a disponibilidade do touch quanto sua leitura na GUI**. A confirmação “Sistema” → “Voltar” respondendo veio do teste físico do usuário, não do preview no computador.

## 4. Dar função aos botões físicos sem mexer no bootloader

Usamos o mesmo probe no `eventN` identificado como botões. Pressionar e soltar gera `EV_KEY` (`type=1`):

| Código | Tecla | Valores |
|---|---|---|
| 116 | Power/lateral | 1 pressionou, 0 soltou, 2 repetição quando emitida |
| 115 | Volume + | idem |
| 114 | Volume − | idem |

A GUI filtra esses códigos e chama `key_event(code, value, clock_ms())`, em [device_controls.h](../src/device_controls.h). No pressionamento lateral guarda o instante; ao soltar, uma pressão curta alterna tela acesa/apagada. `controls_tick` identifica a pressão longa de cerca de um segundo e abre Energia, marcando que não deve executar a ação curta na soltura.

Volume ± **não altera brilho**. Em Arquivos, move a seleção. Isso foi ajustado depois do seu feedback. A leitura ocorre no nosso processo; não reprogramamos o PMIC nem os atalhos de recuperação do bootloader. O console USB foi mantido como um caminho separado para diagnóstico. Isso não é uma garantia de recuperar qualquer falha de firmware.

Para testar a lógica sem telefone:

```sh
make check
```

`tests/controls_test.c` injeta pressionamentos com tempos conhecidos e verifica ação curta/longa, brilho inalterado por volume e navegação na lista. O teste prova a lógica C; não prova que um driver novo emita esses códigos.

## 5. Fazer o slider realmente mudar o brilho

### Primeiro ler o que o kernel oferece

**Computador → consultas no telefone:**

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  'ls /sys/class/backlight' \
  'cat /sys/class/backlight/panel0-backlight/max_brightness' \
  'cat /sys/class/backlight/panel0-backlight/brightness'
```

O máximo observado foi **510**. Não presumimos que o controle funcionasse só porque havia vários nós de backlight; verificamos a mudança visual no painel interno. `actual_brightness=0` não foi um indicador confiável de tela apagada nessa base.

### Exemplo de escrita manual equivalente ao teste

Este comando muda o brilho e não grava partições. O helper já está no runtime instalado:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  'run /lab/set-value /sys/class/backlight/panel0-backlight/brightness 200'
# Aguarde o filho terminar antes de ler a resposta:
python3 tools/serial_lab.py --port "$PIXEL_PORT" command 'cat /tmp/run.log'
```

[set_value.c](../src/set_value.c) abre o caminho com `O_WRONLY`, escreve o argumento e fecha. Na GUI, `write_int_file` faz a mesma operação. Não há uma “API Android de brilho” por trás disso: escrever nesse arquivo do sysfs chama o código do driver no kernel.

No slider, transformamos porcentagem em valor do painel:

```c
int raw = (pct * brightness_max + 50) / 100;
write_int_file("/sys/class/backlight/panel0-backlight/brightness", raw);
```

Por exemplo, 40% vira 204 quando o máximo é 510. O controle da GUI limita a faixa normal a 5–100% e a economia a até 35%. Apagar a tela é uma operação separada: desligamento pelo DRM e brilho zero; acender reapresenta o framebuffer e restaura o brilho.

## 6. Mostrar bateria e perceber o carregador

Primeiro consultamos as leituras diretamente, sem desenhar nada:

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  'cat /sys/class/power_supply/battery/capacity' \
  'cat /sys/class/power_supply/battery/status' \
  'cat /sys/class/power_supply/battery/temp' \
  'cat /sys/class/power_supply/battery/voltage_now' \
  'cat /sys/class/power_supply/battery/health' \
  'cat /sys/class/power_supply/usb/online'
```

O experimento físico foi conectar/desconectar o carregador e observar as mudanças. Os valores já eram calculados pelo driver; nossa tarefa foi lê-los, interpretar unidades/estados e atualizar a UI.

[refresh_battery](../src/device_controls.h) consulta a cada cinco segundos, usando `fopen`/`fscanf`/`fgets`. `capacity` é o percentual observado; `voltage_now` é dividido por 1000 para obter mV nessa base. `temp=355` é apresentado como 35,5 °C conforme a convenção observada. `Charging` e `Full` são estados diferentes: carga completa não significa que continua carregando ativamente. Também consultamos `usb/online`, `ac/online` e `wireless/online`, tolerando nós ausentes.

O código compara os valores com a amostra anterior. Quando o estado de alimentação muda, mostra “CARREGADOR CONECTADO” ou “CARREGADOR DESCONECTADO”; se a leitura falha, mostra indisponível em vez de inventar um percentual.

O gerenciador em [battery_stats.h](../src/battery_stats.h) acumula tempos observados e histórico. Ele não tem um medidor de energia por aplicativo. Não exibimos `current_now` como corrente validada: a convenção encontrada nessa base precisava de investigação. Também não inferimos saúde percentual da capacidade nominal.

Teste de lógica: `tests/battery_test.c`, executado por `make check`. Validação física: trocar o estado do carregador e aguardar pelo menos um período de consulta.

## 7. Saber se o Flip está aberto e usar a tela pequena

### Descobrir a polaridade do sensor

**Consulta equivalente atual:**

```sh
python3 tools/serial_lab.py --port "$PIXEL_PORT" command \
  'cat /sys/class/sec/hall_ic/flip_status'
```

Lemos o valor com o Flip em uma posição conhecida. Na investigação você confirmou “totalmente aberto”; o valor foi **1**. Ao fechar, o valor observado foi **0**. Não deduzimos a polaridade só pelo nome do arquivo. Também investigamos o dispositivo de input `flip`, que oferece `SW_LID`; o código final de dobra faz polling do sysfs, não depende de consumir `SW_LID` para tomar a decisão.

### Alteração de código

Em [fold_display.h](../src/fold_display.h), `fold_tick` consulta o sensor aproximadamente a cada 300 ms:

```c
read_int_file("/sys/class/sec/hall_ic/flip_status", &value);
int closed = value == 0;
```

Só executa a transição quando o estado muda. Ao fechar: apaga a principal, inicia o prazo de 30 segundos e desenha relógio/bateria na externa. Ao abrir: apaga a externa, acende a principal e aplica o bloqueio por gesto se habilitado. Não reiniciamos o kernel a cada dobra.

### Por que não bastava desenhar o relógio no buffer principal

A tela externa é outro conector DSI. `cover_initialize` chama `open_display(1)` e guarda um segundo `display_context`: framebuffer, modo, CRTC, plano, stride e ponteiro do buffer. Os contextos compartilham o descritor DRM, mas têm seus próprios recursos de apresentação.

A resolução observada desse painel é **260 × 512**. Para compor o relógio horizontalmente criamos um canvas **512 × 260**, desenhamos nele e giramos ao copiar para o buffer físico:

```c
for (int y = 0; y < 512; y++)
    for (int x = 0; x < 260; x++)
        target[y * pitch + x] = canvas[x * 512 + (511 - y)];
```

`cover_set` apresenta esse buffer e ajusta `panel1-backlight/brightness`. `cover_until` controla o prazo; o botão lateral permite acender novamente. O teste de aceitação foi fechar o telefone e **ver** hora/bateria na tela externa, depois abrir e recuperar a principal. Você confirmou o funcionamento desse teste.

## 8. Fontes: gerar pixels e integrar uma biblioteca

A fonte pixelada é desenhada pelo código e continua padrão. Para a suave, usamos **Python + Pillow** para rasterizar Manrope em um atlas, gerando um header C com avanço e cobertura de cada glifo:

```sh
python3 tools/generate_font.py
make preview
```

O [gerador](../tools/generate_font.py) abre `third_party/manrope/Manrope.ttf`, usa 42 px/peso 550, desenha cada caractere num quadro de 48 × 60 e grava `src/smooth_font.h`. Versões do rasterizador podem produzir diferenças de pixels; confira o diff e o preview antes de aceitar um atlas regenerado. A licença OFL acompanha a fonte.

Para uma fonte que o usuário importa, um atlas fixo não basta. Compilamos [font_raster.c](../src/font_raster.c) com FreeType, usando o SDK ARM64:

```sh
make fetch-runtime
make build-runtime-tools
```

A GUI chama o helper em processo separado e valida o atlas recebido. Isso muda como desenhamos letras no buffer, não configura o driver da tela. Veja também [o build e suas dependências](build.md).

## 9. Manter um caminho de diagnóstico e só depois persistir

### Por que o console parava após reconectar o cabo

Um descritor aberto de `ttyGS0` podia continuar em hangup. Corrigimos o laço de [init.c](../src/init.c): se `fgets` falha, limpa o erro, aguarda, reabre `/dev/ttyGS0`, reaplica o modo do terminal e refaz `dup2`. Assim o PID 1 volta a receber comandos quando o host reabre a porta.

Isso é código de tratamento de reconexão; nenhum comando de gravação corrige sozinho esse bug. O teste é desconectar/reconectar o USB e conseguir consultar `info` de novo.

### RAM não é instalação

Enviar `/tmp/gui-teste-v1` e iniciá-lo altera a sessão atual. Para sobreviver ao reboot, tivemos que incorporar o binário testado à árvore do ramdisk, gerar uma nova RECOVERY final, transferir e instalar pelo fluxo de atualização. Confirmação de envio, assinatura válida, bytes gravados e boot bem-sucedido são verificações diferentes.

O repositório publica a montagem do ramdisk e o atualizador, mas ainda não oferece um instalador completo reproduzível da base Samsung. Veja [armazenamento e atualização](storage-and-updates.md) e [estado de validação](status.md). Este capítulo não executa nenhuma gravação no aparelho de quem está lendo.

### O que tentamos com suspensão

Escrevemos [suspend_probe.c](../src/suspend_probe.c), um programa C que prepara um alarme de reserva e solicita o estado `freeze`. O objetivo era testar uma transição temporária com possibilidade de retorno, não declarar sono profundo pronto. O código usa uma reserva de cerca de oito segundos. Não incluímos esse experimento no passo a passo de teste básico: o comportamento de wakeup continua pendente de validação.

## Como repetir o método em outra função

A sequência que usamos foi: **consultar a interface do kernel → escrever um probe pequeno → compilar para ARM64 → enviar para RAM → ler o resultado e conferir no hardware → integrar na GUI → testar → só então preparar persistência**.

Exemplo concreto: o slider é o último elo. Antes dele existir, identificamos `panel0-backlight`, lemos o máximo, escrevemos um valor e conferimos a tela. Depois ligamos o gesto ao mesmo `write` em C. O componente gráfico não criou o suporte ao hardware; ele passou a controlar uma interface que havíamos testado separadamente.

Referências de API: [eventos de input](https://docs.kernel.org/input/event-codes.html), [DRM/KMS](https://docs.kernel.org/gpu/drm-uapi.html). Os comandos e trechos acima se referem aos fontes deste projeto; caminhos do sysfs, nomes dos módulos e critérios de painel precisam ser redescobertos em outro hardware.
