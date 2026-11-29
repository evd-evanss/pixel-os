# Para que o Pixel OS pode servir?

O uso mais completo hoje é **um laboratório de Linux embarcado em hardware real**. O projeto também já executa funções simples, mas cada uso tem um grau de maturidade diferente.

| Uso | Situação | O que falta ou exige atenção |
|---|---|---|
| Aprender boot, PID 1, DRM, evdev e rede | Já possível | Um computador basta para previews/testes; hardware exige a base correta |
| Bloco de notas e arquivos locais | Implementado | Backup: o armazenamento atual usa cache |
| Relógio e estado de bateria na tela externa | Testado no aparelho | Sincronização de hora e consumo de longo prazo |
| Instrumentação de bateria, brilho e entrada | Implementado | As medições não substituem equipamento de laboratório |
| Leitura de documentação web simples | Teste HTTPS/leitor confirmado | Hora correta, Wi-Fi e limites do parser HTML |
| Painel para uma página simples da rede local | Possível adaptação | Criar a UI/servidor de dados e testar o caso concreto |
| Terminal de automação residencial | Evolução possível | Cliente/protocolo, autenticação, interface e manutenção ainda precisam ser feitos |
| Quiosque público ou serviço exposto à Internet | Ainda inadequado | Isolamento, atualização, armazenamento, segurança e supervisão de processos |
| Smartphone principal | Fora da capacidade atual | Telefonia, câmera, áudio, apps Android, energia e confiabilidade |

## Três projetos práticos para começar

### Um caderno de laboratório

Usar Notas e Arquivos para registrar experimentos e copiar os resultados pelo USB. Uma contribuição útil é adicionar exportação de notas, busca e backups automáticos, mantendo o formato simples e portátil.

### Um painel de dados da rede local

Exibir texto e indicadores de uma página HTTP(S) própria: estado de um serviço, fila de tarefas ou dados de um microcontrolador. Hoje o leitor já acessa páginas; atualização periódica, widgets dedicados, autenticação e protocolos como MQTT são implementações futuras, não funções que já prometemos.

### Uma bancada de hardware Linux

Comparar eventos de entrada, commits DRM, mudanças de carga e transições de dobra. Criar testes que salvem resultados sem credenciais ou identificadores pessoais ajuda outras pessoas a entender a placa e a avaliar alterações.

## O que torna um protótipo um produto

Precisamos de armazenamento mais durável, relógio automático, serviços supervisionados, rede resiliente, dependências atualizadas, permissões entre apps, um ciclo de atualização/recuperação validado e testes de energia por longos períodos. Só depois faz sentido propor usos autônomos que não tenham um desenvolvedor por perto.

Não há uma promessa de compatibilidade com outros celulares: o componente mais caro de um porte costuma ser o suporte real do kernel, drivers, firmware e layout da placa. A interface é apenas uma das peças.
