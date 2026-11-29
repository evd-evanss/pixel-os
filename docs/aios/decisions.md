# Decisões do AIOS

Registro de direção do projeto, atualizado em 2026-11-29. Estas decisões são requisitos e ideias para fases futuras; não representam funcionalidades instaladas.

## Direção aprovada

O Pixel OS deve evoluir para um sistema orientado a intenções, tarefas e ferramentas. Apps devem oferecer capacidades reutilizáveis, com um mediador local que valida permissões e acompanha a execução. Acesso manual e console de recuperação continuam necessários.

A primeira etapa é desenvolver ferramentas locais, permissões por tarefa e acompanhamento visual, sem custos de inferência e sem envio de dados a provedores. Respostas simuladas ou automações determinísticas devem ser identificadas como tal, nunca apresentadas como um modelo de IA real.

## Integração futura com apps Android de IA

**Pedido explícito do usuário:** dar abertura, em uma etapa posterior, à instalação de apps Android de IA, como **Grok, ChatGPT e Gemini**, permitindo que eles interajam com o AIOS.

Intenção arquitetural:

- Preservar a possibilidade de um ambiente de compatibilidade Android separado do núcleo atual.
- Investigar instalação, execução, interface, rede e dependências desses apps no hardware real.
- Criar uma ponte entre esse ambiente e o mediador de ferramentas do AIOS.
- Atribuir permissões por app e tarefa; permitir revogar acesso e acompanhar ações.
- Manter credenciais e dados de um app separados dos demais.
- Tratar esse caminho como uma extensão futura, sem bloquear a primeira versão do mediador local.

**Questões ainda abertas:** compatibilidade dos apps, suporte a serviços Android exigidos, mecanismos de comunicação disponíveis, possibilidade real de integração oficial e limites de cada fornecedor. Instalar um app não significa que ele ofereça uma API para comandar o sistema ou que sua assinatura inclua acesso a uma API externa.

Não prometemos controlar apps proprietários como agentes automaticamente, nem dar root ou acesso irrestrito ao sistema a esses apps. O objetivo é estudar uma integração explícita e controlada.

## Inferência e cobrança

O usuário perguntou se uma API remota é paga. Foi explicado que a cobrança costuma ser por uso e depende do provedor. **Não houve escolha definitiva de provedor nem autorização para configurar cobrança, usar chaves ou enviar documentos a serviços externos.** A base pode ser construída e testada sem isso.
