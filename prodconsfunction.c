#include "prodconsfunction.h"
#include "mialib.h"

buffer_condiviso* buffer_condiviso_init(grafo_t* grafo,int numero_mutex_hash){
    
}

bool buffer_condiviso_destroy(buffer_condiviso* buffer){

}

ternaoperazione* ternaoperazione_init(char operazione,int u,int v){
    ternaoperazione* terna = xmalloc(sizeof(ternaoperazione),LINEA);
    switch (operazione)
    {
    case '.':
        terna->operazione=-1;
        break;
    case '+':
        terna->operazione=0;
        break;
    case '-':
        terna->operazione=1;
        break;
    default:
        xtermina("errore nel file delle operazioni",LINEA);
        break;
    }
    terna->u = u;
    terna->v = v;
    return terna;
}

void push(buffer_condiviso* buffer,ternaoperazione* element){

}

ternaoperazione* pop(buffer_condiviso* buffer){

}

void* thread_routine(void* tmp){
    buffer_condiviso* buffer = (buffer_condiviso*)(tmp);
    ternaoperazione* terna;
    char* output = xmalloc(sizeof(char)*50,LINEA);
    while(true){
        terna=pop(buffer);
        switch (terna->operazione)
        {
        case -1:
            pthread_exit(0);
        case 0:
            printf("0");
            break;
        case 1:
            if(cancella_arco(buffer->grafo,terna->u,terna->v)==-1){
                sprintf(output,"- %d %d 0",terna->u,terna->v);
            }else{
                sprintf(output, "- %d %d %d %d %ld",terna->u,terna->v,
                                          buffer->grafo->numeroarchi,buffer->grafo->numCoCo,buffer->grafo->costoMSF);
            }
            printf(output);
        default:
            break;
        }
        free(terna);
    }
    free(output);
    pthread_exit(0);
}


void consumer_routine(grafo_t* grafo, char* nomefile,int numero_thread,int numero_mutex_hash){
    pthread_t* threads = (pthread_t*)xmalloc(numero_thread*sizeof(pthread_t),LINEA);
    buffer_condiviso* buffer = buffer_condiviso_init(grafo,numero_mutex_hash);
    
    for(int i=0;i<numero_thread;i++){
        xpthread_create(&threads[i],NULL,&thread_routine,buffer,LINEA);
    }

    FILE* fileoperazioni = xfopen(nomefile,"r",LINEA);
    char operazione;
    int u, v;
    while(fscanf(fileoperazioni,"%c %d %d",&operazione,&u,&v)){
        ternaoperazione* elemento = ternaoperazione_init(operazione,u,v);
        push(buffer,elemento);
    }


    for (int i = 0;i<numero_thread;i++){
        push(buffer,ternaoperazione_init('.',-1,-1));
    }


    for (int i = 0;i<numero_thread;i++){
        xpthread_join(threads[i],NULL,LINEA);
    }

    buffer_condiviso_destroy(buffer);
    free(threads);
    xfclose(fileoperazioni,LINEA);
}