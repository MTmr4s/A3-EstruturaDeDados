#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CRECHES 50
#define MAX_NOME 100

/* LISTA SIMPLESMENTE ENCADEADA - armazena creche + distância */
typedef struct No {
    int indice;       /*creche vizinha */
    float distancia;
    struct No *prox;
} No;

typedef struct {
    No *cabeca;
    int tamanho;
} Lista;

No *criarNo(int indice, float distancia) {
    No *novo = (No *)malloc(sizeof(No));  //para não se perder após sair da função
    if (!novo) { fprintf(stderr, "Erro de alocacao.\n"); exit(1); }
    novo->indice    = indice;
    novo->distancia = distancia;
    novo->prox      = NULL;
    return novo;
}

void inserirOrdenado(Lista *lista, int indice, float distancia) {
    No *novo = criarNo(indice, distancia);
    /* inserção em ordem crescente de distância */
    if (!lista->cabeca || distancia < lista->cabeca->distancia) {
        novo->prox    = lista->cabeca;
        lista->cabeca = novo;
    } else {
        No *atual = lista->cabeca;
        while (atual->prox && atual->prox->distancia <= distancia)
            atual = atual->prox;
        novo->prox  = atual->prox;
        atual->prox = novo;
    }
    lista->tamanho++;
}

void liberarLista(Lista *lista) {
    No *atual = lista->cabeca;
    while (atual) {
        No *tmp = atual->prox;
        free(atual);
        atual = tmp;
    }
    lista->cabeca  = NULL;
    lista->tamanho = 0;
}

/* GRAFO */
typedef struct {
    int    n;                          /* número de creches       */
    char   nomes[MAX_CRECHES][MAX_NOME];
    int    adj[MAX_CRECHES][MAX_CRECHES];   /* matriz 0/1          */
    float  dist[MAX_CRECHES][MAX_CRECHES];  /* peso da aresta      */
} Grafo;

void inicializarGrafo(Grafo *g) {
    g->n = 0;
    memset(g->adj,  0, sizeof(g->adj));
    memset(g->dist, 0, sizeof(g->dist));
}

/* Retorna índice da creche pelo nome, ou -1 se não existir */
int buscarCreche(Grafo *g, const char *nome) {
    for (int i = 0; i < g->n; i++)
        if (strcmp(g->nomes[i], nome) == 0) return i;
    return -1;
}

/* Adiciona creche ao grafo; retorna índice */
int adicionarCreche(Grafo *g, const char *nome) {
    int idx = buscarCreche(g, nome);
    if (idx >= 0) return idx;
    if (g->n >= MAX_CRECHES) { fprintf(stderr, "Limite de creches atingido.\n"); exit(1); }
    strncpy(g->nomes[g->n], nome, MAX_NOME - 1);
    g->nomes[g->n][MAX_NOME - 1] = '\0';
    return g->n++;
}

void adicionarConexao(Grafo *g, int i, int j, float d) {
    g->adj[i][j] = g->adj[j][i] = 1;
    g->dist[i][j] = g->dist[j][i] = d;
}

/* LEITURA DO ARQUIVO*/
void lerArquivo(Grafo *g, const char *arquivo) {
    FILE *f = fopen(arquivo, "r");
    if (!f) { fprintf(stderr, "Erro ao abrir arquivo '%s'.\n", arquivo); exit(1); }

    int nCreches;
    fscanf(f, "%d\n", &nCreches);

    char nome[MAX_NOME];
    for (int i = 0; i < nCreches; i++) {
        fgets(nome, MAX_NOME, f);
        nome[strcspn(nome, "\n")] = '\0';
        adicionarCreche(g, nome);
    }

    int nArestas;
    fscanf(f, "%d\n", &nArestas);

    char nomeA[MAX_NOME], nomeB[MAX_NOME];
    float d;
    for (int i = 0; i < nArestas; i++) {
        fscanf(f, "%s %s %f\n", nomeA, nomeB, &d);
        int ia = buscarCreche(g, nomeA);
        int ib = buscarCreche(g, nomeB);
        if (ia < 0 || ib < 0) {
            fprintf(stderr, "Creche nao encontrada: %s ou %s\n", nomeA, nomeB);
            continue;
        }
        adicionarConexao(g, ia, ib, d);
    }
    fclose(f);
    printf("Grafo carregado: %d creches, %d conexoes.\n\n", g->n, nArestas);
}

/*FUNCIONALIDADES*/

/* 1. Número de conexões de cada creche */
void numConexoes(Grafo *g) {
    printf("=== Numero de conexoes por creche ===\n");
    for (int i = 0; i < g->n; i++) {
        int cnt = 0;
        for (int j = 0; j < g->n; j++) cnt += g->adj[i][j];
        printf("  %-35s : %d conexao(oes)\n", g->nomes[i], cnt);
    }
    printf("\n");
}

/* 2. Vizinhos de uma creche em ordem crescente de distância */
void vizinhosOrdenados(Grafo *g, const char *nome) {
    int idx = buscarCreche(g, nome);
    if (idx < 0) { printf("Creche '%s' nao encontrada.\n\n", nome); return; }

    Lista lista = { NULL, 0 };
    for (int j = 0; j < g->n; j++)
        if (g->adj[idx][j])
            inserirOrdenado(&lista, j, g->dist[idx][j]);

    printf("=== Vizinhos de '%s' (ordem crescente de distancia) ===\n", nome);
    if (!lista.cabeca) { printf("  Nenhuma conexao.\n\n"); return; }

    No *atual = lista.cabeca;
    int rank = 1;
    while (atual) {
        printf("  %d. %-35s %.1f km\n", rank++, g->nomes[atual->indice], atual->distancia);
        atual = atual->prox;
    }
    printf("\n");
    liberarLista(&lista);
}

/* 3. Distância entre duas creches */
void distanciaEntreCreches(Grafo *g, const char *nomeA, const char *nomeB) {
    int ia = buscarCreche(g, nomeA);
    int ib = buscarCreche(g, nomeB);
    if (ia < 0) { printf("Creche '%s' nao encontrada.\n\n", nomeA); return; }
    if (ib < 0) { printf("Creche '%s' nao encontrada.\n\n", nomeB); return; }

    printf("=== Distancia entre '%s' e '%s' ===\n", nomeA, nomeB);
    if (g->adj[ia][ib])
        printf("  %.1f km\n\n", g->dist[ia][ib]);
    else
        printf("  Nao ha conexao direta entre essas creches.\n\n");
}

/* 4. Incluir nova conexão */
void incluirConexao(Grafo *g, const char *nomeA, const char *nomeB, float d) {
    int ia = buscarCreche(g, nomeA);
    int ib = buscarCreche(g, nomeB);
    if (ia < 0) { printf("Creche '%s' nao encontrada.\n\n", nomeA); return; }
    if (ib < 0) { printf("Creche '%s' nao encontrada.\n\n", nomeB); return; }

    if (g->adj[ia][ib]) {
        printf("Conexao entre '%s' e '%s' ja existe (%.1f km). Atualizando distancia.\n\n",
               nomeA, nomeB, g->dist[ia][ib]);
    } else {
        printf("Conexao entre '%s' e '%s' adicionada: %.1f km.\n\n", nomeA, nomeB, d);
    }
    adicionarConexao(g, ia, ib, d);
}

/* ============================================================
   MENU INTERATIVO
   ============================================================ */
void menu(Grafo *g) {
    int opcao;
    char nomeA[MAX_NOME], nomeB[MAX_NOME];
    float d;

    do {
        printf("========================================\n");
        printf("  SISTEMA DE CRECHES - SECRETARIA EDU\n");
        printf("========================================\n");
        printf("1. Numero de conexoes por creche\n");
        printf("2. Vizinhos de uma creche (ordem distancia)\n");
        printf("3. Distancia entre duas creches\n");
        printf("4. Incluir nova conexao\n");
        printf("0. Sair\n");
        printf("Opcao: ");
        scanf("%d", &opcao);
        printf("\n");

        switch (opcao) {
            case 1:
                numConexoes(g);
                break;
            case 2:
                printf("Nome da creche: ");
                scanf("%s", nomeA);
                printf("\n");
                vizinhosOrdenados(g, nomeA);
                break;
            case 3:
                printf("Nome da creche A: ");
                scanf("%s", nomeA);
                printf("Nome da creche B: ");
                scanf("%s", nomeB);
                printf("\n");
                distanciaEntreCreches(g, nomeA, nomeB);
                break;
            case 4:
                printf("Nome da creche A: ");
                scanf("%s", nomeA);
                printf("Nome da creche B: ");
                scanf("%s", nomeB);
                printf("Distancia (km): ");
                scanf("%f", &d);
                printf("\n");
                incluirConexao(g, nomeA, nomeB, d);
                break;
            case 0:
                printf("Encerrando...\n");
                break;
            default:
                printf("Opcao invalida.\n\n");
        }
    } while (opcao != 0);
}

/*  MAIN*/
int main(int argc, char *argv[]) {
    Grafo g;
    inicializarGrafo(&g);

    const char *arquivo = (argc > 1) ? argv[1] : "grafo.txt";
    lerArquivo(&g, arquivo);

    /* Demonstração automática das funcionalidades */
    printf("--- DEMO AUTOMATICA ---\n\n");

    numConexoes(&g);

    vizinhosOrdenados(&g, "PorfiroGabrielDosAnjos");
    vizinhosOrdenados(&g, "AmaroCavalcante");

    distanciaEntreCreches(&g, "PedroFernandes", "FranciscoPauloDeOliveira");
    distanciaEntreCreches(&g, "JoanaTimoteo", "JoseVicente");

    incluirConexao(&g, "JoanaTimoteo", "JoaoGama", 8.3);
    vizinhosOrdenados(&g, "JoanaTimoteo");

    printf("--- FIM DEMO - INICIANDO MENU INTERATIVO ---\n\n");
    menu(&g);

    return 0;
}
