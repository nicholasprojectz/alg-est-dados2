/* Compilar a partir da pasta do projeto. Os testes usam prefixo teste_. */
#define main mainAplicacao
#include "../Trabalho_Algoritmos_II.c"
#undef main
#include <assert.h>

static size_t validarNo(const NoB *n,int raiz,int nivel,int *folhas,int64_t menor,int64_t maior) {
    assert(n && n->n>=0 && n->n<=MAX_CHAVES_B);
    assert(raiz || n->n>=GRAU_B-1);
    size_t total=(size_t)n->n;
    for(int i=0;i<n->n;i++) {
        assert(n->pares[i].chave>menor && n->pares[i].chave<maior);
        if(i) assert(n->pares[i-1].chave<n->pares[i].chave);
    }
    if(n->folha) { if(*folhas<0) *folhas=nivel; assert(*folhas==nivel); }
    else for(int i=0;i<=n->n;i++) total+=validarNo(n->filhos[i],0,nivel+1,folhas,
            i?n->pares[i-1].chave:menor,i<n->n?n->pares[i].chave:maior);
    return total;
}
static void verificarArvore(ArvoreB *a) {
    int folhas=-1;
    if(a->raiz) assert(validarNo(a->raiz,1,0,&folhas,INT64_MIN,INT64_MAX)==a->chaves);
    else assert(a->chaves==0);
}
static void testeArvoreAleatoria(void) {
    ArvoreB a={0}; enum {N=100000};
    int *ordem=malloc(N*sizeof(int)); assert(ordem);
    for(int i=0;i<N;i++) ordem[i]=i;
    uint32_t estado=12345;
    for(int i=N-1;i>0;i--) { estado=estado*1664525u+1013904223u;
        int j=(int)(estado%(uint32_t)(i+1)),t=ordem[i]; ordem[i]=ordem[j]; ordem[j]=t; }
    for(int i=0;i<N;i++) assert(inserirB(&a,ordem[i],(uint64_t)ordem[i]*113));
    verificarArvore(&a); assert(!inserirB(&a,17,999));
    for(int i=0;i<N;i++) { uint64_t end; assert(buscarB(&a,i,&end) && end==(uint64_t)i*113); }
    uint64_t end; assert(!buscarB(&a,-1,&end)); assert(!buscarB(&a,N,&end));
    free(ordem); liberarB(&a);
    for(int i=2000;i>=0;i--) assert(inserirB(&a,i,(uint64_t)i));
    verificarArvore(&a); liberarB(&a);
    puts("OK: B com 100000 insercoes aleatorias, ordem reversa, divisao interna e duplicidade.");
}
static void testeDados(void) {
    ArvoreB a={0}; TabelaHash h={0}; unsigned char r[TAM_PRODUTO];
    assert(construirB(ARQ_PRODUTOS,&a)); verificarArvore(&a);
    FILE *f=fopen(ARQ_PRODUTOS,"rb"); assert(f);
    for(size_t i=0;i<a.chaves;i++) { uint64_t end;
        assert(fread(r,1,TAM_PRODUTO,f)==TAM_PRODUTO);
        assert(buscarB(&a,lerChave(r),&end) && end==i*TAM_PRODUTO);
    }
    fclose(f); assert(construirHash(ARQ_ACESSOS,&h));
    unsigned char *vistos=calloc((size_t)h.total,1); assert(vistos);
    int total=0;
    for(int b=0;b<BALDES_HASH;b++) for(int i=h.baldes[b];i!=-1;i=h.entradas[i].proximo) {
        assert(i>=0 && i<h.total && !vistos[i]); vistos[i]=1; total++;
        assert(funcaoHash(h.entradas[i].usuario)==(unsigned)b);
    }
    assert(total==h.total); free(vistos);
    f=fopen(ARQ_ACESSOS,"rb"); assert(f);
    for(int i=0;i<h.total;i++) {
        assert(fread(r,1,TAM_ACESSO,f)==TAM_ACESSO);
        assert(h.entradas[i].usuario==lerChave(r+USUARIO_POS) && h.entradas[i].registro==i);
    }
    fclose(f);
    printf("OK: todos os %zu produtos e %d acessos conferidos contra seus enderecos.\n",a.chaves,h.total);
    liberarB(&a); liberarHash(&h);
}
static void testeRLE(void) {
    FILE *f=fopen("teste_rle.dat","wb"); assert(f);
    /* Todas as possibilidades de byte, escapes e sequencias nos limites. */
    for(int i=0;i<256;i++) fputc(i,f);
    const int comprimentos[]={1,2,3,4,254,255,256,510,511,1024};
    for(int c=0;c<256;c++) for(size_t j=0;j<sizeof(comprimentos)/sizeof(*comprimentos);j++)
        for(int k=0;k<comprimentos[j];k++) fputc(c,f);
    fclose(f);
    assert(compactarRLE("teste_rle.dat","teste_rle.rle"));
    assert(descompactarRLE("teste_rle.rle","teste_rle_saida.dat"));
    assert(arquivosIguais("teste_rle.dat","teste_rle_saida.dat"));
    f=fopen("teste_rle.rle","r+b"); assert(f); assert(fseek(f,12,SEEK_SET)==0);
    int c=fgetc(f); assert(c!=EOF); assert(fseek(f,12,SEEK_SET)==0); fputc(c^1,f); fclose(f);
    assert(!descompactarRLE("teste_rle.rle","teste_rle_saida.dat"));
    assert(arquivosIguais("teste_rle.dat","teste_rle_saida.dat"));
    f=fopen("teste_rle.rle","wb"); assert(f); fputs("RLP1",f); fclose(f);
    assert(!descompactarRLE("teste_rle.rle","teste_rle_saida.dat"));
    f=fopen("teste_rle.dat","wb"); assert(f); fclose(f);
    assert(compactarRLE("teste_rle.dat","teste_rle.rle"));
    assert(descompactarRLE("teste_rle.rle","teste_rle_saida.dat"));
    assert(arquivosIguais("teste_rle.dat","teste_rle_saida.dat"));
    remove("teste_rle.dat"); remove("teste_rle.rle"); remove("teste_rle_saida.dat");
    puts("OK: RLE para todos os bytes, corridas longas, vazio, checksum e cabecalho truncado.");
}
static void testeColisoesAlteracoes(void) {
    FILE *f=fopen("teste_hash.dat","wb"); assert(f);
    unsigned char r[TAM_ACESSO]; memset(r,' ',sizeof(r)); r[TAM_ACESSO-1]='\n';
    for(int i=0;i<4;i++) { gravarInt(r,0,i+1); gravarInt(r,USUARIO_POS,7+(i%2)*BALDES_HASH);
        assert(fwrite(r,1,sizeof(r),f)==sizeof(r)); }
    fclose(f); TabelaHash h={0}; ResultadoConsulta x,y;
    assert(construirHash("teste_hash.dat",&h)); assert(h.maxCadeia==4);
    f=fopen("teste_hash.dat","rb"); assert(f);
    assert(consultarHash(f,&h,7,&x,0) && consultarExaustiva(f,7,&y));
    assert(resultadosIguais(x,y) && x.quantidade==2); fclose(f);
    assert(removerRegistro("teste_hash.dat",TAM_ACESSO,1));
    assert(construirHash("teste_hash.dat",&h));
    f=fopen("teste_hash.dat","rb"); assert(f);
    assert(consultarHash(f,&h,7,&x,0) && consultarExaustiva(f,7,&y));
    assert(resultadosIguais(x,y) && x.quantidade==1); fclose(f);
    assert(!removerRegistro("teste_hash.dat",TAM_ACESSO,999));
    liberarHash(&h); remove("teste_hash.dat");
    f=fopen("teste_vazio.dat","wb"); assert(f); fclose(f);
    ArvoreB a={0};
    assert(construirB("teste_vazio.dat",&a) && a.chaves==0);
    assert(construirHash("teste_vazio.dat",&h) && h.total==0);
    f=fopen("teste_vazio.dat","ab"); assert(f); fputc(42,f); fclose(f);
    assert(!construirB("teste_vazio.dat",&a)); assert(!construirHash("teste_vazio.dat",&h));
    liberarB(&a); liberarHash(&h); remove("teste_vazio.dat");
    puts("OK: colisoes distintas, usuarios repetidos, remocao com deslocamento e arquivos invalidos/vazios.");
}
int main(void) {
    testeArvoreAleatoria(); testeDados(); testeRLE(); testeColisoesAlteracoes();
    FILE *f=tmpfile(); assert(f); assert(testarAlteracoes(f,0)); assert(testarAlteracoes(f,1)); fclose(f);
    puts("OK: inclusao/remocao nas copias e restauracao identica aos originais.");
    puts("TODOS OS TESTES PASSARAM."); return 0;
}
