#ifndef COMPRESSAO_RLE_H
#define COMPRESSAO_RLE_H
/* RLE: FF, quantidade (1..255), byte. Demais bytes sao literais.
   Corridas de 4+ bytes sao compactadas; FF sempre usa escape.
   Cabecalho RLP1 + tamanho original uint64 LE + checksum FNV-1a uint64 LE.
   O checksum detecta alteracoes acidentais; nao e criptografia. */
static uint64_t checksumByte(uint64_t h, unsigned char c) {
    return (h^c)*1099511628211ULL;
}
static int escrever64(FILE *f,uint64_t v) {
    for(int i=0;i<8;i++) if(fputc((int)((v>>(8*i))&255),f)==EOF) return 0;
    return 1;
}
static int ler64(FILE *f,uint64_t *v) {
    *v=0;
    for(int i=0;i<8;i++) { int c=fgetc(f); if(c==EOF) return 0; *v|=(uint64_t)c<<(8*i); }
    return 1;
}
static int compactarRLE(const char *origem,const char *destino) {
    char tmp[256];
    if(strcmp(origem,destino)==0 || snprintf(tmp,sizeof(tmp),"%s.tmp",destino)>=(int)sizeof(tmp)) return 0;
    FILE *in=fopen(origem,"rb"),*out;
    if(!in) return 0;
    out=fopen(tmp,"wb+");
    if(!out) { fclose(in); return 0; }
    int ok=fwrite("RLP1",1,4,out)==4 && escrever64(out,0) && escrever64(out,0);
    uint64_t total=0,hash=14695981039346656037ULL;
    int c=fgetc(in);
    while(ok && c!=EOF) {
        int n=1, seguinte;
        while((seguinte=fgetc(in))==c && n<255) n++;
        /* Se n chegou a 255, seguinte ja e o primeiro byte da proxima corrida. */
        for(int j=0;j<n;j++) { hash=checksumByte(hash,(unsigned char)c); total++; }
        if(c==255 || n>=4) ok=fputc(255,out)!=EOF && fputc(n,out)!=EOF && fputc(c,out)!=EOF;
        else for(int j=0;j<n && ok;j++) ok=fputc(c,out)!=EOF;
        c=seguinte;
    }
    if(ferror(in)) ok=0;
    if(ok) ok=fseek(out,4,SEEK_SET)==0 && escrever64(out,total) && escrever64(out,hash);
    if(fclose(in)!=0) ok=0;
    if(fclose(out)!=0) ok=0;
    if(!ok) { remove(tmp); return 0; }
    return substituirArquivo(tmp,destino);
}
static int descompactarRLE(const char *origem,const char *destino) {
    char tmp[256],magic[4]; uint64_t esperado,hashEsperado,total=0,hash=14695981039346656037ULL;
    if(strcmp(origem,destino)==0 || snprintf(tmp,sizeof(tmp),"%s.tmp",destino)>=(int)sizeof(tmp)) return 0;
    FILE *in=fopen(origem,"rb"),*out;
    if(!in) return 0;
    if(fread(magic,1,4,in)!=4 || memcmp(magic,"RLP1",4) ||
       !ler64(in,&esperado) || !ler64(in,&hashEsperado) || esperado>LONG_MAX) { fclose(in); return 0; }
    out=fopen(tmp,"wb"); if(!out) { fclose(in); return 0; }
    int c,ok=1;
    while(ok && (c=fgetc(in))!=EOF) {
        int n=1;
        if(c==255) { n=fgetc(in); c=fgetc(in); if(n<=0 || c==EOF) { ok=0; break; } }
        if((uint64_t)n>esperado-total) { ok=0; break; }
        for(int j=0;j<n && ok;j++) { hash=checksumByte(hash,(unsigned char)c); ok=fputc(c,out)!=EOF; total++; }
    }
    if(ferror(in) || total!=esperado || hash!=hashEsperado) ok=0;
    if(fclose(in)!=0) ok=0;
    if(fclose(out)!=0) ok=0;
    if(!ok) { remove(tmp); return 0; }
    return substituirArquivo(tmp,destino);
}
static int arquivosIguais(const char *a,const char *b) {
    FILE *fa=fopen(a,"rb"),*fb=fopen(b,"rb");
    unsigned char ba[8192],bb[8192]; size_t na,nb; int ok=1;
    if(!fa || !fb) { if(fa) fclose(fa); if(fb) fclose(fb); return 0; }
    do { na=fread(ba,1,sizeof(ba),fa); nb=fread(bb,1,sizeof(bb),fb);
         if(na!=nb || memcmp(ba,bb,na)) { ok=0; break; }
    } while(na);
    if(ferror(fa)||ferror(fb)) ok=0;
    fclose(fa); fclose(fb); return ok;
}
static long tamanhoArquivo(const char *nome) {
    FILE *f=fopen(nome,"rb"); if(!f) return -1;
    long n=-1; if(fseek(f,0,SEEK_END)==0) n=ftell(f); fclose(f); return n;
}
static int copiarArquivo(const char *origem,const char *destino) {
    FILE *in=fopen(origem,"rb"),*out; unsigned char b[65536]; size_t n; int ok=1;
    if(!in) return 0;
    out=fopen(destino,"wb"); if(!out) { fclose(in); return 0; }
    while((n=fread(b,1,sizeof(b),in))) if(fwrite(b,1,n,out)!=n) { ok=0; break; }
    if(ferror(in)) ok=0;
    fclose(in); if(fclose(out)!=0) ok=0; return ok;
}
#endif
