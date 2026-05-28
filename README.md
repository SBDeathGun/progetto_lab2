# Dettagli implementativi: cancella_arco

## logica dell'implementazione di LU e LV

La logica della funzione si basa sulla [proprietà del taglio (cut-set)](https://it.wikipedia.org/wiki/Taglio_(teoria_dei_grafi)). Quando viene rimosso un arco $(u, v)$ che fa parte della MSF, l'albero di copertura originale viene diviso in due partizioni separate. L'obiettivo è capire se esiste un arco alternativo che possa ricongiungere queste due partizioni mantenendo il costo minimo.
Per identificare i nodi coinvolti nel taglio, vengono lanciate due `BFS` modificate nel seguente modo: La visita attraversa solo gli archi che hanno il flag msf a true. Questo serve a isolare i due sottogruppi di nodi che, fino a un istante prima, erano connessi tra loro proprio dall'arco rimosso.
La `BFS` sfrutta una coda implementata come linked list. Per ottimizzare le performance e garantire operazioni $O(1)$, la struttura mantiene i puntatori sia alla testa (per il dequeue) che alla coda (per l' enqueue).
Una volta ottenuti gli insiemi di nodi $L_u$ e $L_v$, si procede all'analisi del cut-set (l'insieme degli archi che collegano le due partizioni):
- Ricerca dell'arco minimo: Il programma scansiona gli archi del grafo per trovare il candidato con il peso minore che abbia un estremo in $L_u$ e l'altro in $L_v$.
- Aggiornamento struttura:Se esiste un arco: Viene promosso nella MSF (`arco->msf = true`). In questo modo le due partizioni vengono riunite senza dover modificare l'array delle componenti connesse. Se il cut-set è vuoto: Le due partizioni sono definitivamente isolate. Viene quindi aggiornato l'array cCon per i nodi coinvolti e incrementato il contatore globale numCoCo.

## mutex e sincronizzazione di cancella arco

l'idea prinicipale qui è la fine-grain lock.
funzione degli elementi di sincronizzazione utilizzati:
- hashmap lock: array di mutex la quale ognuno protegge un range di celle della hashmap
- array di busy flag: array (grande quanti sono i nodi) che protegge le varie componenti connesse (a sua volta protetto da un ulteriore lock)
  - se la cella è false allora quella componente connessa è libera.
- array di condition variable: array (grande quanti sono i nodi) usato per mettersi in wait su una compontente busy
- Lock msf: lock per fare la modifica al costo del msf e per aggiornare anche per promuovere l'arco entrato nel msf
- Lock componenti connesse: lock per modificare l'array delle componenti connesse nel caso una cancella arco tagliasse il grafo in due componenti diverse

Per quanto riguarda la rimozione degli archi uso un array di mutex per la hashmap che blocca un certo numero di celle e in più uso un array di bool, protetto anch'esso da un mutex, che funge da lock per ogni componente connessa possibile.

La funzione cancella arco per prima cosa prende l’hash dell’arco e controlla se esiste, poi prova a mettere la componente connessa in stato di busy per poterci lavorare. Se ci riesce continua l'esecuzione, altrimenti rilascia subito la lock della hashmap per evitare il wait while holding e si mette in wait sulla condition variable della componente connessa. Una volta acquisita la componente rilascia la lock sul buffer e rimuove l’arco sia dalla hashmap che dalla lista dei vicini, controllando se faceva parte della msf.

Se non ne faceva parte, prendo il lock sul buffer, rimetto la componente connessa a false e faccio una broadcast a tutti quelli che stavano aspettando. Se invece l'arco faceva parte della msf, prendo la lock sul costo della msf per modificarlo e la rilascio subito. Successivamente lancio le bfs su U e V, che sono protette dal buffer delle componenti connesse, e controllo tramite la hashmap se esiste un arco che colleghi i nodi di LU e LV. Se ne esiste uno aggiorno la msf e rilascio la componente connessa come nel caso precedente, altrimenti aggiorno le componenti connesse usando un ulteriore lock e imposto a tutti i nodi di LU e LV l’indice minore delle rispettive nuove componenti.

## Esempi di Parallelismo Effettivo

Il sistema permette il lavoro in parallelo nei seguenti casi:

- Archi in componenti diverse: Due thread possono cancellare archi appartenenti a componenti connesse differenti contemporaneamente, poiché i rispettivi busy flag sono indipendenti.

- Archi in zone diverse della Hashmap: Grazie all'array di mutex sulla hashmap, thread che operano su archi con hash molto diversi non competono per lo stesso lock.

- Lettura e Scrittura: Mentre un thread sta calcolando le BFS su una componente bloccata, altri thread possono tranquillamente rimuovere o aggiungere archi in altre parti del grafo che non coinvolgono quei nodi.