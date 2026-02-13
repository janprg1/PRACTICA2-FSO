#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <pthread.h>
#include <time.h>
#include "winsuport2.h"
#include "semafor.h"
#include "memoria.h"
#include "missatge.h"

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


int n_fil, n_col, id_win;
tron usu;
tron opo[MAX_OPONENTS];
int df[] = {-1, 0, 1, 0};
int dc[] = {0, -1, 0, 1};
int n_oponents;
int varia;
int retard;
pos *p_usu;
pos *p_opo;
int n_usu = 0, n_opo = 0;
char buffer[50];
const char *fitxer1;
int id_sem_pantalla;
int id_sem_fitxer;
int id_mem_fi;
int *fi;
void *p_win;
int id_bustia[MAX_OPONENTS];

void esborrar_posicions(pos p_pos[], int n_pos) {
    for (int i = n_pos - 1; i >= 0; i--) {
        win_escricar(p_pos[i].f, p_pos[i].c, ' ', NO_INV);
        win_retard(10);
    }
}

void inicialitza_joc(void) {
    usu.f = (n_fil - 1) / 2;
    usu.c = n_col / 4;
    usu.d = 3;
    win_escricar(usu.f, usu.c, '0', INVERS);
    p_usu[n_usu].f = usu.f;
    p_usu[n_usu].c = usu.c;
    n_usu++;

    for (int i = 0; i < n_oponents; i++) {
        opo[i].f = ((n_fil - 1) / (n_oponents + 1)) * (i + 1);
        opo[i].c = (n_col * 3) / 4;
        opo[i].d = rand() % 4;
        win_escricar(opo[i].f, opo[i].c, '1' + i, INVERS);
        p_opo[n_opo].f = opo[i].f;
        p_opo[n_opo].c = opo[i].c;
        n_opo++;
    }
}

void *mou_usuari(void *arg) {

    char cars;
    tron seg;
    int tecla, retorn = 0;
    int fd = open(fitxer1, O_WRONLY | O_CREAT | O_APPEND, 0644);

    do {
        tecla = win_gettec();
        if (tecla != 0)
            switch (tecla) {
                case TEC_AMUNT: usu.d = 0; break;
                case TEC_ESQUER: usu.d = 1; break;
                case TEC_AVALL: usu.d = 2; break;
                case TEC_DRETA: usu.d = 3; break;
                case TEC_RETURN: retorn = -1; break;
            }

        seg.f = usu.f + df[usu.d];
        seg.c = usu.c + dc[usu.d];
        cars = win_quincar(seg.f, seg.c);

	if (cars == ' ') {
	    usu.f = seg.f;
	    usu.c = seg.c;
	    waitS(id_sem_pantalla);
	    win_escricar(usu.f, usu.c, '0', INVERS);
	    signalS(id_sem_pantalla);
	    p_usu[n_usu].f = usu.f;
	    p_usu[n_usu].c = usu.c;
	    n_usu++;
	}
 	else if (cars >= '1' && cars <= '9') {
	    int opponent_index = cars - '1';
	    pos collision_pos;
	    collision_pos.f = seg.f;
	    collision_pos.c = seg.c;
	    collision_pos.car = cars;
	    //fprintf(stderr,"Mostra bustia %d %d", id_bustia[opponent_index], opponent_index);
	    //fprintf(stderr,"Mostra bustia %d", sizeof(pos));
	  
	    sendM(id_bustia[opponent_index], &collision_pos, sizeof(pos));
	    
	    
	    
	    usu.f = seg.f;
	    usu.c = seg.c;
	    waitS(id_sem_pantalla);
	    win_escricar(usu.f, usu.c, '0', INVERS);
	    signalS(id_sem_pantalla);
	    p_usu[n_usu].f = usu.f;
	    p_usu[n_usu].c = usu.c;
	    n_usu++;
            usu.f = seg.f;
            usu.c = seg.c;

            waitS(id_sem_pantalla);
            win_escricar(usu.f, usu.c, '0', INVERS);
            signalS(id_sem_pantalla);

            p_usu[n_usu].f = usu.f;
            p_usu[n_usu].c = usu.c;
            n_usu++;

        } else if (cars == '0' || cars == '+') {
            waitS(id_sem_fitxer);
            *fi = 1;
            int a = sprintf(buffer, "Ha mort l'usuari\n");
            write(fd, buffer, a);
            close(fd);
            signalS(id_sem_fitxer);
            esborrar_posicions(p_usu, n_usu);
            
            
        }

        if (retorn == -1) {
            waitS(id_sem_fitxer);
            *fi = 1;
            int a = sprintf(buffer, "L'usuari ha finalitzat la partida amb la tecla enter\n");
            write(fd, buffer, a);
            close(fd);
            signalS(id_sem_fitxer);
            esborrar_posicions(p_usu, n_usu);
            esborrar_posicions(p_opo, n_opo);
            elim_sem(id_sem_pantalla);
            elim_sem(id_sem_fitxer);

        }

        win_update();
        win_retard(retard);

    } while (*fi == 0);

    pthread_exit(NULL);
}

int main(int n_args, const char *ll_args[]) {
	
	char temps_str[10];
   	srand(getpid());
   	int i, nc, nv;
	int *p_lletres, id_lletres;

	
	id_sem_pantalla = ini_sem(1);
	
	id_sem_fitxer = ini_sem(1);
	id_mem_fi = ini_mem(sizeof(int));
	fi = map_mem(id_mem_fi);
	//fprintf(stderr,"Mostra fi: %d", fi);
	*fi = 0;
	int retwin;
	srand(getpid()); // Inicialitza números aleatoris
	
	if ((n_args != 4) && (n_args != 5)) {
    	fprintf(stderr, "Comanda: ./tron0 variabilitat [retard]\\n");
    	fprintf(stderr, " on 'variabilitat' indica la freqüència de canvi de direcció\\n");
    	fprintf(stderr, " de l'oponent: de 0 a 3 (0- gens variable, 3- molt variable),\\n");
    	fprintf(stderr, " i 'retard' és el número de mil·lisegons que s'espera entre dos\\n");
    	fprintf(stderr, " moviments de cada jugador (mínim 10, màxim 1000, 100 per defecte).\\n");
    	exit(1);
	}
	
	n_oponents = atoi(ll_args[1]); // Obtenir paràmetre d'oponents
	if (n_oponents < 1) n_oponents = 1; // Verificar límits
	if (n_oponents > MAX_OPONENTS) n_oponents = MAX_OPONENTS;
	
	varia = atoi(ll_args[2]); // Obtenir paràmetre de variabilitat
	if (varia < 0) varia = 0; // Verificar límits
	
	const char *fitxer;
	if (n_args == 4) {
    	fitxer1 = ll_args[3];
	}
	
	if (n_args == 5) {
    	retard = atoi(ll_args[4]); // Convertir-lo a enter
    	if (retard < 10) retard = 10; // Verificar límits
    	if (retard > 1000) retard = 1000;
	} else {
    		retard = 100; // Fixar retard per defecte
	}
	
	printf("Joc del Tron\\n\\tTecles: '%c', '%c', '%c', '%c', RETURN-> sortir\\n",TEC_AMUNT, TEC_AVALL, TEC_DRETA, TEC_ESQUER);
	printf("prem una tecla per continuar:\\n");
	getchar();
	n_fil = 0; n_col = 0; // Demanar dimensions de tauler màximes
	retwin = win_ini(&n_fil, &n_col, '+', INVERS); // Intentar crear tauler
	if (retwin < 0) { // Si no pot crear l'entorn de joc amb curses
	    	fprintf(stderr, "Error en la creació del tauler de joc:\\t");
	    	switch (retwin) {
			case -1: fprintf(stderr, "camp de joc ja creat!\\n"); break;
			case -2: fprintf(stderr, "no s'ha pogut inicialitzar l'entorn de curses!\\n"); break;
			case -3: fprintf(stderr, "les mides del camp demanades són massa grans!\\n"); break;
			case -4: fprintf(stderr, "no s'ha pogut crear la finestra!\\n"); break;
    	}
    	
    	exit(2);
    	
	}
    
 	id_win = ini_mem(retwin);	/* crear zona mem. compartida */
 	p_win = map_mem(id_win);
 	win_set(p_win, n_fil, n_col);
 	
	p_usu = calloc(n_fil * n_col / 2, sizeof(pos)); // Demanar memòria dinàmica
	p_opo = calloc(n_fil * n_col / 2, sizeof(pos)); // Per a les posicions anteriors
	
	if (!p_usu || !p_opo) { // Si no hi ha prou memòria per als vectors de posicions
	
	    	win_fi(); // Tancar curses
	    	if (p_usu) free(p_usu);
	    	if (p_opo) free(p_opo); // Alliberar el que s'hagi pogut obtenir
	    	
	    	fprintf(stderr, "Error en l'assignació de memòria dinàmica.\\n");
	    	exit(3);
	}
	
	inicialitza_joc(); // Inicialitzar el joc
	fitxer1 = ll_args[3];

    int fd = open(fitxer1, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) { perror("open"); return 1; }
    close(fd);

    pthread_t usuari_thread;
    pthread_create(&usuari_thread, NULL, mou_usuari, NULL);
	
    for (int i = 0; i < n_oponents; i++) {
    		id_bustia[i] = ini_mis();
	
	}

    for (int index = 0; index < n_oponents; index++) {
        pid_t pid_oponent = fork();
        if (pid_oponent == 0) {
            char id_win_str[10], n_fil_str[10], n_col_str[10], index_str[10], id_sem_pantalla_str[10], id_sem_fitxer_str[10], id_mem_fi_str[10], f_ini_str[10], c_ini_str[10], d_ini_str[10], varia_str[10], 	retard_str[10], id_bustia_str[10];
            sprintf(id_win_str, "%d", id_win);
            sprintf(n_fil_str, "%d", n_fil);
            sprintf(n_col_str, "%d", n_col);
            sprintf(index_str, "%d", index);
            sprintf(id_sem_pantalla_str, "%d", id_sem_pantalla);
            sprintf(id_sem_fitxer_str, "%d", id_sem_fitxer);
            sprintf(id_mem_fi_str, "%d", id_mem_fi);
            sprintf(f_ini_str, "%d", opo[index].f);
            sprintf(c_ini_str, "%d", opo[index].c);
            sprintf(d_ini_str, "%d", opo[index].d);
            sprintf(varia_str, "%d", varia);
            sprintf(retard_str, "%d", retard);
            sprintf(id_bustia_str, "%d", id_bustia[index]);
            //fprintf(stderr, "Usuari: Enviant id_bustia[%d] = %d a oponent\n", index, id_bustia[index]);
	    execlp("./oponent5", "oponent5", fitxer1, id_win_str, n_fil_str, n_col_str, index_str, id_sem_pantalla_str, id_sem_fitxer_str, id_mem_fi_str,  f_ini_str, c_ini_str, d_ini_str, varia_str, 	retard_str, id_bustia_str, (char *)0);
        }
    }

    time_t start_time = time(NULL);
    
  while (*fi == 0) {
    time_t now = time(NULL);
    int elapsed = (int)(now - start_time);
    int min = elapsed / 60, sec = elapsed % 60;

    char temps_str[20];
    sprintf(temps_str, "Temps: %02d:%02d", min, sec);

    waitS(id_sem_pantalla);
    win_escristr(temps_str);
    signalS(id_sem_pantalla);

    win_retard(100);
}

    pthread_join(usuari_thread, NULL);
    for (int i = 0; i < n_oponents; i++) wait(NULL);

    int total = (int)(time(NULL) - start_time);
    printf("Temps total de joc: %02d:%02d\n", total / 60, total % 60);
    printf("\nJa han acabat tots els processos creats!\n");

    win_fi();
    free(p_usu); 
    free(p_opo);
    elim_mem(id_mem_fi); 
    elim_mem(id_win);

    return 0;
}
