#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include "winsuport2.h"
#include "missatge.h"
#include "memoria.h"
#include "semafor.h"
#define MAX_OPONENTS 9

typedef struct {
    int f;
    int c;
    int d;
} tron;

typedef struct {
    int f;
    int c;
    char car;
} pos;

tron opo[MAX_OPONENTS];
pos *p_opo;
int n_opo = 0;
int df[] = {-1, 0, 1, 0};
int dc[] = {0, -1, 0, 1};
char buffer[50];
const char *fitxer1;
int id_sem_pantalla;
int id_sem_fitxer;
int id_mem_fi;
int *fi;
int n_fil, n_col;
int varia;
int retard;
void *p_win;
int id_win, id_bustia;
pthread_mutex_t mutex_ha_mort = PTHREAD_MUTEX_INITIALIZER;
int ha_mort = 0;


void esborrar_posicions(pos p_pos[], int n_pos) {
    for (int i = n_pos - 1; i >= 0; i--) {
        win_escricar(p_pos[i].f, p_pos[i].c, ' ', NO_INV);
        win_retard(10);
    }
}




void mou_oponent(int index) {
    //fprintf(stderr, "He arribat a la funcio");
    int fd = open(fitxer1, O_WRONLY | O_CREAT | O_APPEND, 0644);
    char cars;
    tron seg;
    int k, vk, nd, vd[3];
    int canvi = 0;
    int retorn = 0;
    //fprintf(stderr, "ID_WIN=%d, N_FIL=%d, N_COL=%d\n", id_win, n_fil, n_col);
    p_win = map_mem(id_win);
    win_set(p_win, n_fil, n_col);
    int ha_mort_local;
    
    do {
        
         pthread_mutex_lock(&mutex_ha_mort);
         ha_mort_local = ha_mort;
         pthread_mutex_unlock(&mutex_ha_mort);

     	//fprintf(stderr, "He entrat a la funcio");
     	//fprintf(stderr, "Oponente %d sigue en bucle en (%d,%d) dirección %d\n", index, opo[index].f, opo[index].c, opo[index].d);
        seg.f = opo[index].f + df[opo[index].d]; // Calcular següent posició
        seg.c = opo[index].c + dc[opo[index].d];
        cars = win_quincar(seg.f, seg.c); // Calcular caràcter següent posició
        if (cars != ' ') canvi = 1; // Anotar que s'ha de produir un canvi de direcció
        else if (varia > 0) { // Si hi ha variabilitat
            k = rand() % 10; // Prova un número aleatori del 0 al 9
            if (k < varia) canvi = 1; // Possible canvi de direcció
               
        }
        //fprintf(stderr, "Mostra canvi %d \n", canvi);
        if (canvi) { // Si s'ha de canviar de direcció
            nd = 0;
            for (k = -1; k <= 1; k++) { // Provar direcció actual i dir. veïnes
                vk = (opo[index].d + k) % 4; // Nova direcció
                if (vk < 0) vk += 4; // Corregeix negatius
                seg.f = opo[index].f + df[vk]; // Calcular posició en la nova dir.
                seg.c = opo[index].c + dc[vk];
                cars = win_quincar(seg.f, seg.c); // Calcular caràcter següent posició
                if (cars == ' ') {
                    vd[nd] = vk; // Memoritzar com a direcció possible
                    nd++; // Anotar una direcció possible més
                }
            }
            if (nd == 0) // Si no pot continuar,
                retorn = 1; // Xoc: ha perdut l'oponent!
            else {
                if (nd == 1) opo[index].d = vd[0]; // Li assigna aquesta
                else // Altrament
                    opo[index].d = vd[rand() % nd]; // Segueix una dir. aleatòria
            }
        }
        if (retorn == 0) { // Si no ha col·lisionat amb res
            //fprintf(stderr, "Mostra fi %d \n", *fi);
            opo[index].f = opo[index].f + df[opo[index].d]; // Actualitza posició
            opo[index].c = opo[index].c + dc[opo[index].d];
            
            waitS(id_sem_pantalla);
            
            if (opo[index].f >= 0 && opo[index].f < n_fil && opo[index].c >= 0 && opo[index].c < n_col){
            	win_escricar(opo[index].f, opo[index].c, '1' + index, INVERS);
            }else{
            	printf("Error al mostrar");
            }
            
            signalS(id_sem_pantalla);
            
            p_opo[n_opo].f = opo[index].f; // Memoritzar posició actual
            p_opo[n_opo].c = opo[index].c;
            n_opo++;
           
           
            
        } else {
        
            waitS(id_sem_fitxer);
              
            int a = sprintf(buffer, "L'oponent %d ha mort\n", index );
            write(fd, buffer, a);
            close(fd);
            signalS(id_sem_fitxer);          
            

        }
 

   	win_retard(retard);
        win_update();
        
    } while (*fi == 0 && !ha_mort_local);
    
}

void *seguir_rastre_davant(void *arg) {
    pos *start = (pos *)arg;
    int f = start->f;
    int c = start->c;
    char car = start->car;

    do {

        waitS(id_sem_pantalla);
        win_escricar(f, c, 'X', NO_INV);  // o NO_INVERS si vols
        signalS(id_sem_pantalla);

        win_retard(retard);

        // Buscar la següent posició en el rastre
        for (int d = 0; d < 4; d++) {
            int nf = f + df[d];
            int nc = c + dc[d];
            if (win_quincar(nf, nc) == car) {
                f = nf;
                c = nc;
           	break;
            }
        }
        car = win_quincar(f, c);
   } while (*fi == 0 && car != ' ');


pthread_exit(NULL);
    
}

void *seguir_rastre_darrere(void *arg) {
    pos *start = (pos *)arg;
    int f = start->f;
    int c = start->c;
    char car = start->car;

    do {

        waitS(id_sem_pantalla);
        win_escricar(f, c, 'X', NO_INV);  // o INVERS si vols
        signalS(id_sem_pantalla);

        win_retard(retard);

        // Buscar la posició anterior en el rastre
        for (int d = 0; d < 4; d++) {
            int nf = f - df[d];
            int nc = c - dc[d];
            if (win_quincar(nf, nc) == car) {
                f = nf;
                c = nc;
                break;
            }
        }
        car = win_quincar(f, c);
	} while (*fi == 0 && car != ' ');


pthread_exit(NULL);
 
}


void *rebre_missatge(){

	//fprintf(stderr, "Mostra id_bustia %d %d\n", id_bustia, index);
	pos collision_pos;


    
        if (receiveM(id_bustia, &collision_pos) > 0) {

            pthread_mutex_lock(&mutex_ha_mort);
            ha_mort = 1;
            pthread_mutex_unlock(&mutex_ha_mort);

            pthread_t forward_thread, backward_thread;
            pos *start_pos = malloc(sizeof(pos));
            start_pos->f = collision_pos.f;
            start_pos->c = collision_pos.c;
            start_pos->car = collision_pos.car;

            pthread_create(&forward_thread, NULL, seguir_rastre_davant, start_pos);
            pthread_create(&backward_thread, NULL, seguir_rastre_darrere, start_pos);
        }
    
    pthread_exit(NULL);

}



int main(int argc, const char *argv[]) {
    //fprintf(stderr, "Mostra opo %s \n", argv[0]);
    
    //fprintf(stderr, "Mostra fit %s \n", argv[1]);
    fitxer1 = argv[1];
    
    //fprintf(stderr, "Mostra id win %s \n", argv[2]);
    id_win = atoi(argv[2]);
    
    //fprintf(stderr, "Mostra %s \n", argv[3]);
    n_fil = atoi(argv[3]);
    
    //fprintf(stderr, "Mostra %s \n", argv[4]);
    n_col = atoi(argv[4]);
    
    //fprintf(stderr, "Mostra index %s \n", argv[5]);
    int index = atoi(argv[5]);
    
    //fprintf(stderr, "Mostra id sem pan %s \n", argv[6]);
    id_sem_pantalla = atoi(argv[6]);
    
    //fprintf(stderr, "Mostra id sem fit %s \n", argv[7]);
    id_sem_fitxer = atoi(argv[7]);
    
    //fprintf(stderr, "Mostra id mem fi %s \n", argv[8]);
    id_mem_fi = atoi(argv[8]);
    //fprintf(stderr, "Mostra id sem fit %d \n", id_mem_fi);
    
    int f_ini = atoi(argv[9]);
    int c_ini = atoi(argv[10]);
    int d_ini = atoi(argv[11]);
    
    varia = atoi(argv[12]);
    retard = atoi(argv[13]);
    id_bustia = atoi(argv[14]);
    //fprintf(stderr, "Oponent: Rebut id_bustia = %d\n", id_bustia);


    
    opo[index].f = f_ini;
    opo[index].c = c_ini;
    opo[index].d = d_ini;

    
    //fprintf(stderr, "Inicializado oponente %d en (%d, %d) con dirección %d\n", index, opo[index].f, opo[index].c, opo[index].d);

    
    fi = map_mem(id_mem_fi);
    *fi = 0;
    //fprintf(stderr, "Mostra fi %d \n", *fi);
    
    p_opo = calloc(n_fil * n_col / 2, sizeof(pos)); // asegurar memoria dinámica
    if (!p_opo) {
    	fprintf(stderr, "Error assignant memòria per p_opo\n");
    exit(1);
    }

   pthread_t missatge_thread;
   pthread_create(&missatge_thread, NULL, rebre_missatge, NULL);
   
   mou_oponent(index);
   
   pthread_cancel(missatge_thread);
   pthread_join(missatge_thread, NULL);

   pthread_exit(NULL);

            	
    return 0;
}

