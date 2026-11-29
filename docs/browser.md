# Navegador e runtime Linux

O framebuffer da nossa GUI não interpreta HTML. Precisávamos de um motor web ou de um leitor próprio.

## Leitura nativa

O modo padrão usa `curl` para HTTP(S) e [web_reader.c](../src/web_reader.c) para transformar HTML em linhas de texto e links. Há tratamento de entidades, UTF-8, caminhos relativos, quebra de linhas, histórico e rolagem. Scripts e estilos não são executados.

A GUI inicia a busca em um processo filho e lê um documento de tamanho limitado. O modo é adequado para páginas simples, documentação e conteúdo textual. Ele não executa JavaScript, não implementa todo o CSS e não substitui um navegador moderno em aplicações web complexas.

As opções de protocolo limitam a busca e redirecionamentos a HTTP/HTTPS. A verificação de certificado TLS permanece ativa. No aparelho, um erro de certificado “ainda não válido” foi rastreado até o relógio em 2020; depois de acertar a hora, o teste HTTPS e o leitor passaram. Desativar validação TLS não foi a solução.

## Layout gráfico experimental

O segundo caminho utiliza **Dillo**, com **Xvfb** como servidor X de software, para renderizar em uma superfície fora da tela física. [browser_bridge.c](../src/browser_bridge.c) captura os pixels por X11 e os compartilha com a GUI; toque, rolagem e digitação são enviados de volta. XTest e a seleção de clipboard fazem a ponte de entrada.

Esse Xvfb usa socket local e não escuta TCP. A GUI principal continua sendo DRM/KMS. Não instalamos um desktop completo nem tratamos Xvfb como driver da tela Samsung.

Encontramos problemas de foco e de colagem do endereço no teste inicial. O modo gráfico abriu vazio em um momento de falha de rede; foram feitos ajustes de foco/clipboard, mas ele ainda precisa de validação adicional no aparelho. O modo leitura foi a alternativa implementada para conteúdo simples.

## Por que o runtime fica separado

As dependências gráficas do pacote escolhido incluem bibliotecas grandes, como LLVM/Gallium. Colocar tudo no ramdisk ultrapassaria o orçamento da recovery. O runtime é preparado localmente e instalado em `/persist/browser`; a imagem mantém a GUI e os helpers menores. O perfil do navegador fica em outro diretório para não ser confundido com os arquivos do pacote.

[alpine-aarch64.json](../runtime/locks/alpine-aarch64.json) registra versões, URLs e hashes dos pacotes observados. Eles ajudam a reproduzir os bytes usados; os hashes registrados não substituem a verificação de assinaturas dos pacotes pelo mecanismo do upstream.

Para uma versão de produto, há trabalho em runtime menor, acesso seguro a páginas, atualização de dependências, isolamento do processo e um motor web mais completo. O repositório não promete compatibilidade com bancos, streaming ou aplicações dependentes de JavaScript.
