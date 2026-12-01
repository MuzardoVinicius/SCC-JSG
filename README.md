# Sistema de Cadastro Comunitário do Jardim Santa Genebra (SCC-JSG)

O **SCC-JSG** é um sistema desenvolvido em linguagem C para apoiar a gestão comunitária do bairro **Jardim Santa Genebra** (Campinas/SP). Ele permite cadastrar residências e moradores com adequação à **LGPD (Lei Geral de Proteção de Dados)**, registrar e acompanhar demandas de zeladoria do bairro, lançar métricas mensais de engajamento (Instagram e reuniões presenciais) e exportar relatórios estatísticos anonimizados.

## Sumário

1. [Execução](#1-execução)

2. [Estrutura de Pastas e Arquivos](#2-estrutura-de-pastas-e-arquivos)

3. [Guia de Uso das Funcionalidades (Menu Principal)](#3-guia-de-uso-das-funcionalidades-menu-principal)

   * [Opção 1: Cadastrar Residência e Moradores (com Termo LGPD)](#opção-1--cadastrar-residência-e-moradores-com-termo-lgpd)

   * [Opção 2: Pesquisar Residência / Morador](#opção-2--pesquisar-residência--morador)

   * [Opção 3: Remover Residência (Direito de Exclusão - LGPD)](#opção-3--remover-residência-direito-de-exclusão---lgpd)

   * [Opção 4: Registrar Demanda / Problema do Bairro](#opção-4--registrar-demanda--problema-do-bairro)

   * [Opção 5: Listar e Atualizar Demandas do Bairro](#opção-5--listar-e-atualizar-demandas-do-bairro)

   * [Opção 6: Lançar Métricas Mensais (Instagram + Presencial)](#opção-6--lançar-métricas-mensais-instagram--presencial)

   * [Opção 7: Relatório Geral e Exportação (.txt)](#opção-7--relatório-geral-e-exportação-txt)

   * [Opção 8: Sair](#opção-8--sair)

4. [Regras de Validação de Entrada](#4-regras-de-validação-de-entrada)

5. [Proteção de Dados e LGPD](#5-proteção-de-dados-e-lgpd)

## 1. Execução

### Windows 

```
-Faça o Download da pasta com os arquivos do programa.
-Execute o arquivo "scc_jsg_main.exe"
```

## 2. Estrutura de Pastas e Arquivos

Assim que o programa é iniciado, ele cria automaticamente três pastas no mesmo diretório do executável:

```
├── scc_jsg.exe
├── dados/
│   ├── residencias.txt       # Base de residências e moradores 
│   ├── demandas.txt          # Base de ocorrências e protocolos do bairro
│   └── metricas.txt          # Histórico de métricas mensais
├── termos_lgpd/
│   └── termo_consentimento_residencia_ID_<N>.txt  # Termos individuais para assinatura
└── relatorios/
    └── relatorio_oficial_scc_jsg.txt              # Relatório público estatístico anonimizado

```

* **Capacidade máxima:** Até `1024` residências, `1024` demandas e `1024` registros mensais, com até `20` moradores por residência.

* **Salvamento automático:** Todos os dados são gravados em disco imediatamente após cada cadastro, atualização ou exclusão, além de serem salvos novamente ao encerrar o sistema.

## 3. Guia de Uso das Funcionalidades (Menu Principal)

Ao abrir o programa, o menu principal apresenta 8 opções numeradas de `1` a `8`:

### Opção 1 — Cadastrar Residência e Moradores (com Termo LGPD)

Registra um novo domicílio e seus respectivos moradores.

1. **Dados da residência:**

   * Informe o nome da **Rua / Avenida** (mínimo 3 caracteres, apenas letras, espaços, hífen, apóstrofo ou ponto).

   * Informe o **Número** (ex.: `120`, `45A` ou `S/N` para sem número).

   * Informe o **Telefone / WhatsApp principal** (entre 8 e 15 dígitos numéricos, com DDD, ex.: `(19) 99123-4567`).

   * Informe a **Quantidade de moradores** que serão cadastrados (`1` a `20`).

2. **Dados dos moradores:**

   * O **1º morador** cadastrado será definido automaticamente como o **responsável legal** pela assinatura do termo LGPD.

   * Para cada morador, informe o **Nome completo** (não são permitidos nomes duplicados na mesma residência) e a **Idade** (`0` a `130` anos; moradores com `60` anos ou mais são sinalizados automaticamente como `[Idoso 60+]`).

   * Para o 1º morador, escolha se o telefone é o mesmo da residência (`s` ou `n`). Para os demais moradores, informe se possuem telefone próprio (`s` ou `n`); caso responda `n`, o sistema registra `"Mesmo da residencia"`.

3. **Consentimento LGPD e geração do termo:**

   * Ao final, o sistema exibe o aviso de privacidade e pergunta se o responsável concorda com o uso dos dados (`s/n`).

   * Se responder **`s`**: o sistema verifica se o endereço já não está cadastrado, gera um código único (**ID**), salva os dados cifrados em `dados/residencias.txt` e cria o arquivo pronto para impressão em `termos_lgpd/termo_consentimento_residencia_ID_<ID>.txt`.

   * Se responder **`n`**: o cadastro é cancelado imediatamente em conformidade com a LGPD.

### Opção 2 — Pesquisar Residência / Morador

Permite localizar cadastros existentes por meio de quatro filtros:

1. **Por Código da Residência (ID):**

   * Digite o número do ID. Exibe endereço, telefone principal, total de moradores, quantidade de idosos e a lista detalhada de moradores.

   * Permite ainda **gerar/reimprimir o Termo LGPD** da residência na hora (`s/n`).

2. **Por Nome de Morador (ou parte do nome):**

   * Digite o nome completo ou parcial (a busca ignora maiúsculas e minúsculas). Lista todos os moradores correspondentes junto com o ID e o endereço da residência.

3. **Por Rua:**

   * Digite o nome completo ou parcial da rua para listar todas as residências cadastradas nela e seus respectivos moradores.

4. **Listar apenas residências com Idosos (60+):**

   * Filtra e exibe todas as casas que possuem moradores com 60 anos ou mais, facilitando a organização de campanhas prioritárias de saúde e assistência social.

### Opção 3 — Remover Residência 

Atende ao direito de eliminação de dados pessoais previsto na LGPD:

1. Informe o **ID da residência** que deseja excluir.

2. Confira o endereço e a quantidade de moradores exibidos na tela.

3. Confirme a exclusão definitiva digitando **`s`**. O registro é apagado da memória e imediatamente removido do arquivo `dados/residencias.txt`.

### Opção 4 — Registrar Demanda / Problema do Bairro

Abre uma ocorrência de zeladoria ou solicitação comunitária:

1. Informe a **Categoria** (apenas letras, ex.: `Iluminacao`, `Buraco`, `Lixo`, `Seguranca`, `Saude`).

2. Informe a **Rua afetada**.

3. Digite a **Descrição** detalhada do problema (entre `5` e `254` caracteres).

4. O sistema gera automaticamente um **Número de Protocolo**, define o status inicial como **`ABERTO`** e salva em `dados/demandas.txt`.

### Opção 5 — Listar e Atualizar Demandas do Bairro

Exibe todas as ocorrências registradas com seus respectivos protocolos, status, categorias, ruas e descrições.

* Caso existam demandas cadastradas, o sistema pergunta se você deseja atualizar o status de alguma (`s/n`).

* Se responder **`s`**, digite o **número do protocolo** e escolha o novo status:

  * `1` — **Aberto**

  * `2` — **Em Andamento**

  * `3` — **Resolvido**

### Opção 6 — Lançar Métricas Mensais (Instagram + Presencial)

Permite registrar o acompanhamento mensal do engajamento digital e presencial da associação:

1. **Mês/Ano de referência:** digite exatamente no formato `MM/AAAA` (ex.: `11/2026`).

2. **Contas alcançadas no mês (Instagram):** número inteiro positivo.

3. **Total de seguidores atuais (Instagram):** número inteiro positivo.

4. **Taxa de engajamento (%):** número decimal positivo (aceita ponto ou vírgula, ex.: `5.8` ou `5,8`).

5. **Novas residências cadastradas no mês (Presencial):** número inteiro positivo.

6. **Participantes na reunião mensal (Presencial):** número inteiro positivo.

### Opção 7 — Relatório Geral e Exportação (.txt)

Exibe um painel consolidado na tela dividido em quatro seções e gera um arquivo externo:

1. **Censo das Residências e Moradores:** total de residências, total de moradores, total de idosos (60+) e número de lares com idosos.

2. **Ouvidoria do Bairro:** contagem de demandas em aberto, em andamento e resolvidas.

3. **Histórico de Métricas:** lista todos os meses lançados e, quando há **2 ou mais meses**, exibe automaticamente o **comparativo de variação** (alcance e seguidores) entre os dois últimos períodos.

4. **Lista Completa de Residências e Moradores (apenas na tela):** exibição interna para consulta da diretoria.

5. **Exportação Automática (`relatorios/relatorio_oficial_scc_jsg.txt`):** gera o relatório oficial **anonimizado** (omitindo nomes, números de casas e telefones, preservando apenas dados estatísticos e demandas do bairro para prestação de contas pública).

### Opção 8 — Sair

Solicita confirmação (`s/n`), força o salvamento final dos arquivos em `dados/` e encerra o programa com segurança.

