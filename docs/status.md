# Estado de validação

Snapshot da documentação: **29 de novembro de 2026**, código derivado da interface R3 do laboratório.

| Componente | Evidência disponível |
|---|---|
| Boot Linux/PID 1/USB | Executados no aparelho; a imagem R2 foi conferida por build-id e hash da partição |
| Tela interna/toque | Funcionamento confirmado em interação real |
| Brilho, botões e bateria | Leituras e operações testadas; testes host complementares |
| Wi-Fi WPA2 e DHCP | Associação, IP e teste de rede confirmados |
| HTTPS e leitor HTML | Teste em aparelho passou após acertar o relógio |
| Dobra/tela externa | Usuário confirmou fechamento/abertura, relógio e bateria |
| Home, bandeja e `<`/`×` R3 | Usuário confirmou a interface em memória |
| Imagem R3 | Log confirmou a gravação; o relatório local de conferência pós-boot não estava atualizado ao preparar esta documentação |
| Cópias, caminhos, UTF-8 e UI | Testes host com fixtures sintéticas |
| Atualizador assinado | Verificação e rejeição de alterações testadas; gravação/rollback exigem validação adicional em hardware |
| Navegador gráfico | Motor iniciou; ajustes de foco/clipboard ainda precisam de testes adicionais |
| Suspensão profunda | Não validada |
| Áudio, câmera, telefonia, Bluetooth | Sem suporte funcional validado pelo projeto |

A documentação não inclui logs crus do aparelho nem credenciais. Prévias em `docs/images` são renderizações com dados demonstrativos. Um teste host não valida um driver; um teste em memória não demonstra que a imagem gravada corresponde àquela versão.

O repositório reorganiza o código para desenvolvimento aberto e acrescenta ajustes de portabilidade dos testes. Nenhuma execução de CI deve gravar aparelhos ou acessar segredos. Resultados novos devem registrar o modelo, base de firmware, versão do código, método e limites do teste.

## Verificações do snapshot público

Os seis testes de host e a geração de previews passaram no macOS. A compilação do núcleo e dos helpers dinâmicos ARM64 passou com Zig; a montagem do rootfs e do initramfs passou usando entradas locais excluídas do Git e uma chave de desenvolvimento própria. Essa montagem não foi gravada nem validada em boot no telefone.
