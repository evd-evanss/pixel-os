# Compilar e contribuir sem gravar um celular

Este é um snapshot de desenvolvimento do userland do Pixel OS. Não é uma ROM universal nem um instalador pronto para qualquer Samsung. A base testada é o SM-F711B com F711BXXU2CVF1; o kernel e o mapa de partições precisam corresponder. O repositório não contém imagens flasháveis nem os componentes proprietários do aparelho.

## Primeiro: testes no computador

Requisitos: Python 3.10+, compilador C (`cc`), Make e Pillow. Linux ou macOS. No Windows, use um ambiente Linux; o fluxo nativo não foi validado.

```sh
python3 -m venv .venv
. .venv/bin/activate
pip install -r requirements-dev.txt
make check
make preview
```

Os seis testes C verificam controles, navegação, bateria, fontes, senha e transferência de documentos com dados sintéticos. Não acessam o telefone. Os previews são imagens em `build/preview`; não emulam kernel, toque ou Wi-Fi. A CI executa esses mesmos testes no Ubuntu.

## Compilação ARM64

Instale Zig (o laboratório usou 0.17.1) e OpenSSL 3. Os comandos abaixo produzem executáveis Linux ARM64; eles não devem ser executados diretamente no computador de desenvolvimento.

```sh
make build-core
make fetch-runtime
make build-runtime-tools
```

`build-core` compila GUI, init e helpers estáticos para aarch64-linux-musl. `fetch-runtime` baixa os APKs indicados em `runtime/locks/alpine-aarch64.json`, confere os hashes registrados e extrai para `local/alpine-root`. Não instala pacotes no sistema do computador. Os hashes são registros do laboratório, não verificação de assinatura do distribuidor. Versões antigas podem desaparecer dos mirrors; nesse caso é necessário atualizar e revisar o manifesto, sem desabilitar a conferência.

`build-runtime-tools` usa headers e bibliotecas desse SDK para FreeType, OpenSSL e X11. O montador também fornece o alias `libc.so` para o loader musl, necessário aos helpers dinâmicos produzidos pelo Zig. O SDK inclui dependências de desenvolvimento; a montagem seleciona executáveis e a cadeia de bibliotecas necessárias em vez de copiar todo o SDK. `PIXEL_DEPS_ROOT` permite indicar outro SDK no build; os montadores aceitam `--deps`.

## Entradas locais do aparelho

Estes arquivos não são distribuídos aqui. Obtenha-os da base correta do seu aparelho e mantenha tudo em `local/`, ignorado pelo Git:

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

Os módulos precisam corresponder ao kernel qgki, inclusive ABI/configuração; o nome do arquivo não basta. Os módulos Wi-Fi continuam sendo lidos do vendor original montado em tempo de execução. O montador não extrai automaticamente vendor/super nem verifica toda a compatibilidade do dispositivo.

Gere uma identidade de desenvolvimento própria, sem usar a chave privada do laboratório:

```sh
sh scripts/create-dev-keys.sh
make prepare-rootfs
make pack-ramdisk
```

Apenas a chave pública entra em `build/rootfs/lab/update-public.key`. A privada fica em `local/keys`, fora do Git. A imagem que contém uma chave pública só aceita pacotes assinados pela privada correspondente. Trocar a chave no computador não muda um aparelho já instalado.

O montador exige todas as entradas antes de recriar `build/rootfs`. O resultado é um initramfs, não uma imagem RECOVERY instalável. O navegador gráfico é opcional e separado:

```sh
python3 scripts/prepare-browser.py
```

Seu runtime é grande e foi destinado a `/persist/browser`. Não há instalação automática desse runtime; consulte [o navegador](browser.md) e [o estado validado](status.md).

## Candidato de RECOVERY: limite deliberado

`tools/extract_stock.py` extrai imagens de um ZIP de firmware fornecido localmente (exige `lz4`). `tools/build_recovery_candidate.py` usa os scripts AOSP para substituir somente o ramdisk, preservando kernel, DTB e recovery DTBO:

```sh
python3 tools/build_recovery_candidate.py \
  --stock local/stock/recovery.img \
  --ramdisk build/initramfs.cpio.gz \
  --out build/pixel-os-UNSIGNED-UNTESTED.img
```

Esse utilitário é o construtor de candidato do laboratório: **não produz o footer AVB/tamanho final necessário ao atualizador** e não transforma qualquer base em imagem inicializável. Seu relatório descreve um candidato ainda não testado. Não há um `make flash` nem publicação de imagem pronta neste snapshot. A finalização e o fluxo de recuperação precisam ser documentados e validados para a base exata antes de oferecer instalação pública.

`tools/package_update.py` recebe uma imagem RECOVERY já finalizada e validada de 96 MiB com footer AVB; assina metadados Ed25519. Ele não faz essa finalização. `tools/send_update.py` é um enviador macOS via USB e usa por padrão a chave pública local em `local/keys/update-public.der` (ou `PIXEL_UPDATE_PUBLIC_KEY`). O envio não equivale à instalação: a GUI valida e solicita a ação no aparelho. Veja [o protocolo e seus limites](storage-and-updates.md).

## Fontes, ferramentas e cuidados com contribuições

`python3 tools/generate_font.py` recria o atlas Manrope. A fonte pixelada continua sendo o padrão. As ferramentas de transferência/importação em `tools/` usam o protocolo USB do projeto; alguns seletores de arquivo usam AppleScript e são específicos de macOS. Não são parte dos testes sem hardware.

Nunca faça commit de `local/`, `build/`, firmware, imagens, logs do aparelho, senhas Wi-Fi ou chaves privadas. Não execute código ARM64 do SDK no host. Antes de abrir PR, rode `make check` e `make preview` e descreva separadamente o que foi testado no computador, em RAM e após reiniciar o aparelho.

Referências: [Zig](https://ziglang.org/download/), [partições dinâmicas Android](https://source.android.com/docs/core/ota/dynamic_partitions/implement), [licenças e proveniência](../THIRD_PARTY.md).
