#! /usr/bin/env python3
import sys
import os
import heapq

class Nodo:
    id:int
    adiacenti:dict[int,int]
    parent:int
    costo:int
    def __init__(self, id):
        self.id = id
        self.adiacenti = {} # Usiamo un dizionario {dest: peso} per gestire rimozioni facili
        self.parent = None
        self.costo=float('inf')

    def aggiungi_vicino(self, v_id, peso):
        self.adiacenti[v_id] = peso

    def rimuovi_vicino(self, v_id):
        if v_id in self.adiacenti:
            del self.adiacenti[v_id]

class Grafo:
    nodi:dict[int,Nodo]
    costo_msf:int
    num_coco:int
    def __init__(self):
        self.nodi = {}
        self.costo_msf = 0
        self.num_coco = 0

    def crea_nodo(self, id:int):
        if id not in self.nodi:
            self.nodi[id] = Nodo(id)
        return self.nodi[id]

    def ottieni_nodo(self, id:int):
        return self.nodi[id]

    def aggiungi_arco(self, u:int, v:int, w:int):
        self.ottieni_nodo(u).aggiungi_vicino(v, w)
        self.ottieni_nodo(v).aggiungi_vicino(u, w)

    def rimuovi_arco(self, u:int, v:int):
        if u in self.nodi: self.nodi[u].rimuovi_vicino(v)
        if v in self.nodi: self.nodi[v].rimuovi_vicino(u)

    def conta_archi(self):
        # Ogni arco è memorizzato due volte (u->v e v->u), quindi dividiamo per 2
        totale = 0
        for nodo in self.nodi.values():
            totale += len(nodo.adiacenti)
        return totale // 2

    def calcola_msf(self):
        visitati = set()
        self.costo_msf = 0
        self.num_coco = 0
        
        # Consideriamo solo i nodi che hanno almeno un arco o che sono stati definiti
        for id_partenza in self.nodi.keys():
            if id_partenza not in visitati:
                self.num_coco += 1
            
                # Per ogni nuova componente, il nodo di partenza ha costo 0
                self.nodi[id_partenza].costo = 0
                
                # La frontiera ora è gestita come Prim Eager
                # Usiamo un heap, ma estraiamo solo se il peso è quello aggiornato
                frontiera = [(0, id_partenza)]
                
                while frontiera:
                    # 1. Estrai il nodo con il costo minimo (il tuo "elemento")
                    d_u, u = heapq.heappop(frontiera)
                    
                    if u in visitati:
                        continue
                    
                    # 2. "Cattura" il nodo nella MSF
                    visitati.add(u)
                    self.costo_msf += d_u
                    
                    # 3. Rilassamento degli archi 
                    for v_id, peso in self.nodi[u].adiacenti.items():
                        if v_id not in visitati:
                            # Se troviamo un arco verso v_id più economico di quello attuale
                            if peso < self.nodi[v_id].costo:
                                self.nodi[v_id].costo = peso
                                self.nodi[v_id].parent = u
                                # Inseriamo il nuovo costo 
                                heapq.heappush(frontiera, (peso, v_id))
        
        return self.costo_msf

def main(argv):
    if len(argv) < 3:
        sys.exit(1)

    file_g = argv[1]
    file_a = argv[2]
    
    grafo = Grafo()

    # 1. Lettura Grafo
    if os.path.exists(file_g):
        with open(file_g, 'r') as f:
            for linea in f:
                token = linea.split()
                if not token: continue
                if token[0] == 'a':
                    grafo.aggiungi_arco(int(token[1]), int(token[2]), int(token[3]))
                elif token[0] == 'p':
                    n_nodi = int(token[2])
                    for i in range(n_nodi + 1):
                        grafo.crea_nodo(i)

    # 2. Lettura Operazioni (Fondamentale gestire + e -)
    if os.path.exists(file_a):
        with open(file_a, 'r') as f:
            for linea in f:
                token = linea.split()
                if not token: continue
                if token[0] == '+':
                    grafo.aggiungi_arco(int(token[1]), int(token[2]), int(token[3]))
                elif token[0] == '-':
                    grafo.rimuovi_arco(int(token[1]), int(token[2]))

    # 3. Calcolo
    grafo.calcola_msf()

    # 4. Output (Numero Archi REALI, Num Componenti, Costo MSF)
    print(f"{grafo.conta_archi()} {grafo.num_coco} {grafo.costo_msf}")

if __name__ == "__main__":
    main(sys.argv)