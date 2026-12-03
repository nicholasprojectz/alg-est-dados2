#ifndef EXPERIMENTOS_H
#define EXPERIMENTOS_H
static int resultadosIguais(ResultadoConsulta a,ResultadoConsulta b) {
    return a.quantidade==b.quantidade && a.soma==b.soma;
}
/* Inclui e remove apenas nas copias de teste; os dados de uso ficam intactos. */
static int testarAlteracoes(FILE *csv, int acesso) {
    const char *origem=acesso?ARQ_ACESSOS:ARQ_PRODUTOS;
    const char *copia=acesso?"teste_acessos.dat":"teste_produtos.dat";
    int tam=acesso?TAM_ACESSO:TAM_PRODUTO,ok=0;
    ArvoreB a={0}; TabelaHash h={0}; Indice parcial={0};
    unsigned char r[TAM_PRODUTO]; FILE *f=NULL;
    if(!copiarArquivo(origem,copia)) goto fim;
    f=fopen(copia,"rb"); if(!f) goto fim;
    int total=contarRegistros(f,tam);
    if(total<=0 || !lerRegistro(f,tam,acesso?total-1:0,r)) goto fim;
    if(acesso && lerChave(r)==INT_MAX) goto fim;
    int chave=acesso?lerChave(r)+1:0;
    if(chave<=0 && acesso) goto fim;
    if(!acesso && lerChave(r)==0) goto fim;
    fclose(f); f=NULL; gravarInt(r,0,chave);
    int usuario=acesso?lerChave(r+USUARIO_POS):0;
    ResultadoConsulta antes={0},depois={0},referencia={0};
    if(acesso) {
        f=fopen(copia,"rb"); if(!f) goto fim;
        if(!consultarExaustiva(f,usuario,&antes)) goto fim;
        fclose(f); f=NULL;
    }
    for(int remover=0;remover<2;remover++) {
        double inicio=agoraMs();
        int mudou=remover?removerRegistro(copia,tam,chave):
                  (acesso?acrescentarNoFim(copia,tam,r):inserirOrdenado(copia,tam,r,chave));
        double dadosMs=agoraMs()-inicio;
        if(!mudou) goto fim;
        if(acesso ? !construirHash(copia,&h) : !construirB(copia,&a)) goto fim;
        double memoriaMs=acesso?h.criacaoMs:a.criacaoMs;
        inicio=agoraMs();
        if(!construirIndice(copia,tam,&parcial)) goto fim;
        double parcialMs=agoraMs()-inicio;
        f=fopen(copia,"rb"); if(!f) goto fim;
        if(acesso) {
            if(!consultarHash(f,&h,usuario,&depois,0) || !consultarExaustiva(f,usuario,&referencia) ||
               !resultadosIguais(depois,referencia) || depois.quantidade!=antes.quantidade+(remover?0:1)) goto fim;
        } else {
            if(!consultarB(f,&a,chave,&depois,0) || depois.quantidade!=(remover?0:1)) goto fim;
            /* Conferencia de TODOS os enderecos, pois a inclusao foi no inicio. */
            int n=contarRegistros(f,tam); unsigned char item[TAM_PRODUTO]; uint64_t pos;
            for(int j=0;j<n;j++) if(!lerRegistro(f,tam,j,item) ||
               !buscarB(&a,lerChave(item),&pos) || pos!=(uint64_t)j*tam) goto fim;
        }
        fclose(f); f=NULL;
        fprintf(csv,"%s,%s,%d,%.6f,%.6f,%.6f,OK\n",acesso?"hash":"arvore_b",
                remover?"remocao":"inclusao",parcial.totalRegistros,dadosMs,memoriaMs,parcialMs);
    }
    ok=arquivosIguais(origem,copia);
fim:
    if(f) fclose(f);
    liberarB(&a); liberarHash(&h); free(parcial.itens); remove(copia);
    return ok;
}
static int executarExperimentos(const Indice *parcial,const ArvoreB *a,const TabelaHash *h) {
    FILE *prod=NULL,*ace=NULL,*csv=NULL; int ok=0;
    unsigned char r[TAM_PRODUTO]; int chaves[5],usuarios[5];
    ResultadoConsulta ref,atual; volatile uint64_t observavel=0;
    if(!a->chaves || h->total<=0) { puts("Experimentos exigem arquivos nao vazios."); return 0; }
    prod=fopen(ARQ_PRODUTOS,"rb"); ace=fopen(ARQ_ACESSOS,"rb"); if(!prod||!ace) goto fim;
    for(int i=0;i<4;i++) {
        int p=(int)((a->chaves-1)*(size_t)i/3),q=(h->total-1)/3*i;
        if(!lerRegistro(prod,TAM_PRODUTO,p,r)) goto fim;
        chaves[i]=lerChave(r);
        if(!lerRegistro(ace,TAM_ACESSO,q,r)) goto fim;
        usuarios[i]=lerChave(r+USUARIO_POS);
    }
    chaves[4]=-1; usuarios[4]=-1;
    csv=fopen("tempos_criacao.csv","w"); if(!csv) goto fim;
    fprintf(csv,"indice,registros,tempo_ms,memoria_bytes\narvore_b,%zu,%.6f,%zu\nhash,%d,%.6f,%zu\n",
            a->chaves,a->criacaoMs,a->nos*sizeof(NoB),h->total,h->criacaoMs,
            BALDES_HASH*sizeof(int)+(size_t)h->total*sizeof(EntradaHash));
    if(fclose(csv)!=0) { csv=NULL; goto fim; } csv=NULL;
    csv=fopen("tempos_consultas.csv","w"); if(!csv) goto fim;
    fprintf(csv,"arquivo,chave,campo,resultados,metodo,repeticoes,media_ms,validacao\n");
    for(int i=0;i<5;i++) {
        if(!consultarParcial(prod,parcial,chaves[i],&ref) ||
           !consultarB(prod,a,chaves[i],&atual,0) || !resultadosIguais(ref,atual)) goto fim;
        for(int metodo=0;metodo<2;metodo++) {
            double inicio=agoraMs();
            for(int j=0;j<1000;j++) {
                if(metodo ? !consultarB(prod,a,chaves[i],&atual,0):!consultarParcial(prod,parcial,chaves[i],&atual)) goto fim;
                if(!resultadosIguais(ref,atual)) goto fim;
                observavel+=atual.soma;
            }
            double media=(agoraMs()-inicio)/1000;
            fprintf(csv,"produtos,%d,id_produto,%d,%s,1000,%.6f,OK\n",chaves[i],ref.quantidade,
                    metodo?"arvore_b":"indice_parcial",media);
        }
    }
    for(int i=0;i<5;i++) {
        if(!consultarExaustiva(ace,usuarios[i],&ref) ||
           !consultarHash(ace,h,usuarios[i],&atual,0) || !resultadosIguais(ref,atual)) goto fim;
        for(int metodo=0;metodo<2;metodo++) {
            double inicio=agoraMs();
            for(int j=0;j<5;j++) {
                if(metodo ? !consultarHash(ace,h,usuarios[i],&atual,0):!consultarExaustiva(ace,usuarios[i],&atual)) goto fim;
                if(!resultadosIguais(ref,atual)) goto fim;
                observavel+=atual.soma;
            }
            double media=(agoraMs()-inicio)/5;
            fprintf(csv,"acessos,%d,id_usuario,%d,%s,5,%.6f,OK\n",usuarios[i],ref.quantidade,
                    metodo?"hash":"exaustiva",media);
        }
    }
    if(fclose(csv)!=0) { csv=NULL; goto fim; } csv=NULL;
    csv=fopen("tempos_alteracoes.csv","w"); if(!csv) goto fim;
    fputs("indice,operacao,registros_depois,dados_ms,recriacao_memoria_ms,recriacao_parcial_ms,validacao\n",csv);
    if(!testarAlteracoes(csv,0) || !testarAlteracoes(csv,1)) goto fim;
    if(fclose(csv)!=0) { csv=NULL; goto fim; } csv=NULL;
    double inicio=agoraMs();
    if(!compactarRLE(ARQ_PRODUTOS,"produtos.rle")) goto fim;
    double compactacao=agoraMs()-inicio;
    inicio=agoraMs();
    if(!descompactarRLE("produtos.rle","teste_restaurado.dat")) goto fim;
    double descompactacao=agoraMs()-inicio;
    if(!arquivosIguais(ARQ_PRODUTOS,"teste_restaurado.dat")) goto fim;
    remove("teste_restaurado.dat");
    csv=fopen("tempos_compressao.csv","w"); if(!csv) goto fim;
    long bruto=tamanhoArquivo(ARQ_PRODUTOS),compacto=tamanhoArquivo("produtos.rle");
    fprintf(csv,"arquivo,original_bytes,compactado_bytes,reducao_percentual,compactar_ms,descompactar_ms,validacao\nprodutos,%ld,%ld,%.4f,%.6f,%.6f,OK\n",
            bruto,compacto,100.0*(1.0-(double)compacto/bruto),compactacao,descompactacao);
    if(fclose(csv)!=0) { csv=NULL; goto fim; } csv=NULL;
    printf("Experimentos concluidos. CSVs gerados; verificacoes OK. Controle: %llu\n",(unsigned long long)observavel);
    ok=1;
fim:
    if(prod) fclose(prod);
    if(ace) fclose(ace);
    if(csv) fclose(csv);
    if(!ok) puts("Experimentos interrompidos: houve erro de leitura, escrita ou validacao. Nao use CSVs parciais.");
    return ok;
}
#endif
