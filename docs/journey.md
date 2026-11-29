# Diário de engenharia

Este é o caminho real do laboratório. As etapas foram consolidadas em arquivos organizados neste repositório; as tentativas não são apresentadas como uma sequência de commits que nunca existiu.

## 1. Identificar a plataforma e manter uma saída

O código de modelo relevante é **SM-F711B**, correspondente ao Flip3 usado no laboratório. Registramos base de firmware, kernel e partições antes de preparar candidatos. Mantivemos o caminho de recovery/Download Mode e os componentes de boot originais como referência.

**Aprendizado:** “Android 12” ou “modo desenvolvedor ativado” não descrevem toda a plataforma. Bootloader, ABI dos módulos, layout de partições e firmware são informações distintas.

## 2. Fazer o Linux executar um programa nosso

Construímos um initramfs e um programa PID 1 em C. O primeiro objetivo era obter confirmação do boot e um console USB, antes de depender da interface gráfica. O kernel e o DT do fabricante já sabiam inicializar boa parte da placa.

**Aprendizado:** um sistema mínimo precisa de montagem de arquivos virtuais, nós de dispositivos, entrada/saída e tratamento dos filhos; a tela inicial é uma etapa posterior.

## 3. Mostrar pixels e receber toque

Escolher o conector DRM errado levava a um modo virtual, não à tela esperada. Ajustamos seleção de DSI e commits atômicos. A tela preta só foi resolvida depois de uma sequência de desligar/apresentar do painel. Para toque, carregamos dependências do driver original e disponibilizamos o firmware correto.

**Aprendizado:** um buffer desenhado em RAM não garante pixels no painel; uma interface visível não garante entrada funcionando.

## 4. Brilho, botões e estado real

Encontramos o controle funcional de backlight, passamos a ler bateria e preservamos a semântica desejada dos botões. O volume deixou de ser usado para brilho; em Arquivos, navega na seleção. Os botões de emergência do hardware continuaram independentes do tratamento da GUI.

**Aprendizado:** nomes semelhantes em sysfs não garantem que os nós tenham a mesma função ou unidade.

## 5. Persistir documentos e configurações

Montamos a pasta de dados em cache sem formatar o filesystem. Testamos escrita, sincronização, desmontagem e remontagem. Notas, teclado, arquivos e preferências passaram a usar esse armazenamento.

Uma versão nova enviada apenas à RAM desapareceu ao reiniciar, embora uma imagem antiga tivesse sido gravada corretamente. A comparação do hash da RECOVERY esclareceu a situação. Passamos a conferir versão e leitura da partição após o boot.

**Aprendizado:** testar em memória, empacotar a versão certa, gravar e confirmar o boot são quatro etapas.

## 6. Wi-Fi por camadas

A carga WLAN dependia da preparação CNSS e da calibração a frio. Depois vieram detalhes de userspace: aleatoriedade, pasta/socket, opções da versão instalada do supplicant e DHCP. Uma mensagem genérica de conexão escondia um serviço que nem iniciava. O capítulo [Wi-Fi](wifi.md) detalha cada correção.

**Aprendizado:** não culpar a senha antes de localizar em qual camada a conexão parou.

## 7. Navegador, relógio e serviços gráficos

Uma GUI pequena não trouxe um navegador pronto. Integramos um motor gráfico em framebuffer de software e depois um leitor HTML nativo. Um erro de certificado levou à descoberta de hora incorreta no aparelho.

**Aprendizado:** rede associada, endereço IP, DNS, HTTPS e renderização de conteúdo precisam de testes diferentes.

## 8. Dobra e tela externa

Confirmamos com o usuário a polaridade do sensor, encontramos o segundo DSI e construímos um contexto próprio de display. A composição da tela externa foi rotacionada e recebeu um timeout. O teste em aparelho confirmou fechamento, retorno da tela interna e relógio/bateria externos.

**Aprendizado:** consultar o estado do input é melhor que inferir “fechado” só por uma tela apagada.

## 9. Nome e interface Pixel OS

O nome Pixel OS foi escolhido pelo autor do projeto. A home ganhou papel de parede, relógio e dock; os aplicativos foram para uma bandeja. A animação monta o nome com pixels, e `<`/`×` substituem os botões extensos. Os dados e renderizadores das fontes foram comparados para preservar a fonte escolhida e o tamanho de texto.

**Aprendizado:** melhorar navegação também exige preservar rascunhos, comportamento de voltar, fechamento de diálogos e operações que não podem ser interrompidas pela UI.

## Experimentos ainda abertos

Áudio: módulos, ADSP e dependências chegaram a carregar, mas não obtivemos uma placa ALSA utilizável confirmada. Não publicamos um controle de volume que finja tocar áudio.

Suspensão: fizemos um probe de `freeze` com alarme de reserva. Sono profundo, consumo e retorno precisam de uma campanha de testes. Apagar o painel não comprova suspensão da plataforma.
