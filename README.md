# 💧 AquaGestão

Sistema de gerenciamento desenvolvido em linguagem C com o objetivo de simular o funcionamento de uma empresa de saneamento básico, auxiliando no controle de estações de tratamento, monitoramento da qualidade da água e gerenciamento de ocorrências e ordens de serviço.

O projeto faz parte do Trabalho Integrador da disciplina de **Linguagem de Programação II**, do curso de Análise e Desenvolvimento de Sistemas (ADS) da **UNIJORGE**.

# 🎯 Objetivo

Desenvolver uma solução computacional para um problema real relacionado ao saneamento básico, utilizando os conhecimentos adquiridos nas aulas de programação em C.

O sistema tem como referência o **ODS 6 – Água Potável e Saneamento**, estabelecido pela Organização das Nações Unidas (ONU), que busca garantir a disponibilidade e a gestão sustentável da água potável e do saneamento para todos.

# ⚙️ Funcionalidades

- Cadastro, consulta, edição e exclusão de estações de tratamento.
- Registro e monitoramento da qualidade da água.
- Cadastro e gerenciamento de ocorrências.
- Controle de ordens de serviço.
- Geração de relatórios gerenciais.
- Armazenamento e recuperação de informações.
- Organização e manipulação de registros.

# 💻 Tecnologias e conceitos utilizados

- Linguagem C (C99 ou superior).
- Structs e modularização.
- Funções e ponteiros.
- Alocação dinâmica de memória (`malloc`, `calloc`, `realloc` e `free`).
- Manipulação de arquivos de texto e binários.
- Leitura e escrita de dados (`fread` e `fwrite`).
- Manipulação de arquivos (`fseek`, `ftell`, `rewind` e `remove`).
- Ponteiros para funções.
- Ordenação e organização de registros.

# 📁 Estrutura do projeto

```text
AquaGestao/
│
├── include/
│   ├── estruturas.h
│   ├── interface.h
│   ├── persistencia.h
│   ├── validacao.h
│
├── src/
│   ├── main.c
│   ├── interface.c
│   ├── memoria.c
│   ├── persistencia.c
│   ├── validacao.c
│
├── dados/
│
├── DOCUMENTACAO.md
├── ROTEIRO_DEMONSTRACAO.md
├── ROTEIRO_APRESENTACAO.md
├── README.md
└── Makefile
```

# 🚀 Como rodar

### 1. Clonar o repositório

Abra o terminal e execute:

```bash
git clone URL_DO_REPOSITORIO
```

Entre na pasta do projeto:

```bash
cd AquaGestao
```

### 2. Compilar o projeto

É necessário ter um compilador GCC instalado.

Caso exista um Makefile configurado:

```bash
make
```

Ou compile os arquivos diretamente:

```bash
gcc -std=c99 -Wall -Wextra -Iinclude src/*.c -o AquaGestao
```

### 3. Executar

No Windows:

```bash
AquaGestao.exe
```

No Linux:

```bash
./AquaGestao
```

# 👥 Equipe

Cada integrante será responsável pelo desenvolvimento de uma parte do sistema, respeitando a divisão dos módulos e mantendo a integração entre os arquivos.

| Integrante | Responsabilidade |
|---|---|
| Thiago Fontan   |   Persistência de Dados e Manipulação de Arquivos   |
| Felipe Gustavo  | Arquitetura de Dados, Ponteiros e Alocação Dinâmica |
| Cauã Brasileiro |   Interface, Validação e Recursos Avançados de C    |
| Kauã Alves      |           Integração, Testes, Massa de Dados        |
| Breno Cruz      |           Documentação e técnica do projeto         |


# 📌 Como será desenvolvido

O projeto será desenvolvido de maneira modular, dividindo as funcionalidades em arquivos `.c` e `.h`.

Cada integrante ficará responsável por um módulo específico, desenvolvendo e testando suas funcionalidades individualmente.

Após a implementação, os módulos serão integrados ao programa principal (`main.c`), responsável por organizar o funcionamento geral do sistema.

**IMPORTANTE 🚨**

Todos os integrantes devem adicionar comentários explicativos nas partes relevantes do código, facilitando a compreensão e a manutenção das funcionalidades.

Exemplo:

```c
// Função responsável por cadastrar uma nova estação.
void cadastrarEstacao(void);
```

# 🔄 Como enviar alterações para o GitHub

### 1. Atualizar o projeto

Antes de começar a trabalhar, atualize sua cópia local:

```bash
git pull
```

### 2. Criar sua própria branch

Cada integrante deve trabalhar em uma branch individual:

```bash
git checkout -b nome-da-sua-branch
```

### 3. Salvar as alterações

Após finalizar e testar sua implementação:

```bash
git add .
git commit -m "Descrição da alteração"
git push origin nome-da-sua-branch
```

### 4. Integrar ao projeto

Após enviar as alterações, abra um **Pull Request** no GitHub para que o código seja revisado e integrado à branch principal.

# ⚠️ Regras importantes

- Não desenvolver diretamente na branch `main`.
- Cada integrante deve utilizar sua própria branch.
- Sempre atualizar o projeto antes de iniciar novas alterações.
- Testar o código antes de enviar qualquer contribuição.
- Evitar modificar arquivos de outros integrantes sem comunicação prévia.
- Manter comentários explicativos nas funções mais importantes.
- Comunicar possíveis conflitos antes de realizar a integração.
- Não excluir ou modificar funcionalidades de outros módulos sem autorização da equipe.

# 📊 Status do projeto

🚧 **Projeto em desenvolvimento.**

As funcionalidades estão sendo implementadas e integradas gradualmente.

# 🌱 ODS 6 – Água Potável e Saneamento

