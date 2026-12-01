#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arvore_B_mais.h"


void normaliza_nome(char *nome){
    int ini = 0;
    while(nome[ini] == ' ') ini++;
    if(ini > 0) memmove(nome, nome + ini, strlen(nome + ini) + 1);

    int fim = strlen(nome) - 1;
    while(fim >= 0 && (nome[fim] == ' ' || nome[fim] == '\n')){
        nome[fim] = '\0';
        fim--;
    }
}

void encontra_separador(char *chave1, char *chave2, char *sep){
    while(1){
        *sep = *chave2;
        sep++;
        if(*chave2 != *chave1) break;
        if(*chave2 == '\0') break;
        chave1++;
        chave2++;
    }
    *sep = '\0';
}


void inicializa_arvore_b_mais(FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    TNoFolha folha;
    memset(&folha, 0, sizeof(TNoFolha));
    folha.m = 0;
    folha.pai = NULO;
    folha.prox = NULO;
    salva_no_folha(&folha, arqDados, 0);

    TMetadados meta;
    meta.raiz = 0;
    meta.raiz_eh_folha = 1;
    meta.prox_livre_indice = 0;
    meta.prox_livre_dados = 1;
    salva_metadados(&meta, arqMeta);
}

TMetadados le_metadados(FILE *arqMeta){
    TMetadados meta;
    rewind(arqMeta);
    fread(&meta, sizeof(TMetadados), 1, arqMeta);
    return meta;
}

void salva_metadados(TMetadados *meta, FILE *arqMeta){
    rewind(arqMeta);
    fwrite(meta, sizeof(TMetadados), 1, arqMeta);
    fflush(arqMeta);
}

TNoIndice le_no_indice(FILE *arqIndice, int rrn){
    TNoIndice no;
    fseek(arqIndice, rrn * sizeof(TNoIndice), SEEK_SET);
    fread(&no, sizeof(TNoIndice), 1, arqIndice);
    return no;
}

void salva_no_indice(TNoIndice *no, FILE *arqIndice, int rrn){
    fseek(arqIndice, rrn * sizeof(TNoIndice), SEEK_SET);
    fwrite(no, sizeof(TNoIndice), 1, arqIndice);
    fflush(arqIndice);
}

TNoFolha le_no_folha(FILE *arqDados, int rrn){
    TNoFolha no;
    fseek(arqDados, rrn * sizeof(TNoFolha), SEEK_SET);
    fread(&no, sizeof(TNoFolha), 1, arqDados);
    return no;
}

void salva_no_folha(TNoFolha *no, FILE *arqDados, int rrn){
    fseek(arqDados, rrn * sizeof(TNoFolha), SEEK_SET);
    fwrite(no, sizeof(TNoFolha), 1, arqDados);
    fflush(arqDados);
}

void atualiza_pai(int rrnFilho, int rrnPai, int filhoEhFolha, FILE *arqIndice, FILE *arqDados){
    if(filhoEhFolha){
        TNoFolha folha = le_no_folha(arqDados, rrnFilho);
        folha.pai = rrnPai;
        salva_no_folha(&folha, arqDados, rrnFilho);
    }else{
        TNoIndice no = le_no_indice(arqIndice, rrnFilho);
        no.pai = rrnPai;
        salva_no_indice(&no, arqIndice, rrnFilho);
    }
}

/* BUSCA  */

int busca_folha_b_mais(char *nome, FILE *arqMeta, FILE *arqIndice){
    TMetadados meta = le_metadados(arqMeta);
    if(meta.raiz_eh_folha) return meta.raiz;

    int rrn = meta.raiz;
    while(1){
        TNoIndice no = le_no_indice(arqIndice, rrn);
        int i = 0;
        while(i < no.m && strcmp(nome, no.separadores[i]) >= 0) i++;
        if(no.aponta_folha) return no.filhos[i];
        rrn = no.filhos[i];
    }
}

TFunc *busca_b_mais(char *nome, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    int rrnFolha = busca_folha_b_mais(nome, arqMeta, arqIndice);
    TNoFolha folha = le_no_folha(arqDados, rrnFolha);

    for(int i = 0; i < folha.m; i++){
        if(strcmp(folha.registros[i].nome, nome) == 0){
            TFunc *achou = (TFunc *) malloc(sizeof(TFunc));
            *achou = folha.registros[i];
            return achou;
        }
    }
    return NULL;
}

/* INSERÇÃO */

void insere_b_mais(TFunc *func, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    int rrnFolha = busca_folha_b_mais(func->nome, arqMeta, arqIndice);
    TNoFolha folha = le_no_folha(arqDados, rrnFolha);

    for(int i = 0; i < folha.m; i++){
        if(strcmp(folha.registros[i].nome, func->nome) == 0){
            printf("Nome \"%s\" ja existe na arvore, nao foi inserido.\n", func->nome);
            return;
        }
    }

    int i = folha.m - 1;
    while(i >= 0 && strcmp(folha.registros[i].nome, func->nome) > 0){
        folha.registros[i + 1] = folha.registros[i];
        i--;
    }
    folha.registros[i + 1] = *func;
    folha.m++;
    salva_no_folha(&folha, arqDados, rrnFolha);

    if(folha.m > MAX_CHAVES)
        divide_folha(rrnFolha, arqMeta, arqIndice, arqDados);
}

void divide_folha(int rrnFolha, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    TMetadados meta = le_metadados(arqMeta);
    TNoFolha antiga = le_no_folha(arqDados, rrnFolha);

    TNoFolha nova;
    memset(&nova, 0, sizeof(TNoFolha));
    int rrnNova = meta.prox_livre_dados++;
    salva_metadados(&meta, arqMeta);

    int total = antiga.m;
    antiga.m = ORDEM_D;
    nova.m = total - ORDEM_D;
    for(int i = 0; i < nova.m; i++)
        nova.registros[i] = antiga.registros[ORDEM_D + i];

    nova.pai = antiga.pai;
    nova.prox = antiga.prox;
    antiga.prox = rrnNova;

    char sep[TAM_NOME];
    encontra_separador(antiga.registros[antiga.m - 1].nome, nova.registros[0].nome, sep);

    salva_no_folha(&antiga, arqDados, rrnFolha);
    salva_no_folha(&nova, arqDados, rrnNova);

    insere_no_pai(antiga.pai, rrnFolha, sep, rrnNova, 1, arqMeta, arqIndice, arqDados);
}

void insere_no_pai(int rrnPai, int rrnEsq, char *sep, int rrnDir, int filhosSaoFolhas,
                   FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    if(rrnPai == NULO){
        TMetadados meta = le_metadados(arqMeta);
        TNoIndice raiz;
        memset(&raiz, 0, sizeof(TNoIndice));
        int rrnRaiz = meta.prox_livre_indice++;

        raiz.m = 1;
        raiz.aponta_folha = filhosSaoFolhas;
        raiz.pai = NULO;
        strcpy(raiz.separadores[0], sep);
        raiz.filhos[0] = rrnEsq;
        raiz.filhos[1] = rrnDir;
        salva_no_indice(&raiz, arqIndice, rrnRaiz);

        atualiza_pai(rrnEsq, rrnRaiz, filhosSaoFolhas, arqIndice, arqDados);
        atualiza_pai(rrnDir, rrnRaiz, filhosSaoFolhas, arqIndice, arqDados);

        meta.raiz = rrnRaiz;
        meta.raiz_eh_folha = 0;
        salva_metadados(&meta, arqMeta);
        return;
    }

    TNoIndice pai = le_no_indice(arqIndice, rrnPai);

    int pos = 0;
    while(pai.filhos[pos] != rrnEsq) pos++;

    for(int i = pai.m; i > pos; i--){
        strcpy(pai.separadores[i], pai.separadores[i - 1]);
        pai.filhos[i + 1] = pai.filhos[i];
    }
    strcpy(pai.separadores[pos], sep);
    pai.filhos[pos + 1] = rrnDir;
    pai.m++;
    salva_no_indice(&pai, arqIndice, rrnPai);

    if(pai.m > MAX_CHAVES)
        divide_indice(rrnPai, arqMeta, arqIndice, arqDados);
}

void divide_indice(int rrnNo, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    TMetadados meta = le_metadados(arqMeta);
    TNoIndice antigo = le_no_indice(arqIndice, rrnNo);

    TNoIndice novo;
    memset(&novo, 0, sizeof(TNoIndice));
    int rrnNovo = meta.prox_livre_indice++;
    salva_metadados(&meta, arqMeta);

    char sobe[TAM_NOME];
    strcpy(sobe, antigo.separadores[ORDEM_D]);

    novo.m = antigo.m - ORDEM_D - 1;
    novo.aponta_folha = antigo.aponta_folha;
    novo.pai = antigo.pai;
    for(int i = 0; i < novo.m; i++)
        strcpy(novo.separadores[i], antigo.separadores[ORDEM_D + 1 + i]);
    for(int i = 0; i <= novo.m; i++)
        novo.filhos[i] = antigo.filhos[ORDEM_D + 1 + i];

    antigo.m = ORDEM_D;

    salva_no_indice(&antigo, arqIndice, rrnNo);
    salva_no_indice(&novo, arqIndice, rrnNovo);

    for(int i = 0; i <= novo.m; i++)
        atualiza_pai(novo.filhos[i], rrnNovo, novo.aponta_folha, arqIndice, arqDados);

    insere_no_pai(antigo.pai, rrnNo, sobe, rrnNovo, 0, arqMeta, arqIndice, arqDados);
}

/* CRIAÇÃO */

void criar_arvore_b_mais(FILE *arqBase, int nFunc, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    inicializa_arvore_b_mais(arqMeta, arqIndice, arqDados);

    for(int i = 0; i < nFunc; i++){
        fseek(arqBase, i * tamanho_registro(), SEEK_SET);
        TFunc *func = le_funcionario(arqBase);
        if(func == NULL) break;
        normaliza_nome(func->nome);
        insere_b_mais(func, arqMeta, arqIndice, arqDados);
        free(func);
    }
}

/* IMPRESSÃO */

static void imprime_no_b_mais(int rrn, int ehFolha, int nivel, FILE *arqIndice, FILE *arqDados){
    for(int t = 0; t < nivel; t++) printf("    ");

    if(ehFolha){
        TNoFolha folha = le_no_folha(arqDados, rrn);
        printf("Folha %d: [", rrn);
        for(int i = 0; i < folha.m; i++)
            printf("%s%s", folha.registros[i].nome, (i < folha.m - 1) ? " | " : "");
        printf("]\n");
        return;
    }

    TNoIndice no = le_no_indice(arqIndice, rrn);
    printf("Indice %d: [", rrn);
    for(int i = 0; i < no.m; i++)
        printf("\"%s\"%s", no.separadores[i], (i < no.m - 1) ? " | " : "");
    printf("]\n");

    for(int i = 0; i <= no.m; i++)
        imprime_no_b_mais(no.filhos[i], no.aponta_folha, nivel + 1, arqIndice, arqDados);
}

void imprime_indice_b_mais(FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    TMetadados meta = le_metadados(arqMeta);
    printf("\nArvore B+ de prefixo simples (separadores entre aspas):\n");
    imprime_no_b_mais(meta.raiz, meta.raiz_eh_folha, 0, arqIndice, arqDados);
}

void imprime_folhas_b_mais(FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    TMetadados meta = le_metadados(arqMeta);
    int rrn = meta.raiz;

    if(!meta.raiz_eh_folha){
        TNoIndice no = le_no_indice(arqIndice, rrn);
        while(!no.aponta_folha)
            no = le_no_indice(arqIndice, no.filhos[0]);
        rrn = no.filhos[0];
    }

    printf("\nPercurso sequencial pelas folhas:\n");
    while(rrn != NULO){
        TNoFolha folha = le_no_folha(arqDados, rrn);
        printf("-- folha %d\n", rrn);
        for(int i = 0; i < folha.m; i++)
            imprime_funcionario(&folha.registros[i]);
        rrn = folha.prox;
    }
}
