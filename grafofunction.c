#include "grafofunction.h"



/*typedef struct grafo_t{
    arco_t **gHash;       // tabella hash (array di liste di archi)
    elemento **vicini;  // array di liste di adiacenza
    pthread_mutex_t* mutex_hash_map;
    pthread_mutex_t componenti_buffer_lock;
    bool componenti_connesse_busy;
    pthread_cond_t* componenti_connesse_cv;
    int hash_size;
    int* hash_map_list_size;
    int numero_mutex_hashmap;
    int *cCon;          // array delle componenti connesse
    int numCoCo;        // numero di componente connesse
    long costoMSF;      // costo della MSF
    int numero_archi; 
    int numero_nodi;
} grafo_t;*/



grafo_t* grafo_init(int hash_size, int numero_mutex_hashmap){
    grafo_t* grafo = xmalloc(sizeof(grafo_t),LINEA);
    grafo->hash_size= hash_size;
    grafo->gHash = hash_init(hash_size);
    grafo->numero_mutex_hashmap=numero_mutex_hashmap;
    grafo->mutex_hash_map=mutex_init(numero_mutex_hashmap);
    grafo->costoMSF=0;
    grafo->cCon=NULL;
    grafo->vicini=NULL;
    grafo->numero_nodi=0;
    xpthread_mutex_init(&grafo->componenti_buffer_lock,NULL,LINEA);
    xpthread_mutex_init(&grafo->msf_lock,NULL,LINEA);

    return grafo;
}

void grafo_destroy(grafo_t* grafo){
    hashmap_destroy(grafo->gHash,grafo->hash_size);
    vicini_destroy(grafo->vicini,grafo->numero_nodi);
    mutex_destroy(grafo->mutex_hash_map,grafo->numero_mutex_hashmap);
    pthread_mutex_destroy(&grafo->msf_lock);
    pthread_mutex_destroy(&grafo->componenti_buffer_lock);
    cv_destroy(grafo);
    free(grafo->cCon);
    free(grafo->componenti_connesse_busy);
    free(grafo);
}

arco_t* arco_init(int u, int v, int weight,bool msf){
    arco_t* arco = xmalloc(sizeof(arco_t),LINEA);
    arco->u=u;
    arco->v=v;
    arco->weight=weight;
    arco->msf = msf;
    arco->next=NULL;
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
    int length_heap=0;
    operazione_t** min_heap = xmalloc(sizeof(operazione_t*)*size_heap,LINEA);
    dsnode** dsset=NULL;
    operazione_t* op;
    char operazione;
    while(getline(&line,&sizeline,file)>=0){
        if(sscanf(line," %c",&operazione)>0){
            switch (operazione){
                case 'c':
                break;
                case 'p': // caso nodi
                sscanf(line," %*c %*s %d %d",&grafo->numero_nodi,&grafo->numero_archi);
                grafo->numero_nodi+=1;
                grafo->vicini=vicini_init(grafo->numero_nodi);
                grafo->cCon = xmalloc(sizeof(int)*grafo->numero_nodi,LINEA);
                grafo->numCoCo = grafo->numero_nodi;
                dsset = xmalloc(sizeof(dsnode*)*grafo->numero_nodi,LINEA);
                grafo->componenti_connesse_cv = xmalloc(sizeof(pthread_cond_t)*grafo->numero_nodi,LINEA);
                grafo->componenti_connesse_busy = xmalloc(sizeof(bool)*grafo->numero_nodi,LINEA);
                for (int i=0; i<grafo->numero_nodi;i++){
                    grafo->componenti_connesse_busy[i]=false;
                    xpthread_cond_init(&grafo->componenti_connesse_cv[i],NULL,LINEA);
                        dsset[i] = makeset(i);
                    }
                    break;
                    default:
                if (operazione == 'a'){ // caso archi
                    op = xmalloc(sizeof(operazione_t),LINEA);
                        sscanf(line," %*c %d %d %d",&op->u,&op->v,&op->w);
                        min_heap_push(&min_heap,&size_heap,&length_heap,op); // inserisco archi nell min-heap
                    }
                    break;
                }
    
                
            }
        }

    // popolazione archi, calcolo msf, gestione componenti connesse
    while((op = min_heap_pop(min_heap,&size_heap,&length_heap))!=NULL){
        dsnode* uset = findset(dsset[op->u]); 
        dsnode* vset = findset(dsset[op->v]);

        if(uset!=vset){
            mergesets(dsset[op->u],dsset[op->v]);
            hash_put(grafo->gHash, grafo->hash_size,op->u,op->v,op->w,true);
            vicini_put(grafo->vicini,op->u,op->v,op->w,true);
            grafo->costoMSF += op->w;
            grafo->numCoCo--;
        }else{
            hash_put(grafo->gHash, grafo->hash_size,op->u,op->v,op->w,false);
            vicini_put(grafo->vicini,op->u,op->v,op->w,false);
        }
        free(op);
    }
    //popolazione array componenti connesse 
    for (int i=0;i<grafo->numero_nodi;i++){
        grafo->cCon[i]=findset(dsset[i])->min_id;
    }

    free(min_heap);
    set_destroy(dsset,grafo->numero_nodi);
    free(line);
    xfclose(file,LINEA);

}

stato_msf* cancella_arco(grafo_t* grafo,int u, int v){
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
    if(u<0 || u>=grafo->numero_nodi  || v<0 || v>=grafo->numero_nodi){
        return NULL;
    }
    int key = hash_fun(u,v,grafo->hash_size);
    // controllo se l'arco esiste
    xpthread_mutex_lock(&grafo->mutex_hash_map[key%grafo->numero_mutex_hashmap],LINEA);
    arco_t* arco = hash_find(grafo->gHash, grafo->hash_size, u, v);
    if(arco==NULL){
        xpthread_mutex_unlock(&grafo->mutex_hash_map[key%grafo->numero_mutex_hashmap],LINEA);
        return NULL;
    }
    //rilascio la lock per evitare wait while holding
    xpthread_mutex_unlock(&grafo->mutex_hash_map[key%grafo->numero_mutex_hashmap],LINEA); 
    
    //acquisisco l'array di flag delle componenti connesse e setto la componente connessa dell'arco a true
    xpthread_mutex_lock(&grafo->componenti_buffer_lock,LINEA);
    while(grafo->componenti_connesse_busy[grafo->cCon[u]]){
        //se la componente e' busy mi metto in wait sulla cv della componente
        xpthread_cond_wait(&grafo->componenti_connesse_cv[grafo->cCon[u]],&grafo->componenti_buffer_lock,LINEA);
    }
    int comp =grafo->cCon[u]; 
    grafo->componenti_connesse_busy[comp] = true;
    xpthread_mutex_unlock(&grafo->componenti_buffer_lock,LINEA);
    
    //acquisisco la lock sulla hashmap e controllo che qualcun'altro abbia cancellato l'arco
    // e cancello l'arco
    xpthread_mutex_lock(&grafo->mutex_hash_map[key%grafo->numero_mutex_hashmap],LINEA);
    if(hash_find(grafo->gHash, grafo->hash_size, u, v)==NULL){
        xpthread_mutex_unlock(&grafo->mutex_hash_map[key%grafo->numero_mutex_hashmap],LINEA);
        xpthread_mutex_lock(&grafo->componenti_buffer_lock,LINEA);
        grafo->componenti_connesse_busy[comp] = false;
        xpthread_mutex_unlock(&grafo->componenti_buffer_lock,LINEA);
        xpthread_cond_broadcast(&grafo->componenti_connesse_cv[comp],LINEA);
        return NULL;
    }
    stato_msf* res = xmalloc(sizeof(stato_msf),LINEA);//inizializzo varibile di ritorno
    int peso = arco->weight;
    bool era_msf =arco->msf;
    hash_remove(grafo->gHash, grafo->hash_size, u, v);
    vicini_remove(grafo->vicini,u,v);
    grafo->numero_archi--;
    res->numero_archi=grafo->numero_archi;
    xpthread_mutex_unlock(&grafo->mutex_hash_map[key%grafo->numero_mutex_hashmap],LINEA);

    //se era un arco appartenente alla msf faccio operazioni per vedere se c'e' un altro candidato alla msf
    if(era_msf){
        xpthread_mutex_lock(&grafo->msf_lock,LINEA);
        grafo->costoMSF-=peso;
        xpthread_mutex_unlock(&grafo->msf_lock,LINEA);

        //faccio una bfs che ritorna la lista degli elementi della componente connessa al nodo (considerando solo archi msf)
        //e in piu' ritorna la bitmap dei nodi visitati
        int LU_length;
        int LV_length;
        bool* visitatiLU;
        bool* visitatiLV;
        int* LU = bfs(grafo,u, &LU_length,&visitatiLU);
        int* LV = bfs(grafo,v, &LV_length,&visitatiLV);

        int* small_comp;
        int small_len;
        bool *bitmap; 

        //itero sulla componente con meno nodi sperando di fare meno operazioni
        if (LU_length <= LV_length) {
            small_comp = LU;
            small_len = LU_length;
            bitmap = visitatiLV;
        } else {
            small_comp = LV;
            small_len = LV_length;
            bitmap = visitatiLU;
        }
        //dati del possibile arco rimpiazzo
        int min_weight = INT_MAX;
        int u_rimpiazzo = -1; 
        int v_rimpiazzo = -1;

        for (int i = 0; i < small_len; i++) {
            int ucurr = small_comp[i];
            
            // Scorro la lista di adiacenza 
            elemento* curr = grafo->vicini[ucurr];
            while (curr != NULL) {
                //se l'id del nodo e' true nella bitmap vuol dire che e' nell'altra componente connessa
                if (bitmap[curr->id]) {
                    if (curr->w < min_weight) {
                        min_weight = curr->w;
                        u_rimpiazzo = ucurr;
                        v_rimpiazzo = curr->id;
                    }
                }
                curr = curr->next;
            }
        }
        //se u_rimpiazzo !=-1 allora ho trovato il rimpiazzo e quindi lo modifico altrimenti spezzo le componenti connesse
        if (u_rimpiazzo != -1) {
            int Lkey = hash_fun(u_rimpiazzo, v_rimpiazzo, grafo->hash_size);
            xpthread_mutex_lock(&grafo->mutex_hash_map[Lkey % grafo->numero_mutex_hashmap], LINEA);
            
            arco_t* arco_finale = hash_find(grafo->gHash, grafo->hash_size, u_rimpiazzo, v_rimpiazzo);
            if (arco_finale != NULL && !arco_finale->msf) {
                xpthread_mutex_lock(&grafo->msf_lock, LINEA);
                arco_finale->msf = true;
                grafo->costoMSF += arco_finale->weight;
                xpthread_mutex_unlock(&grafo->msf_lock, LINEA);
                vicini_set_msf(grafo->vicini, u_rimpiazzo, v_rimpiazzo, true);
            }
            
            xpthread_mutex_unlock(&grafo->mutex_hash_map[Lkey % grafo->numero_mutex_hashmap], LINEA);
        }else{
            int umin=INT_MAX;
            int vmin=INT_MAX;
            //calcolo l'indice delle nuove componenti connesse
            for(int i=0;i<LV_length;i++){
                if(LV[i]<vmin){
                    vmin=LV[i];
                }
            }            
            for(int i=0;i<LU_length;i++){
                if(LU[i]<umin){
                    umin=LU[i];
                }
            }
            xpthread_mutex_lock(&grafo->componenti_buffer_lock,LINEA);
            for(int i=0;i<LU_length;i++){
                grafo->cCon[LU[i]]=umin;
            }
            for(int i=0;i<LV_length;i++){
                grafo->cCon[LV[i]]=vmin;
            }
            grafo->numCoCo++;
            xpthread_mutex_unlock(&grafo->componenti_buffer_lock,LINEA);

        }
        
        
        free(LU);
        free(LV);
        free(visitatiLU);
        free(visitatiLV);
    }
    //aggiorno il valore di ritorno, risetto il flag a false chiamo la broadcast e ritorno
    xpthread_mutex_lock(&grafo->componenti_buffer_lock,LINEA);
    res->numCoCo=grafo->numCoCo;
    xpthread_mutex_unlock(&grafo->componenti_buffer_lock,LINEA);

    xpthread_mutex_lock(&grafo->msf_lock, LINEA);
    res->costoMSF=grafo->costoMSF;
    xpthread_mutex_unlock(&grafo->msf_lock, LINEA);
    
    xpthread_mutex_lock(&grafo->componenti_buffer_lock,LINEA);
    grafo->componenti_connesse_busy[comp] = false;
    xpthread_mutex_unlock(&grafo->componenti_buffer_lock,LINEA);
    
    xpthread_cond_broadcast(&grafo->componenti_connesse_cv[comp],LINEA);
    
    return res;
}

int* bfs(grafo_t* grafo,int src,int* ret_length,bool** bitmap){
    int size=10;
    int length=0;
    int* res = xmalloc(sizeof(int)*size,LINEA);
    bool* visitati = xmalloc(grafo->numero_nodi*sizeof(bool), LINEA);
    int* queue = xmalloc(grafo->numero_nodi*sizeof(int), LINEA);
    int front=0,last=1;
    int nelementi=1;
    for(int i=0;i<grafo->numero_nodi;i++){
        visitati[i]=false;
    }
    queue[front]=src;
    visitati[src]=true;
    while(nelementi!=0){
        int current = queue[front];
        front = (front+1)%grafo->numero_nodi;
        nelementi--;
        if(length>=size){
            size*=2;
            res = xrealloc(res,sizeof(int)*size,LINEA);
        }
        res[length]=current;
        length++;
        elemento* vicini = grafo->vicini[current];
        while(vicini!=NULL){
            if(!(visitati[vicini->id]) && vicini->msf){
                visitati[vicini->id]=true;
                queue[last]=vicini->id;
                last=(last+1)%grafo->numero_nodi;
                nelementi++;
            }
            vicini = vicini->next;
        }
    }
    free(queue);
    *ret_length = length;
    *bitmap = visitati;
    return res;
}

void stampa_statistiche(grafo_t* grafo){
    int posizioni_popolate=0;
    double totale_length=0;
    int valore_max=0;
    int numero_archi=0;
    long costoMSF=0;
    int numcCon=0;
    for(int i=0;i<grafo->hash_size;i++){
        if(grafo->gHash[i]!=NULL){
            posizioni_popolate++;
            int cnt = 0;
            arco_t* current = grafo->gHash[i]; 
            while(current!=NULL){
                cnt++;
                totale_length++;
                numero_archi++;
                if(current->msf){
                    costoMSF+=current->weight;
                }
                current = current->next;
            }
            if(cnt>valore_max)
                valore_max=cnt;
        }
    }
    bool* visti = xmalloc(sizeof(bool)*grafo->numero_nodi,LINEA);
    for(int i = 0; i<grafo->numero_nodi;i++){
        visti[i]=false;
    }
    for(int i=0;i<grafo->numero_nodi; i++){
        if(!visti[grafo->cCon[i]]){
            numcCon++;
            visti[grafo->cCon[i]]=true;
        }
    }
    double media = (posizioni_popolate > 0) ? totale_length / posizioni_popolate : 0.0;
    free(visti);
    printf("Operazioni terminate\n");
    printf("Numero posizioni non vuote: %d\n", posizioni_popolate);
    printf("Lunghezza media liste: %f\n", media);
    printf("Lunghezza massima liste: %d\n", valore_max);
    printf("%d %d %ld\n", numero_archi, numcCon, costoMSF);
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
    if(current==NULL){ // se non esiste la lista
        vicini[u] = nodo;
        return;
    }
    else{
        while(true){
            if(current->id == v){
                free(nodo);
                break; // esiste gia nella lista vicini
            }
            if(current->id>v){ // devo inserire il nodo prima di current
                if(prec==NULL){ // se current e' la head
                    vicini[u]=nodo;
                    nodo->next=current;
                }else{ // se current e' in mezzo
                    prec->next=nodo;
                    nodo->next=current;
                }
                break;
            }
            if(current->next==NULL){ // se arrivo alla fine della lista
                current->next=nodo;
                break;
            }
            // aggiorno i puntatori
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
    while(current->id!=v){ // esco dal ciclo se trovo il target
        if(current->next==NULL){ // esco dalla funzione se non trovo il target
            return false;
        }
        prec=current;
        current=prec->next;
    }
    if(prec==NULL){ // rimuovo la testa
        vicini[u]=current->next;
    }else{ // target non e' in testa
        prec->next=current->next;
        }
    
    free(current);
    return true;
}

void vicini_set_msf(elemento** vicini, int u, int v, bool msf){
    vicini_set_msf_aux(vicini, u, v, msf);
    vicini_set_msf_aux(vicini, v, u, msf);
}

void vicini_set_msf_aux(elemento** vicini, int u, int v, bool msf){
    elemento* current = vicini[u];
    while(current != NULL){
        if(current->id == v){
            current->msf = msf;
            return;
        }
        current = current->next;
    }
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
    free(vicini);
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
    free(mutexarr);
}
void cv_destroy(grafo_t* grafo){
    for (int i=0;i<grafo->numero_nodi;i++){
        xpthread_cond_destroy(&grafo->componenti_connesse_cv[i],LINEA);
    }
    free(grafo->componenti_connesse_cv);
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
    unsigned long uu =(unsigned long)(u);
    unsigned long uv =(unsigned long)(v);
    unsigned long key = ((uu + uv) * 31) + ((uu * uv) * 17);
    return key%hashsize;
}

void hash_put(arco_t** gHash, int hash_size, int u,int v, int w, bool msf){
    if(hash_find(gHash,hash_size,u,v)==NULL){
        arco_t* arco = arco_init(u,v,w,msf);
        int key = hash_fun(arco->u,arco->v,hash_size);
        if(gHash[key]==NULL){
            gHash[key]=arco;
        }else{
            arco->next=gHash[key];
            gHash[key]=arco;
        }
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
    if(prec==NULL){ // rimuovo la testa
        gHash[key]=current->next;
    }else{ // target non e' in testa
        prec->next=current->next;
    }
    free(current);
    return true;
}

arco_t* hash_find(arco_t** gHash, int hash_size, int u, int v){
    int key = hash_fun(u,v,hash_size);
    arco_t* current= gHash[key];
    if(current!=NULL){
        while(!((current->u == u && current->v == v) || (current->u == v && current->v == u))){
        if(current->next==NULL){ // esco dalla funzione se non trovo il target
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
    free(gHash);
}

//~funzioni min_heap

int parent(int index){
    return (index-1)/2;
}
int left(int index){
    return (2*index)+1;
}
int right(int index){
    return (2*index)+2;
}

void swap(operazione_t** heap, int a, int b){
    operazione_t* tmp = heap[a];
    heap[a]= heap[b];
    heap[b]=tmp;
}

void min_heap_push(operazione_t*** heap,int* size, int* length, operazione_t* op){
    if(*length==*size){
        *size = *size*2;
        *heap = xrealloc(*heap,sizeof(operazione_t*)*(*size),LINEA);
    }
    (*heap)[*length]=op;
    swim(*heap,*length);
    (*length)++;
}

void swim(operazione_t** heap,int index_nodo){
    if(index_nodo!=0 && heap[index_nodo]->w<=heap[parent(index_nodo)]->w){
        swap(heap,index_nodo,parent(index_nodo));
        swim(heap,parent(index_nodo));
    }
    
}

operazione_t* min_heap_pop(operazione_t** heap,int* size, int* length){
    if(*length==0){
        return NULL;
    }
    operazione_t* res = heap[0];
    if(*length!=1){
        heap[0] = heap[*length-1];
        heap[*length-1]=NULL;
        sink(heap,*length-1,0);
    }
    (*length)--;
    return res;
}

void sink(operazione_t** heap,int length, int index_nodo){
    int minimo = index_nodo;
    int nodo_left = left(index_nodo);
    int nodo_right = right(index_nodo);
    if(nodo_left<length && heap[nodo_left]->w<heap[minimo]->w){
        minimo=nodo_left;
    }
    if(nodo_right<length && heap[nodo_right]->w<heap[minimo]->w){
        minimo=nodo_right;
    }
    if (minimo!=index_nodo){
        swap(heap,index_nodo,minimo);
        sink(heap,length,minimo);
    }


}



//~funzioni disjoint-sets

dsnode* makeset(int u){
        dsnode* node = xmalloc(sizeof(dsnode),LINEA);
        node->parent = node;
        node->rank = 0;
        node->id = u;
        node->min_id = u;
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
    if(uset==vset){ // sono nello stesso set
        return;
    }


    if(uset->rank<vset->rank) { // se il rank del primo e' minore del secondo swappo
        dsnode* tmp = uset; 
        uset=vset; 
        vset=tmp;
    }
    
    vset->parent=uset;
    if(uset->min_id>vset->min_id)
        uset->min_id=vset->min_id;
    
    if(uset->rank==vset->rank) // se il rank e' uguale allora il primo set deve aumentare di 1 perche' aumenta l'altezza
        uset->rank+=1;
}

void set_destroy(dsnode** dsset,int size){
    for (int i=0; i<size;i++){
        free(dsset[i]);
    }
    free(dsset);
}

