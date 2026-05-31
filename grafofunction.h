#ifndef GRAFOFUNCTION_H
#define GRAFOFUNCTION_H

#include "mialib.h"


typedef struct arco {
    int u, v;
    int weight;
    bool msf;
    struct arco *next;
} arco_t;

typedef struct elemento {
    int id;   // indice del nodo       
    int w;    // peso 
    bool msf; // true se questo arco appartiene alla MSF
    struct elemento *next;
} elemento;

typedef struct grafo_t{
    arco_t **gHash;       // tabella hash (array di liste di archi)
    elemento **vicini;  // array di liste di adiacenza
    pthread_mutex_t* mutex_hash_map;
    pthread_mutex_t componenti_buffer_lock;
    bool* componenti_connesse_busy;
    pthread_cond_t* componenti_connesse_cv;
    int hash_size;
    int* hash_map_list_size;
    int numero_mutex_hashmap;
    pthread_mutex_t msf_lock;
    int *cCon;          // array delle componenti connesse
    int numCoCo;        // numero di componente connesse
    long costoMSF;      // costo della MSF
    int numero_archi; 
    int numero_nodi;
} grafo_t;

//struct per implementare la Union-Find-Data-Struct
typedef struct dsnode{
    struct dsnode* parent;
    int rank;
    int id;
    int min_id;
}dsnode;

//struct per implementare la queue (semplice nodo LL)
typedef struct queue_node{
    int val;
    struct queue_node* next;
}queue_node_t;

//struct per stampare senza race condition l'operazione effettuata
typedef struct stato_msf{
    int numero_archi;
    int numCoCo;
    long costoMSF;
}stato_msf;


//inizializza la struct grafo_t prendendo i nodi e gli archi da un file
grafo_t* grafo_init(int hashsize,int numero_mutex_hashmap);

//libera la memoria dalla struct grafo_t
void grafo_destroy(grafo_t* grafo);

//inizializza la struct arco (non serve la destroy perche' sono solo interi)
arco_t* arco_init(int u,int v,int weight,bool msf);

//inizializza la struct elemento (non serve la destroy perche' sono solo interi)
elemento* elemento_init (int id,int w, bool msf);

//poplazione grafo + calcolo della minimun spanning forest tramite kruskal
void msf(grafo_t* grafo,char* nomefile);

/*cancella l'arco aggiornando componenti connesse hasmap e vicini e ricalcola la msf 
ritorna 0 se e' stato cancellato un arco o -1 se l'arco non esiste*/
stato_msf* cancella_arco(grafo_t* grafo,int u, int v);

/*stampa delle statistiche del grafo come 
il numero di posizioni della tabella non vuota, e la lunghezza media e massima delle liste
e poi numero di archi, numero di componenti connesse, costoMSF*/
void stampa_statistiche(grafo_t* grafo);

//bfs modificata che ritorna tutti i nodi visitati partendo da src attraversando solo nodi appartenenti alla msf
//e ritorna anche una bitmap di chi e' stato visitato del tipo <indice,bool>
int* bfs(grafo_t* grafo,int src,int* length,bool** bitmap);

//~funzioni mutex

pthread_mutex_t* mutex_init(int numero_mutex);

void mutex_destroy(pthread_mutex_t* mutexarr,int size);

void cv_destroy(grafo_t* grafo);

//~funzioni vicini

elemento** vicini_init(int numero_nodi);

//inserisce elemento tra i vicini di un nodo in entrambe le liste
void vicini_put(elemento** vicini, int u, int v, int w, bool msf);

//funzione ausiliaria usata da vicini_put per inserire il nuovo elemento
void vicini_put_aux(elemento** vicini, int u, int v, int w, bool msf);

//rimuove elemento dai vicini di un nodo in entrambe le liste
bool vicini_remove(elemento** vicini, int u, int v);

//funzione ausiliaria usata da vicini_remove per rimuovere un elemento
bool vicini_remove_aux(elemento** vicini, int u, int v);

//funzione che dato un arco setta il flag della msf nella lista di adiacenza
void vicini_set_msf(elemento** vicini, int u, int v, bool msf);

void vicini_set_msf_aux(elemento** vicini, int u, int v, bool msf);

void vicini_destroy(elemento** vicini,int size);

//~funzioni hashmap

//esegue l'hash per assegnare la posizione sull'hashmap
int hash_fun(int u, int v,int hashsize);

arco_t** hash_init(int hash_size,int** hash_map_list_size);

//inserisce arco nell'hashmap risolvendo le collisioni tramite LL inserimento sempre in testa
void hash_put(arco_t** gHash, int* hash_map_list_size, int hash_size, int u, int v,int w, bool msf);

//rimuove arco nell'hashmap
bool hash_remove(arco_t** gHash, int* hash_map_list_size, int hash_size, int u, int v);

//trova e restituisce arco nella hashmap
arco_t* hash_find(arco_t** gHash, int hash_size, int u, int v);

void hashmap_destroy(arco_t ** gHash,int hash_size);

//~funzioni min_heap

int parent(int index);
int left(int index);
int right(int index);
void swap(operazione_t** heap, int a, int b);

//operazione di inserimento del heap
void min_heap_push(operazione_t*** heap,int* size, int* length, operazione_t* op);

//operazione ausiliaria alla heap_push che fa risalire il nodo appena inserito per mantenere la proprieta' di heap
void swim(operazione_t** heap,int index_nodo);

//operazione che rimuove e ritorna radice del heap 
operazione_t* min_heap_pop(operazione_t** heap, int* size, int* length);

//operazione ausiliaria alla heap_pop che fa scendere il nodo foglia messo come radice dell'albero per mantenre la proprieta' di heap
void sink(operazione_t** heap,int length, int index_nodo);

//~funzioni disjoint-sets

//crea un set per il nodo
dsnode* makeset(int u);

//cerca a che set appartiene il nodo e in piu' comprime il path facendo in modo che il nodo punti direttamente alla root
dsnode* findset(dsnode* u);

//unisce i set facendo in modo che la root col minore rank punti alla root col maggiore rank
void mergesets(dsnode* u, dsnode* v);

void set_destroy(dsnode** dsset, int size);

//~funzioni queue

//inizializzazione nodo della queue
queue_node_t* queue_node_init(int val,queue_node_t* next);

#endif
