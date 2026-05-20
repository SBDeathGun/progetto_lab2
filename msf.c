#include "mialib.h"
#include "grafofunction.h"
#include "prodconsfunction.h"



int main(int argc, char** argv){
    int numero_thread,hashsize,numero_mutex_hash;

    parse_argument(argc,argv,&numero_thread,&hashsize,&numero_mutex_hash);

    grafo_t* grafo = grafo_init(argv[1],hashsize,numero_mutex_hash);
    
    msf(grafo);
    
    printf("%d\n %d \n %d ",grafo->numeroarchi, grafo->numCoCo,grafo->costoMSF);
    
    consumer_routine(grafo,argv[2],numero_thread,numero_mutex_hash);

    stampastatistiche(grafo);

    grafo_destroy(grafo);

    return 0;
}