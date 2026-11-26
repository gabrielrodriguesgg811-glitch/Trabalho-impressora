# 🖨️ Controle da Impressora Térmica Elgin (i8/i9) em C
### *Aplicação nativa para Windows integrada à DLL oficial `E1_Impressora01.dll`*
---

## 📘 Sobre o Projeto

Este projeto consiste na conversão completa, de Java (JNA) para a linguagem **C (C11)**, de uma aplicação de console orientada por menu voltada ao controle das impressoras térmicas **Elgin i8/i9** no **Windows**, utilizando a biblioteca oficial **`E1_Impressora01.dll`**.

A aplicação elimina totalmente a dependência de Java, JNA ou JVM: a DLL é carregada dinamicamente em tempo de execução por meio da API Win32 (`LoadLibraryEx` e `GetProcAddress`, via `windows.h`). Também conta com fechamento automático da conexão ao encerrar o programa (`atexit`) e tratamento de eventos do console do Windows (`Ctrl+C`, `Ctrl+Break`, fechamento da janela, logoff e desligamento).

O programa preserva o menu interativo, as mensagens, os parâmetros enviados à impressora e os códigos de retorno da versão original, oferecendo autenticação por login (3 tentativas) e as seguintes operações:

| Opção | Operação |
| :---: | :--- |
| **1** | Configurar Conexão (`tipo`, `modelo`, `conexão`, `parâmetro`) |
| **2** | Abrir Conexão |
| **3** | Fechar Conexão |
| **4** | Imprimir Texto (com definição do número de cópias e corte automático) |
| **5** | Imprimir QR Code |
| **6** | Imprimir Código de Barras |
| **7** | Imprimir XML SAT |
| **8** | Imprimir XML Cancelamento SAT |
| **9** | Abrir Gaveta |
| **10** | Sinal Sonoro (bips) |
| **11** | Avançar Papel |
| **0** | Sair (fecha a conexão e descarrega a DLL) |

---

## 🧰 Tecnologias Utilizadas

- **Linguagem C (C11)**
- **API Win32 (`windows.h` / `kernel32`)** — carregamento dinâmico da DLL (`LoadLibraryEx` / `GetProcAddress`), tratamento de sinais de console (`SetConsoleCtrlHandler`) e entrada/saída
- **DLL Oficial da Elgin (`E1_Impressora01.dll`)** — módulo Térmica do SDK da Elgin (arquiteturas `x64` e `x86`)
- **MinGW-w64 (GCC)** ou **MSVC (Visual Studio 2015+)** — compiladores suportados no Windows
- **Make (`Makefile`) e Scripts Batch (`.bat`)** — automação de compilação (`build_mingw.bat` e `build_msvc.bat`)
- **GCC + AddressSanitizer / UBSan (Linux)** — utilizados na suíte de testes automatizados de lógica (`tests/`)

---

## 📁 Estrutura do Projeto

```text
/src
  ├── main.c                 → Ponto de entrada, tratador de sinais do console, login e menu principal
  ├── operacoes.c/.h         → Ações do menu (perguntas ao usuário e chamadas à impressora)
  ├── impressora.c/.h        → Carregamento da DLL, estado da conexão e mapeamento dos exports
  ├── login.c/.h             → Autenticação de usuário (3 tentativas)
  ├── util.c/.h              → Entrada/saída de console, conversão de codificação e leitura de XML
  └── config.h               → Constantes (nome da DLL, credenciais e assinatura QR Code do cancelamento SAT)
/tests                       → Suíte de verificação de lógica em Linux (não faz parte do produto final)
  ├── build_tests.sh         → Compilação do binário de teste com sanitizers e DLLs simuladas
  ├── run_tests.sh           → Execução das 57 verificações automatizadas
  ├── fake_e1/fake_e1.c      → DLL simulada (mock) que registra chamadas e simula ausências de funções
  └── shim/
        ├── shim.c           → Camada de compatibilidade Win32 para execução dos testes em Linux
        └── windows.h        → Cabeçalho Win32 simulado para o ambiente de testes
Makefile                     → Automação de compilação com MinGW/Make (alvos all e clean)
build_mingw.bat              → Script de compilação para MinGW-w64 (GCC)
build_msvc.bat               → Script de compilação para MSVC (Visual Studio)
.gitignore                   → Regras de arquivos ignorados pelo Git
```

---

## ⚙️ Instalação e Execução

### 📋 1. Pré-requisitos
- **Sistema Operacional:** Windows 7 ou superior.
- **Compilador C:** **MinGW-w64 (GCC)** ou **MSVC (Visual Studio 2015+)**. O projeto usa apenas a biblioteca padrão C e a API Win32 (`kernel32`, já vinculada por padrão).
- **DLL da Elgin:** arquivo **`E1_Impressora01.dll`** (presente no SDK da Elgin) **com a mesma arquitetura do executável gerado**:
  - Executável **64 bits** → DLL **x64**
  - Executável **32 bits** → DLL **x86**
- **Arquivos XML de teste:** `XMLSAT.xml` e `CANC_SAT.xml` para utilização das opções **7** e **8** do menu.

### 🔽 2. Obter o Projeto
1. Acesse o repositório do projeto no GitHub.
2. Clone o repositório ou clique em **Code** → **Download ZIP** e extraia a pasta em seu computador.

### 🛠️ 3. Compilar o Projeto

#### Opção A — MinGW-w64 / GCC
Execute no Prompt de Comando ou PowerShell conforme a arquitetura da DLL que será utilizada:

```bat
:: 64 bits (use a DLL x64)
x86_64-w64-mingw32-gcc -std=c11 -O2 -Wall -Wextra -o impressora.exe src\main.c src\impressora.c src\login.c src\util.c src\operacoes.c -static

:: 32 bits (use a DLL x86)
i686-w64-mingw32-gcc -std=c11 -O2 -Wall -Wextra -o impressora.exe src\main.c src\impressora.c src\login.c src\util.c src\operacoes.c -static
```

Atalhos disponíveis:
- `build_mingw.bat` (usa `gcc` no `PATH`; para 32 bits, ajuste para `i686-w64-mingw32-gcc`).
- `mingw32-make` (ou `mingw32-make CC=i686-w64-mingw32-gcc` para 32 bits). É possível passar flags extras pela variável `EXTRA` (ex.: `mingw32-make EXTRA="-DE1_USAR_UTF8"`).

#### Opção B — MSVC (Visual Studio 2015+)
Abra o **x64 Native Tools Command Prompt** (ou **x86 Native Tools**, para 32 bits) e execute:

```bat
cl /nologo /utf-8 /W4 /O2 /Fe:impressora.exe src\main.c src\impressora.c src\login.c src\util.c src\operacoes.c
```

Atalho disponível: `build_msvc.bat` (gera os objetos intermediários em `build\` e o executável `impressora.exe` na raiz).  
> **Atenção:** a opção `/utf-8` é obrigatória no MSVC, pois os arquivos-fonte e as mensagens de console estão codificados em UTF-8.

#### Opções adicionais de compilação *(utilize apenas se necessário)*

| Flag | Efeito |
| :--- | :--- |
| `-DE1_CALL_CDECL` | Chama a DLL com `__cdecl` em vez de `__stdcall` (relevante apenas em 32 bits) |
| `-DE1_USAR_UTF8` | Envia os textos à DLL em UTF-8 em vez da code page ANSI padrão do Windows |

### ▶️ 4. Executar a Aplicação
1. Coloque na mesma pasta (ou execute a partir dela): `impressora.exe`, `E1_Impressora01.dll`, `XMLSAT.xml` e `CANC_SAT.xml`.
   - A DLL é procurada primeiro na **pasta atual** (como no programa Java original) e, se não estiver lá, na **pasta do executável**.
2. Execute `impressora.exe`.
3. Faça login com as credenciais padrão: usuário **`admin`**, senha **`1234`**.
4. Escolha a opção **1** para configurar a conexão (ex.: tipo `1`, modelo `i9`, conexão `USB`, parâmetro `0`) e, em seguida, a opção **2** para abrir a conexão.

### 🔧 5. Solução de Problemas Comuns

| Sintoma | Causa provável / Ação |
| :--- | :--- |
| `erro 126` ao abrir a conexão | `E1_Impressora01.dll` não está na pasta atual nem ao lado do `.exe`, ou falta uma DLL da qual ela depende |
| `erro 193` | Arquitetura incompatível: executável 64 bits com DLL x86 (ou o contrário) |
| `"A função 'X' não existe em E1_Impressora01.dll"` | DLL de outra versão ou de outro fabricante |
| Travamento imediato ao chamar a DLL (32 bits) | Convenção de chamada diferente: recompile com `-DE1_CALL_CDECL` |
| Acentos incorretos na impressão em papel | Codificação de caracteres: recompile com `-DE1_USAR_UTF8` |
| Acentos incorretos na tela do console | No MSVC, garanta a flag `/utf-8` |
| `"Erro … Código: -5"` ao abrir a conexão | Modelo informado não corresponde ao hardware conectado (conforme manual da Elgin) |

---

## 🧪 Testes

### ✅ Testes automatizados realizados (ambiente Linux)
O código C real foi compilado e testado em Linux (`bash tests/build_tests.sh && bash tests/run_tests.sh`), totalizando **57 verificações**, com `gcc -std=c11 -Wall -Wextra` (sem avisos) e sanitizers **AddressSanitizer (`-fsanitize=address`)**, **UBSan (`-fsanitize=undefined`)** e detector de vazamento de memória, utilizando um `windows.h` de teste (`tests/shim/`) e **DLLs simuladas (`tests/fake_e1/fake_e1.c`)** que registram as chamadas e simulam bibliotecas sem funções opcionais ou obrigatórias.

Cenários cobertos:
- Autenticação por login e bloqueio após 3 tentativas incorretas
- Bloqueio de operações enquanto a conexão estiver fechada
- Todas as 11 operações do menu e verificação dos parâmetros enviados à DLL
- Execução de cortes e tratamento de códigos de retorno/erro
- Leitura de arquivos XML inexistentes, vazios, diretórios e arquivos com BOM UTF-8
- Conversão de acentuação e tratamento de entradas hostis (linha de 20.000 bytes e números fora da faixa de `int`)
- Encerramento ordenado no fim de entrada (EOF) com fechamento automático da conexão
- Tratamento de DLL ausente ou sem função obrigatória e busca da DLL ao lado do executável

### ⚠️ Limitações dos testes (ainda não validado em Windows e hardware físico)
Como o ambiente de desenvolvimento não dispunha de compilador Windows nem de impressora física conectada, os seguintes itens **não foram testados** e exigem validação direta no Windows:

1. **Compilação nativa no Windows:** compilação real com MinGW-w64 ou MSVC.
2. **DLL real da Elgin e impressora física:** nenhuma impressão real foi realizada; a convenção de chamada em 32 bits (`__stdcall`) e a correta codificação de acentos na impressão só podem ser confirmadas com a `E1_Impressora01.dll` oficial e o hardware físico.
3. **Console nativo do Windows:** comportamento real de `ReadConsoleW`/`WriteConsoleW`, conversão de acentos pelas APIs Win32 (simulada nos testes) e tratador de `Ctrl+C`.

### ☑️ Checklist rápido de validação no Windows
Compilar → abrir com a DLL ausente (deve informar `erro 126`) → fazer login → configurar e abrir conexão (opções `1` e `2`) com a impressora ligada → imprimir texto com acento → imprimir QR Code → imprimir XML SAT → encerrar com a opção `0`.

---

## 📚 Documentação Adicional

### 📖 Manual e Referência Oficial da Elgin
- [Plataforma de Comunicação Elgin — Módulo Térmica (v3.14.10)](https://elgindevelopercommunity.github.io/group___m1.html) — documentação oficial utilizada para conferência das assinaturas de função, convenções de chamada e códigos de retorno da `E1_Impressora01.dll`.

### 🧩 Assinaturas e Especificações da `E1_Impressora01.dll`
- **Tipos e convenção de chamada:** todos os textos são `const char *`, os inteiros são `int` e os retornos são `int`. No Windows, a convenção padrão é `__stdcall` (`__cdecl` apenas em Linux; caso uma DLL x86 utilize `__cdecl`, compile com `-DE1_CALL_CDECL`).
- **Funções obrigatórias e opcionais:** das 19 funções mapeadas em `src/impressora.h`, as **11 utilizadas pelo menu são obrigatórias** (se ausentes, o carregamento falha com mensagem descritiva). As **8 funções restantes** (`StatusImpressora`, `AbreGavetaElgin`, modo página e posição) são opcionais e retornam `IMPRESSORA_ERRO_FUNCAO_AUSENTE` (`INT_MIN`) caso não existam na DLL.
- **Conformidade com o manual:** `AbreGavetaElgin()` não recebe parâmetros (ao contrário da interface JNA original, que a declarava com 3 parâmetros; o menu utiliza `AbreGaveta`, mantendo o comportamento inalterado). `ModoPagina`, `LimpaBufferModoPagina`, `ImprimeModoPagina` e `ModoPadrao` não recebem parâmetros; `PosicaoImpressaoHorizontal`, `PosicaoImpressaoVertical` e `StatusImpressora` recebem um `int`.
- **Codificação de textos:** o manual não especifica a codificação esperada. Por padrão, o programa converte os textos para a **code page ANSI do Windows** (caracteres sem representação tornam-se `?`, como no Java); caso haja problemas com acentuação na impressão, utilize `-DE1_USAR_UTF8`.

### 🔄 Correspondência Java (`Main.java`) → C

| Java (`Main.java`) | C |
| :--- | :--- |
| Interface `ImpressoraDLL` (JNA) | `impressora.c` — 19 funções resolvidas via `GetProcAddress` |
| `capturarEntrada`, `lerInteiro`, `lerArquivo` | `util_ler_linha`, `util_ler_inteiro`, `util_ler_arquivo_texto` |
| `fazerLogin` | `login_executar` |
| `configurarConexao`, `abrirConexao`, `fecharConexao` | `op_configurar_conexao`, `op_abrir_conexao`, `op_fechar_conexao` |
| `imprimirTexto`, `imprimirQRCode`, `imprimirCodigoBarras` | `op_imprimir_texto`, `op_imprimir_qrcode`, `op_imprimir_codigo_barras` |
| `imprimirXMLSAT`, `imprimirXMLCancelamentoSAT` | `op_imprimir_xml_sat`, `op_imprimir_xml_cancelamento_sat` |
| `abrirGaveta`, `sinalSonoro`, `avancarPapel` | `op_abrir_gaveta`, `op_sinal_sonoro`, `op_avancar_papel` |
| `exibirMenu`, `main` | `exibir_menu`, `main` |

**Parâmetros preservados da versão Java:** texto `(1, 4, 0)` + `Corte(5)` após o laço de cópias (mantendo o corte mesmo com zero cópias e tratando apenas retornos `< 0` como erro em `ImpressaoTexto`); QR Code `(6, 4)`; código de barras `(8, "{A012345678912", 100, 2, 3)`; XML SAT com `param = 0`; gaveta `(1, 5, 10)`; sinal sonoro `(qtd, 50, 5)`; corte `5` após cada impressão bem-sucedida; assinatura do QR Code de cancelamento SAT em `src/config.h` (344 caracteres Base64 = 256 bytes, idêntica à do Java).

### ⚖️ Diferenças Deliberadas em Relação ao Projeto em Java

| Situação | Comportamento em Java | Comportamento em C |
| :--- | :--- | :--- |
| Abrir conexão sem configurar (opção 2 antes da 1) | Passava `null` à DLL | Recusa: `"Conexão não configurada. Configure antes (opção 1)."` |
| Fim da entrada (`Ctrl+Z` ou pipe fechado) | Exceção e queda do programa | Encerra de forma ordenada, fechando a conexão |
| `Ctrl+C` ou fechamento da janela | Conexão permanecia aberta | Tenta fechar a conexão (melhor esforço) |
| DLL ausente | `UnsatisfiedLinkError` e queda | Exibe mensagem de erro e o programa continua |
| XML com BOM UTF-8 | BOM aparecia como lixo no início | BOM é ignorado automaticamente |
| Linha digitada muito longa | Sem limite | Recusada (limite: 8.191 bytes por linha; 32 MiB para arquivos XML) |
| `AbreGavetaElgin` | Declarada com 3 parâmetros | Sem parâmetros (conforme o manual oficial) |

### 🔒 Considerações e Limitações de Segurança
- **Credenciais em texto puro:** usuário e senha estão em texto puro em `src/config.h` (expostos no binário final via `strings impressora.exe`) e a senha aparece na tela durante a digitação, como na versão Java. Apesar de `login.c` utilizar comparação em tempo constante e limpar os buffers com `SecureZeroMemory`, trata-se apenas de um controle básico de balcão, não de segurança para produção (para uso real, recomenda-se hash com sal — PBKDF2/bcrypt/Argon2 — ou delegação ao login do Windows, além de ocultar a digitação).
- **Carregamento relativo da DLL:** a DLL é buscada na pasta atual e na pasta do executável, como no original. Não execute o programa em diretórios onde terceiros possam gravar arquivos.
- **Proteções contra estouro de buffer:** todas as leituras possuem limite máximo (entradas excedentes são recusadas, nunca truncadas), números seguem regras equivalentes a `Integer.parseInt` sem overflow e arquivos têm tamanho verificado antes da leitura.

---

## 👥 Autores  
*(em ordem alfabética)*

- **Gabriel Rodrigues Silveira** — RA: 077665
- **João Vitor Caldas** — RA: 234470
- **Kaio Ribeiro de Paiva** — RA: 251802
