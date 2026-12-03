#ifndef INDICES_MEMORIA_H
#define INDICES_MEMORIA_H
#include <stdint.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

/* Tempo decorrido em milissegundos, com relogio monotono quando disponivel. */
static double agoraMs(void) {
#ifdef _WIN32
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t);
    return 1000.0 * (double)t.QuadPart / (double)f.QuadPart;
#elif defined(CLOCK_MONOTONIC)
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1000000.0;
#else
    struct timeval t;
    gettimeofday(&t, NULL);
    return t.tv_sec * 1000.0 + t.tv_usec / 1000.0;
#endif
}

/* Cada chave guarda o endereco EM BYTES de seu registro no arquivo. */
typedef struct { int chave; uint64_t endereco; } ParB;
#define PAGINA_B 4096
/* Cabecalho: dois int. Um nodo tem 2t-1 pares e 2t ponteiros. */
#define GRAU_B ((int)((PAGINA_B - 2*sizeof(int) + sizeof(ParB)) / \
                            (2*(sizeof(ParB) + sizeof(void *)))))
#define MAX_CHAVES_B (2*GRAU_B-1)
typedef struct NoB {
    int n, folha;
    ParB pares[MAX_CHAVES_B];
    struct NoB *filhos[MAX_CHAVES_B+1];
} NoB;
_Static_assert(GRAU_B >= 2, "Pagina pequena demais");
_Static_assert(sizeof(NoB) <= PAGINA_B, "Nodo ultrapassa a pagina");
typedef struct { NoB *raiz; size_t nos, chaves; double criacaoMs; } ArvoreB;

static NoB *novoNoB(ArvoreB *a, int folha) {
    NoB *n = calloc(1, sizeof(*n));
    if (n) { n->folha = folha; a->nos++; }
    return n;
}
static void liberarNoB(NoB *n) {
    if (!n) return;
    if (!n->folha) for (int i=0; i<=n->n; i++) liberarNoB(n->filhos[i]);
    free(n);
}
static void liberarB(ArvoreB *a) { liberarNoB(a->raiz); memset(a,0,sizeof(*a)); }
static int buscarB(const ArvoreB *a, int chave, uint64_t *endereco) {
    const NoB *n = a->raiz;
    while (n) {
        int lo=0, hi=n->n;
        while (lo<hi) {
            int m=lo+(hi-lo)/2;
            if (n->pares[m].chave < chave) lo=m+1; else hi=m;
        }
        if (lo<n->n && n->pares[lo].chave==chave) {
            *endereco=n->pares[lo].endereco; return 1;
        }
        if (n->folha) return 0;
        n=n->filhos[lo];
    }
    return 0;
}
/* Divide um filho cheio; o par central sobe para o pai. */
static int dividirB(ArvoreB *a, NoB *pai, int i) {
    NoB *esq=pai->filhos[i], *dir=novoNoB(a, esq->folha);
    if (!dir) return 0;
    dir->n=GRAU_B-1;
    for(int j=0;j<GRAU_B-1;j++) dir->pares[j]=esq->pares[j+GRAU_B];
    if (!esq->folha) for(int j=0;j<GRAU_B;j++) dir->filhos[j]=esq->filhos[j+GRAU_B];
    for(int j=pai->n;j>i;j--) pai->filhos[j+1]=pai->filhos[j];
    pai->filhos[i+1]=dir;
    for(int j=pai->n;j>i;j--) pai->pares[j]=pai->pares[j-1];
    pai->pares[i]=esq->pares[GRAU_B-1]; pai->n++; esq->n=GRAU_B-1;
    return 1;
}
static int inserirNaoCheioB(ArvoreB *a, NoB *n, ParB p) {
    int i=n->n-1;
    if(n->folha) {
        while(i>=0 && p.chave<n->pares[i].chave) { n->pares[i+1]=n->pares[i]; i--; }
        n->pares[i+1]=p; n->n++; return 1;
    }
    while(i>=0 && p.chave<n->pares[i].chave) i--;
    i++;
    if(n->filhos[i]->n==MAX_CHAVES_B) {
        if(!dividirB(a,n,i)) return 0;
        if(p.chave>n->pares[i].chave) i++;
    }
    return inserirNaoCheioB(a,n->filhos[i],p);
}
static int inserirB(ArvoreB *a, int chave, uint64_t endereco) {
    uint64_t existente;
    ParB p={chave,endereco};
    if(buscarB(a,chave,&existente)) return 0;
    if(!a->raiz && !(a->raiz=novoNoB(a,1))) return 0;
    if(a->raiz->n==MAX_CHAVES_B) {
        NoB *nova=novoNoB(a,0);
        if(!nova) return 0;
        nova->filhos[0]=a->raiz;
        if(!dividirB(a,nova,0)) { free(nova); a->nos--; return 0; }
        a->raiz=nova;
    }
    if(!inserirNaoCheioB(a,a->raiz,p)) return 0;
    a->chaves++; return 1;
}
static int construirB(const char *nome, ArvoreB *a) {
    double inicio=agoraMs();
    ArvoreB nova={0};
    unsigned char r[TAM_PRODUTO];
    FILE *f=fopen(nome,"rb");
    if(!f) return 0;
    int total=contarRegistros(f,TAM_PRODUTO), anterior=-1;
    rewind(f);
    for(int i=0;i<total;i++) {
        if(fread(r,1,sizeof(r),f)!=sizeof(r) || lerChave(r)<0 ||
           (i && lerChave(r)<=anterior) ||
           !inserirB(&nova,lerChave(r),(uint64_t)i*TAM_PRODUTO)) {
            fclose(f); liberarB(&nova); return 0;
        }
        anterior=lerChave(r);
    }
    fclose(f);
    if(total<0) { liberarB(&nova); return 0; }
    liberarB(a); *a=nova; a->criacaoMs=agoraMs()-inicio; return 1;
}

/* Encadeamento separado: cada balde aponta para uma lista de ocorrencias.
   Os elos sao indices em um vetor; cada acesso ocupa uma entrada de 12 bytes. */
#define BALDES_HASH 131071
typedef struct { int usuario, registro, proximo; } EntradaHash;
typedef struct {
    int *baldes;
    EntradaHash *entradas;
    int total;
    size_t ocupados, maxCadeia;
    double criacaoMs;
} TabelaHash;
static unsigned funcaoHash(int usuario) { return (uint32_t)usuario % BALDES_HASH; }
static void liberarHash(TabelaHash *h) {
    free(h->baldes); free(h->entradas); memset(h,0,sizeof(*h));
}
static int construirHash(const char *nome, TabelaHash *h) {
    double inicio=agoraMs();
    TabelaHash nova={0};
    FILE *f=fopen(nome,"rb");
    unsigned char r[TAM_ACESSO];
    if(!f) return 0;
    int total=contarRegistros(f,TAM_ACESSO), anterior=-1;
    if(total<0) { fclose(f); return 0; }
    nova.baldes=malloc(BALDES_HASH*sizeof(int));
    nova.entradas=malloc((size_t)(total?total:1)*sizeof(EntradaHash));
    if(!nova.baldes || !nova.entradas) { fclose(f); liberarHash(&nova); return 0; }
    for(int i=0;i<BALDES_HASH;i++) nova.baldes[i]=-1;
    rewind(f);
    for(int i=0;i<total;i++) {
        if(fread(r,1,sizeof(r),f)!=sizeof(r) || lerChave(r)<0 ||
           (i && lerChave(r)<=anterior)) { fclose(f); liberarHash(&nova); return 0; }
        anterior=lerChave(r);
        int usuario=lerChave(r+USUARIO_POS);
        unsigned b=funcaoHash(usuario);
        nova.entradas[i]=(EntradaHash){usuario,i,nova.baldes[b]};
        nova.baldes[b]=i;
    }
    fclose(f); nova.total=total;
    for(int b=0;b<BALDES_HASH;b++) {
        size_t n=0;
        for(int i=nova.baldes[b];i!=-1;i=nova.entradas[i].proximo) n++;
        if(n) nova.ocupados++;
        if(n>nova.maxCadeia) nova.maxCadeia=n;
    }
    liberarHash(h); *h=nova; h->criacaoMs=agoraMs()-inicio; return 1;
}

/* Ambas as consultas leem os registros encontrados. A soma independe da ordem. */
typedef struct { int quantidade; uint64_t soma; } ResultadoConsulta;
static void acumularRegistro(ResultadoConsulta *v, const unsigned char *r, int tam) {
    uint64_t soma=14695981039346656037ULL;
    for(int j=0;j<tam;j++) soma=(soma^r[j])*1099511628211ULL;
    v->quantidade++; v->soma+=soma;
}
static int consultarHash(FILE *f, const TabelaHash *h, int usuario, ResultadoConsulta *v, int mostrar) {
    unsigned char r[TAM_ACESSO]; *v=(ResultadoConsulta){0,0};
    for(int i=h->baldes[funcaoHash(usuario)];i!=-1;i=h->entradas[i].proximo) {
        const EntradaHash *e=&h->entradas[i];
        if(e->usuario!=usuario) continue;
        if(!lerRegistro(f,TAM_ACESSO,e->registro,r)) return 0;
        acumularRegistro(v,r,TAM_ACESSO);
        if(mostrar && v->quantidade<=20) mostrarAcesso(r,e->registro);
    }
    return 1;
}
static int consultarExaustiva(FILE *f, int usuario, ResultadoConsulta *v) {
    unsigned char r[TAM_ACESSO]; size_t l;
    *v=(ResultadoConsulta){0,0}; rewind(f);
    while((l=fread(r,1,sizeof(r),f))==sizeof(r))
        if(lerChave(r+USUARIO_POS)==usuario) acumularRegistro(v,r,TAM_ACESSO);
    return !ferror(f) && l==0;
}
/* Mesmo indice parcial do Trabalho I; arquivo aberto fora da cronometragem. */
static int consultarParcial(FILE *f, const Indice *idx, int chave, ResultadoConsulta *v) {
    unsigned char r[TAM_PRODUTO]; int lo=0,hi=idx->quantidade-1,bloco=-1;
    *v=(ResultadoConsulta){0,0};
    while(lo<=hi) { int m=lo+(hi-lo)/2;
        if(idx->itens[m].chave<=chave) { bloco=m; lo=m+1; } else hi=m-1;
    }
    if(bloco<0) return 1;
    lo=idx->itens[bloco].registro;
    hi=bloco+1<idx->quantidade?idx->itens[bloco+1].registro-1:idx->totalRegistros-1;
    while(lo<=hi) { int m=lo+(hi-lo)/2;
        if(!lerRegistro(f,TAM_PRODUTO,m,r)) return 0;
        int atual=lerChave(r);
        if(atual==chave) { acumularRegistro(v,r,TAM_PRODUTO); return 1; }
        if(atual<chave) lo=m+1; else hi=m-1;
    }
    return 1;
}
static int consultarB(FILE *f, const ArvoreB *a, int chave, ResultadoConsulta *v, int mostrar) {
    uint64_t endereco; unsigned char r[TAM_PRODUTO];
    *v=(ResultadoConsulta){0,0};
    if(!buscarB(a,chave,&endereco)) return 1;
    if(endereco>LONG_MAX || fseek(f,(long)endereco,SEEK_SET)!=0 ||
       fread(r,1,sizeof(r),f)!=sizeof(r)) return 0;
    acumularRegistro(v,r,TAM_PRODUTO);
    if(mostrar) mostrarProduto(r,(int)(endereco/TAM_PRODUTO));
    return 1;
}
static void mostrarMemoria(const ArvoreB *a,const TabelaHash *h) {
    int altura=0; const NoB *n=a->raiz;
    while(n) { altura++; if(n->folha) break; n=n->filhos[0]; }
    printf("Arvore B: pagina=%d; grau minimo=%d; maximo=%d chaves/%d filhos; nodo=%zu bytes.\n",
           PAGINA_B,GRAU_B,MAX_CHAVES_B,MAX_CHAVES_B+1,sizeof(NoB));
    printf("%zu chaves; %zu nodos; %d niveis; %zu bytes; criacao %.6f ms.\n",
           a->chaves,a->nos,altura,a->nos*sizeof(NoB),a->criacaoMs);
    printf("Hash por id_usuario: %d entradas; %d baldes; %zu ocupados; maior cadeia=%zu.\n",
           h->total,BALDES_HASH,h->ocupados,h->maxCadeia);
    printf("Memoria hash: %zu bytes; criacao %.6f ms.\n",
           BALDES_HASH*sizeof(int)+(size_t)h->total*sizeof(EntradaHash),h->criacaoMs);
}
#endif
