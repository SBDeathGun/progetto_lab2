#include "mialib.h"
#include "grafofunction.h"
#include "prodconsfunction.h"

void parse_argument(int argc,char** argv,int* numero_thread,int* hashsize,int* numero_mutex_hash){
    char opt;
    while ((opt = getopt(argc, argv, "t:H:M:")) != -1) {
        switch (opt)
        {
        case 't':
            *numero_thread=atoi(optarg);
            break;
        case 'H':
            *hashsize=atoi(optarg);
            break;
        case 'M':
            *numero_mutex_hash=atoi(optarg);
            break;
        default:
            break;
        }
    }
}



int main(int argc, char** argv){
    int numero_thread=3;
    int hashsize=100000;
    int numero_mutex_hash=1000;
    int buffer_size = 10;
    
    parse_argument(argc,argv,&numero_thread,&hashsize,&numero_mutex_hash);
    
    if (argc - optind < 2) {
        fprintf(stderr,"il programma funziona nel seguente modo %s file_grafo file_operazio \n\n ed eventuali opzioni quali: \n -t numero thread consumatori \n -H grandezza hashmap \n -M grandezza mutex",argv[0]);
        exit(1);
    }

    grafo_t* grafo = grafo_init(argv[optind],hashsize,numero_mutex_hash);
    
    msf(grafo);
    
    printf("%d %d %ld\n",grafo->numero_archi, grafo->numCoCo,grafo->costoMSF);
    
    producer_routine(grafo,argv[optind+1],numero_thread,buffer_size);

    printf("Operazioni terminate\n");

    stampa_statistiche(grafo);

    grafo_destroy(grafo);

    return 0;
}

//dsadasd