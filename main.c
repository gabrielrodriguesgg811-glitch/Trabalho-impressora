/*
 * main.c - Programa completo da impressora (Elgin E1_Impressora01.dll) em UM unico arquivo.
 *
 * Gerado a partir de: config.h, util.h/.c, impressora.h/.c, login.h/.c,
 * operacoes.h/.c e main.c.
 *
 * Compilar (MinGW-w64):
 *   gcc -std=c11 -O2 -Wall -Wextra -o impressora.exe main.c -static
 * Compilar (MSVC):
 *   cl /utf-8 /W3 main.c /Fe:impressora.exe
 *
 * Opcoes de compilacao: -DE1_USAR_UTF8  e  -DE1_CALL_CDECL (veja o README).
 */
#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

/* DLL do fabricante (Elgin). E procurada na pasta atual e, se nao estiver la,
 * na pasta do executavel. */
#define E1_DLL_NOME "E1_Impressora01.dll"

/*
 * Credenciais do login (iguais as do Java).
 *
 * LIMITACAO DE SEGURANCA: usuario e senha ficam em TEXTO PURO dentro do
 * executavel (qualquer pessoa consegue le-los com "strings impressora.exe") e
 * sao comparados diretamente. Isto e adequado apenas como controle de acesso
 * "de balcao", nunca como seguranca real. Veja o README.
 */
#define LOGIN_USUARIO        "admin"
#define LOGIN_SENHA          "1234"
#define LOGIN_MAX_TENTATIVAS 3

/* Assinatura do QR Code da venda, usada no cancelamento SAT (copiada do Java). */
#define ASS_QRCODE "Q5DLkpdRijIRGY6YSSNsTWK1TztHL1vD0V1Jc4spo/CEUqICEb9SFy82ym8EhBRZjbh3btsZhF+sjHqEMR159i4agru9x6KsepK/q0E2e5xlU5cv3m1woYfgHyOkWDNcSdMsS6bBh2Bpq6s89yJ9Q6qh/J8YHi306ce9Tqb/drKvN2XdE5noRSS32TAWuaQEVd7u+TrvXlOQsE3fHR1D5f1saUwQLPSdIv01NF6Ny7jZwjCwv1uNDgGZONJdlTJ6p0ccqnZvuE70aHOI09elpjEO6Cd+orI7XHHrFCwhFhAcbalc+ZfO5b/+vkyAHS6CYVFCDtYR9Hi5qgdk31v23w=="


#include <windows.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* UTIL - entrada/saida de console, codificacao e arquivos                  */
/* ========================================================================== */

/* Tamanho maximo (em bytes, com o '\0') de qualquer linha lida do teclado. */
#define UTIL_LINHA_MAX 8192

typedef enum {
    UTIL_OK = 0,   /* linha lida normalmente                              */
    UTIL_EOF,      /* fim da entrada (Ctrl+Z/Ctrl+D ou pipe encerrado)    */
    UTIL_LONGA     /* linha maior que o buffer informado (foi descartada) */
} UtilStatus;

#define LIMITE_ARQUIVO_BYTES (32L * 1024L * 1024L)
#define CHUNK_CONSOLE        256
#define BUF_SAIDA            2048

static HANDLE g_entrada;
static HANDLE g_saida;
static bool   g_entrada_console;
static bool   g_saida_console;
static bool   g_eof;

/* ------------------------------------------------------------------------ */
/* Codificacao                                                              */
/* ------------------------------------------------------------------------ */

/*
 * Code page usada para os textos enviados a DLL.
 *
 * O manual da Elgin declara os textos como "const char *" sem informar a
 * codificacao. Por padrao usamos a code page ANSI do Windows (GetACP), que e a
 * convencao dos exemplos em C e o que o JNA usa quando a JVM tem o charset
 * padrao do sistema. Se a sua DLL/impressora esperar UTF-8, compile com
 * -DE1_USAR_UTF8.
 */
static UINT util_codificacao_dll(void)
{
#ifdef E1_USAR_UTF8
    return CP_UTF8;
#else
    return GetACP();
#endif
}

static bool cp_aceita_flags_extras(UINT cp)
{
    if (cp == CP_UTF8 || cp == 65000 || cp == 54936 || cp == 42) return false;
    if (cp >= 50220 && cp <= 50229) return false;
    if (cp >= 57002 && cp <= 57011) return false;
    return true;
}

/*
 * UTF-16 -> codificacao da DLL. Caracteres sem representacao viram '?'
 * (mesmo comportamento do encoder do Java), sem "best fit".
 * Com dest == NULL e cap == 0 devolve apenas o tamanho necessario.
 */
static int wide_para_dll(const WCHAR *w, int nw, char *dest, int cap)
{
    UINT   cp      = util_codificacao_dll();
    DWORD  flags   = 0;
    LPCSTR padrao  = NULL;
    BOOL   usado   = FALSE;
    BOOL  *pusado  = NULL;

    if (cp_aceita_flags_extras(cp)) {
        flags  = WC_NO_BEST_FIT_CHARS;
        padrao = "?";
        pusado = &usado;
    }
    return WideCharToMultiByte(cp, flags, w, nw, dest, cap, padrao, pusado);
}

/* ------------------------------------------------------------------------ */
/* Saida                                                                    */
/* ------------------------------------------------------------------------ */

void util_iniciar(void)
{
    DWORD modo;

    g_entrada = GetStdHandle(STD_INPUT_HANDLE);
    g_saida   = GetStdHandle(STD_OUTPUT_HANDLE);

    g_entrada_console = g_entrada != NULL && g_entrada != INVALID_HANDLE_VALUE &&
                        GetConsoleMode(g_entrada, &modo);
    g_saida_console   = g_saida != NULL && g_saida != INVALID_HANDLE_VALUE &&
                        GetConsoleMode(g_saida, &modo);
}

static void escrever(const char *utf8)
{
    if (g_saida_console) {
        WCHAR w[BUF_SAIDA];
        int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, BUF_SAIDA);
        if (n > 1) {
            DWORD escritos = 0;
            if (WriteConsoleW(g_saida, w, (DWORD)(n - 1), &escritos, NULL)) return;
        }
    }
    fputs(utf8, stdout);
    fflush(stdout);
}

void util_printf(const char *fmt, ...)
{
    char buf[BUF_SAIDA];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    escrever(buf);
}

/* ------------------------------------------------------------------------ */
/* Entrada                                                                  */
/* ------------------------------------------------------------------------ */

bool util_entrada_encerrada(void)
{
    return g_eof;
}

/* Le uma linha do console em UTF-16. */
static UtilStatus ler_linha_console(WCHAR *w, size_t wcap, size_t *n, bool *estourou)
{
    size_t len = 0;
    bool terminou = false, leu_algo = false, ctrl_z = false;

    *estourou = false;
    while (!terminou) {
        WCHAR bloco[CHUNK_CONSOLE];
        DWORD lidos = 0;
        DWORD i;

        if (!ReadConsoleW(g_entrada, bloco, CHUNK_CONSOLE, &lidos, NULL) || lidos == 0) {
            if (!leu_algo) return UTIL_EOF;
            break;
        }
        leu_algo = true;
        for (i = 0; i < lidos; i++) {
            WCHAR c = bloco[i];
            if (c == (WCHAR)'\n') { terminou = true; break; }
            if (c == (WCHAR)'\r') continue;
            if (c == 0x1A && len == 0) { ctrl_z = true; continue; }   /* Ctrl+Z */
            if (len < wcap) w[len++] = c; else *estourou = true;
        }
    }
    if (ctrl_z && len == 0) return UTIL_EOF;
    *n = len;
    return UTIL_OK;
}

/* Le uma linha de stdin redirecionado (pipe/arquivo), assumindo UTF-8. */
static UtilStatus ler_linha_pipe(WCHAR *w, size_t wcap, size_t *n, bool *estourou)
{
    size_t cap_bytes = wcap * 4, len = 0;
    char *bytes = (char *)malloc(cap_bytes + 1);
    bool leu = false;
    int c, nw = 0;

    *estourou = false;
    if (!bytes) return UTIL_EOF;

    while ((c = getc(stdin)) != EOF) {
        leu = true;
        if (c == '\n') break;
        if (c == '\r') continue;
        if (len < cap_bytes) bytes[len++] = (char)c; else *estourou = true;
    }
    if (!leu) { free(bytes); return UTIL_EOF; }

    if (len > 0) {
        nw = MultiByteToWideChar(CP_UTF8, 0, bytes, (int)len, w, (int)wcap);
        if (nw <= 0) { nw = 0; *estourou = true; }
    }
    free(bytes);
    *n = (size_t)nw;
    return UTIL_OK;
}

UtilStatus util_ler_linha(const char *prompt, char *dest, size_t cap)
{
    WCHAR w[UTIL_LINHA_MAX];
    size_t n = 0;
    bool estourou = false;
    UtilStatus st;
    int r;

    if (!dest || cap < 2 || cap > UTIL_LINHA_MAX) return UTIL_LONGA;
    dest[0] = '\0';

    if (prompt) escrever(prompt);
    if (g_eof) return UTIL_EOF;

    st = g_entrada_console ? ler_linha_console(w, UTIL_LINHA_MAX, &n, &estourou)
                           : ler_linha_pipe(w, UTIL_LINHA_MAX, &n, &estourou);
    if (st == UTIL_EOF) { g_eof = true; return UTIL_EOF; }
    if (estourou) return UTIL_LONGA;
    if (n == 0) return UTIL_OK;

    r = wide_para_dll(w, (int)n, dest, (int)cap - 1);
    if (r <= 0) { dest[0] = '\0'; return UTIL_LONGA; }
    dest[r] = '\0';
    return UTIL_OK;
}

bool util_parse_int(const char *s, int *out)
{
    size_t i = 0;
    bool negativo = false;
    long long acc = 0;

    if (!s) return false;
    if (s[0] == '-') { negativo = true; i = 1; }
    else if (s[0] == '+') { i = 1; }
    if (s[i] == '\0') return false;

    for (; s[i] != '\0'; i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        acc = acc * 10 + (s[i] - '0');
        if (acc > 2147483648LL) return false;
    }
    if (negativo) acc = -acc;
    if (acc > INT_MAX || acc < INT_MIN) return false;
    *out = (int)acc;
    return true;
}

UtilStatus util_ler_inteiro(const char *prompt, int *valor)
{
    for (;;) {
        char linha[64];
        UtilStatus st = util_ler_linha(prompt, linha, sizeof linha);
        if (st == UTIL_EOF) return UTIL_EOF;
        if (st == UTIL_OK && util_parse_int(linha, valor)) return UTIL_OK;
        escrever("Digite apenas números.\n");
    }
}

/* ------------------------------------------------------------------------ */
/* Arquivos                                                                 */
/* ------------------------------------------------------------------------ */

char *util_ler_arquivo_texto(const char *nome)
{
    FILE *f;
    long tam;
    unsigned char *bruto = NULL;
    WCHAR *w = NULL;
    char *saida = NULL;
    size_t offset = 0, n;
    int nw, nb;

    if (!nome || !*nome) return NULL;
    f = fopen(nome, "rb");
    if (!f) return NULL;

    if (fseek(f, 0, SEEK_END) != 0 || (tam = ftell(f)) < 0 ||
        tam > LIMITE_ARQUIVO_BYTES || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    bruto = (unsigned char *)malloc((size_t)tam + 1);
    if (!bruto) { fclose(f); return NULL; }
    if (tam > 0 && fread(bruto, 1, (size_t)tam, f) != (size_t)tam) {
        free(bruto);
        fclose(f);
        return NULL;
    }
    fclose(f);

    /* O BOM UTF-8 nao faz parte do XML: se ficasse, viraria '?' antes de "<?xml". */
    if (tam >= 3 && bruto[0] == 0xEF && bruto[1] == 0xBB && bruto[2] == 0xBF) offset = 3;
    n = (size_t)tam - offset;

    if (n == 0) {                       /* arquivo vazio -> string vazia */
        saida = (char *)malloc(1);
        if (saida) saida[0] = '\0';
        free(bruto);
        return saida;
    }

    /* UTF-8 -> UTF-16 (bytes invalidos viram U+FFFD, como no Java). */
    nw = MultiByteToWideChar(CP_UTF8, 0, (const char *)bruto + offset, (int)n, NULL, 0);
    if (nw <= 0) goto falha;
    w = (WCHAR *)malloc((size_t)nw * sizeof(WCHAR));
    if (!w) goto falha;
    if (MultiByteToWideChar(CP_UTF8, 0, (const char *)bruto + offset, (int)n, w, nw) != nw) goto falha;

    /* UTF-16 -> codificacao da DLL. */
    nb = wide_para_dll(w, nw, NULL, 0);
    if (nb <= 0) goto falha;
    saida = (char *)malloc((size_t)nb + 1);
    if (!saida) goto falha;
    if (wide_para_dll(w, nw, saida, nb) != nb) { free(saida); saida = NULL; goto falha; }
    saida[nb] = '\0';

    free(w);
    free(bruto);
    return saida;

falha:
    free(w);
    free(bruto);
    return NULL;
}

/* ========================================================================== */
/* IMPRESSORA - carga e chamadas da DLL da Elgin                            */
/* ========================================================================== */

/* Capacidades dos campos de configuracao (incluindo o '\0'). */
#define IMPRESSORA_MODELO_MAX  64
#define IMPRESSORA_CONEXAO_MAX 128

/* Valor devolvido quando a funcao opcional nao existe na DLL; nao colide com os
 * codigos de erro da Elgin (-1 a -140). */
#define IMPRESSORA_ERRO_FUNCAO_AUSENTE INT_MIN

/*
 * Convencao de chamada.
 *
 * A documentacao oficial da Elgin (Plataforma de Comunicacao Elgin, modulo
 * "Termica") informa __stdcall para Windows. Em x64 so existe uma convencao, entao
 * a escolha so importa em compilacoes x86 (32 bits). Se a sua DLL x86 for
 * cdecl, compile com -DE1_CALL_CDECL.
 */
#if defined(E1_CALL_CDECL)
#define E1_CALL __cdecl
#else
#define E1_CALL __stdcall
#endif

typedef int (E1_CALL *Fn_AbreConexaoImpressora)(int tipo, const char *modelo, const char *conexao, int parametro);
typedef int (E1_CALL *Fn_FechaConexaoImpressora)(void);
typedef int (E1_CALL *Fn_ImpressaoTexto)(const char *dados, int posicao, int stilo, int tamanho);
typedef int (E1_CALL *Fn_Corte)(int avanco);
typedef int (E1_CALL *Fn_ImpressaoQRCode)(const char *dados, int tamanho, int nivelCorrecao);
typedef int (E1_CALL *Fn_ImpressaoCodigoBarras)(int tipo, const char *dados, int altura, int largura, int HRI);
typedef int (E1_CALL *Fn_AvancaPapel)(int linhas);
typedef int (E1_CALL *Fn_StatusImpressora)(int param);
typedef int (E1_CALL *Fn_AbreGavetaElgin)(void);
typedef int (E1_CALL *Fn_AbreGaveta)(int pino, int ti, int tf);
typedef int (E1_CALL *Fn_SinalSonoro)(int qtd, int tempoInicio, int tempoFim);
typedef int (E1_CALL *Fn_SemParametros)(void);
typedef int (E1_CALL *Fn_UmInteiro)(int valor);
typedef int (E1_CALL *Fn_ImprimeXMLSAT)(const char *dados, int param);
typedef int (E1_CALL *Fn_ImprimeXMLCancelamentoSAT)(const char *dados, const char *assQRCode, int param);

static struct {
    HMODULE dll;
    Fn_AbreConexaoImpressora     AbreConexaoImpressora;
    Fn_FechaConexaoImpressora    FechaConexaoImpressora;
    Fn_ImpressaoTexto            ImpressaoTexto;
    Fn_Corte                     Corte;
    Fn_ImpressaoQRCode           ImpressaoQRCode;
    Fn_ImpressaoCodigoBarras     ImpressaoCodigoBarras;
    Fn_AvancaPapel               AvancaPapel;
    Fn_StatusImpressora          StatusImpressora;
    Fn_AbreGavetaElgin           AbreGavetaElgin;
    Fn_AbreGaveta                AbreGaveta;
    Fn_SinalSonoro               SinalSonoro;
    Fn_SemParametros             ModoPagina;
    Fn_SemParametros             LimpaBufferModoPagina;
    Fn_SemParametros             ImprimeModoPagina;
    Fn_SemParametros             ModoPadrao;
    Fn_UmInteiro                 PosicaoImpressaoHorizontal;
    Fn_UmInteiro                 PosicaoImpressaoVertical;
    Fn_ImprimeXMLSAT             ImprimeXMLSAT;
    Fn_ImprimeXMLCancelamentoSAT ImprimeXMLCancelamentoSAT;
} g_e1;

static struct {
    int  tipo;
    char modelo[IMPRESSORA_MODELO_MAX];
    char conexao[IMPRESSORA_CONEXAO_MAX];
    int  parametro;
    bool definida;
} g_cfg;

static volatile bool g_conexao_aberta;

/*
 * Funcoes resolvidas na carga. As "obrigatorias" sao as usadas pelo menu; as
 * demais (declaradas na interface Java, mas nunca chamadas pelo menu) sao
 * opcionais: se faltarem, so falha quem tentar usa-las - igual ao JNA, que
 * resolve cada funcao apenas na primeira chamada.
 */
typedef struct { const char *nome; void *destino; bool obrigatoria; } EntradaDll;
#define ENTRADA(n, obrig) { #n, &g_e1.n, obrig }

static const EntradaDll g_tabela[] = {
    ENTRADA(AbreConexaoImpressora,     true),
    ENTRADA(FechaConexaoImpressora,    true),
    ENTRADA(ImpressaoTexto,            true),
    ENTRADA(Corte,                     true),
    ENTRADA(ImpressaoQRCode,           true),
    ENTRADA(ImpressaoCodigoBarras,     true),
    ENTRADA(AvancaPapel,               true),
    ENTRADA(AbreGaveta,                true),
    ENTRADA(SinalSonoro,               true),
    ENTRADA(ImprimeXMLSAT,             true),
    ENTRADA(ImprimeXMLCancelamentoSAT, true),
    ENTRADA(StatusImpressora,          false),
    ENTRADA(AbreGavetaElgin,           false),
    ENTRADA(ModoPagina,                false),
    ENTRADA(LimpaBufferModoPagina,     false),
    ENTRADA(ImprimeModoPagina,         false),
    ENTRADA(ModoPadrao,                false),
    ENTRADA(PosicaoImpressaoHorizontal,false),
    ENTRADA(PosicaoImpressaoVertical,  false),
};

/* ------------------------------------------------------------------------ */
/* Carga da DLL                                                             */
/* ------------------------------------------------------------------------ */

static bool caminho_na_pasta_atual(char *buf, size_t cap)
{
    DWORD n = GetFullPathNameA(E1_DLL_NOME, (DWORD)cap, buf, NULL);
    return n > 0 && n < cap;
}

static bool caminho_na_pasta_do_exe(char *buf, size_t cap)
{
    char *b1, *b2, *barra;
    DWORD n = GetModuleFileNameA(NULL, buf, (DWORD)cap);

    if (n == 0 || n >= cap) return false;
    b1 = strrchr(buf, '\\');
    b2 = strrchr(buf, '/');
    barra = (b1 > b2) ? b1 : b2;
    if (!barra) return false;
    barra[1] = '\0';
    if (strlen(buf) + strlen(E1_DLL_NOME) >= cap) return false;
    strcat(buf, E1_DLL_NOME);
    return true;
}

static void montar_erro_carga(char *erro, size_t cap, DWORD codigo)
{
    const char *dica = "";
    char arq[192];

    if (codigo == ERROR_MOD_NOT_FOUND) {
        dica = "O arquivo não foi encontrado (ou falta uma DLL da qual ele depende). "
               "Copie a DLL para a pasta atual ou para a pasta do executável.";
    } else if (codigo == ERROR_BAD_EXE_FORMAT) {
        snprintf(arq, sizeof arq,
                 "Arquitetura incompatível: este executável é de %d bits e a DLL precisa ser da mesma arquitetura (%s).",
                 (int)(sizeof(void *) * 8), sizeof(void *) == 8 ? "x64" : "x86");
        dica = arq;
    } else if (codigo == ERROR_ACCESS_DENIED) {
        dica = "Acesso negado ao arquivo da DLL.";
    }
    snprintf(erro, cap, "Não foi possível carregar %s (erro %lu). %s",
             E1_DLL_NOME, (unsigned long)codigo, dica);
}

bool impressora_carregar_dll(char *erro, size_t erro_cap)
{
    char p1[MAX_PATH], p2[MAX_PATH];
    HMODULE h = NULL;
    DWORD codigo = ERROR_MOD_NOT_FOUND;
    bool tem_p1, tem_p2;
    size_t i;

    if (g_e1.dll) return true;

    /* Como no Java: caminho absoluto a partir da pasta atual; se a DLL nao
     * estiver la, tenta a pasta do executavel. */
    tem_p1 = caminho_na_pasta_atual(p1, sizeof p1);
    tem_p2 = caminho_na_pasta_do_exe(p2, sizeof p2) && !(tem_p1 && strcmp(p1, p2) == 0);

    if (tem_p1) {
        h = LoadLibraryExA(p1, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!h) codigo = GetLastError();
    }
    if (!h && tem_p2) {
        DWORD c2;
        h = LoadLibraryExA(p2, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!h) {
            c2 = GetLastError();
            if (codigo == ERROR_MOD_NOT_FOUND) codigo = c2;   /* prefere o erro mais informativo */
        }
    }
    if (!h) {
        montar_erro_carga(erro, erro_cap, codigo);
        return false;
    }

    g_e1.dll = h;
    for (i = 0; i < sizeof g_tabela / sizeof g_tabela[0]; i++) {
        FARPROC p = GetProcAddress(h, g_tabela[i].nome);
        if (!p && g_tabela[i].obrigatoria) {
            snprintf(erro, erro_cap,
                     "A função '%s' não existe em %s (DLL de versão incompatível?).",
                     g_tabela[i].nome, E1_DLL_NOME);
            FreeLibrary(h);
            memset(&g_e1, 0, sizeof g_e1);
            return false;
        }
        memcpy(g_tabela[i].destino, &p, sizeof p);
    }
    return true;
}

/* Declaracao antecipada (definida mais abaixo). */
void impressora_fechar_se_aberta(void);

void impressora_descarregar(void)
{
    impressora_fechar_se_aberta();
    if (g_e1.dll && !g_conexao_aberta) {
        FreeLibrary(g_e1.dll);
        memset(&g_e1, 0, sizeof g_e1);
    }
}

/* ------------------------------------------------------------------------ */
/* Estado                                                                   */
/* ------------------------------------------------------------------------ */

void impressora_definir_config(int tipo, const char *modelo, const char *conexao, int parametro)
{
    g_cfg.tipo = tipo;
    snprintf(g_cfg.modelo, sizeof g_cfg.modelo, "%s", modelo ? modelo : "");
    snprintf(g_cfg.conexao, sizeof g_cfg.conexao, "%s", conexao ? conexao : "");
    g_cfg.parametro = parametro;
    g_cfg.definida = true;
}

bool impressora_configurada(void)     { return g_cfg.definida; }
bool impressora_conexao_aberta(void)  { return g_conexao_aberta; }

void impressora_fechar_se_aberta(void)
{
    if (g_conexao_aberta && g_e1.FechaConexaoImpressora) {
        if (g_e1.FechaConexaoImpressora() == 0) g_conexao_aberta = false;
    }
}

/* ------------------------------------------------------------------------ */
/* Chamadas                                                                 */
/* ------------------------------------------------------------------------ */

#define EXIGIR(fn) do { if (!g_e1.fn) return IMPRESSORA_ERRO_FUNCAO_AUSENTE; } while (0)

int impressora_abre_conexao(void)
{
    int r;
    EXIGIR(AbreConexaoImpressora);
    r = g_e1.AbreConexaoImpressora(g_cfg.tipo, g_cfg.modelo, g_cfg.conexao, g_cfg.parametro);
    if (r == 0) g_conexao_aberta = true;
    return r;
}

int impressora_fecha_conexao(void)
{
    int r;
    EXIGIR(FechaConexaoImpressora);
    r = g_e1.FechaConexaoImpressora();
    if (r == 0) g_conexao_aberta = false;
    return r;
}

int impressora_impressao_texto(const char *dados, int posicao, int estilo, int tamanho)
{ EXIGIR(ImpressaoTexto); return g_e1.ImpressaoTexto(dados, posicao, estilo, tamanho); }

int impressora_corte(int avanco)
{ EXIGIR(Corte); return g_e1.Corte(avanco); }

int impressora_impressao_qrcode(const char *dados, int tamanho, int nivel_correcao)
{ EXIGIR(ImpressaoQRCode); return g_e1.ImpressaoQRCode(dados, tamanho, nivel_correcao); }

int impressora_impressao_codigo_barras(int tipo, const char *dados, int altura, int largura, int hri)
{ EXIGIR(ImpressaoCodigoBarras); return g_e1.ImpressaoCodigoBarras(tipo, dados, altura, largura, hri); }

int impressora_avanca_papel(int linhas)
{ EXIGIR(AvancaPapel); return g_e1.AvancaPapel(linhas); }

int impressora_status(int param)
{ EXIGIR(StatusImpressora); return g_e1.StatusImpressora(param); }

int impressora_abre_gaveta_elgin(void)
{ EXIGIR(AbreGavetaElgin); return g_e1.AbreGavetaElgin(); }

int impressora_abre_gaveta(int pino, int ti, int tf)
{ EXIGIR(AbreGaveta); return g_e1.AbreGaveta(pino, ti, tf); }

int impressora_sinal_sonoro(int qtd, int tempo_inicio, int tempo_fim)
{ EXIGIR(SinalSonoro); return g_e1.SinalSonoro(qtd, tempo_inicio, tempo_fim); }

int impressora_modo_pagina(void)
{ EXIGIR(ModoPagina); return g_e1.ModoPagina(); }

int impressora_limpa_buffer_modo_pagina(void)
{ EXIGIR(LimpaBufferModoPagina); return g_e1.LimpaBufferModoPagina(); }

int impressora_imprime_modo_pagina(void)
{ EXIGIR(ImprimeModoPagina); return g_e1.ImprimeModoPagina(); }

int impressora_modo_padrao(void)
{ EXIGIR(ModoPadrao); return g_e1.ModoPadrao(); }

int impressora_posicao_horizontal(int posicao)
{ EXIGIR(PosicaoImpressaoHorizontal); return g_e1.PosicaoImpressaoHorizontal(posicao); }

int impressora_posicao_vertical(int posicao)
{ EXIGIR(PosicaoImpressaoVertical); return g_e1.PosicaoImpressaoVertical(posicao); }

int impressora_imprime_xml_sat(const char *dados, int param)
{ EXIGIR(ImprimeXMLSAT); return g_e1.ImprimeXMLSAT(dados, param); }

int impressora_imprime_xml_cancelamento_sat(const char *dados, const char *ass_qrcode, int param)
{ EXIGIR(ImprimeXMLCancelamentoSAT); return g_e1.ImprimeXMLCancelamentoSAT(dados, ass_qrcode, param); }

/* ========================================================================== */
/* LOGIN                                                                    */
/* ========================================================================== */

#define CAMPO_MAX 128

/*
 * Comparacao em tempo (quase) constante: nao interrompe no primeiro byte
 * diferente. Reduz vazamento por tempo, mas NAO resolve o problema de fundo:
 * as credenciais continuam em texto puro no executavel (ver config.h).
 */
static bool textos_iguais(const char *a, const char *b)
{
    size_t la = strlen(a), lb = strlen(b);
    size_t n = la > lb ? la : lb, i;
    unsigned char dif = (unsigned char)(la != lb);

    for (i = 0; i < n; i++) {
        unsigned char ca = i < la ? (unsigned char)a[i] : 0;
        unsigned char cb = i < lb ? (unsigned char)b[i] : 0;
        dif |= (unsigned char)(ca ^ cb);
    }
    return dif == 0;
}

bool login_executar(void)
{
    int tentativa;

    for (tentativa = 1; tentativa <= LOGIN_MAX_TENTATIVAS; tentativa++) {
        char usuario[CAMPO_MAX], senha[CAMPO_MAX];
        UtilStatus su, ss;
        bool ok;

        su = util_ler_linha("Usuário: ", usuario, sizeof usuario);
        if (su == UTIL_EOF) return false;
        ss = util_ler_linha("Senha: ", senha, sizeof senha);
        if (ss == UTIL_EOF) {
            SecureZeroMemory(usuario, sizeof usuario);
            return false;
        }

        /* Campo maior que o buffer nunca coincide com a credencial. */
        ok = su == UTIL_OK && ss == UTIL_OK &&
             textos_iguais(usuario, LOGIN_USUARIO) && textos_iguais(senha, LOGIN_SENHA);

        SecureZeroMemory(senha, sizeof senha);
        SecureZeroMemory(usuario, sizeof usuario);

        if (ok) {
            util_printf("Login realizado com sucesso!\n");
            return true;
        }
        util_printf("Dados incorretos. Restam %d tentativa(s).\n", LOGIN_MAX_TENTATIVAS - tentativa);
    }

    util_printf("Tentativas esgotadas.\n");
    return false;
}

/* ========================================================================== */
/* OPERACOES - acoes do menu                                                */
/* ========================================================================== */

/* Nome de arquivo: MAX_PATH do Windows. */
#define NOME_ARQUIVO_MAX 260

/* Primeira linha de toda operacao que usa a impressora: nao permite imprimir
 * com a conexao fechada. */
static bool exigir_conexao(void)
{
    if (!impressora_conexao_aberta()) {
        util_printf("Conexão fechada. Abra a conexão antes (opção 2).\n");
        return false;
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* Conexao                                                                  */
/* ------------------------------------------------------------------------ */

void op_configurar_conexao(void)
{
    int tipo, parametro;
    char modelo[IMPRESSORA_MODELO_MAX], conexao[IMPRESSORA_CONEXAO_MAX];
    UtilStatus st;

    if (util_ler_inteiro("Tipo (ex: 1 para USB): ", &tipo) == UTIL_EOF) return;

    st = util_ler_linha("Modelo (ex: i8 ou i9): ", modelo, sizeof modelo);
    if (st == UTIL_EOF) return;
    if (st == UTIL_LONGA) { util_printf("Modelo muito longo. Configuração não alterada.\n"); return; }

    st = util_ler_linha("Conexão (ex: USB): ", conexao, sizeof conexao);
    if (st == UTIL_EOF) return;
    if (st == UTIL_LONGA) { util_printf("Conexão muito longa. Configuração não alterada.\n"); return; }

    if (util_ler_inteiro("Parâmetro (ex: 0): ", &parametro) == UTIL_EOF) return;

    impressora_definir_config(tipo, modelo, conexao, parametro);
    util_printf("Configuração salva!\n");
}

void op_abrir_conexao(void)
{
    char erro[512];
    int retorno;

    if (impressora_conexao_aberta()) {
        util_printf("Conexão já está aberta.\n");
        return;
    }
    /* Diferenca deliberada em relacao ao Java: la, abrir sem configurar passava
     * NULL (modelo/conexao) para a DLL, o que e comportamento indefinido. */
    if (!impressora_configurada()) {
        util_printf("Conexão não configurada. Configure antes (opção 1).\n");
        return;
    }
    if (!impressora_carregar_dll(erro, sizeof erro)) {
        util_printf("%s\n", erro);
        return;
    }

    retorno = impressora_abre_conexao();
    if (retorno == 0) {
        util_printf("Conexão aberta com sucesso.\n");
    } else {
        util_printf("Erro ao abrir conexão. Código de erro: %d\n", retorno);
    }
}

void op_fechar_conexao(void)
{
    int retorno;

    if (impressora_conexao_aberta()) {
        retorno = impressora_fecha_conexao();
        if (retorno == 0) {
            util_printf("Conexão fechada com sucesso.\n");
        } else {
            util_printf("Erro ao fechar conexão. Código: %d\n", retorno);
        }
    } else {
        util_printf("Conexão já está fechada.\n");
    }
}

/* ------------------------------------------------------------------------ */
/* Impressao                                                                */
/* ------------------------------------------------------------------------ */

void op_imprimir_texto(void)
{
    char texto[UTIL_LINHA_MAX];
    int copias;
    long long i;
    UtilStatus st;

    if (!exigir_conexao()) return;

    st = util_ler_linha("Texto a imprimir: ", texto, sizeof texto);
    if (st == UTIL_EOF) return;
    if (st == UTIL_LONGA) {
        util_printf("Texto muito longo (máximo %d caracteres).\n", UTIL_LINHA_MAX - 1);
        return;
    }
    if (util_ler_inteiro("Quantas cópias? ", &copias) == UTIL_EOF) return;

    for (i = 1; i <= copias; i++) {
        /* Atenção: no ImpressaoTexto, só é erro se for negativo (< 0). */
        int retorno = impressora_impressao_texto(texto, 1, 4, 0);
        if (retorno >= 0) {
            util_printf("Cópia %lld impressa!\n", i);
        } else {
            util_printf("Erro ao imprimir. Código: %d\n", retorno);
        }
    }
    impressora_corte(5);
}

void op_imprimir_qrcode(void)
{
    char dados[UTIL_LINHA_MAX];
    int retorno;
    UtilStatus st;

    if (!exigir_conexao()) return;

    st = util_ler_linha("Conteúdo do QR Code: ", dados, sizeof dados);
    if (st == UTIL_EOF) return;
    if (st == UTIL_LONGA) {
        util_printf("Conteúdo muito longo (máximo %d caracteres).\n", UTIL_LINHA_MAX - 1);
        return;
    }

    retorno = impressora_impressao_qrcode(dados, 6, 4);
    if (retorno == 0) {
        util_printf("QR Code impresso!\n");
        impressora_corte(5);
    } else {
        util_printf("Erro ao imprimir QR Code. Código: %d\n", retorno);
    }
}

void op_imprimir_codigo_barras(void)
{
    int retorno;

    if (!exigir_conexao()) return;

    retorno = impressora_impressao_codigo_barras(8, "{A012345678912", 100, 2, 3);
    if (retorno == 0) {
        util_printf("Código de barras impresso!\n");
        impressora_corte(5);
    } else {
        util_printf("Erro ao imprimir código de barras. Código: %d\n", retorno);
    }
}

void op_imprimir_xml_sat(void)
{
    char nome[NOME_ARQUIVO_MAX];
    char *xml;
    int retorno;
    UtilStatus st;

    if (!exigir_conexao()) return;

    st = util_ler_linha("Nome do arquivo XML (ex: XMLSAT.xml): ", nome, sizeof nome);
    if (st == UTIL_EOF) return;
    xml = (st == UTIL_OK) ? util_ler_arquivo_texto(nome) : NULL;
    if (xml == NULL) {
        util_printf("Arquivo não encontrado.\n");
        return;
    }

    retorno = impressora_imprime_xml_sat(xml, 0);
    free(xml);
    if (retorno == 0) {
        util_printf("XML SAT impresso!\n");
        impressora_corte(5);
    } else {
        util_printf("Erro ao imprimir XML SAT. Código: %d\n", retorno);
    }
}

void op_imprimir_xml_cancelamento_sat(void)
{
    char nome[NOME_ARQUIVO_MAX];
    char *xml;
    int retorno;
    UtilStatus st;

    if (!exigir_conexao()) return;

    st = util_ler_linha("Nome do arquivo XML (ex: CANC_SAT.xml): ", nome, sizeof nome);
    if (st == UTIL_EOF) return;
    xml = (st == UTIL_OK) ? util_ler_arquivo_texto(nome) : NULL;
    if (xml == NULL) {
        util_printf("Arquivo não encontrado.\n");
        return;
    }

    retorno = impressora_imprime_xml_cancelamento_sat(xml, ASS_QRCODE, 0);
    free(xml);
    if (retorno == 0) {
        util_printf("XML Cancelamento SAT impresso!\n");
        impressora_corte(5);
    } else {
        util_printf("Erro ao imprimir cancelamento SAT. Código: %d\n", retorno);
    }
}

/* ------------------------------------------------------------------------ */
/* Gaveta, som e papel                                                      */
/* ------------------------------------------------------------------------ */

void op_abrir_gaveta(void)
{
    int retorno;

    if (!exigir_conexao()) return;

    retorno = impressora_abre_gaveta(1, 5, 10);
    if (retorno == 0) {
        util_printf("Gaveta aberta!\n");
    } else {
        util_printf("Erro ao abrir gaveta. Código: %d\n", retorno);
    }
}

void op_sinal_sonoro(void)
{
    int qtd, retorno;

    if (!exigir_conexao()) return;
    if (util_ler_inteiro("Quantos bips? ", &qtd) == UTIL_EOF) return;

    retorno = impressora_sinal_sonoro(qtd, 50, 5);
    if (retorno == 0) {
        util_printf("Bip executado!\n");
    } else {
        util_printf("Erro no sinal sonoro. Código: %d\n", retorno);
    }
}

void op_avancar_papel(void)
{
    int linhas, retorno;

    if (!exigir_conexao()) return;
    if (util_ler_inteiro("Quantas linhas avançar? ", &linhas) == UTIL_EOF) return;

    retorno = impressora_avanca_papel(linhas);
    if (retorno == 0) {
        util_printf("Papel avançado!\n");
    } else {
        util_printf("Erro ao avançar papel. Código: %d\n", retorno);
    }
}

/* ========================================================================== */
/* MAIN - inicializacao, login e menu                                       */
/* ========================================================================== */

/*
 * Ctrl+C, fechar a janela, logoff ou desligamento: tenta fechar a conexao com
 * a impressora antes do processo terminar. O tratador roda em outra thread;
 * o fechamento e "melhor esforco".
 */
static BOOL WINAPI tratar_sinal_console(DWORD evento)
{
    switch (evento) {
    case CTRL_C_EVENT:
    case CTRL_BREAK_EVENT:
    case CTRL_CLOSE_EVENT:
    case CTRL_LOGOFF_EVENT:
    case CTRL_SHUTDOWN_EVENT:
        impressora_fechar_se_aberta();
        break;
    default:
        break;
    }
    return FALSE;   /* deixa o Windows encerrar o processo normalmente */
}

static void exibir_menu(void)
{
    util_printf("\n*************************************************\n");
    util_printf("**************** MENU IMPRESSORA *******************\n");
    util_printf("*************************************************\n\n");

    util_printf("1  - Configurar Conexao\n");
    util_printf("2  - Abrir Conexao\n");
    util_printf("3  - Fechar Conexao\n");
    util_printf("4  - Imprimir Texto\n");
    util_printf("5  - Imprimir QR Code\n");
    util_printf("6  - Imprimir Codigo de Barras\n");
    util_printf("7  - Imprimir XML SAT\n");
    util_printf("8  - Imprimir XML Cancelamento SAT\n");
    util_printf("9  - Abrir Gaveta\n");
    util_printf("10 - Sinal Sonoro\n");
    util_printf("11 - Avancar Papel\n");
    util_printf("0  - Sair\n");
}

int main(void)
{
    int opcao = -1;

    util_iniciar();
    atexit(impressora_fechar_se_aberta);
    SetConsoleCtrlHandler(tratar_sinal_console, TRUE);

    if (!login_executar()) {
        return 0;   /* errou 3 vezes: encerra o programa (codigo 0, como o Java) */
    }

    while (opcao != 0) {
        exibir_menu();
        if (util_ler_inteiro("\nDigite a opção desejada: ", &opcao) == UTIL_EOF) {
            break;   /* entrada encerrada: o fechamento da conexao vem logo abaixo */
        }

        switch (opcao) {
        case 1:  op_configurar_conexao();            break;
        case 2:  op_abrir_conexao();                 break;
        case 3:  op_fechar_conexao();                break;
        case 4:  op_imprimir_texto();                break;
        case 5:  op_imprimir_qrcode();               break;
        case 6:  op_imprimir_codigo_barras();        break;
        case 7:  op_imprimir_xml_sat();              break;
        case 8:  op_imprimir_xml_cancelamento_sat(); break;
        case 9:  op_abrir_gaveta();                  break;
        case 10: op_sinal_sonoro();                  break;
        case 11: op_avancar_papel();                 break;
        case 0:
            op_fechar_conexao();
            util_printf("Programa encerrado.\n");
            break;
        default:
            util_printf("Opção inválida.\n");
            break;
        }

        if (opcao != 0 && util_entrada_encerrada()) {
            break;   /* EOF no meio de uma operacao */
        }
    }

    if (util_entrada_encerrada() && opcao != 0) {
        util_printf("\nEntrada encerrada. Fechando a conexão e saindo.\n");
    }

    /* Garante que a conexao nao fica aberta, mesmo se a opcao 0 falhou ao fechar. */
    impressora_fechar_se_aberta();
    impressora_descarregar();
    return 0;
}
