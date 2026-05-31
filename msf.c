#include "mialib.h"
#include "grafofunction.h"
#include "prodconsfunction.h"

//funzione per fare il parsing delle opzioni su argv
void parse_argument(int argc,char** argv,int* numero_thread,int* hashsize,int* numero_mutex_hash){
    char opt;
    while ((opt = getopt(argc, argv, "t:H:M:")) != -1) {
        switch (opt)
        {
        case 't':
            *numero_thread=atoi(optarg);
            if(*numero_thread<1){
                fprintf(stderr,"il numero dei thread deve essere strettamente maggiore di 0");
                exit(1);
            }
            break;
        case 'H':
            *hashsize=atoi(optarg);
            if(*hashsize<1){
                fprintf(stderr,"il numero della hashmap deve essere strettamente maggiore di 0");
                exit(1);
            }
            break;
        case 'M':
            *numero_mutex_hash=atoi(optarg);
            if(*numero_mutex_hash<1){
                fprintf(stderr,"il numero dei mutex deve essere strettamente maggiore di 0");
                exit(1);
            }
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
    
    parse_argument(argc,argv,&numero_thread,&hashsize,&numero_mutex_hash);// parsing opzioni argv
    
    if (argc - optind < 2) {
        fprintf(stderr,"il programma funziona nel seguente modo %s file_grafo file_operazio \n\n ed eventuali opzioni quali: \n -t numero thread consumatori \n -H grandezza hashmap \n -M grandezza mutex",argv[0]);
        exit(1);
    }

    grafo_t* grafo = grafo_init(hashsize,numero_mutex_hash);//inizializzazione della struct grafo
    
    msf(grafo,argv[optind]);//popolamento grafo più calcolo msf
    
    printf("%d %d %ld\n",grafo->numero_archi, grafo->numCoCo,grafo->costoMSF);//print di fine msf
    
    producer_routine(grafo,argv[optind+1],numero_thread,buffer_size);//operazioni sugli archi

    stampa_statistiche(grafo);//stampa statistiche grafo e hashmap

    grafo_destroy(grafo);//liberazione memoria

    return 0;
}
