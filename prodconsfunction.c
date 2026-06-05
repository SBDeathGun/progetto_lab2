#include "prodconsfunction.h"

/*typedef struct {
    grafo_t* grafo;
    int buffersize;
    operazione_t** buffer;
    int last;
    int front;
    pthread_mutex_t buffer_lock;
    sem_t free_slots;
    sem_t data_item;
}buffer_condiviso;*/

buffer_condiviso* buffer_condiviso_init(grafo_t* grafo,int buffer_size){
    buffer_condiviso* buffer = xmalloc(sizeof(buffer_condiviso),LINEA);
    buffer->grafo=grafo;
    buffer->buffer = xmalloc(sizeof(operazione_t*)*buffer_size,LINEA);
    buffer->last=0;
    buffer->front=0;
    buffer->buffer_size = buffer_size;
    pthread_mutex_init(&buffer->buffer_lock,NULL);
    xsem_init(&buffer->free_slots,0,buffer->buffer_size,LINEA);
    xsem_init(&buffer->data_item,0,0,LINEA);
    return buffer;
}

void buffer_condiviso_destroy(buffer_condiviso* buffer){
    pthread_mutex_destroy(&buffer->buffer_lock);
    free(buffer->buffer);
    sem_destroy(&buffer->free_slots);
    sem_destroy(&buffer->data_item);
    free(buffer);

}

operazione_t* operazione_init(char operazione,int u,int v, int w){
    operazione_t* terna = xmalloc(sizeof(operazione_t),LINEA);
    switch (operazione)
    {
    case '.':
        terna->operazione=-1;
        break;
    case '+':
        terna->operazione=0;
        terna->w=w;
        break;
    case '-':
        terna->operazione=1;
        terna->w=-1;
        break;
    default:
        xtermina("errore nel file delle operazioni",LINEA);
        break;
    }
    terna->u = u;
    terna->v = v;
    return terna;
}

void push(buffer_condiviso* buffer,operazione_t* element){
    sem_wait(&buffer->free_slots);
    pthread_mutex_lock(&buffer->buffer_lock);
    buffer->buffer[buffer->last]=element;
    buffer->last=(buffer->last+1)%buffer->buffer_size;
    pthread_mutex_unlock(&buffer->buffer_lock);
    sem_post(&buffer->data_item);
}

operazione_t* pop(buffer_condiviso* buffer){
    sem_wait(&buffer->data_item);
    pthread_mutex_lock(&buffer->buffer_lock);
    operazione_t* item = buffer->buffer[buffer->front];
    buffer->front=(buffer->front+1)%buffer->buffer_size;
    pthread_mutex_unlock(&buffer->buffer_lock);
    sem_post(&buffer->free_slots);
    return item;
}

void* thread_routine(void* tmp){
    buffer_condiviso* buffer = (buffer_condiviso*)(tmp);
    operazione_t* operazione;
    while(true){
        operazione=pop(buffer);
        switch (operazione->operazione)
        {
        case -1://caso fine operazioni
            free(operazione);
            return NULL;
        case 0://caso aggiunta arco
            printf("+ %d %d %d 0\n",operazione->u,operazione->v, operazione->w);
            break;
        case 1://caso cancella arco
            stato_msf* stato =cancella_arco(buffer->grafo,operazione->u,operazione->v);
            if(stato==NULL){
                printf("- %d %d 0\n",operazione->u,operazione->v);
            }else{
                printf("- %d %d %d %d %ld\n",operazione->u,operazione->v,
                                          stato->numero_archi,stato->numCoCo,stato->costoMSF);
                free(stato);
            }
            break;
        }
        free(operazione);
    }
}

//ritorna false se la linea e' vuota o se e' un commento, 
//altrimenti torna true e passa l'operazione, u e v
bool parseoperazione(char* line, char* operazione, int* u, int* v, int* w){
    if(sscanf(line," %c",operazione)<=0){
        return false;
    }
    switch (*operazione)
    {
        case '+':
            if(sscanf(line," %c %d %d %d",operazione, u, v, w)<4) 
                return false;
            return true;
        case '-':
            if(sscanf(line," %c %d %d",operazione, u, v)<3)
                return false;
            return true;
        default:
            return false;
    }
}


void producer_routine(grafo_t* grafo, char* nomefile,int numero_thread,int buffer_size){
    pthread_t* threads = (pthread_t*)xmalloc(numero_thread*sizeof(pthread_t),LINEA);
    buffer_condiviso* buffer = buffer_condiviso_init(grafo,buffer_size);
    
    //creazione thread
    for(int i=0;i<numero_thread;i++){
        xpthread_create(&threads[i],NULL,&thread_routine,buffer,LINEA);
    }

    //lettura file e caricamento buffer
    FILE* fileoperazioni = xfopen(nomefile,"r",LINEA);
    char operazione;
    int u, v, w;
    size_t size = 0;
    char* line = NULL;
    while(getline(&line,&size,fileoperazioni)!=-1){
        if(!(parseoperazione(line, &operazione, &u, &v, &w))) continue;
        operazione_t* elemento = operazione_init(operazione,u,v,w);
        push(buffer,elemento);
    }

    //inserimento operazioni sentinelle per stoppare i thread
    for (int i = 0;i<numero_thread;i++){
        push(buffer,operazione_init('.',-1,-1,-1));
    }
    
    //join dei thread per far eliminare il TCB dalla memoria
    for (int i = 0;i<numero_thread;i++){
        xpthread_join(threads[i],NULL,LINEA);
    }
    
    buffer_condiviso_destroy(buffer);
    free(threads);
    free(line);
    xfclose(fileoperazioni,LINEA);
}