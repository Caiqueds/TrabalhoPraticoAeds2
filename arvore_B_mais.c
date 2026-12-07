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

/* REMOÇÃO */

/* devolve a posição de rrnFilho dentro do vetor filhos[] do pai */
int posicao_filho(TNoIndice *pai, int rrnFilho){
    int pos = 0;
    while(pai->filhos[pos] != rrnFilho) pos++;
    return pos;
}

int remove_b_mais(char *nome, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    int rrnFolha = busca_folha_b_mais(nome, arqMeta, arqIndice);
    TNoFolha folha = le_no_folha(arqDados, rrnFolha);

    int pos = 0;
    while(pos < folha.m && strcmp(folha.registros[pos].nome, nome) != 0) pos++;
    if(pos == folha.m) return 0;   /* não está na árvore */

    /* exclusão simples: tira o registro da folha (o separador no índice fica como está) */
    for(int i = pos; i < folha.m - 1; i++)
        folha.registros[i] = folha.registros[i + 1];
    folha.m--;
    salva_no_folha(&folha, arqDados, rrnFolha);

    /* a raiz pode ficar com menos de d; as outras folhas não */
    if(folha.pai != NULO && folha.m < ORDEM_D)
        trata_underflow_folha(rrnFolha, arqMeta, arqIndice, arqDados);

    return 1;
}

void trata_underflow_folha(int rrnFolha, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    TNoFolha folha = le_no_folha(arqDados, rrnFolha);
    int rrnPai = folha.pai;
    TNoIndice pai = le_no_indice(arqIndice, rrnPai);
    int pos = posicao_filho(&pai, rrnFolha);

    /* 1) REDISTRIBUIÇÃO com o irmão da esquerda (pega o último registro dele) */
    if(pos > 0){
        int rrnEsq = pai.filhos[pos - 1];
        TNoFolha esq = le_no_folha(arqDados, rrnEsq);
        if(esq.m > ORDEM_D){
            for(int i = folha.m; i > 0; i--)
                folha.registros[i] = folha.registros[i - 1];
            folha.registros[0] = esq.registros[esq.m - 1];
            folha.m++;
            esq.m--;

            /* o separador entre as duas folhas muda */
            encontra_separador(esq.registros[esq.m - 1].nome, folha.registros[0].nome, pai.separadores[pos - 1]);

            salva_no_folha(&esq, arqDados, rrnEsq);
            salva_no_folha(&folha, arqDados, rrnFolha);
            salva_no_indice(&pai, arqIndice, rrnPai);
            return;
        }
    }

    /* 1) REDISTRIBUIÇÃO com o irmão da direita (pega o primeiro registro dele) */
    if(pos < pai.m){
        int rrnDir = pai.filhos[pos + 1];
        TNoFolha dir = le_no_folha(arqDados, rrnDir);
        if(dir.m > ORDEM_D){
            folha.registros[folha.m] = dir.registros[0];
            folha.m++;
            for(int i = 0; i < dir.m - 1; i++)
                dir.registros[i] = dir.registros[i + 1];
            dir.m--;

            encontra_separador(folha.registros[folha.m - 1].nome, dir.registros[0].nome, pai.separadores[pos]);

            salva_no_folha(&dir, arqDados, rrnDir);
            salva_no_folha(&folha, arqDados, rrnFolha);
            salva_no_indice(&pai, arqIndice, rrnPai);
            return;
        }
    }

    /* 2) CONCATENAÇÃO: junta a folha da direita na da esquerda.
          O separador entre elas NÃO desce (na folha ele é só apagado do pai). */
    int posEsq = (pos > 0) ? pos - 1 : pos;
    int rrnE = pai.filhos[posEsq];
    int rrnD = pai.filhos[posEsq + 1];
    TNoFolha e = le_no_folha(arqDados, rrnE);
    TNoFolha d = le_no_folha(arqDados, rrnD);

    for(int i = 0; i < d.m; i++)
        e.registros[e.m + i] = d.registros[i];
    e.m += d.m;
    e.prox = d.prox;          /* mantém o encadeamento das folhas */
    salva_no_folha(&e, arqDados, rrnE);

    d.m = 0;                  /* folha da direita deixa de ser usada */
    d.prox = NULO;
    salva_no_folha(&d, arqDados, rrnD);

    remove_do_pai(rrnPai, posEsq, arqMeta, arqIndice, arqDados);
}

void remove_do_pai(int rrnPai, int posSep, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    TNoIndice pai = le_no_indice(arqIndice, rrnPai);

    /* tira separadores[posSep] e o filho da direita dele (filhos[posSep + 1]) */
    for(int i = posSep; i < pai.m - 1; i++){
        strcpy(pai.separadores[i], pai.separadores[i + 1]);
        pai.filhos[i + 1] = pai.filhos[i + 2];
    }
    pai.m--;
    salva_no_indice(&pai, arqIndice, rrnPai);

    if(pai.pai == NULO){
        /* é a raiz: se ficou sem separador, o único filho vira a nova raiz */
        if(pai.m == 0){
            TMetadados meta = le_metadados(arqMeta);
            meta.raiz = pai.filhos[0];
            meta.raiz_eh_folha = pai.aponta_folha;
            salva_metadados(&meta, arqMeta);
            atualiza_pai(pai.filhos[0], NULO, pai.aponta_folha, arqIndice, arqDados);
        }
        return;
    }

    if(pai.m < ORDEM_D)
        trata_underflow_indice(rrnPai, arqMeta, arqIndice, arqDados);
}

void trata_underflow_indice(int rrnNo, FILE *arqMeta, FILE *arqIndice, FILE *arqDados){
    TNoIndice no = le_no_indice(arqIndice, rrnNo);
    int rrnPai = no.pai;
    TNoIndice pai = le_no_indice(arqIndice, rrnPai);
    int pos = posicao_filho(&pai, rrnNo);

    /* 1) REDISTRIBUIÇÃO com o irmão da esquerda (igual Árvore B:
          separador do pai desce, último separador do irmão sobe) */
    if(pos > 0){
        int rrnEsq = pai.filhos[pos - 1];
        TNoIndice esq = le_no_indice(arqIndice, rrnEsq);
        if(esq.m > ORDEM_D){
            for(int i = no.m; i > 0; i--)
                strcpy(no.separadores[i], no.separadores[i - 1]);
            for(int i = no.m + 1; i > 0; i--)
                no.filhos[i] = no.filhos[i - 1];

            strcpy(no.separadores[0], pai.separadores[pos - 1]);
            no.filhos[0] = esq.filhos[esq.m];
            no.m++;

            strcpy(pai.separadores[pos - 1], esq.separadores[esq.m - 1]);
            esq.m--;

            salva_no_indice(&esq, arqIndice, rrnEsq);
            salva_no_indice(&no, arqIndice, rrnNo);
            salva_no_indice(&pai, arqIndice, rrnPai);
            atualiza_pai(no.filhos[0], rrnNo, no.aponta_folha, arqIndice, arqDados);
            return;
        }
    }

    /* 1) REDISTRIBUIÇÃO com o irmão da direita */
    if(pos < pai.m){
        int rrnDir = pai.filhos[pos + 1];
        TNoIndice dir = le_no_indice(arqIndice, rrnDir);
        if(dir.m > ORDEM_D){
            strcpy(no.separadores[no.m], pai.separadores[pos]);
            no.filhos[no.m + 1] = dir.filhos[0];
            no.m++;

            strcpy(pai.separadores[pos], dir.separadores[0]);

            for(int i = 0; i < dir.m - 1; i++)
                strcpy(dir.separadores[i], dir.separadores[i + 1]);
            for(int i = 0; i < dir.m; i++)
                dir.filhos[i] = dir.filhos[i + 1];
            dir.m--;

            salva_no_indice(&dir, arqIndice, rrnDir);
            salva_no_indice(&no, arqIndice, rrnNo);
            salva_no_indice(&pai, arqIndice, rrnPai);
            atualiza_pai(no.filhos[no.m], rrnNo, no.aponta_folha, arqIndice, arqDados);
            return;
        }
    }

    /* 2) CONCATENAÇÃO de nós internos (igual Árvore B):
          esquerdo + separador do pai (desce) + direito */
    int posEsq = (pos > 0) ? pos - 1 : pos;
    int rrnE = pai.filhos[posEsq];
    int rrnD = pai.filhos[posEsq + 1];
    TNoIndice e = le_no_indice(arqIndice, rrnE);
    TNoIndice d = le_no_indice(arqIndice, rrnD);

    strcpy(e.separadores[e.m], pai.separadores[posEsq]);
    e.m++;
    for(int i = 0; i < d.m; i++)
        strcpy(e.separadores[e.m + i], d.separadores[i]);
    for(int i = 0; i <= d.m; i++){
        e.filhos[e.m + i] = d.filhos[i];
        atualiza_pai(d.filhos[i], rrnE, d.aponta_folha, arqIndice, arqDados);
    }
    e.m += d.m;
    salva_no_indice(&e, arqIndice, rrnE);

    d.m = 0;                  /* nó da direita deixa de ser usado */
    salva_no_indice(&d, arqIndice, rrnD);

    remove_do_pai(rrnPai, posEsq, arqMeta, arqIndice, arqDados);
}
