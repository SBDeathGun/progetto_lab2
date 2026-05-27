#! /usr/bin/env python3
import sys
import os
import heapq

class Nodo:
    def __init__(self, id):
        self.id = id
        self.adiacenti = {} # Usiamo un dizionario {dest: peso} per gestire rimozioni facili

    def aggiungi_vicino(self, v_id, peso):
        self.adiacenti[v_id] = peso

    def rimuovi_vicino(self, v_id):
        if v_id in self.adiacenti:
            del self.adiacenti[v_id]

class Grafo:
    def __init__(self):
        self.nodi = {}
        self.costo_msf = 0
        self.num_coco = 0

    def crea_nodo(self, id):
        if id not in self.nodi:
            self.nodi[id] = Nodo(id)
        return self.nodi[id]

    def ottieni_nodo(self, id):
        return self.crea_nodo(id)

    def aggiungi_arco(self, u, v, w):
        self.ottieni_nodo(u).aggiungi_vicino(v, w)
        self.ottieni_nodo(v).aggiungi_vicino(u, w)

    def rimuovi_arco(self, u, v):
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
        id_nodi = sorted(self.nodi.keys())
        
        for id_partenza in id_nodi:
            if id_partenza not in visitati:
                self.num_coco += 1
                frontiera = []
                
                def espandi(u_id):
                    visitati.add(u_id)
                    nodo = self.nodi[u_id]
                    for v_id, peso in nodo.adiacenti.items():
                        if v_id not in visitati:
                            heapq.heappush(frontiera, (peso, v_id))

                espandi(id_partenza)
                while frontiera:
                    w, v_id = heapq.heappop(frontiera)
                    if v_id not in visitati:
                        self.costo_msf += w
                        espandi(v_id)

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
                p = linea.split()
                if not p: continue
                if p[0] == 'a':
                    grafo.aggiungi_arco(int(p[1]), int(p[2]), int(p[3]))
                elif p[0] == 'p':
                    n_nodi = int(p[2]+1)
                    for i in range(n_nodi + 1):
                        grafo.crea_nodo(i)

    # 2. Lettura Operazioni (Fondamentale gestire + e -)
    if os.path.exists(file_a):
        with open(file_a, 'r') as f:
            for linea in f:
                p = linea.split()
                if not p: continue
                if p[0] == '+':
                    grafo.aggiungi_arco(int(p[1]), int(p[2]), int(p[3]))
                elif p[0] == '-':
                    grafo.rimuovi_arco(int(p[1]), int(p[2]))

    # 3. Calcolo
    grafo.calcola_msf()

    # 4. Output (Numero Archi REALI, Num Componenti, Costo MSF)
    print(f"{grafo.conta_archi()} {grafo.num_coco} {grafo.costo_msf}")

if __name__ == "__main__":
    main(sys.argv)