# Dettagli implementativi: cancella_arco

## Logica dell'implementazione di LU e LV

La logica della funzione si basa sulla [proprietà del taglio (cut-set)](https://it.wikipedia.org/wiki/Taglio_(teoria_dei_grafi)). Quando viene rimosso un arco $(u, v)$ che fa parte della MSF, l'albero di copertura originale viene diviso in due partizioni separate. L'obiettivo è capire se esiste un arco alternativo che possa ricongiungere queste due partizioni mantenendo il costo minimo.

Per identificare i nodi coinvolti nel taglio, vengono lanciate due `BFS` modificate nel seguente modo: la visita attraversa solo gli archi che hanno il flag `msf` a `true`. Questo serve a isolare i due sottogruppi di nodi che, fino a un istante prima, erano connessi tra loro proprio dall'arco rimosso.

La BFS sfrutta una coda implementata come array circolare di dimensione pari al numero di nodi (poiché ogni nodo viene visitato al più una volta, la coda non può mai superare quella dimensione). Per garantire operazioni O(1), la struttura mantiene due indici, front e last, rispettivamente per il dequeue e l'enqueue.

Una volta ottenuti gli insiemi di nodi $L_u$ e $L_v$, si procede all'analisi del cut-set (l'insieme degli archi che collegano le due partizioni):

- **Ricerca dell'arco minimo**: il programma scansiona la lista di adiacenza `vicini` dei nodi in $L_u$ (o $L_v$, scegliendo la partizione più piccola per ottimizzare) per trovare il candidato con il peso minore che abbia un estremo in $L_u$ e l'altro in $L_v$. La appartenenza all'altra partizione viene verificata tramite una bitmap booleana costruita durante la BFS.
- **Aggiornamento della struttura**: se esiste un arco candidato, viene promosso nella MSF (`arco->msf = true` sia nella hashmap che nelle liste di adiacenza). In questo modo le due partizioni vengono riunite senza dover modificare l'array delle componenti connesse. Se invece il cut-set è vuoto, le due partizioni sono definitivamente isolate: viene aggiornato l'array `cCon` assegnando a ciascun nodo l'indice minimo della propria partizione, e viene incrementato il contatore globale `numCoCo`.

## Mutex e sincronizzazione di cancella_arco

L'idea principale è la fine-grained locking.

Elementi di sincronizzazione utilizzati:

- **Hashmap lock**: array di mutex, ognuno dei quali protegge un sottoinsieme di celle della hashmap (la cella `i` è protetta da `mutex_hash_map[i % nmutex]`).
- **Array di busy flag**: array di booleani grande quanto il numero di nodi, che indica se una componente connessa è attualmente in uso da un thread. L'identificatore della componente è l'indice del nodo minimo al suo interno, quindi `componenti_connesse_busy[cCon[u]]` protegge la componente a cui appartiene il nodo `u`. L'array è a sua volta protetto da `componenti_buffer_lock`.
- **Array di condition variable**: array grande quanto il numero di nodi, usato per attendere che una componente diventi libera.
- **`msf_lock`**: mutex dedicato alla modifica del costo della MSF e alla promozione di un arco nella MSF.

### Sequenza temporale di cancella_arco

1. Si calcola la chiave hash dell'arco e si acquisisce il relativo mutex. Si verifica che l'arco esista nella hashmap. Si rilascia subito il mutex (per evitare wait-while-holding).
2. Si acquisisce `componenti_buffer_lock` e si attende sulla condition variable della componente finché `componenti_connesse_busy[cCon[u]]` non è `false`. Una volta libera, si setta il flag a `true` e si rilascia `componenti_buffer_lock`.
3. Si riacquisisce il mutex della hashmap per un secondo controllo (un altro thread potrebbe aver cancellato l'arco nel frattempo o potrebbe essere stato promosso ad arco della msf). Se l'arco non esiste più, si rilascia il mutex, si rimette il flag a `false` e si fa broadcast sulla condition variable, poi si ritorna `NULL`.
4. Si rimuove l'arco da hashmap e da `vicini`, si decrementa `numero_archi`, si rilascia il mutex della hashmap.
5. Se l'arco **non apparteneva alla MSF**, si legge lo stato corrente di `numero_archi`, `numCoCo` e `costoMSF`, si rimette il flag a `false` e si fa broadcast.
6. Se l'arco **apparteneva alla MSF**, si acquisisce `msf_lock`, si sottrae il peso dal costo e si rilascia. Si lanciano le due BFS su `u` e `v` (che leggono `vicini`; la sicurezza è garantita dal fatto che la componente è busy e nessun altro thread può modificarne gli archi). Si cerca l'arco di costo minimo nel cut-set. Se trovato, si acquisisce il mutex della sua cella hash, si promuove nella MSF aggiornando hashmap e `vicini`, si rilascia il mutex. Se non trovato, si acquisisce `componenti_buffer_lock` e si aggiornano `cCon` e `numCoCo`. Infine si rimette il flag a `false` e si fa broadcast.

### Esempi di parallelismo effettivo

Il sistema permette il lavoro in parallelo nei seguenti casi:

- **Archi in componenti diverse**: due thread possono cancellare archi appartenenti a componenti connesse differenti contemporaneamente, poiché i rispettivi busy flag sono indipendenti.
- **Archi in zone diverse della hashmap**: grazie all'array di mutex, thread che operano su archi con hash molto diversi non competono per lo stesso lock.
- **Lettura e scrittura su parti distinte**: mentre un thread sta calcolando le BFS su una componente bloccata, altri thread possono rimuovere archi in componenti diverse del grafo senza alcuna attesa.