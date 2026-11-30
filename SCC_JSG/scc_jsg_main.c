#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <locale.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

// Constantes e estruturas principais 

#define NUM_MAX_CAD 1024
#define MAX_MORADORES_RESIDENCIA 20
#define CHAVE_CRIPTO 7 // Pula 7 casas na tabela ASCII

#define PASTA_DADOS "dados"
#define PASTA_TERMOS_LGPD "termos_lgpd"
#define PASTA_RELATORIOS "relatorios"

typedef struct Morador {
    char nome[256];
    int idade;
    char telefone[30];
} Morador;

typedef struct Residencia {
    int ocupado;
    int id;
    char rua[120];
    char numero[20];
    char telefone_principal[30];
    int qtd_moradores;
    Morador moradores[MAX_MORADORES_RESIDENCIA];
    int consentimento_lgpd;
} Residencia;

typedef struct Demanda {
    int ocupado;
    int protocolo;
    char categoria[50];
    char rua[120];
    char descricao[256];
    int status; // 1 = Aberto, 2 = Em Andamento, 3 = Resolvido
} Demanda;

typedef struct MetricaMensal {
    int ocupado;
    char periodo[20];
    int insta_alcance;
    int insta_seguidores;
    float insta_engajamento;
    int novos_cadastros;
    int presentes_reuniao;
} MetricaMensal;

// Vars globais 

Residencia vetor_residencias[NUM_MAX_CAD];
int total_residencias = 0;
int proximo_id_residencia = 1;
char caminho_arquivo_residencias[256];

Demanda vetor_demandas[NUM_MAX_CAD];
int total_demandas = 0;
int proximo_protocolo_demanda = 1;
char caminho_arquivo_demandas[256];

MetricaMensal vetor_metricas[NUM_MAX_CAD];
int total_metricas = 0;
char caminho_arquivo_metricas[256];

// Protótipos das funções

void configurar_idioma_console();
void criar_diretorio_se_nao_existir(const char *caminho);
void inicializar_pastas_sistema();
void limpar_buffer();
void ler_linha_segura(char *buffer, int tamanho);
void remover_espacos_extremidades(char *str);
void texto_para_minusculo(char *origem, char *destino);
void obter_texto_status(int status, char *destino);
int residencia_contar_idosos(Residencia res);
void criptografar_texto(char *origem, char *destino);
void descriptografar_texto(char *origem, char *destino);
void gerar_termo_consentimento_txt(Residencia res);

void residencias_inicializar();
int residencias_verificar_capacidade_maxima();
void residencias_inserir(Residencia res);
Residencia residencias_pesquisar_por_id(int id);
int residencias_remover_por_id(int id);
void residencias_inicializar_arquivo();
void residencias_carregar_dados_arquivo();
void residencias_salvar_dados_arquivo();

void demandas_inicializar();
int demandas_verificar_capacidade_maxima();
void demandas_inserir(Demanda demanda);
int demandas_atualizar_status(int protocolo, int novo_status);
void demandas_inicializar_arquivo();
void demandas_carregar_dados_arquivo();
void demandas_salvar_dados_arquivo();

void metricas_inicializar();
int metricas_verificar_capacidade_maxima();
void metricas_inserir(MetricaMensal metrica);
void metricas_inicializar_arquivo();
void metricas_carregar_dados_arquivo();
void metricas_salvar_dados_arquivo();

int tela_menu_opcoes();
void tela_cadastrar_residencia();
void tela_pesquisar_residencia();
void tela_remover_residencia();
void tela_registrar_demanda();
void tela_gerenciar_demandas();
void tela_registrar_metricas();
void tela_relatorio_geral();
void gerar_arquivo_relatorio_txt();
int tela_sair();

int tela_mensagem(char *mensagem);
void leia_texto(char *rotulo, char *str, int min_len, int max_len);
void leia_texto_somente_letras(char *rotulo, char *str, int min_len, int max_len, int permitir_ponto);
void leia_numero_residencia(char *rotulo, char *str, int max_len);
void leia_telefone(char *rotulo, char *str, int max_len);
void leia_periodo_mes_ano(char *rotulo, char *str);
int leia_inteiro_intervalo(char *rotulo, int min_val, int max_val);
float leia_float_positivo(char *rotulo);

// Função principal

int main()
{
    configurar_idioma_console();

    int sair = 0;
    int opcao;

    // Cria as pastas, zera os vetores e carrega o que já tava salvo nos arquivos
    inicializar_pastas_sistema();

    residencias_inicializar();
    demandas_inicializar();
    metricas_inicializar();

    residencias_inicializar_arquivo();
    demandas_inicializar_arquivo();
    metricas_inicializar_arquivo();

    residencias_carregar_dados_arquivo();
    demandas_carregar_dados_arquivo();
    metricas_carregar_dados_arquivo();

    // Loop principal que mantém o menu rodando até o usuário sair
    do
    {
        opcao = tela_menu_opcoes();

        switch(opcao)
        {
            case 1:
                tela_cadastrar_residencia();
                break;

            case 2:
                tela_pesquisar_residencia();
                break;

            case 3:
                tela_remover_residencia();
                break;

            case 4:
                tela_registrar_demanda();
                break;

            case 5:
                tela_gerenciar_demandas();
                break;

            case 6:
                tela_registrar_metricas();
                break;

            case 7:
                tela_relatorio_geral();
                break;

            case 8:
                sair = tela_sair();
                break;

            default:
                printf("\nOpção Inválida! Digite apenas um número entre 1 e 8.\n");
                system("pause");
        }

    } while(sair == 0);

    // Salva tudo antes de fechar 
    residencias_salvar_dados_arquivo();
    demandas_salvar_dados_arquivo();
    metricas_salvar_dados_arquivo();

    system("cls");
    printf("\n[SCC-JSG] Dados salvos e protegidos com sucesso. Fim da execução do programa!\n");

    return 0;
}

// Funções auxiliares e LGPD

void configurar_idioma_console()
{
    int arquivo_utf8 = (strlen("á") == 2);

#ifdef _WIN32
    if(arquivo_utf8)
    {
        SetConsoleOutputCP(65001);
        SetConsoleCP(65001);
        if(setlocale(LC_ALL, ".UTF8") == NULL)
            setlocale(LC_ALL, "");
    }
    else
    {
        SetConsoleOutputCP(1252);
        SetConsoleCP(1252);
        if(setlocale(LC_ALL, "Portuguese_Brazil.1252") == NULL)
            if(setlocale(LC_ALL, "Portuguese") == NULL)
                setlocale(LC_ALL, "");
    }
#else
    (void)arquivo_utf8;
    if(setlocale(LC_ALL, "pt_BR.UTF-8") == NULL)
        setlocale(LC_ALL, "");
#endif

    setlocale(LC_NUMERIC, "C"); // Mantém ponto nos decimais pra não dar erro na hora de salvar/ler
}

void criar_diretorio_se_nao_existir(const char *caminho)
{
#ifdef _WIN32
    CreateDirectoryA(caminho, NULL);
#else
    mkdir(caminho, 0777);
#endif
}

void inicializar_pastas_sistema()
{
    criar_diretorio_se_nao_existir(PASTA_DADOS);
    criar_diretorio_se_nao_existir(PASTA_TERMOS_LGPD);
    criar_diretorio_se_nao_existir(PASTA_RELATORIOS);
}

void limpar_buffer()
{
    int c;
    while((c = getchar()) != '\n' && c != EOF);
}

void ler_linha_segura(char *buffer, int tamanho)
{
    if(fgets(buffer, tamanho, stdin) != NULL)
    {
        size_t len = strlen(buffer);
        if(len > 0 && buffer[len - 1] == '\n')
        {
            buffer[len - 1] = '\0';
        }
        else
        {
            limpar_buffer();
        }
    }
    else
    {
        buffer[0] = '\0';
    }
}

void remover_espacos_extremidades(char *str)
{
    int inicio = 0;
    int fim = (int)strlen(str) - 1;

    while(str[inicio] == ' ' || str[inicio] == '\t')
        inicio++;

    while(fim >= inicio && (str[fim] == ' ' || str[fim] == '\t'))
        fim--;

    int j = 0;
    for(int i = inicio; i <= fim; i++)
    {
        str[j++] = str[i];
    }
    str[j] = '\0';
}

void texto_para_minusculo(char *origem, char *destino)
{
    int i = 0;
    while(origem[i] != '\0')
    {
        unsigned char c = (unsigned char)origem[i];

        if(c == 0xC3 && origem[i + 1] != '\0')
        {
            unsigned char prox = (unsigned char)origem[i + 1];
            if(prox >= 0x80 && prox <= 0x9E && prox != 0x97)
            {
                destino[i] = (char)0xC3;
                destino[i + 1] = (char)(prox + 0x20);
                i += 2;
                continue;
            }
        }

        destino[i] = (char)tolower(c);
        i++;
    }
    destino[i] = '\0';
}

void obter_texto_status(int status, char *destino)
{
    if(status == 1)
        strcpy(destino, "ABERTO");
    else if(status == 2)
        strcpy(destino, "EM ANDAMENTO");
    else
        strcpy(destino, "RESOLVIDO");
}

int residencia_contar_idosos(Residencia res)
{
    int qtd_idosos = 0;
    for(int i = 0; i < res.qtd_moradores; i++)
    {
        if(res.moradores[i].idade >= 60)
            qtd_idosos++;
    }
    return qtd_idosos;
}

// Embaralha o texto usando cifra de cesar antes de salvar no arquivo
void criptografar_texto(char *origem, char *destino)
{
    int i = 0;
    while(origem[i] != '\0')
    {
        unsigned char c = (unsigned char)origem[i];

        if(c == ' ')
            c = '_';

        if(c >= 33 && c <= 126)
        {
            destino[i] = (char)(33 + ((c - 33 + CHAVE_CRIPTO) % 94));
        }
        else
        {
            destino[i] = origem[i];
        }
        i++;
    }
    destino[i] = '\0';
}

// Desfaz o embaralhamento 
void descriptografar_texto(char *origem, char *destino)
{
    int i = 0;
    while(origem[i] != '\0')
    {
        unsigned char c = (unsigned char)origem[i];

        if(c >= 33 && c <= 126)
        {
            int dec = (c - 33 - CHAVE_CRIPTO) % 94;
            if(dec < 0) dec += 94;
            c = (unsigned char)(33 + dec);
        }

        if(c == '_')
            c = ' ';

        destino[i] = (char)c;
        i++;
    }
    destino[i] = '\0';
}

// Cria o arquivo do termo LGPD pro morador assinar
void gerar_termo_consentimento_txt(Residencia res)
{
    char nome_arquivo[200];
    sprintf(nome_arquivo, "%s/termo_consentimento_residencia_ID_%d.txt", PASTA_TERMOS_LGPD, res.id);

    FILE *fp = fopen(nome_arquivo, "w");
    if(fp == NULL)
    {
        printf("Aviso: Não foi possível gerar o arquivo do termo de consentimento.\n");
        return;
    }

    int qtd_idosos = residencia_contar_idosos(res);

    fprintf(fp, "====================================================================\n");
    fprintf(fp, "        TERMO DE CONSENTIMENTO PARA TRATAMENTO DE DADOS (LGPD)      \n");
    fprintf(fp, "             CADASTRO DE RESIDÊNCIA E MORADORES - SCC-JSG           \n");
    fprintf(fp, "      SISTEMA DE CADASTRO COMUNITÁRIO DO JARDIM SANTA GENEBRA       \n");
    fprintf(fp, "====================================================================\n\n");

    fprintf(fp, "1. DADOS DA RESIDÊNCIA CADASTRADA (Cadastro Residencial ID #%d):\n", res.id);
    fprintf(fp, "   - Endereço: %s, Nº %s\n", res.rua, res.numero);
    fprintf(fp, "   - Telefone / WhatsApp Principal: %s\n", res.telefone_principal);
    fprintf(fp, "   - Total de Moradores Cadastrados: %d pessoa(s)\n", res.qtd_moradores);
    if(qtd_idosos > 0)
        fprintf(fp, "   - Moradores Idosos (60+): Sim (%d idoso(s) na residência)\n\n", qtd_idosos);
    else
        fprintf(fp, "   - Moradores Idosos (60+): Não\n\n");

    fprintf(fp, "2. RELAÇÃO DE MORADORES INCLUÍDOS NESTE CADASTRO:\n");
    for(int i = 0; i < res.qtd_moradores; i++)
    {
        fprintf(fp, "   %d) Nome: %s\n", i + 1, res.moradores[i].nome);
        fprintf(fp, "      Idade: %d anos%s | Telefone: %s\n",
                res.moradores[i].idade,
                (res.moradores[i].idade >= 60) ? " [Idoso 60+]" : "",
                res.moradores[i].telefone);
    }
    fprintf(fp, "\n");

    fprintf(fp, "3. FINALIDADE DO TRATAMENTO DOS DADOS (Art. 7º, I e Art. 14 da LGPD):\n");
    fprintf(fp, "   Os dados pessoais da residência e de seus moradores listados acima\n");
    fprintf(fp, "   serão utilizados exclusivamente pela diretoria comunitária do\n");
    fprintf(fp, "   Jardim Santa Genebra para comunicação local, convocação de\n");
    fprintf(fp, "   assembleias, organização de campanhas sociais e de saúde (incluindo\n");
    fprintf(fp, "   ações prioritárias para idosos) e encaminhamento de demandas de\n");
    fprintf(fp, "   zeladoria do bairro, sem qualquer finalidade comercial.\n");
    fprintf(fp, "   Caso haja menores de idade entre os moradores listados, o(a)\n");
    fprintf(fp, "   responsável abaixo declara-se legalmente apto(a) a autorizar o\n");
    fprintf(fp, "   presente registro em seu melhor interesse (Art. 14, § 1º).\n\n");

    fprintf(fp, "4. DIREITOS DOS TITULARES (Art. 18 da Lei nº 13.709/2018):\n");
    fprintf(fp, "   O responsável pela residência ou qualquer morador cadastrado poderá\n");
    fprintf(fp, "   solicitar a consulta, correção ou exclusão definitiva de seus dados\n");
    fprintf(fp, "   ou de todo o cadastro residencial no SCC-JSG a qualquer momento.\n\n");

    fprintf(fp, "Declaro que conferi os dados da residência e de todos os moradores\n");
    fprintf(fp, "listados acima e autorizo o seu cadastro.\n\n\n");
    fprintf(fp, "Campinas/SP, ____/____/2026.\n\n\n");
    fprintf(fp, "____________________________________________________________\n");
    fprintf(fp, "Assinatura do Responsável pela Residência: %s\n", res.moradores[0].nome);
    fprintf(fp, "====================================================================\n");

    fclose(fp);

    printf("\n[LGPD] Termo gerado para impressão em: '%s'\n", nome_arquivo);
}

// Telas e interação

int tela_menu_opcoes()
{
    char buffer[64];

    system("cls");
    printf("================================================================\n");
    printf("    SISTEMA DE CADASTRO COMUNITÁRIO DO JARDIM SANTA GENEBRA     \n");
    printf("                           (SCC-JSG)                            \n");
    printf("================================================================\n");
    printf("1 - Cadastrar Residência e Moradores (com Termo LGPD) \n");
    printf("2 - Pesquisar Residência / Morador (ID, Nome, Rua ou Idosos) \n");
    printf("3 - Remover Residência (Direito de Exclusão - LGPD) \n");
    printf("----------------------------------------------------------------\n");
    printf("4 - Registrar Demanda / Problema do Bairro \n");
    printf("5 - Listar e Atualizar Demandas do Bairro \n");
    printf("----------------------------------------------------------------\n");
    printf("6 - Lançar Métricas Mensais (Instagram + Presencial) \n");
    printf("7 - Relatório Geral e Exportação (.txt) \n");
    printf("----------------------------------------------------------------\n");
    printf("8 - Sair \n");
    printf("================================================================\n\n");

    printf("Escolha uma opção: ");
    ler_linha_segura(buffer, sizeof(buffer));
    remover_espacos_extremidades(buffer);

    if(buffer[0] == '\0')
        return -1;

    char *fim_ptr = NULL;
    errno = 0;
    long op = strtol(buffer, &fim_ptr, 10);

    if(fim_ptr == buffer || *fim_ptr != '\0' || errno == ERANGE || op < 1 || op > 8)
        return -1;

    return (int)op;
}

// Cadastra a casa e os moradores
void tela_cadastrar_residencia()
{
    int continuar;
    Residencia res;

    do {
        system("cls");
        printf("[SCC-JSG] 1 - Cadastrar Residência e Moradores \n");

        if(residencias_verificar_capacidade_maxima() == 1)
        {
            printf("\nErro: O cadastro de residências já atingiu sua capacidade máxima!\n");
            system("pause");
            break;
        }

        leia_texto_somente_letras("Digite o nome da Rua / Avenida (apenas letras): ", res.rua, 3, 118, 1);
        leia_numero_residencia("Digite o número da residência (ex: 120, 45A ou S/N): ", res.numero, 18);
        leia_telefone("Digite o telefone / WhatsApp principal da residência (ex: (19) 99123-4567): ", res.telefone_principal, 28);
        res.qtd_moradores = leia_inteiro_intervalo("Quantos moradores serão cadastrados nesta residência? ", 1, MAX_MORADORES_RESIDENCIA);

        printf("\n----------------------------------------------------------------\n");
        printf("CADASTRO DOS MORADORES DA RESIDÊNCIA (%s, Nº %s)\n", res.rua, res.numero);
        printf("Obs.: O 1º morador será considerado o responsável pelo termo.\n");
        printf("----------------------------------------------------------------\n");

        for(int i = 0; i < res.qtd_moradores; i++)
        {
            printf("\n>>> Dados do %dº Morador:\n", i + 1);

            // Impede o cadastro de duas pessoas com mesmo nome na msm casa
            int nome_repetido;
            do {
                nome_repetido = 0;
                leia_texto_somente_letras("Nome completo do morador (apenas letras): ", res.moradores[i].nome, 3, 254, 0);

                char novo_min[256], ant_min[256];
                texto_para_minusculo(res.moradores[i].nome, novo_min);
                for(int k = 0; k < i; k++)
                {
                    texto_para_minusculo(res.moradores[k].nome, ant_min);
                    if(strcmp(novo_min, ant_min) == 0)
                    {
                        nome_repetido = 1;
                        printf("ERRO: Este morador já foi adicionado nesta residência! Informe outro morador.\n");
                        break;
                    }
                }
            } while(nome_repetido == 1);

            res.moradores[i].idade = leia_inteiro_intervalo("Idade do morador (em anos): ", 0, 130);

            if(i == 0)
            {
                int usar_principal = tela_mensagem("O telefone deste morador é o mesmo telefone principal da residência?");
                if(usar_principal == 1)
                    strcpy(res.moradores[i].telefone, res.telefone_principal);
                else
                    leia_telefone("Digite o telefone / WhatsApp deste morador: ", res.moradores[i].telefone, 28);
            }
            else
            {
                int tem_tel = tela_mensagem("Este morador possui telefone / WhatsApp próprio?");
                if(tem_tel == 1)
                    leia_telefone("Digite o telefone / WhatsApp deste morador: ", res.moradores[i].telefone, 28);
                else
                    strcpy(res.moradores[i].telefone, "Mesmo da residencia");
            }
        }

        // Finaliza o cadastro se o morador concordar com o termo
        printf("\n----------------------------------------------------------------\n");
        printf("AVISO DE PRIVACIDADE (LGPD - SCC-JSG):\n");
        printf("Os dados da residência e dos %d morador(es) serão usados apenas\n", res.qtd_moradores);
        printf("para comunicação comunitária no Jardim Santa Genebra,\n");
        printf("armazenados de forma cifrada.\n");
        printf("----------------------------------------------------------------\n");

        int aceitou = tela_mensagem("O responsável concorda com o uso dos dados e deseja gerar o termo LGPD?");

        if(aceitou == 1)
        {
            res.consentimento_lgpd = 1;
            residencias_inserir(res);
        }
        else
        {
            printf("\nCadastro cancelado: o consentimento é obrigatório pela LGPD.\n");
            system("pause");
        }

        continuar = tela_mensagem("\nGostaria de cadastrar outra residência?");

    } while(continuar == 1);
}

// Busca casa ou morador por ID, nome, rua ou idosos 
void tela_pesquisar_residencia()
{
    int continuar;
    int tipo_busca;

    do {
        system("cls");
        printf("[SCC-JSG] 2 - Pesquisar Residência / Morador \n\n");
        printf("Como deseja pesquisar?\n");
        printf("1 - Por Código da Residência (ID)\n");
        printf("2 - Por Nome de Morador (ou parte do nome)\n");
        printf("3 - Por Rua (listar residências de uma rua)\n");
        printf("4 - Listar apenas residências com Idosos (60+)\n\n");

        tipo_busca = leia_inteiro_intervalo("Escolha uma opção de busca: ", 1, 4);

        if(tipo_busca == 1)
        {
            int id = leia_inteiro_intervalo("Digite o ID da residência: ", 1, 999999);
            Residencia r = residencias_pesquisar_por_id(id);

            if(r.ocupado == 1)
            {
                int qtd_idosos = residencia_contar_idosos(r);
                printf("\nResidência Encontrada:\n");
                printf("----------------------------------------------------------------\n");
                printf("ID da Residência: %d\n", r.id);
                printf("Endereço:         %s, Nº %s\n", r.rua, r.numero);
                printf("Tel. Principal:   %s\n", r.telefone_principal);
                printf("Total Moradores:  %d pessoa(s) | Idosos (60+): %d\n", r.qtd_moradores, qtd_idosos);
                printf("Moradores Cadastrados:\n");
                for(int j = 0; j < r.qtd_moradores; j++)
                {
                    printf("  %d. %s - %d anos%s | Tel: %s\n",
                           j + 1,
                           r.moradores[j].nome,
                           r.moradores[j].idade,
                           (r.moradores[j].idade >= 60) ? " [Idoso 60+]" : "",
                           r.moradores[j].telefone);
                }
                printf("----------------------------------------------------------------\n\n");

                int reimprimir = tela_mensagem("Deseja gerar/reimprimir o Termo LGPD desta residência?");
                if(reimprimir == 1)
                {
                    gerar_termo_consentimento_txt(r);
                    printf("\n");
                }
            }
            else
            {
                printf("\nNão foi encontrada uma residência com o ID informado!\n\n");
            }
        }
        else if(tipo_busca == 2)
        {
            char termo[120];
            char termo_min[120];
            char nome_min[256];
            int encontrados = 0;

            leia_texto_somente_letras("Digite o nome do morador (ou parte dele): ", termo, 2, 118, 0);
            texto_para_minusculo(termo, termo_min);

            printf("\nMoradores encontrados:\n");
            printf("----------------------------------------------------------------\n");

            for(int i = 0; i < NUM_MAX_CAD; i++)
            {
                if(vetor_residencias[i].ocupado == 1)
                {
                    for(int j = 0; j < vetor_residencias[i].qtd_moradores; j++)
                    {
                        texto_para_minusculo(vetor_residencias[i].moradores[j].nome, nome_min);
                        if(strstr(nome_min, termo_min) != NULL)
                        {
                            printf("Residência ID #%d (%s, Nº %s) | Morador: %s (%d anos) | Tel: %s\n",
                                   vetor_residencias[i].id,
                                   vetor_residencias[i].rua,
                                   vetor_residencias[i].numero,
                                   vetor_residencias[i].moradores[j].nome,
                                   vetor_residencias[i].moradores[j].idade,
                                   vetor_residencias[i].moradores[j].telefone);
                            encontrados++;
                        }
                    }
                }
            }

            if(encontrados == 0)
                printf("Nenhum morador encontrado com esse nome.\n");

            printf("----------------------------------------------------------------\n\n");
        }
        else if(tipo_busca == 3)
        {
            char termo[120];
            char termo_min[120];
            char rua_min[120];
            int encontrados = 0;

            leia_texto_somente_letras("Digite o nome da rua (ou parte dela): ", termo, 2, 118, 1);
            texto_para_minusculo(termo, termo_min);

            printf("\nResidências encontradas na rua:\n");
            printf("----------------------------------------------------------------\n");

            for(int i = 0; i < NUM_MAX_CAD; i++)
            {
                if(vetor_residencias[i].ocupado == 1)
                {
                    texto_para_minusculo(vetor_residencias[i].rua, rua_min);
                    if(strstr(rua_min, termo_min) != NULL)
                    {
                        int qtd_idosos = residencia_contar_idosos(vetor_residencias[i]);
                        printf("ID #%d | %s, Nº %s | Tel: %s | Moradores: %d | Idosos: %d\n",
                               vetor_residencias[i].id,
                               vetor_residencias[i].rua,
                               vetor_residencias[i].numero,
                               vetor_residencias[i].telefone_principal,
                               vetor_residencias[i].qtd_moradores,
                               qtd_idosos);
                        for(int j = 0; j < vetor_residencias[i].qtd_moradores; j++)
                        {
                            printf("   - %s (%d anos)\n",
                                   vetor_residencias[i].moradores[j].nome,
                                   vetor_residencias[i].moradores[j].idade);
                        }
                        encontrados++;
                    }
                }
            }

            if(encontrados == 0)
                printf("Nenhuma residência encontrada nessa rua.\n");

            printf("----------------------------------------------------------------\n\n");
        }
        else if(tipo_busca == 4)
        {
            int encontrados = 0;
            printf("\nResidências com Idosos (60+ - Prioridade para Campanhas):\n");
            printf("----------------------------------------------------------------\n");

            for(int i = 0; i < NUM_MAX_CAD; i++)
            {
                if(vetor_residencias[i].ocupado == 1)
                {
                    int qtd_idosos = residencia_contar_idosos(vetor_residencias[i]);
                    if(qtd_idosos > 0)
                    {
                        printf("ID #%d | %s, Nº %s | Tel: %s | Idosos na casa: %d\n",
                               vetor_residencias[i].id,
                               vetor_residencias[i].rua,
                               vetor_residencias[i].numero,
                               vetor_residencias[i].telefone_principal,
                               qtd_idosos);

                        for(int j = 0; j < vetor_residencias[i].qtd_moradores; j++)
                        {
                            if(vetor_residencias[i].moradores[j].idade >= 60)
                            {
                                printf("   -> Idoso(a): %s (%d anos)\n",
                                       vetor_residencias[i].moradores[j].nome,
                                       vetor_residencias[i].moradores[j].idade);
                            }
                        }
                        encontrados++;
                    }
                }
            }

            if(encontrados == 0)
                printf("Nenhuma residência com idosos cadastrada.\n");

            printf("----------------------------------------------------------------\n\n");
        }

        system("pause");
        continuar = tela_mensagem("\nGostaria de fazer outra pesquisa?");

    } while(continuar == 1);
}

// Apaga a residencia e os moradores
void tela_remover_residencia()
{
    int continuar;
    int id;

    do {
        system("cls");
        printf("[SCC-JSG] 3 - Remover Residência (Direito de Exclusão - LGPD) \n\n");

        id = leia_inteiro_intervalo("Digite o ID da residência que deseja remover: ", 1, 999999);
        Residencia r = residencias_pesquisar_por_id(id);

        if(r.ocupado == 1)
        {
            printf("\nResidência localizada: %s, Nº %s (%d morador(es) cadastrado(s))\n",
                   r.rua, r.numero, r.qtd_moradores);

            int confirmar = tela_mensagem("Confirma a exclusão definitiva desta residência e de todos os seus moradores?");
            if(confirmar == 1)
            {
                residencias_remover_por_id(id);
                printf("\nDados da residência e de seus moradores removidos definitivamente do SCC-JSG!\n");
            }
            else
            {
                printf("\nOperação cancelada.\n");
            }
        }
        else
        {
            printf("\nNão foi possível remover: ID de residência não encontrado!\n");
        }

        system("pause");
        continuar = tela_mensagem("\nGostaria de remover outra residência?");

    } while(continuar == 1);
}

// Registra um problema novo do bairro
void tela_registrar_demanda()
{
    int continuar;
    Demanda demanda;

    do {
        system("cls");
        printf("[SCC-JSG] 4 - Registrar Demanda / Problema do Bairro \n");

        if(demandas_verificar_capacidade_maxima() == 1)
        {
            printf("\nErro: O cadastro de demandas já atingiu sua capacidade máxima!\n");
            system("pause");
            break;
        }

        printf("\nCategorias sugeridas: Iluminacao, Buraco, Lixo, Seguranca, Saude\n");
        leia_texto_somente_letras("Digite a categoria (apenas letras): ", demanda.categoria, 3, 48, 0);
        leia_texto_somente_letras("Digite a rua afetada (apenas letras): ", demanda.rua, 3, 118, 1);
        leia_texto("Descreva o problema: ", demanda.descricao, 5, 254);

        demanda.status = 1;
        demandas_inserir(demanda);

        continuar = tela_mensagem("\nGostaria de registrar outra demanda?");

    } while(continuar == 1);
}

// Lista as demandas ja cadastradas e deixa mudar o status delas
void tela_gerenciar_demandas()
{
    system("cls");
    printf("[SCC-JSG] 5 - Lista de Demandas do Jardim Santa Genebra \n\n");
    printf("Total de Demandas Registradas: %d\n\n", total_demandas);

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_demandas[i].ocupado == 1)
        {
            char texto_status[20];
            obter_texto_status(vetor_demandas[i].status, texto_status);

            printf("Protocolo #%d [%s]\n", vetor_demandas[i].protocolo, texto_status);
            printf("  Categoria: %s | Rua: %s\n", vetor_demandas[i].categoria, vetor_demandas[i].rua);
            printf("  Descrição: %s\n\n", vetor_demandas[i].descricao);
        }
    }

    if(total_demandas > 0)
    {
        int alterar = tela_mensagem("Deseja atualizar o status de alguma demanda?");
        if(alterar == 1)
        {
            int prot = leia_inteiro_intervalo("Digite o número do protocolo: ", 1, 999999);
            int st = leia_inteiro_intervalo("Novo status (1-Aberto | 2-Em Andamento | 3-Resolvido): ", 1, 3);

            if(demandas_atualizar_status(prot, st) == 1)
                printf("\nStatus atualizado e salvo com sucesso!\n");
            else
                printf("\nProtocolo não encontrado!\n");
        }
    }

    system("pause");
}

// Lança os números do mês (Instagram e reuniões presenciais)
void tela_registrar_metricas()
{
    int continuar;
    MetricaMensal metrica;

    do {
        system("cls");
        printf("[SCC-JSG] 6 - Lançar Métricas Mensais (Instagram + Presencial) \n");

        if(metricas_verificar_capacidade_maxima() == 1)
        {
            printf("\nErro: Limite de registros mensais atingido!\n");
            system("pause");
            break;
        }

        leia_periodo_mes_ano("Digite o Mês/Ano de referência (formato MM/AAAA, ex: 11/2026): ", metrica.periodo);
        metrica.insta_alcance = leia_inteiro_intervalo("[Instagram] Contas alcançadas no mês: ", 0, 10000000);
        metrica.insta_seguidores = leia_inteiro_intervalo("[Instagram] Total de seguidores atuais: ", 0, 10000000);
        metrica.insta_engajamento = leia_float_positivo("[Instagram] Taxa de engajamento (%): ");
        metrica.novos_cadastros = leia_inteiro_intervalo("[Presencial] Novas residências cadastradas no mês: ", 0, 10000);
        metrica.presentes_reuniao = leia_inteiro_intervalo("[Presencial] Participantes na reunião mensal: ", 0, 10000);

        metricas_inserir(metrica);

        continuar = tela_mensagem("\nGostaria de lançar métricas de outro mês?");

    } while(continuar == 1);
}

// Mostra o resumo geral na tela e exporta o relatório público em arquivo
void tela_relatorio_geral()
{
    system("cls");
    printf("================================================================\n");
    printf("    SCC-JSG - RELATÓRIO CONSOLIDADO DO JARDIM SANTA GENEBRA     \n");
    printf("================================================================\n\n");

    int soma_moradores = 0;
    int total_idosos = 0;
    int casas_com_idosos = 0;

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_residencias[i].ocupado == 1)
        {
            soma_moradores += vetor_residencias[i].qtd_moradores;
            int idosos_casa = residencia_contar_idosos(vetor_residencias[i]);
            total_idosos += idosos_casa;
            if(idosos_casa > 0)
                casas_com_idosos++;
        }
    }

    printf("1. CENSO DAS RESIDÊNCIAS E MORADORES\n");
    printf("   - Residências cadastradas: %d\n", total_residencias);
    printf("   - Total de moradores cadastrados: %d pessoas\n", soma_moradores);
    printf("   - Total de idosos (60+): %d idoso(s) em %d residência(s)\n\n", total_idosos, casas_com_idosos);

    int dem_abertas = 0, dem_andamento = 0, dem_resolvidas = 0;
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_demandas[i].ocupado == 1)
        {
            if(vetor_demandas[i].status == 1) dem_abertas++;
            else if(vetor_demandas[i].status == 2) dem_andamento++;
            else if(vetor_demandas[i].status == 3) dem_resolvidas++;
        }
    }

    printf("2. OUVIDORIA DO BAIRRO\n");
    printf("   - Demandas em Aberto: %d\n", dem_abertas);
    printf("   - Demandas em Andamento: %d\n", dem_andamento);
    printf("   - Demandas Resolvidas: %d\n\n", dem_resolvidas);

    printf("3. HISTÓRICO DE MÉTRICAS (INSTAGRAM + COMUNIDADE)\n");
    if(total_metricas == 0)
    {
        printf("   Nenhuma métrica mensal lançada ainda.\n\n");
    }
    else
    {
        for(int i = 0; i < total_metricas; i++)
        {
            printf("   [%s] Alcance IG: %d | Seguidores: %d | Engaj.: %.2f%% | Novas Res.: %d | Reunião: %d\n",
                   vetor_metricas[i].periodo,
                   vetor_metricas[i].insta_alcance,
                   vetor_metricas[i].insta_seguidores,
                   vetor_metricas[i].insta_engajamento,
                   vetor_metricas[i].novos_cadastros,
                   vetor_metricas[i].presentes_reuniao);
        }

        if(total_metricas >= 2)
        {
            MetricaMensal ant = vetor_metricas[total_metricas - 2];
            MetricaMensal atu = vetor_metricas[total_metricas - 1];
            int diff_alcance = atu.insta_alcance - ant.insta_alcance;
            int diff_seguidores = atu.insta_seguidores - ant.insta_seguidores;

            printf("\n   >>> Comparativo (%s para %s):\n", ant.periodo, atu.periodo);
            printf("       Variação no Alcance Instagram: %+d contas\n", diff_alcance);
            printf("       Variação de Seguidores: %+d seguidores\n", diff_seguidores);
        }
        printf("\n");
    }

    printf("4. LISTA DE RESIDÊNCIAS E MORADORES CADASTRADOS\n");
    printf("----------------------------------------------------------------\n");
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_residencias[i].ocupado == 1)
        {
            printf("Residência ID #%d | %s, Nº %s | Tel: %s | Moradores: %d\n",
                   vetor_residencias[i].id,
                   vetor_residencias[i].rua,
                   vetor_residencias[i].numero,
                   vetor_residencias[i].telefone_principal,
                   vetor_residencias[i].qtd_moradores);

            for(int j = 0; j < vetor_residencias[i].qtd_moradores; j++)
            {
                printf("   - %s (%d anos%s) | Tel: %s\n",
                       vetor_residencias[i].moradores[j].nome,
                       vetor_residencias[i].moradores[j].idade,
                       (vetor_residencias[i].moradores[j].idade >= 60) ? ", Idoso 60+" : "",
                       vetor_residencias[i].moradores[j].telefone);
            }
        }
    }
    printf("----------------------------------------------------------------\n\n");

    gerar_arquivo_relatorio_txt();

    system("pause");
}

// Gera o relatório público 
void gerar_arquivo_relatorio_txt()
{
    char nome_arquivo[200];
    sprintf(nome_arquivo, "%s/relatorio_oficial_scc_jsg.txt", PASTA_RELATORIOS);

    FILE *fp = fopen(nome_arquivo, "w");
    if(fp == NULL)
    {
        printf("Erro ao gerar arquivo de relatório!\n");
        return;
    }

    int soma_moradores = 0;
    int total_idosos = 0;
    int casas_com_idosos = 0;

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_residencias[i].ocupado == 1)
        {
            soma_moradores += vetor_residencias[i].qtd_moradores;
            int idosos_casa = residencia_contar_idosos(vetor_residencias[i]);
            total_idosos += idosos_casa;
            if(idosos_casa > 0)
                casas_com_idosos++;
        }
    }

    fprintf(fp, "====================================================================\n");
    fprintf(fp, "      SISTEMA DE CADASTRO COMUNITÁRIO DO JARDIM SANTA GENEBRA       \n");
    fprintf(fp, "                   RELATÓRIO OFICIAL (SCC-JSG)                      \n");
    fprintf(fp, "       (Dados estatísticos anonimizados conforme a LGPD)            \n");
    fprintf(fp, "====================================================================\n\n");
    fprintf(fp, "RESUMO DA COMUNIDADE:\n");
    fprintf(fp, "- Residências Cadastradas: %d\n", total_residencias);
    fprintf(fp, "- População Mapeada: %d moradores\n", soma_moradores);
    fprintf(fp, "- Total de Idosos (60+): %d\n", total_idosos);
    fprintf(fp, "- Lares com Idosos: %d\n\n", casas_com_idosos);

    if(total_metricas > 0)
    {
        MetricaMensal ultima = vetor_metricas[total_metricas - 1];
        fprintf(fp, "ÚLTIMO FECHAMENTO MENSAL (%s):\n", ultima.periodo);
        fprintf(fp, "- Alcance Instagram: %d contas\n", ultima.insta_alcance);
        fprintf(fp, "- Seguidores Instagram: %d\n", ultima.insta_seguidores);
        fprintf(fp, "- Taxa de Engajamento: %.2f%%\n", ultima.insta_engajamento);
        fprintf(fp, "- Novas Residências Cadastradas: %d\n", ultima.novos_cadastros);
        fprintf(fp, "- Presentes na Reunião: %d\n\n", ultima.presentes_reuniao);
    }

    fprintf(fp, "DEMANDAS REGISTRADAS NO BAIRRO:\n");
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_demandas[i].ocupado == 1)
        {
            char st[20];
            obter_texto_status(vetor_demandas[i].status, st);

            fprintf(fp, "- Protocolo #%d [%s] - %s (%s): %s\n",
                    vetor_demandas[i].protocolo, st,
                    vetor_demandas[i].categoria,
                    vetor_demandas[i].rua,
                    vetor_demandas[i].descricao);
        }
    }

    fprintf(fp, "\n====================================================================\n");
    fclose(fp);

    printf("[OK] Arquivo '%s' exportado com sucesso!\n\n", nome_arquivo);
}

int tela_sair()
{
    int sair;
    system("cls");
    printf("[SCC-JSG] 8 - Sair \n\n");
    sair = tela_mensagem("\nDeseja mesmo sair do sistema?");
    return sair;
}

// Funções de leitura e validação de dados

int tela_mensagem(char *mensagem)
{
    char ch = 'N';
    char buffer[64];
    int erro;

    do {
        erro = 0;
        printf("%s (s/n): ", mensagem);
        ler_linha_segura(buffer, sizeof(buffer));
        remover_espacos_extremidades(buffer);

        if(strlen(buffer) == 1)
        {
            ch = (char)toupper((unsigned char)buffer[0]);
            if(ch != 'S' && ch != 'N')
                erro = 1;
        }
        else
        {
            erro = 1;
        }

        if(erro == 1)
        {
            printf("ERRO: Digite apenas 's' ou 'n'!\n");
        }

    } while(erro == 1);

    return (ch == 'S') ? 1 : 0;
}

void leia_texto(char *rotulo, char *str, int min_len, int max_len)
{
    int erro;
    char buffer[512];

    do {
        erro = 0;
        buffer[0] = '\0';
        printf("\n%s", rotulo);
        ler_linha_segura(buffer, sizeof(buffer));

        remover_espacos_extremidades(buffer);

        int qtd_letras = 0;
        for(int i = 0; buffer[i] != '\0'; i++)
        {
            unsigned char c = (unsigned char)buffer[i];
            if(isalpha(c) || c >= 128)
                qtd_letras++;
        }

        if((int)strlen(buffer) > max_len)
        {
            erro = 1;
            printf("ERRO: O texto pode possuir no máximo %d caracteres!\n", max_len);
        }
        else if((int)strlen(buffer) < min_len)
        {
            erro = 1;
            printf("ERRO: O texto deve possuir pelo menos %d caracteres!\n", min_len);
        }
        else if(qtd_letras < 2)
        {
            erro = 1;
            printf("ERRO: Digite uma descrição válida contendo palavras!\n");
        }
        else
        {
            strcpy(str, buffer);
        }

    } while(erro == 1);
}

void leia_texto_somente_letras(char *rotulo, char *str, int min_len, int max_len, int permitir_ponto)
{
    int erro;
    char buffer[512];

    do {
        erro = 0;
        buffer[0] = '\0';
        printf("\n%s", rotulo);
        ler_linha_segura(buffer, sizeof(buffer));

        remover_espacos_extremidades(buffer);

        int tem_numero = 0;
        int tem_simbolo_invalido = 0;
        int qtd_letras = 0;

        for(int i = 0; buffer[i] != '\0'; i++)
        {
            unsigned char c = (unsigned char)buffer[i];

            if(isdigit(c))
            {
                tem_numero = 1;
            }
            else if(isalpha(c) || c >= 128)
            {
                qtd_letras++;
            }
            else if(c == ' ' || c == '-' || c == '\'')
            {
            }
            else if(permitir_ponto == 1 && c == '.')
            {
            }
            else
            {
                tem_simbolo_invalido = 1;
            }
        }

        if((int)strlen(buffer) > max_len)
        {
            erro = 1;
            printf("ERRO: O texto pode possuir no máximo %d caracteres!\n", max_len);
        }
        else if((int)strlen(buffer) < min_len)
        {
            erro = 1;
            printf("ERRO: O texto deve possuir pelo menos %d caracteres!\n", min_len);
        }
        else if(tem_numero == 1)
        {
            erro = 1;
            printf("ERRO: Este campo não aceita números! Digite apenas letras.\n");
        }
        else if(tem_simbolo_invalido == 1)
        {
            erro = 1;
            printf("ERRO: Caracteres especiais não são permitidos neste campo!\n");
        }
        else if(qtd_letras < 2)
        {
            erro = 1;
            printf("ERRO: Digite pelo menos 2 letras válidas!\n");
        }
        else
        {
            strcpy(str, buffer);
        }

    } while(erro == 1);
}

void leia_numero_residencia(char *rotulo, char *str, int max_len)
{
    int erro;
    char buffer[512];

    do {
        erro = 0;
        buffer[0] = '\0';
        printf("\n%s", rotulo);
        ler_linha_segura(buffer, sizeof(buffer));

        remover_espacos_extremidades(buffer);

        int len = (int)strlen(buffer);
        if(len < 1 || len > max_len)
        {
            erro = 1;
            printf("ERRO: Informe entre 1 e %d caracteres!\n", max_len);
            continue;
        }

        char aux[32];
        if(len < 30)
        {
            for(int i = 0; i <= len; i++)
                aux[i] = (char)toupper((unsigned char)buffer[i]);

            if(strcmp(aux, "S/N") == 0 || strcmp(aux, "SN") == 0)
            {
                strcpy(str, "S/N");
                return;
            }
        }

        int tem_digito = 0;
        int invalido = 0;

        if(!isdigit((unsigned char)buffer[0]))
            invalido = 1;

        for(int i = 0; buffer[i] != '\0'; i++)
        {
            unsigned char c = (unsigned char)buffer[i];
            if(isdigit(c))
                tem_digito = 1;
            else if(isalpha(c) || c == '-')
            {
            }
            else
            {
                invalido = 1;
            }
        }

        if(invalido == 1 || tem_digito == 0)
        {
            erro = 1;
            printf("ERRO: Digite um número válido (ex: 120, 45A) ou 'S/N' para sem número!\n");
        }
        else
        {
            strcpy(str, buffer);
        }

    } while(erro == 1);
}

void leia_telefone(char *rotulo, char *str, int max_len)
{
    int erro;
    char buffer[512];

    do {
        erro = 0;
        buffer[0] = '\0';
        printf("\n%s", rotulo);
        ler_linha_segura(buffer, sizeof(buffer));

        remover_espacos_extremidades(buffer);

        int len = (int)strlen(buffer);
        int qtd_digitos = 0;
        int invalido = 0;

        for(int i = 0; buffer[i] != '\0'; i++)
        {
            unsigned char c = (unsigned char)buffer[i];
            if(isdigit(c))
            {
                qtd_digitos++;
            }
            else if(c == ' ' || c == '(' || c == ')' || c == '-' || c == '+')
            {
            }
            else
            {
                invalido = 1;
            }
        }

        if(len > max_len)
        {
            erro = 1;
            printf("ERRO: O telefone pode possuir no máximo %d caracteres!\n", max_len);
        }
        else if(invalido == 1)
        {
            erro = 1;
            printf("ERRO: O telefone não aceita letras ou símbolos inválidos!\n");
        }
        else if(qtd_digitos < 8 || qtd_digitos > 15)
        {
            erro = 1;
            printf("ERRO: O telefone deve conter entre 8 e 15 dígitos numéricos (com DDD)!\n");
        }
        else
        {
            strcpy(str, buffer);
        }

    } while(erro == 1);
}

void leia_periodo_mes_ano(char *rotulo, char *str)
{
    int erro;
    char buffer[512];

    do {
        erro = 0;
        buffer[0] = '\0';
        printf("\n%s", rotulo);
        ler_linha_segura(buffer, sizeof(buffer));

        remover_espacos_extremidades(buffer);

        int mes = 0, ano = 0;
        char lixo;

        if(strlen(buffer) != 7 || buffer[2] != '/' ||
           !isdigit((unsigned char)buffer[0]) || !isdigit((unsigned char)buffer[1]) ||
           !isdigit((unsigned char)buffer[3]) || !isdigit((unsigned char)buffer[4]) ||
           !isdigit((unsigned char)buffer[5]) || !isdigit((unsigned char)buffer[6]) ||
           sscanf(buffer, "%d/%d %c", &mes, &ano, &lixo) != 2)
        {
            erro = 1;
            printf("ERRO: Use exatamente o formato MM/AAAA (ex: 11/2026)!\n");
        }
        else if(mes < 1 || mes > 12)
        {
            erro = 1;
            printf("ERRO: O mês deve estar entre 01 e 12!\n");
        }
        else if(ano < 2000 || ano > 2100)
        {
            erro = 1;
            printf("ERRO: O ano deve estar entre 2000 e 2100!\n");
        }
        else
        {
            strcpy(str, buffer);
        }

    } while(erro == 1);
}

int leia_inteiro_intervalo(char *rotulo, int min_val, int max_val)
{
    int erro;
    int valor = 0;
    char buffer[128];

    do {
        erro = 0;
        printf("\n%s", rotulo);
        ler_linha_segura(buffer, sizeof(buffer));
        remover_espacos_extremidades(buffer);

        if(buffer[0] == '\0')
        {
            erro = 1;
            printf("ERRO: O campo não pode ficar vazio! Digite um número inteiro.\n");
            continue;
        }

        char *fim_ptr = NULL;
        errno = 0;
        long temp = strtol(buffer, &fim_ptr, 10);

        if(fim_ptr == buffer || *fim_ptr != '\0')
        {
            erro = 1;
            printf("ERRO: Digite apenas números inteiros válidos (sem letras, espaços ou decimais)!\n");
        }
        else if(errno == ERANGE || temp < min_val || temp > max_val)
        {
            erro = 1;
            printf("ERRO: O valor deve estar entre %d e %d!\n", min_val, max_val);
        }
        else
        {
            valor = (int)temp;
        }

    } while(erro == 1);

    return valor;
}

float leia_float_positivo(char *rotulo)
{
    int erro;
    float valor = 0.0f;
    char buffer[128];

    do {
        erro = 0;
        printf("\n%s", rotulo);
        ler_linha_segura(buffer, sizeof(buffer));
        remover_espacos_extremidades(buffer);

        if(buffer[0] == '\0')
        {
            erro = 1;
            printf("ERRO: O campo não pode ficar vazio! Digite um valor numérico positivo.\n");
            continue;
        }

        for(int i = 0; buffer[i] != '\0'; i++)
        {
            if(buffer[i] == ',')
                buffer[i] = '.';
        }

        char *fim_ptr = NULL;
        errno = 0;
        float temp = strtof(buffer, &fim_ptr);

        if(fim_ptr == buffer || *fim_ptr != '\0' || errno == ERANGE || !isfinite(temp) || temp < 0.0f)
        {
            erro = 1;
            printf("ERRO: Digite um valor numérico positivo válido (ex: 5.8 ou 5,8)!\n");
        }
        else
        {
            valor = temp;
        }

    } while(erro == 1);

    return valor;
}

// Parte de residências e moradores 

void residencias_inicializar()
{
    total_residencias = 0;
    proximo_id_residencia = 1;

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        vetor_residencias[i].ocupado = 0;
        vetor_residencias[i].qtd_moradores = 0;
    }
}

int residencias_verificar_capacidade_maxima()
{
    if(total_residencias >= NUM_MAX_CAD) return 1;
    else return 0;
}

// Checa se o endereço ja existe, salva na memória/arquivo e gera o termo LGPD
void residencias_inserir(Residencia res)
{
    int duplicado = -1;
    char rua_nova_min[120], num_novo_min[20];
    char rua_cad_min[120], num_cad_min[20];

    texto_para_minusculo(res.rua, rua_nova_min);
    texto_para_minusculo(res.numero, num_novo_min);

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_residencias[i].ocupado == 1)
        {
            texto_para_minusculo(vetor_residencias[i].rua, rua_cad_min);
            texto_para_minusculo(vetor_residencias[i].numero, num_cad_min);

            if(strcmp(rua_cad_min, rua_nova_min) == 0 &&
               strcmp(num_cad_min, num_novo_min) == 0)
            {
                duplicado = i;
                break;
            }
        }
    }

    if(duplicado != -1)
    {
        printf("\nErro: Esta residência (%s, Nº %s) já está cadastrada sob o ID #%d!\n",
               vetor_residencias[duplicado].rua,
               vetor_residencias[duplicado].numero,
               vetor_residencias[duplicado].id);
        system("pause");
    }
    else
    {
        for(int i = 0; i < NUM_MAX_CAD; i++)
        {
            if(vetor_residencias[i].ocupado == 0)
            {
                vetor_residencias[i].ocupado = 1;
                vetor_residencias[i].id = proximo_id_residencia;
                strcpy(vetor_residencias[i].rua, res.rua);
                strcpy(vetor_residencias[i].numero, res.numero);
                strcpy(vetor_residencias[i].telefone_principal, res.telefone_principal);
                vetor_residencias[i].qtd_moradores = res.qtd_moradores;
                vetor_residencias[i].consentimento_lgpd = res.consentimento_lgpd;

                for(int j = 0; j < res.qtd_moradores; j++)
                {
                    vetor_residencias[i].moradores[j] = res.moradores[j];
                }

                total_residencias++;
                proximo_id_residencia++;

                residencias_salvar_dados_arquivo();

                printf("\nResidência e seus %d morador(es) cadastrados com sucesso! Código gerado: ID #%d\n",
                       vetor_residencias[i].qtd_moradores, vetor_residencias[i].id);

                gerar_termo_consentimento_txt(vetor_residencias[i]);

                system("pause");
                break;
            }
        }
    }
}

Residencia residencias_pesquisar_por_id(int id)
{
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_residencias[i].ocupado == 1 && vetor_residencias[i].id == id)
        {
            return vetor_residencias[i];
        }
    }

    Residencia vazia;
    vazia.ocupado = 0;
    vazia.id = 0;
    vazia.qtd_moradores = 0;
    return vazia;
}

int residencias_remover_por_id(int id)
{
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_residencias[i].ocupado == 1 && vetor_residencias[i].id == id)
        {
            vetor_residencias[i].ocupado = 0;
            vetor_residencias[i].qtd_moradores = 0;
            total_residencias--;

            residencias_salvar_dados_arquivo();
            return 1;
        }
    }
    return 0;
}

void residencias_inicializar_arquivo()
{
    sprintf(caminho_arquivo_residencias, "%s/residencias.txt", PASTA_DADOS);
    FILE *fp = fopen(caminho_arquivo_residencias, "r");

    if(fp == NULL)
    {
        fp = fopen(caminho_arquivo_residencias, "w");
        if(fp != NULL)
        {
            fprintf(fp, "%d\n", total_residencias);
            fclose(fp);
        }
    }
    else
    {
        fclose(fp);
    }
}

// Le o arquivo residencias.txt e descriptografa os dados pra memória
void residencias_carregar_dados_arquivo()
{
    FILE *fp = fopen(caminho_arquivo_residencias, "r");
    if(fp == NULL)
    {
        printf("Erro ao abrir o arquivo de residências !!!");
        exit(EXIT_FAILURE);
    }

    if(fscanf(fp, "%d ", &total_residencias) != 1)
    {
        total_residencias = 0;
        fclose(fp);
        return;
    }

    int maior_id = 0;
    char rua_cifrada[120];
    char num_cifrado[20];
    char tel_principal_cifrado[30];
    char nome_morador_cifrado[256];
    char tel_morador_cifrado[30];

    for(int i = 0; i < total_residencias; i++)
    {
        Residencia r;
        fscanf(fp, "%d ", &r.id);
        fscanf(fp, "%119[^\n] ", rua_cifrada);
        fscanf(fp, "%19[^\n] ", num_cifrado);
        fscanf(fp, "%29[^\n] ", tel_principal_cifrado);
        fscanf(fp, "%d ", &r.consentimento_lgpd);
        fscanf(fp, "%d ", &r.qtd_moradores);

        descriptografar_texto(rua_cifrada, r.rua);
        descriptografar_texto(num_cifrado, r.numero);
        descriptografar_texto(tel_principal_cifrado, r.telefone_principal);

        for(int j = 0; j < r.qtd_moradores; j++)
        {
            fscanf(fp, "%255[^\n] ", nome_morador_cifrado);
            fscanf(fp, "%d ", &r.moradores[j].idade);
            fscanf(fp, "%29[^\n] ", tel_morador_cifrado);

            descriptografar_texto(nome_morador_cifrado, r.moradores[j].nome);
            descriptografar_texto(tel_morador_cifrado, r.moradores[j].telefone);
        }

        r.ocupado = 1;
        vetor_residencias[i] = r;

        if(r.id > maior_id) maior_id = r.id;
    }

    proximo_id_residencia = maior_id + 1;
    fclose(fp);
}

// Salva as residencias ativas no arquivo ja criptografadas
void residencias_salvar_dados_arquivo()
{
    FILE *fp = fopen(caminho_arquivo_residencias, "w");
    if(fp == NULL)
    {
        printf("Erro ao salvar o arquivo de residências !!!");
        exit(EXIT_FAILURE);
    }

    fprintf(fp, "%d\n", total_residencias);

    char rua_cifrada[120];
    char num_cifrado[20];
    char tel_principal_cifrado[30];
    char nome_morador_cifrado[256];
    char tel_morador_cifrado[30];

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_residencias[i].ocupado == 1)
        {
            criptografar_texto(vetor_residencias[i].rua, rua_cifrada);
            criptografar_texto(vetor_residencias[i].numero, num_cifrado);
            criptografar_texto(vetor_residencias[i].telefone_principal, tel_principal_cifrado);

            fprintf(fp, "%d\n", vetor_residencias[i].id);
            fprintf(fp, "%s\n", rua_cifrada);
            fprintf(fp, "%s\n", num_cifrado);
            fprintf(fp, "%s\n", tel_principal_cifrado);
            fprintf(fp, "%d\n", vetor_residencias[i].consentimento_lgpd);
            fprintf(fp, "%d\n", vetor_residencias[i].qtd_moradores);

            for(int j = 0; j < vetor_residencias[i].qtd_moradores; j++)
            {
                criptografar_texto(vetor_residencias[i].moradores[j].nome, nome_morador_cifrado);
                criptografar_texto(vetor_residencias[i].moradores[j].telefone, tel_morador_cifrado);

                fprintf(fp, "%s\n", nome_morador_cifrado);
                fprintf(fp, "%d\n", vetor_residencias[i].moradores[j].idade);
                fprintf(fp, "%s\n", tel_morador_cifrado);
            }
        }
    }

    fclose(fp);
}

// Parte de demandas do bairro (memória e arquivo)

void demandas_inicializar()
{
    total_demandas = 0;
    proximo_protocolo_demanda = 1;

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        vetor_demandas[i].ocupado = 0;
    }
}

int demandas_verificar_capacidade_maxima()
{
    if(total_demandas >= NUM_MAX_CAD) return 1;
    else return 0;
}

void demandas_inserir(Demanda demanda)
{
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_demandas[i].ocupado == 0)
        {
            vetor_demandas[i].ocupado = 1;
            vetor_demandas[i].protocolo = proximo_protocolo_demanda;
            strcpy(vetor_demandas[i].categoria, demanda.categoria);
            strcpy(vetor_demandas[i].rua, demanda.rua);
            strcpy(vetor_demandas[i].descricao, demanda.descricao);
            vetor_demandas[i].status = demanda.status;

            total_demandas++;
            proximo_protocolo_demanda++;

            demandas_salvar_dados_arquivo();

            printf("\nDemanda registrada e salva com sucesso! Protocolo #%d\n", vetor_demandas[i].protocolo);
            system("pause");
            break;
        }
    }
}

int demandas_atualizar_status(int protocolo, int novo_status)
{
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_demandas[i].ocupado == 1 && vetor_demandas[i].protocolo == protocolo)
        {
            vetor_demandas[i].status = novo_status;
            demandas_salvar_dados_arquivo();
            return 1;
        }
    }
    return 0;
}

void demandas_inicializar_arquivo()
{
    sprintf(caminho_arquivo_demandas, "%s/demandas.txt", PASTA_DADOS);
    FILE *fp = fopen(caminho_arquivo_demandas, "r");

    if(fp == NULL)
    {
        fp = fopen(caminho_arquivo_demandas, "w");
        if(fp != NULL)
        {
            fprintf(fp, "%d\n", total_demandas);
            fclose(fp);
        }
    }
    else
    {
        fclose(fp);
    }
}

void demandas_carregar_dados_arquivo()
{
    FILE *fp = fopen(caminho_arquivo_demandas, "r");
    if(fp == NULL) return;

    if(fscanf(fp, "%d ", &total_demandas) != 1)
    {
        total_demandas = 0;
        fclose(fp);
        return;
    }

    int maior_prot = 0;
    for(int i = 0; i < total_demandas; i++)
    {
        Demanda d;
        fscanf(fp, "%d ", &d.protocolo);
        fscanf(fp, "%49[^\n] ", d.categoria);
        fscanf(fp, "%119[^\n] ", d.rua);
        fscanf(fp, "%255[^\n] ", d.descricao);
        fscanf(fp, "%d ", &d.status);

        d.ocupado = 1;
        vetor_demandas[i] = d;

        if(d.protocolo > maior_prot) maior_prot = d.protocolo;
    }

    proximo_protocolo_demanda = maior_prot + 1;
    fclose(fp);
}

void demandas_salvar_dados_arquivo()
{
    FILE *fp = fopen(caminho_arquivo_demandas, "w");
    if(fp == NULL) return;

    fprintf(fp, "%d\n", total_demandas);

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_demandas[i].ocupado == 1)
        {
            fprintf(fp, "%d\n", vetor_demandas[i].protocolo);
            fprintf(fp, "%s\n", vetor_demandas[i].categoria);
            fprintf(fp, "%s\n", vetor_demandas[i].rua);
            fprintf(fp, "%s\n", vetor_demandas[i].descricao);
            fprintf(fp, "%d\n", vetor_demandas[i].status);
        }
    }

    fclose(fp);
}

// Parte de metricas mensais (memória e arquivo)

void metricas_inicializar()
{
    total_metricas = 0;
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        vetor_metricas[i].ocupado = 0;
    }
}

int metricas_verificar_capacidade_maxima()
{
    if(total_metricas >= NUM_MAX_CAD) return 1;
    else return 0;
}

void metricas_inserir(MetricaMensal metrica)
{
    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_metricas[i].ocupado == 0)
        {
            vetor_metricas[i].ocupado = 1;
            strcpy(vetor_metricas[i].periodo, metrica.periodo);
            vetor_metricas[i].insta_alcance = metrica.insta_alcance;
            vetor_metricas[i].insta_seguidores = metrica.insta_seguidores;
            vetor_metricas[i].insta_engajamento = metrica.insta_engajamento;
            vetor_metricas[i].novos_cadastros = metrica.novos_cadastros;
            vetor_metricas[i].presentes_reuniao = metrica.presentes_reuniao;

            total_metricas++;

            metricas_salvar_dados_arquivo();

            printf("\nMétricas mensais de %s registradas e salvas com sucesso!\n", metrica.periodo);
            system("pause");
            break;
        }
    }
}

void metricas_inicializar_arquivo()
{
    sprintf(caminho_arquivo_metricas, "%s/metricas.txt", PASTA_DADOS);
    FILE *fp = fopen(caminho_arquivo_metricas, "r");

    if(fp == NULL)
    {
        fp = fopen(caminho_arquivo_metricas, "w");
        if(fp != NULL)
        {
            fprintf(fp, "%d\n", total_metricas);
            fclose(fp);
        }
    }
    else
    {
        fclose(fp);
    }
}

void metricas_carregar_dados_arquivo()
{
    FILE *fp = fopen(caminho_arquivo_metricas, "r");
    if(fp == NULL) return;

    if(fscanf(fp, "%d ", &total_metricas) != 1)
    {
        total_metricas = 0;
        fclose(fp);
        return;
    }

    for(int i = 0; i < total_metricas; i++)
    {
        MetricaMensal met;
        fscanf(fp, "%19[^\n] ", met.periodo);
        fscanf(fp, "%d ", &met.insta_alcance);
        fscanf(fp, "%d ", &met.insta_seguidores);
        fscanf(fp, "%f ", &met.insta_engajamento);
        fscanf(fp, "%d ", &met.novos_cadastros);
        fscanf(fp, "%d ", &met.presentes_reuniao);

        met.ocupado = 1;
        vetor_metricas[i] = met;
    }

    fclose(fp);
}

void metricas_salvar_dados_arquivo()
{
    FILE *fp = fopen(caminho_arquivo_metricas, "w");
    if(fp == NULL) return;

    fprintf(fp, "%d\n", total_metricas);

    for(int i = 0; i < NUM_MAX_CAD; i++)
    {
        if(vetor_metricas[i].ocupado == 1)
        {
            fprintf(fp, "%s\n", vetor_metricas[i].periodo);
            fprintf(fp, "%d\n", vetor_metricas[i].insta_alcance);
            fprintf(fp, "%d\n", vetor_metricas[i].insta_seguidores);
            fprintf(fp, "%.2f\n", vetor_metricas[i].insta_engajamento);
            fprintf(fp, "%d\n", vetor_metricas[i].novos_cadastros);
            fprintf(fp, "%d\n", vetor_metricas[i].presentes_reuniao);
        }
    }

    fclose(fp);
}