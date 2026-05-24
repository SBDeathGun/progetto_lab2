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



grafo_t* grafo_init(int hash_size, int numero_mutex_hashmap){
    grafo_t* grafo = xmalloc(sizeof(grafo_t),LINEA);
    grafo->hash_size= hash_size;
    grafo->gHash = hash_init(hash_size);
    grafo->numero_mutex_hashmap=numero_mutex_hashmap;
    grafo->mutex_hash_map=mutex_init(numero_mutex_hashmap);
    grafo->costoMSF=0;
    return grafo;
}

void grafo_destroy(grafo_t* grafo){
    hashmap_destroy(grafo->gHash,grafo->hash_size);
    vicini_destroy(grafo->vicini,grafo->numero_nodi);
    mutex_destroy(grafo->mutex_hash_map,grafo->numero_mutex_hashmap);
    free(grafo->cCon);
    free(grafo);
}

arco_t* arco_init(int u, int v, int weight,bool msf){
    arco_t* arco = xmalloc(sizeof(arco_t),LINEA);
    arco->u=u;
    arco->v=v;
    arco->weight=weight;
    arco->msf = msf;
    return arco;
}


elemento* elemento_init (int id, int w,bool msf){
    elemento* nodo = xmalloc(sizeof(elemento),LINEA);
    nodo->id=id;
    nodo->w=w;
    nodo->msf=msf;
    nodo->next=NULL;
    return nodo;
}



void msf(grafo_t* grafo,char* nomefile){
    /*leggo nodi e archi, inserisco archi sortati tramite min-heap per kruskal
    inserimento e marcatura archi della msf tenendo conto se due nodi non fanno parte della stessa componente connessa
    popolazione archi non msf*/
    FILE* file =xfopen(nomefile,"r",LINEA);
    char* line=NULL;
    size_t sizeline=0;
    int size_heap = 10;
    operazione_t** min_heap = xmalloc(sizeof(operazione_t*)*size_heap,LINEA);
    dsnode** dsset;
    operazione_t* op;
    char operazione;
    while(getline(&line,&sizeline,file)>=0 && sscanf(line," %c",&operazione)>0){
        switch (operazione){
            case 'c':
            break;
            case 'p':
                sscanf(line," %*c %*s %d %d",&grafo->numero_nodi,&grafo->numero_archi);
                grafo->numero_nodi+=1;
                grafo->vicini=vicini_init(grafo->numero_nodi);
                grafo->cCon = xmalloc(sizeof(int)*grafo->numero_nodi,LINEA);
                grafo->numCoCo = grafo->numero_nodi;
                dsset = xmalloc(sizeof(dsnode*)*grafo->numero_nodi,LINEA);
                for (int i=0; i<grafo->numero_nodi;i++){
                    dsset[i] = makeset(i);
                }
                break;
            default:
            if (operazione == 'a'){
                    op = xmalloc(sizeof(operazione_t),LINEA);
                    sscanf(line," %*c %d %d %d",&op->u,&op->v,&op->w);
                    min_heap_push(&min_heap,&size_heap,op);//inserisco archi nell min-heap
                }
                break;
            }

            
        }


    while((op = min_heap_pop(&min_heap,&size_heap))!=NULL){
        if(findset(dsset[op->u])!=findset(dsset[op->v])){
            mergesets(dsset[op->u],dsset[op->v]);
            hash_put(grafo->gHash,grafo->hash_size,op->u,op->v,op->w,true);
            vicini_put(grafo->vicini,op->u,op->v,op->w,true);
            grafo->costoMSF += op->w;
        }else{
            hash_put(grafo->gHash,grafo->hash_size,op->u,op->v,op->w,false);
            vicini_put(grafo->vicini,op->u,op->v,op->w,false);
        }
        free(op);
    }
    int size_componenti_uniche=10;
    int length_componenti_uniche=0;
    dsnode** componenti_uniche = xmalloc(sizeof(dsnode*)*size_componenti_uniche,LINEA);
    int* ids = xmalloc(sizeof(int)*size_componenti_uniche,LINEA);
    
    for(int i=0;i<grafo->numero_nodi;i++){
         
        bool trovato=false;
        dsnode* current = findset(dsset[i]);
        for(int j=0; j<length_componenti_uniche;j++){
            if(componenti_uniche[j]==current){
                trovato=true;
                if(ids[j]>dsset[i]->id){
                    ids[j]=dsset[i]->id;
                }
            }
        }
        if(!trovato){
            if(length_componenti_uniche==size_componenti_uniche){
                size_componenti_uniche*=2;
                componenti_uniche = xrealloc(componenti_uniche, sizeof(dsnode*)*size_componenti_uniche, LINEA);
                ids = xrealloc(ids, sizeof(int)*size_componenti_uniche, LINEA);
            }
            componenti_uniche[length_componenti_uniche] = current;
            ids[length_componenti_uniche] = dsset[i]->id;
            length_componenti_uniche++;
        }
    }
    for(int i = 0;i<grafo->numero_nodi;i++){
        dsnode* current =findset(dsset[i]);
        for(int j=0;j<length_componenti_uniche;j++){
            if(current == componenti_uniche[j]){
                grafo->cCon[i]=ids[j];
            }
        }
    }
    grafo->numCoCo = length_componenti_uniche;

    free(ids);
    free(componenti_uniche);
    free(min_heap);
    set_destroy(dsset,grafo->numero_nodi);
    free(line);
    fclose(file);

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

void stampa_statistiche(grafo_t* grafo){

}

//~funzioni vicini

elemento** vicini_init(int numero_nodi){
    elemento** vicini = xmalloc(sizeof(elemento*)*numero_nodi,LINEA);
    for(int i=0; i<numero_nodi;i++){
        vicini[i]=NULL;
    }
    return vicini;
}

void vicini_put(elemento** vicini, int u, int v, int w, bool msf){
    vicini_put_aux(vicini, u, v, w, msf);
    vicini_put_aux(vicini, v, u, w, msf);
}

void vicini_put_aux(elemento** vicini, int u, int v, int w, bool msf){
    elemento* nodo = elemento_init(v,w, msf);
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
        vicini[i]=NULL;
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

void hash_put(arco_t** gHash,int hash_size, int u,int v, int w, bool msf){
    arco_t* arco = arco_init(u,v,w,msf);
    int key = hash_fun(arco->u,arco->v,hash_size);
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
            arco_t* prox = current->next; 
            free(current);
            current = prox;
        }
        gHash[i]=NULL;
    }
}

//~funzioni min_heap

void min_heap_push(operazione_t*** heap,int* size, operazione_t* op){

}

operazione_t* min_heap_pop(operazione_t*** heap,int* size){

}


//~funzioni disjoint-sets

dsnode* makeset(int u){
        dsnode* node = xmalloc(sizeof(dsnode),LINEA);
        node->parent = node;
        node->rank = 0;
        node->id = u;
        return node;
}

dsnode* findset(dsnode* u){
    if(u->parent != u){
        u->parent=findset(u->parent);
        return u->parent;
    }else{
        return u;
    }
}

void mergesets(dsnode* u, dsnode* v){
    dsnode* uset = findset(u);
    dsnode* vset = findset(v);
    if(uset==vset){//sono nello stesso set
        return;
    }


    if(uset->rank<vset->rank) {//se il rank del primo e' minore del secondo swappo
        dsnode* tmp = uset; 
        uset=vset; 
        vset=tmp;
    }
    
    vset->parent=uset;
    if(uset->rank==vset->rank)//se il rank e' uguale allora il primo set deve aumentare di 1 perche' aumenta l'altezza
        uset->rank+=1;
}

void set_destroy(dsnode** dsset,int size){
    for (int i=0; i<size;i++){
        free(dsset[i]);
    }
    free(dsset);
}