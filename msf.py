#! /usr/bin/env python3
import sys
import os
import heapq

class Nodo:
    """Rappresenta un nodo del grafo seguendo lo stile delle tue classi MioFile/Stringa."""
    def __init__(self, id):
        self.id = id
        self.adiacenti = [] # Lista di tuple (peso, id_destinazione)

    def aggiungi_vicino(self, v_id, peso):
        self.adiacenti.append((peso, v_id))

class Grafo:
    def __init__(self):
        self.nodi = {} # Dizionario id_nodo -> oggetto Nodo
        self.numero_archi = 0
        self.costo_msf = 0
        self.num_coco = 0

    def crea_nodo(self, id):
        """Crea un nuovo oggetto Nodo e lo aggiunge al dizionario."""
        nuovo = Nodo(id)
        self.nodi[id] = nuovo
        return nuovo

    def ottieni_nodo(self, id):
        """Restituisce il nodo se esiste, altrimenti lo crea (helper per aggiungi_arco)."""
        if id not in self.nodi:
            return self.crea_nodo(id)
        return self.nodi[id]

    def aggiungi_arco(self, u, v, w):
        """Aggiunge un arco non diretto tra u e v con peso w."""
        nodo_u = self.ottieni_nodo(u)
        nodo_v = self.ottieni_nodo(v)
        
        nodo_u.aggiungi_vicino(v, w)
        nodo_v.aggiungi_vicino(u, w)
        self.numero_archi += 1

    def calcola_msf(self):
        """Algoritmo di Prim per trovare la Foresta di Copertura Minima."""
        visitati = set()
        self.costo_msf = 0
        self.num_coco = 0
        
        # Ordiniamo gli ID per un'esecuzione deterministica
        id_nodi = sorted(self.nodi.keys())
        
        for id_partenza in id_nodi:
            if id_partenza not in visitati:
                self.num_coco += 1
                frontiera = [] # Min-heap di tuple (peso, id_dest)
                
                # Funzione di supporto per espandere la frontiera
                def espandi(u_id):
                    visitati.add(u_id)
                    cur_nodo = self.nodi[u_id]
                    for peso, v_id in cur_nodo.adiacenti:
                        if v_id not in visitati:
                            heapq.heappush(frontiera, (peso, v_id))

                espandi(id_partenza)

                while frontiera:
                    w, v_id = heapq.heappop(frontiera)
                    if v_id not in visitati:
                        self.costo_msf += w
                        espandi(v_id)

def main(argv):
    # Controllo argomenti in stile linee.py
    if len(argv) < 3:
        print("Errore: msf.py file_grafo file_archi", file=sys.stderr)
        sys.exit(1)

    file_g = argv[1]
    file_a = argv[2]
    
    # Verifica esistenza file in stile reverse.py
    if not os.path.exists(file_g) or not os.path.exists(file_a):
        print("Errore: uno dei file specificati non esiste", file=sys.stderr)
        sys.exit(1)

    grafo = Grafo()

    # 1. Lettura del grafo base
    with open(file_g, 'r') as f:
        for linea in f:
            p = linea.split()
            if not p: continue
            if p[0] == 'a':
                # Formato: a u v w
                grafo.aggiungi_arco(int(p[1]), int(p[2]), int(p[3]))
            elif p[0] == 'p':
                # Se la riga p definisce nodi isolati, creiamoli
                try:
                    num_nodi = int(p[2])
                    for i in range(num_nodi + 1):
                        if i not in grafo.nodi:
                            grafo.crea_nodo(i)
                except (IndexError, ValueError):
                    pass

    # 2. Lettura operazioni aggiuntive (chi fa progetto ridotto deve supportare +)
    with open(file_a, 'r') as f:
        for linea in f:
            p = linea.split()
            if not p: continue
            if p[0] == '+':
                # Formato: + u v w
                grafo.aggiungi_arco(int(p[1]), int(p[2]), int(p[3]))

    # 3. Calcolo MSF (Prim su tutte le componenti)
    grafo.calcola_msf()

    # 4. Output finale richiesto su stdout
    # numero_archi numero_componenti costo_totale
    print(f"{grafo.numero_archi} {grafo.num_coco} {grafo.costo_msf}")

if __name__ == "__main__":
    main(sys.argv)