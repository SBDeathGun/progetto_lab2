#include <math.h>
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
    int hash_size;
    int numero_mutex_hashmap;
    int *cCon;          // array delle componenti connesse
    int numCoCo;        // numero di componente connesse
    long costoMSF;      // costo della MSF
    int numero_archi; 
    int numero_nodi;
} grafo_t;

//inizializza la struct grafo_t prendendo i nodi e gli archi da un file
grafo_t* grafo_init(char* nomefile,int hashsize,int numero_mutex_hashmap);

//libera la memoria dalla struct grafo_t
void grafo_destroy(grafo_t* grafo);

//inizializza la struct arco (non serve la destroy perche' sono solo interi)
arco_t* arco_init(int u,int v,int weight);

//inizializza la struct elemento (non serve la destroy perche' sono solo interi)
elemento* elemento_init (int id,int w);

//calcola la minimun spanning forest del grafo tramite kruskal
void msf(grafo_t* grafo);

/*cancella l'arco aggiornando componenti connesse hasmap e vicini e ricalcola la msf 
ritorna 0 se e' stato cancellato un arco o -1 se l'arco non esiste*/
int cancella_arco(grafo_t* grafo,int u, int v);

/*stampa delle statistiche del grafo come 
il numero di posizioni della tabella non vuota, e la lunghezza media e massima delle liste
e poi numero di archi, numero di componenti connesse, costoMSF*/
void stampa_statistiche(grafo_t* grafo);

int* bfs(grafo_t* grafo,int src);

//~funzioni mutex

pthread_mutex_t* mutex_init(int numero_mutex);

void mutex_destroy(pthread_mutex_t* mutexarr,int size);

//~funzioni vicini

//inserisce elemento tra i vicini di un nodo in entrambe le liste
void vicini_put(elemento** vicini, int u, int v, int w);

//rimuove elemento dai vicini di un nodo in entrambe le liste
bool vicini_remove(elemento** vicini, int u, int v);

void vicini_destroy(elemento** vicini,int size);

//~funzioni hashmap

//esegue l'hash per assegnare la posizione sull'hashmap
int hash_fun(int u, int v,int hashsize);

//inserisce arco nell'hashmap risolvendo le collisioni tramite LL inserimento sempre in testa
void hash_put(arco_t** gHash, int hash_size, int u, int v,int w);

//rimuove arco nell'hashmap
bool hash_remove(arco_t** gHash, int hash_size, int u, int v);

elemento* hash_find(arco_t** gHash, int hash_size, int u, int v){

}

void hashmap_destroy(arco_t ** gHash,int hash_size);

//~funzioni componenti connesse

//controlla l'arco inserito e aggiorna le componenti connesse unendo set oppure separando set
//(non serve la destroy perche' e' un array di interi)
void componenti_connessi_put(int* cCon,int* numero_di_cCon, int u,int v);
