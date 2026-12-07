#ifndef ARVORE_B_MAIS_H
#define ARVORE_B_MAIS_H

#include <stdio.h>
#include <stdlib.h>
#include "funcionarios.h"


#define ORDEM_D 2
#define MAX_CHAVES (2 * ORDEM_D)
#define NULO -1

//  Metadados
typedef struct {
    int raiz;
    int raiz_eh_folha;
    int prox_livre_indice;
    int prox_livre_dados;
} TMetadados;

// Nós internos (B+ de prefixo simples: separadores são strings)
typedef struct {
    int m;
    int aponta_folha;
    int pai;
    char separadores[MAX_CHAVES + 1][TAM_NOME];
    int filhos[MAX_CHAVES + 2];
} TNoIndice;

// Dados, nós folhas
typedef struct {
    int m;
    int pai;
    int prox;
    TFunc registros[MAX_CHAVES + 1];
} TNoFolha;

/* Auxiliares */

/* tira espaços do início e espaços/'\n' do fim do nome */
void normaliza_nome(char *nome);

/* menor prefixo de chave2 que a separa de chave1 (prefixo simples) */
void encontra_separador(char *chave1, char *chave2, char *sep);

/* atualiza o campo pai de um nó filho (folha ou índice) */
void atualiza_pai(int rrnFilho, int rrnPai, int filhoEhFolha, FILE *arqIndice, FILE *arqDados);

/*Leitura/escrita em disco*/
void inicializa_arvore_b_mais(FILE *arqMeta, FILE *arqIndice, FILE *arqDados);
TMetadados le_metadados(FILE *arqMeta);
void salva_metadados(TMetadados *meta, FILE *arqMeta);
TNoIndice le_no_indice(FILE *arqIndice, int rrn);
void salva_no_indice(TNoIndice *no, FILE *arqIndice, int rrn);
TNoFolha le_no_folha(FILE *arqDados, int rrn);
void salva_no_folha(TNoFolha *no, FILE *arqDados, int rrn);

/* Funções principais da B+ */

/* desce pelo índice e devolve o RRN da folha onde o nome está/deveria estar */
int busca_folha_b_mais(char *nome, FILE *arqMeta, FILE *arqIndice);

/* procura um funcionário pelo nome; devolve NULL se não existir */
TFunc *busca_b_mais(char *nome, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* insere um funcionário na árvore (divide nós se precisar) */
void insere_b_mais(TFunc *func, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* divide uma folha cheia e manda o separador para o pai */
void divide_folha(int rrnFolha, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* insere separador + filho direito no pai (cria nova raiz ou divide se precisar) */
void insere_no_pai(int rrnPai, int rrnEsq, char *sep, int rrnDir, int filhosSaoFolhas,
                   FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* divide um nó interno cheio (o separador do meio SOBE e sai do nó) */
void divide_indice(int rrnNo, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);


/* remove um funcionário pelo nome; devolve 1 se removeu e 0 se não achou */
int remove_b_mais(char *nome, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* devolve a posição de rrnFilho no vetor filhos[] do pai */
int posicao_filho(TNoIndice *pai, int rrnFilho);

/* folha ficou com menos de d registros: redistribui com um irmão ou concatena */
void trata_underflow_folha(int rrnFolha, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* apaga um separador (e o filho à direita dele) de um nó interno */
void remove_do_pai(int rrnPai, int posSep, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* nó interno ficou com menos de d separadores: redistribui ou concatena (igual Árvore B) */
void trata_underflow_indice(int rrnNo, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* lê base_funcionarios.dat e insere cada funcionário na B+ */
void criar_arvore_b_mais(FILE *arqBase, int nFunc, FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* imprime a árvore nível a nível (índice + folhas) */
void imprime_indice_b_mais(FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

/* percorre as folhas pelo encadeamento e imprime os funcionários em ordem */
void imprime_folhas_b_mais(FILE *arqMeta, FILE *arqIndice, FILE *arqDados);

#endif
