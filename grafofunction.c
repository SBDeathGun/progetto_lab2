#include "grafofunction.h"



/*typedef struct grafo_t{
    arco **gHash;       // tabella hash (array di liste di archi)
    elemento **vicini;  // array di liste di adiacenza
    pthread_mutex_t* mutex_hash_map;
    int hashsize;
    int numero_mutex_hashmap;
    int *cCon;          // array delle componenti connesse
    int numCoCo;        // numero di componente connesse
    long costoMSF;      // costo della MSF
    int numeroarchi; 
} grafo_t;*/



grafo_t* grafo_init(char* nomefile, int hash_size, int numero_mutex_hashmap){
    grafo_t* grafo = xmalloc(sizeof(grafo_t),LINEA);
    grafo->hash_size= hash_size;
    grafo->gHash = hash_init(hash_size);
    grafo->numero_mutex_hashmap=numero_mutex_hashmap;
    grafo->mutex_hash_map=mutex_init(numero_mutex_hashmap);
    grafo->costoMSF=0;
    
    
    FILE* file =xfopen(nomefile,"r",LINEA);
    char* line=NULL;
    size_t size=0;
    char op;
    int u,v,w;
    while(getline(&line,&size,file)>=0 && sscanf(line," %c",&op)>0){
        switch (op){
            case 'c':
                break;
            case 'p':
                sscanf(line," %*c %*s %d %d",&grafo->numero_nodi,&grafo->numero_archi);
                grafo->numero_nodi+=1;
                grafo->vicini=vicini_init(grafo->numero_nodi);
                grafo->cCon = xmalloc(sizeof(int)*grafo->numero_nodi,LINEA);
                grafo->numCoCo = grafo->numero_nodi;
                for (int i=0; i<grafo->numero_nodi;i++){
                    grafo->cCon[i]=i;
                }
                break;
            
            default:
                if (op == 'a'){
                    sscanf(line," %*c %d %d %d",&u,&v,&w);
                    vicini_put(grafo->vicini, u, v, w);
                    hash_put(grafo->gHash,grafo->hash_size, u, v, w);
                }
                break;
        }

    }
    free(line);
    fclose(file);
    return grafo;
}

void grafo_destroy(grafo_t* grafo){
    hashmap_destroy(grafo->gHash,grafo->hash_size);
    vicini_destroy(grafo->vicini,grafo->numero_nodi);
    mutex_destroy(grafo->mutex_hash_map,grafo->numero_mutex_hashmap);
    free(grafo->cCon);
    free(grafo);
}

arco_t* arco_init(int u, int v, int weight){
    arco_t* arco = xmalloc(sizeof(arco_t),LINEA);
    arco->u=u;
    arco->v=v;
    arco->weight=weight;
    return arco;
}


elemento* elemento_init (int id, int w){
    elemento* nodo = xmalloc(sizeof(elemento),LINEA);
    nodo->id=id;
    nodo->w=w;
    nodo->next=NULL;
    nodo->msf=false;
    return nodo;
}


void stampa_statistiche(grafo_t* grafo){

}

void msf(grafo_t* grafo){

}

int cancella_arco(grafo_t* grafo,int u, int v){
    /*Se l'arco (u,v,w) non è nella MSF si cancella dal grafo (aggiornando gHash e vicini) e non ci sono altre operazioni da fare.
    Se l'arco è nella MSF lo si cancella dal grafo ma come effetto di questo la componente C contente u e v potrebbe essere spezzata in due componenti diverse. Si proceda nel seguente modo:
    si esegue una visita della componente contenente u e si costruisce la lista Lu dei nodi dell'albero di copertura 
    raggiungibili da u (e senza passare da v dato che l'arco (u,v) è stato tolto)
    si costruisce una analoga lista Lv dei nodi della componente raggiungibili da v
    sempre utilizzando le liste di adiacenza vicini si cerca l'arco di costo minimo che collega un nodo in Lu con un nodo di Lv.
    Tale arco viene aggiunto alla MSF.
    Se non esistono archi che collegano Lu con Lv allora queste diventano due componenti connesse diverse ed è necessario 
    aggiornare l'array cCon.
*/
}

int* bfs(grafo_t* grafo,int src){
    
}


//~funzioni vicini

elemento** vicini_init(int numero_nodi){
    elemento** vicini = xmalloc(sizeof(elemento*)*numero_nodi,LINEA);
    for(int i=0; i<numero_nodi;i++){
        vicini[i]=NULL;
    }
    return vicini;
}

void vicini_put(elemento** vicini, int u, int v, int w){
    vicini_put_aux(vicini, u, v, w);
    vicini_put_aux(vicini, v, u, w);
}

void vicini_put_aux(elemento** vicini, int u, int v, int w){
    elemento* nodo = elemento_init(v,w);
    elemento* current = vicini[u];
    elemento* prec=NULL;
    if(current==NULL){//se non esiste la lista
        vicini[u] = nodo;
        return;
    }
    else{
        while(true){
            if(current->id == v){
                free(nodo);
                break; //esiste gia nella lista vicini
            }
            if(current->id>v){//devo inserire il nodo prima di current
                if(prec==NULL){//se current e' la head
                    vicini[u]=nodo;
                    nodo->next=current;
                }else{//se current e' in mezzo
                    prec->next=nodo;
                    nodo->next=current;
                }
                break;
            }
            if(current->next==NULL){//se arrivo alla fine della lista
                current->next=nodo;
                break;
            }
            //aggiorno i puntatori
            prec=current;
            current=prec->next;
        }
    }
}

bool vicini_remove(elemento** vicini, int u, int v){
    return vicini_remove_aux(vicini, u, v) && vicini_remove_aux(vicini, v, u); 
}

bool vicini_remove_aux(elemento** vicini, int u, int v){
    elemento* current= vicini[u];
    elemento* prec = NULL;
    if (current == NULL) {
        return false;
    }
    while(current->id!=v){//esco dal ciclo se trovo il target
        if(current->next==NULL){//esco dalla funzione se non trovo il target
            return false;
        }
        prec=current;
        current=prec->next;
    }
    if(prec==NULL){//rimuovo la testa
        if(current->next==NULL){//e non ci sono altri elemeti dopo il target
            vicini[u]=NULL;
        }else{//e ci sono elementi dopo il target
            vicini[u]=current->next;
        }
    }else{//target non e' in testa
        if(current->next==NULL){//e non ci sono elementi dopo
            prec->next=NULL;
        }else{// e ci sono elementi dopo
            prec->next=current->next;
        }
    }
    free(current);
    return true;
}

void vicini_destroy(elemento** vicini,int size){
    for(int i=0;i<size;i++){
        elemento* current = vicini[i];
        while(current != NULL){
            elemento* prox = current->next; 
            free(current);
            current = prox;
        }
        vicini[i]==NULL;
    }
}
//~funzioni mutex

pthread_mutex_t* mutex_init(int numero_mutex){
    pthread_mutex_t* mutexarr = xmalloc(sizeof(pthread_mutex_t)*numero_mutex,LINEA);
    for(int i=0; i<numero_mutex;i++){
        pthread_mutex_init(&mutexarr[i],NULL);
    }
    return mutexarr;
}

void mutex_destroy(pthread_mutex_t* mutexarr,int size){
    for(int i=0;i<size;i++){
        pthread_mutex_destroy(&mutexarr[i]);
    }
}

//~funzioni hashmap

arco_t** hash_init(int hash_size){
    arco_t** hashmap = xmalloc(sizeof(arco_t*)*hash_size,LINEA);
    for(int i=0; i<hash_size;i++){
        hashmap[i]=NULL;
    }
    return hashmap;
}


int hash_fun(int u, int v,int hashsize){
/*  Funzione hash commutativa: restituisce lo stesso indice sia per (u,v) che per (v,u).  
    Usa somma e prodotto per evitare collisioni tra archi con la stessa somma.
    Moltiplica per i numeri primi 31 e 17 per distribuire gli archi in modo uniforme.*/
    unsigned long key = ((unsigned long)(u + v) * 31) + ((unsigned long)(u * v) * 17);
    return key%hashsize;
}

void hash_put(arco_t** gHash,int hash_size, int u, int v,int w){
    int key = hash_fun(u,v,hash_size);
    arco_t* arco = arco_init(u,v,w); 
    if(gHash[key]==NULL){
        gHash[key]=arco;
    }else{
        arco->next=gHash[key];
        gHash[key]=arco;
    }
}

bool hash_remove(arco_t** gHash,int hash_size, int u, int v){
    int key = hash_fun(u,v,hash_size);
    arco_t* current= gHash[key];
    arco_t* prec = NULL;
    if (current == NULL) {
        return false;
    }
    while(!((current->u == u && current->v == v) || (current->u == v && current->v == u))){//esco dal ciclo se trovo il target
        if(current->next==NULL){//esco dalla funzione se non trovo il target
            return false;
        }
        prec=current;
        current=prec->next;
    }
    if(prec==NULL){//rimuovo la testa
        if(current->next==NULL){//e non ci sono altri elemeti dopo il target
            gHash[key]=NULL;
        }else{//e ci sono elementi dopo il target
            gHash[key]=current->next;
        }
    }else{//target non e' in testa
        if(current->next==NULL){//e non ci sono elementi dopo
            prec->next=NULL;
        }else{// e ci sono elementi dopo
            prec->next=current->next;
        }
    }
    free(current);
    return true;
}

arco_t* hash_find(arco_t** gHash, int hash_size, int u, int v){
    int key = hash_fun(u,v,hash_size);
    arco_t* current= gHash[key];
    if(current!=NULL){
        while(!((current->u == u && current->v == v) || (current->u == v && current->v == u))){
        if(current->next==NULL){//esco dalla funzione se non trovo il target
            return NULL;
        }
        current=current->next;
        }
    }
    return current;
}

void hashmap_destroy(arco_t ** gHash,int hash_size){
    for(int i=0;i<hash_size;i++){
        arco_t* current = gHash[i];
        while(current != NULL){
            elemento* prox = current->next; 
            free(current);
            current = prox;
        }
        gHash[i]==NULL;
    }
}


//~funzioni componenti connesse

void componenti_connesse_put(int* cCon,int* numero_di_cCon, int u,int v){

}