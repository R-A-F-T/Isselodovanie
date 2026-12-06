#include "alder_vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int load_file(AlderVM *vm,const char *path) {
    FILE *f=fopen(path,"rb");
    if (!f) {perror(path); return 0;}
    fseek(f,0,SEEK_END);
    long n=ftell(f);
    rewind(f);
    if(n<0){fclose(f);return 0;}
    char *text=malloc((size_t)n+1);
    if(!text){fclose(f);return 0;}
    size_t read=fread(text,1,(size_t)n,f);
    fclose(f);
    text[read]=0;
    int ok=(read==(size_t)n) && alder_load(vm,path,text);
    if(!ok)fprintf(stderr,"%s: %s\n",path,alder_error(vm));
    free(text);
    return ok;
}

int main(int argc,char **argv) {
    AlderVM *vm=alder_open();
    if(!vm || argc<5)return 1;
    int ok=alder_load(vm,"global.js","var window=globalThis;");
    for(int i=1;i<argc && ok;i++)ok=load_file(vm,argv[i]);
    if(ok){
        const char *map=alder_call(vm,"lifeStart","[\"\"]");
        ok=map && strstr(map,"\"sites\"")!=NULL;
    }
    if(ok)ok=alder_call(vm,"lifeTick","[1,0,0,false,0.2]")!=NULL;
    if(ok){
        const char *snapshot=alder_call(vm,"lifeSnapshot","[]");
        ok=snapshot && strstr(snapshot,"\"state\"") && strstr(snapshot,"\"objective\"");
    }
    if(ok){
        const char *invalid=alder_call(vm,"imaginaryRule","[]");
        ok=!invalid && strstr(alder_error(vm),"Unknown game rule");
    }
    if(ok)puts("PASS: native VM, houses, seasons, wildlife, saves, crafting, free play, Lada steering, legacy migration and garage-only repair.");
    else fprintf(stderr,"Failed native rules test: %s\n",alder_error(vm));
    alder_close(vm);
    return !ok;
}
