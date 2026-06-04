#ifndef PRODCONSFUNCTION_H
#define PRODCONSFUNCTION_H

#include "mialib.h"
#include "grafofunction.h"

//buffer condiviso tra i threa per poter fare le operazioni
typedef struct {
    grafo_t* grafo;
    operazione_t** buffer;
    int last;//indice inserimento
    int front;//indice elemento da rimuovere
    int buffer_size;
    pthread_mutex_t buffer_lock;
    sem_t free_slots;
    sem_t data_item;
}buffer_condiviso;

//inizializza il buffer conviso dai thread
buffer_condiviso* buffer_condiviso_init(grafo_t* grafo,int buffersize);

//distrugge buffer condiviso
void buffer_condiviso_destroy(buffer_condiviso* buffer);

//inizializza l'operazione che deve essere inserita nel buffer
operazione_t* operazione_init(char operazione,int u,int v, int w);

//funzione che esegue il thread
void* thread_routine(void* tmp);

//funzione che esegue il main
void producer_routine(grafo_t* grafo, char* nomefile,int numero_thread,int numero_mutex_hash);

//operazione per inserire nel buffer
void push(buffer_condiviso* buffer,operazione_t* element);

//operazione per rimuovere dal buffer
operazione_t* pop(buffer_condiviso* buffer);


#endif