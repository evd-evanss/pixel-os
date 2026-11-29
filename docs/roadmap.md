# Roadmap e oportunidades de contribuição

O roadmap indica trabalho proposto, não funções já implementadas.

## Próximas prioridades

- [ ] Hora automática e fuso configurável; distinguir falha TLS de falha Wi-Fi na UI.
- [ ] Supervisão/reinício de serviços e recuperação de sockets/processos antigos.
- [ ] Perfil de placa explícito e descoberta de partições por nome no mounter.
- [ ] Testar reconexão, renovação DHCP, redes ocultas e codificação de SSIDs.
- [ ] Teclado com cursor, seleção e clipboard.
- [ ] Melhorar parser HTML, testes de navegação e feedback de carregamento.
- [ ] Validar atualizado/rollback em hardware com falhas controladas.
- [ ] Armazenamento durável e backup/restauração de dados.

## Boas primeiras contribuições

- [ ] Testes de cancelamento/salvamento e acessibilidade na navegação.
- [ ] Testes de parser com entidades, URLs relativas e HTML incompleto.
- [ ] Comparar a interface nas duas fontes e tamanhos disponíveis.
- [ ] Melhorar comentários e diagramas relacionando UI, sysfs e driver.
- [ ] Extrair código independente da placa para módulos menores.

## Pesquisa de hardware

- [ ] Áudio ALSA/ASoC: completar o vínculo entre ADSP, codecs e máquina.
- [ ] Suspensão e wakeup: medir retorno e consumo em cenários reproduzíveis.
- [ ] Entrada da tela externa e controles por toque.
- [ ] Suporte a outras placas por perfis separados.

Câmera, telefonia, Bluetooth, aceleração gráfica, sandbox de apps e um motor web completo são projetos maiores. Abra uma proposta técnica antes de começar mudanças amplas: explique qual camada será alterada e como pretende medir o resultado.

## AIOS — direção registrada

- [ ] Ferramentas locais com permissões por tarefa e acompanhamento visual.
- [ ] Executor isolado, com verificação de suporte do kernel e falha fechada.
- [ ] Adaptador de modelo somente após escolher provedor e política de dados/custos.
- [ ] Futuro: investigar apps Android de IA (Grok, ChatGPT e Gemini) e uma ponte controlada ao mediador.

Ver [decisões do AIOS](aios/decisions.md), incluindo o pedido explícito sobre apps Android e as perguntas ainda abertas.
