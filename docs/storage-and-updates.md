# Armazenamento, arquivos e atualizações

## RAM e persistência são coisas diferentes

Uma GUI enviada para `/tmp` pode funcionar perfeitamente e desaparecer no próximo boot. Isso aconteceu durante o desenvolvimento: a imagem gravada ainda era uma versão anterior, enquanto a interface nova estava só em memória.

Passamos a identificar o build em `/lab/build-id` e a conferir tanto o identificador após reiniciar quanto o SHA256 da RECOVERY lida do aparelho. Saída zero de uma ferramenta, interface bonita e gravação correta são evidências diferentes.

O `platform_mount.c` monta `vendor` e a partição de firmware para leitura. Para dados do protótipo, usa uma pasta exclusiva no filesystem ext4 de cache e a oferece como `/persist`. Não formata a partição. Essa escolha é limitada: reset ou atualização do Android pode limpar cache. Ela ainda não é o armazenamento definitivo de um sistema para uso diário.

## O que fica salvo

| Caminho no telefone | Conteúdo |
|---|---|
| `/persist/documents` | Notas, fontes importadas, arquivos e Lixeira |
| `/persist/settings.conf` | Fonte, tema, brilho, tamanho, timeouts e preferências |
| `/persist/wifi.conf` | Configuração de rede, incluindo credencial derivada |
| `/persist/battery-stats.bin` | Tempos e histórico observados |
| `/persist/browser` | Runtime gráfico e HTTP do navegador |
| `/persist/browser-profile` | Perfil separado do navegador |
| `/persist/updates` | Estado/backup do atualizador |

Gravações pequenas usam arquivo temporário, `fsync`, `rename` e sincronização do diretório. A finalidade é reduzir a chance de uma interrupção deixar o arquivo principal pela metade. Não prometemos que isso elimina todas as falhas possíveis de energia ou armazenamento.

A GUI restringe operações de escrita a Documentos, resolve caminhos e evita escapes por symlink. Cópias usam destino temporário e renomeação sem substituir um arquivo existente. “Excluir” move para a Lixeira. Os testes usam arquivos sintéticos para conferir cópia exata, UTF-8 e tentativas de escape.

O protocolo USB possui operações específicas de Documentos (`docls`, `docget`, `docput`, `doccommit` etc.). O console geral continua sendo uma ferramenta de desenvolvimento com privilégios elevados, não uma interface segura para oferecer a terceiros.

## Estatísticas de bateria

Registramos tempo observado de tela ligada/apagada, carga e desconexão, além de mudanças reais de nível. O histórico tem até 120 amostras e os contadores são salvos periodicamente. Intervalos desconhecidos não são atribuídos a um aplicativo. A porcentagem vem do controlador; não calculamos consumo por app nem autonomia precisa a partir de poucos pontos.

## Dois caminhos de atualização

**Instalador no computador:** usa uma ferramenta Odin compatível, grava apenas RECOVERY e pode solicitar reinício normal. Reinício normal pode abrir o Android; o Pixel OS continua no caminho de recovery. Ferramentas de flash não estão embutidas no repositório e não são chamadas por `make`.

**Atualizador no sistema:** recebe `sistema.img`, `sistema.meta` e `sistema.sig`. O helper verifica tamanho, cabeçalho, footer, hash e assinatura Ed25519 usando uma chave pública instalada no ramdisk. A chave privada de cada desenvolvedor fica local, fora do Git.

O formato atual do metadata tem 112 bytes: identificador de 8 bytes, tamanho de 8, SHA256 de 32 e versão de 64. A assinatura tem 64 bytes. O identificador legado `FLIPUPD1` permanece por compatibilidade, apesar do novo nome Pixel OS.

[update_helper.c](../src/update_helper.c) identifica RECOVERY pelo nome da partição e tamanho esperado; verifica uma cópia anterior, grava a nova imagem e lê novamente para comparar o hash. Se houver falha detectada, tenta restaurar o backup. Isso não é A/B nem garantia de recuperação automática depois de qualquer perda de energia. A recuperação por Download Mode continua importante.

Testes de assinatura e corrupção não equivalem a ensaios de todas as falhas de hardware. Consulte [status](status.md) antes de usar o atualizador em um aparelho.
