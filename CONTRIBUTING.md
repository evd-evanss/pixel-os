# Como contribuir

Obrigado pelo interesse no Pixel OS. A proposta é aprender e produzir evidências que outras pessoas consigam reproduzir. Documentação e perguntas técnicas também contam como contribuição.

## Sem celular

Faça um fork, crie uma branch, instale `requirements-dev.txt` e rode `make check` e `make preview`. É possível trabalhar na interface, parser HTML, testes, ferramentas e documentação sem tocar em hardware. O arquivo `docs/build.md` descreve os alvos de compilação.

## Com hardware

Informe modelo exato, base de firmware, kernel, versão do código e método de validação. Um porte novo deve ter perfil próprio; não substitua constantes do Flip3 silenciosamente. Teste um comportamento por vez e mantenha uma forma de recuperação independente da GUI.

Não envie imagens de firmware, módulos do fabricante, dumps de partições, chaves privadas, `wifi.conf`, SSIDs pessoais ou logs sem revisão. Use nomes e endereços fictícios nos exemplos. Os testes existentes usam apenas dados sintéticos.

## Pull requests

Explique o problema, o comportamento final e como testou. Para alterações visuais, inclua uma renderização com dados de exemplo e confira as fontes/tamanhos existentes. Para código de hardware, diferencie teste host, teste em memória, gravação e teste após boot. Para atualização/armazenamento, inclua os cenários de falha e preservação de dados relevantes.

Mudanças de fonte padrão, botões físicos, navegação, limites de energia e formato de dados devem ser explícitas. Não inclua chamadas automáticas de flash no build ou no CI. Mantenha ferramentas de teste host separadas de ações sobre o aparelho.

Comece pequeno. Refatorações são úteis quando tornam o comportamento mais fácil de verificar; evite misturar mudança de arquitetura com porte de hardware e alteração visual na mesma proposta.

## Issues e discussão

Use os formulários de bug, proposta ou pergunta. O [roadmap](docs/roadmap.md) tem sugestões. Issues e PRs são o espaço público de colaboração; não é necessário divulgar contato pessoal. Achados de segurança seguem [SECURITY](SECURITY.md).

As contribuições originais entram sob a licença MIT do projeto. Preserve avisos de arquivos e dependências de terceiros. Não é exigida cessão de direitos para contribuir.
