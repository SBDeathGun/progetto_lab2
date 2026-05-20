#include <stdbool.h>
#include "mialib.h"


typedef struct arco {
    int u, v;
    int weight;
    bool msf;
    struct arco *next;
} arco;

typedef struct elemento {
    int id;   // indice del nodo       
    int w;    // peso 
    bool msf; // true se questo arco appartiene alla MSF
    struct elemento *next;
} elemento;

typedef struct grafo_t{
    arco **gHash;       // tabella hash (array di liste di archi)
    elemento **vicini;  // array di liste di adiacenza
    pthread_mutex_t* mutex_hash_map;
    int hashsize;
    int numero_mutex_hashmap;
    int *cCon;          // array delle componenti connesse
    int numCoCo;        // numero di componente connesse
    long costoMSF;      // costo della MSF
    int numeroarchi; 
} grafo_t;

//inizializza la struct grafo_t prendendo i nodi e gli archi da un file
grafo_t* grafo_init(char* nomefile,int hashsize,int numero_mutex_hashmap);

//libera la memoria dalla struct grafo_t
void grafo_destroy(grafo_t* grafo);

//inizializza la struct arco
arco* arco_init(int u,int v,int weight);

//libera la memoria dalla struct arco
void arco_destroy(arco* arco);

//inizializza la struct elemento
elemento* elemento_init (int id,int w);

//libera la memoria dalla struct elemento
void elemento_destroy(elemento* elemento);

//calcola la minimun spanning forest del grafo
void mfs(grafo_t* grafo);

/*cancella l'arco e ricalcola la msf 
ritorna 0 se e' stato cancellato un arco o -1 se l'arco non esiste*/
int cancella_arco(grafo_t* grafo,int u, int v);

/*stampa delle statistiche del grafo come 
il numero di posizioni della tabella non vuota, e la lunghezza media e massima delle liste
e poi numero di archi, numero di componenti connesse, costoMSF*/
void stampastatistiche(grafo_t* grafo);