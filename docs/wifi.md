# Wi-Fi: do rádio ao ícone na tela

O Wi-Fi exigiu mudanças na **inicialização e integração**, usando o kernel e os drivers que o aparelho já tinha. Não escrevemos um novo driver de rádio.

## As peças usadas

| Peça | Camada | O que faz |
|---|---|---|
| Plataforma CNSS, descrita como `qca6490` no DT observado | Hardware/kernel | Liga e prepara a conectividade Qualcomm |
| `cnss2.ko` e dependências | Kernel | Preparação da plataforma, comunicação e carregamento do firmware |
| `qca_cld3_wlan.ko` | Kernel | Driver WLAN que expõe interfaces como `wlan0` |
| Arquivos em `qca6390/` da base original | Firmware de periférico | Código/dados pedidos pelo driver; o prefixo do arquivo não é uma identificação universal de chip |
| `nl80211`/`cfg80211` | API/pilha Linux | Comunicação entre processos de rede e o driver |
| `iw` | Userspace | Busca de redes e diagnóstico da interface |
| `wpa_supplicant` + `wpa_cli` | Userspace | Associação/autenticação WPA e consulta de estado |
| BusyBox `udhcpc` | Userspace | DHCP: obter endereço IP e configuração de rede |
| Nosso hook DHCP | Integração | Aplicar endereço, rota e DNS |
| Nossa GUI | Aplicação | Digitar senha, escolher rede e exibir feedback |

```mermaid
flowchart LR
    UI[GUI em C] --> SH[Scripts de rede]
    SH --> WPA[wpa_supplicant / wpa_cli]
    WPA --> NL[nl80211 / cfg80211]
    NL --> DRV[Driver WLAN do kernel]
    DRV --> FW[Firmware do rádio]
    FW --> RADIO[Rádio Wi-Fi]
    SH --> DHCP[udhcpc + endereço, rota e DNS]
```

## 1. Tornar os arquivos disponíveis

`platform_mount.c` lê metadados de partições dinâmicas, localiza `vendor` dentro de `super` e a monta somente para leitura. A partição de firmware também é montada para leitura. Esses arquivos permanecem na base original do aparelho.

[driver_loader.c](../src/driver_loader.c) lê `modules.dep` para carregar dependências e chama `finit_module`. Também oferece caminhos de firmware em `/lib/firmware`. A compatibilidade de `vermagic` importa: a variante alternativa `5.4-gki` não correspondia ao kernel `qgki` usado no laboratório.

## 2. A ordem de inicialização era parte do problema

O driver rejeitava a carga antes da preparação/calibração a frio, com a mensagem “Reject WLAN Driver insmod before CBC”. O init da base original indicava o controle `fs_ready` da plataforma CNSS. Nossa sequência passou a carregar `cnss2.ko`, sinalizar `/sys/kernel/cnss/fs_ready` e tentar carregar WLAN enquanto a calibração assíncrona terminava.

Mesmo com sucesso na carga do módulo, `wlan0` ainda pode demorar a aparecer. [services.sh](../runtime/lab/services.sh) espera essa interface antes da reconexão automática. Módulo carregado e interface utilizável são dois marcos diferentes.

## 3. Autenticar na rede

[network.sh](../runtime/lab/network.sh) faz a busca e prepara a configuração. No teste confirmado usamos **WPA2-PSK com CCMP**. O campo de senha é oculto por padrão e pode ser revelado no próprio aparelho.

O helper [wifi_psk.c](../src/wifi_psk.c) chama `PKCS5_PBKDF2_HMAC_SHA1` do **OpenSSL**, com 4096 iterações, SSID como salt e saída de 32 bytes. É a derivação da chave WPA-PSK; não criamos uma cifra nova. O `wpa_supplicant` negocia com o ponto de acesso e entrega a configuração de chaves ao caminho do driver/firmware.

A configuração persistente contém uma PSK derivada. Ela **continua sendo uma credencial**: não deve ser publicada. A GUI e os scripts evitam logs de senha e não usam a opção de depuração que revela chaves.

## 4. Obter conectividade IP

[Wi-Fi connect](../runtime/lab/wifi-connect.sh) espera o socket de controle responder `PONG`, acompanha `wpa_state=COMPLETED` e identifica falhas como `WRONG_KEY`. Só então chama DHCP.

[dhcp-hook.sh](../runtime/lab/dhcp-hook.sh) configura IPv4, rota padrão e `/etc/resolv.conf`. A leitura web exige ainda DNS, rota funcional e certificados válidos. O ícone verde significa que houve associação e IP; ainda não é um teste completo de acesso à Internet.

## Erros que resolvemos

1. **Sem `/dev/urandom`:** faltava um nó de dispositivo usado por programas de autenticação. Corrigimos o init; não substituímos aleatoriedade por uma função caseira.
2. **`wpa_passphrase` esperando terminal:** a versão usada reclamava de `tcgetattr` ao ler a senha. Substituímos essa etapa pelo pequeno helper OpenSSL com entrada por arquivo/pipe.
3. **Opção `-f` não suportada naquele pacote:** o `wpa_supplicant` mostrava ajuda e não chegava a iniciar. Passamos a executar em foreground como filho em background do shell, redirecionando logs, sem essa opção.
4. **Cliente no diretório errado:** `wpa_cli` passou a usar explicitamente `-p /run/wpa_supplicant`.
5. **Pasta ausente no boot automático:** o helper passou a criar `/run/wpa_supplicant`, sem depender de o usuário abrir antes a página de rede.
6. **Certificado “ainda não válido”:** o aparelho estava com relógio em 2020. Acertar a hora permitiu HTTPS; o erro não era senha nem perda de associação Wi-Fi. Sincronização automática ainda é uma tarefa aberta.

## Limites e próximos testes

Redes ocultas, WPA3/SAE, Enterprise, roaming, IPv6, renovação prolongada de DHCP e SSIDs com casos de codificação especiais precisam de trabalho e testes específicos. O suporte amplo do `wpa_supplicant` não significa que nossa UI já configura todos esses modos.

Referências: [wpa_supplicant](https://www.w1.fi/wpa_supplicant/), [API de firmware Linux](https://docs.kernel.org/driver-api/firmware/request_firmware.html). Os comandos e caminhos acima descrevem o aparelho/base do laboratório, não uma receita universal para outros modelos.
