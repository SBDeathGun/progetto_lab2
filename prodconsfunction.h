#include <stdbool.h>
#include <pthread.h>
#include "grafofunction.h"

typedef struct ternaoperazione
{
    int operazione;
    int u;
    int v;
}ternaoperazione;



typedef struct {
    grafo_t* grafo;
    int buffersize;
    ternaoperazione** buffer;
    int last;
    int front;
    pthread_mutex_t buffer_lock;
    sem_t free_slots;
    sem_t data_item;
}buffer_condiviso;

buffer_condiviso* buffer_condiviso_init(grafo_t* grafo,int numero_mutex_hash);

bool buffer_condiviso_destroy(buffer_condiviso* buffer);

ternaoperazione* ternaoperazione_init(char operazione,int u,int v);

void* thread_routine(void* tmp);

void consumer_routine(grafo_t* grafo, char* nomefile,int numero_thread,int numero_mutex_hash);

void push(buffer_condiviso* buffer,ternaoperazione* element);
