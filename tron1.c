#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "winsuport.h"

#define MAX_OPONENTS 9

typedef struct {
	int f;
	int c;
	int d;
} tron;

typedef struct {
	int f;
	int c;
} pos;

int n_fil, n_col, fi1 = 0, fi2 = 0;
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
pid_t pid1;
char buffer[50];
const char *fitxer1;


void esborrar_posicions(pos p_pos[], int n_pos) {

	for (int i = n_pos - 1; i >= 0; i--) {
        	win_escricar(p_pos[i].f, p_pos[i].c, ' ', NO_INV);
        	win_retard(10);
	}
}


void inicialitza_joc(void) {
	// Inicialitza l'usuari
	usu.f = (n_fil - 1) / 2;
	usu.c = n_col / 4;
	usu.d = 3;
	win_escricar(usu.f, usu.c, '0', INVERS);
	p_usu[n_usu].f = usu.f;
	p_usu[n_usu].c = usu.c;
	n_usu++;

	// Inicialitza els oponents
	for (int i = 0; i < n_oponents; i++) {
    	opo[i].f = ((n_fil - 1) / (n_oponents + 1)) * (i + 1); // Posició equidistant en files
    	opo[i].c = (n_col * 3) / 4; // Manté la columna
    	opo[i].d = 1; // Direcció aleatòria
    	win_escricar(opo[i].f, opo[i].c, '1' + i, INVERS); // Mostrar número del 1 al 9
    	p_opo[n_opo].f = opo[i].f;
    	p_opo[n_opo].c = opo[i].c;
    	n_opo++;
	}
}





void mou_oponent(int index) {

 	int fd = open(fitxer1, O_WRONLY | O_CREAT | O_APPEND, 0644);

	int retard_min = 50; // Valor predefinit
	int retard_max = 150; // Valor predefinit

	char cars;
	tron seg;
	int k, vk, nd, vd[3];
	int canvi = 0;
	int retorn = 0;
	int nindex = index;
	nindex++;

	do {
    	seg.f = opo[index].f + df[opo[index].d]; // Calcular següent posició
    	seg.c = opo[index].c + dc[opo[index].d];
    	cars = win_quincar(seg.f, seg.c); // Calcular caràcter següent posició
    	if (cars != ' ') canvi = 1; // Anotar que s'ha de produir un canvi de direcció
    	else if (varia > 0) { // Si hi ha variabilitat
        	k = rand() % 10; // Prova un número aleatori del 0 al 9
        	if (k < varia) canvi = 1; // Possible canvi de direcció
    	}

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
        	opo[index].f = opo[index].f + df[opo[index].d]; // Actualitza posició
        	opo[index].c = opo[index].c + dc[opo[index].d];
        	win_escricar(opo[index].f, opo[index].c, '1' + index, INVERS); // Dibuixa bloc oponent
        	p_opo[n_opo].f = opo[index].f; // Memoritzar posició actual
        	p_opo[n_opo].c = opo[index].c;
        	n_opo++;
    	} else {
   	 
        	int a = sprintf(buffer, "Ha mort l'oponent numero: %d \n",nindex);
    	write(fd, buffer, a);
    	close(fd);  // El pare tanca el fitxer
        	esborrar_posicions(p_opo, n_opo);
        	esborrar_posicions(p_usu, n_usu);
        	fi2 = 1; // Actualitzar la condició de final de joc
    	}

    	int retard_aleatori = retard_min + rand() % (retard_max - retard_min + 1);
    	win_retard(retard_aleatori);

	} while (fi1 == 0 && fi2 == 0);
}


void mou_usuari(void) {
    
    	char cars;
    	tron seg;
    	int tecla, retorn;
    	retorn = 0;
 	int fd = open(fitxer1, O_WRONLY | O_CREAT | O_APPEND, 0644);

   	 
    	do{
    	tecla = win_gettec();
    	if (tecla != 0)
        	switch (tecla) { /* modificar direccio usuari segons tecla */
            	case TEC_AMUNT: usu.d = 0; break;
            	case TEC_ESQUER: usu.d = 1; break;
            	case TEC_AVALL: usu.d = 2; break;
            	case TEC_DRETA: usu.d = 3; break;
            	case TEC_RETURN: retorn = -1; break;
        	}
    	seg.f = usu.f + df[usu.d]; /* calcular seguent posicio */
    	seg.c = usu.c + dc[usu.d];
    	cars = win_quincar(seg.f, seg.c); /* calcular caracter seguent posicio */
    	if (cars == ' ') { /* si seguent posicio lliure */
        	usu.f = seg.f; usu.c = seg.c; /* actualitza posicio */
        	win_escricar(usu.f, usu.c, '0', INVERS); /* dibuixa bloc usuari */
        	p_usu[n_usu].f = usu.f; /* memoritza posicio actual */
        	p_usu[n_usu].c = usu.c;
        	n_usu++;
    	} else {
		int a = sprintf(buffer, "Ha mort l'usuari \n");
		write(fd, buffer, a);
		close(fd);  // El fill tanca el fitxer
        	esborrar_posicions(p_usu, n_usu);
        	esborrar_posicions(p_opo, n_opo);
        	fi1 = 1;
        	break;  // Enviar señal para detener el proceso del oponente
      	 
    	}
    	if (retorn == -1) {
        	int a = sprintf(buffer, "L'usuari ha finilitzat la partida amb la tecla enter \n");
    		write(fd, buffer, a);
    		close(fd);  // El fill tanca el fitxer
        	fi1 = -1; // Indicar colisión
        	esborrar_posicions(p_usu, n_usu);
        	esborrar_posicions(p_opo, n_opo);
       	 
       	 
    	}
    
    	win_retard(retard);
   	 
	} while (fi1== 0 && fi2 == 0);
}


int main(int n_args, const char *ll_args[]) {

	int retwin;
	srand(getpid()); // Inicializa números aleatorios
    
	if ((n_args != 4) && (n_args != 5)) {
        	fprintf(stderr, "Comanda: ./tron0 variabilitat [retard]\n");
        	fprintf(stderr, " on 'variabilitat' indica la frequencia de canvi de direccio\n");
        	fprintf(stderr, " de l'oponent: de 0 a 3 (0- gens variable, 3- molt variable),\n");
        	fprintf(stderr, " i 'retard' es el numero de mil.lisegons que s'espera entre dos\n");
        	fprintf(stderr, " moviments de cada jugador (minim 10, maxim 1000, 100 per defecte).\n");
        	exit(1);
	}
    
	n_oponents = atoi(ll_args[1]); // Obtener parámetro de oponentes
	if (n_oponents < 1) n_oponents = 1; // Verificar límites
	if (n_oponents > MAX_OPONENTS) n_oponents = MAX_OPONENTS;

	varia = atoi(ll_args[2]); // Obtener parámetro de variabilidad
	if (varia < 0) varia = 0; // Verificar límites
	if (varia > 3) varia = 3;
    
	if (n_args == 4) { // Si se ha especificado parámetro de retraso
        	fitxer1 = ll_args[3]; // Convertirlo a entero
    	}
   	 
	if (n_args == 5) { // Si se ha especificado parámetro de retraso
    	retard = atoi(ll_args[4]); // Convertirlo a entero
    	if (retard < 10) retard = 10; // Verificar límites
    	if (retard > 1000) retard = 1000;
	} else {
        	retard = 100; // Fijar retraso por defecto
	}
	printf("Joc del Tron\n\tTecles: '%c', '%c', '%c', '%c', RETURN-> sortir\n",
       	TEC_AMUNT, TEC_AVALL, TEC_DRETA, TEC_ESQUER);
	printf("prem una tecla per continuar:\n");
	getchar();
	n_fil = 0; n_col = 0; // Pedir dimensiones de tablero máximas
	retwin = win_ini(&n_fil, &n_col, '+', INVERS); // Intentar crear tablero
    
	if (retwin < 0) { // Si no puede crear el entorno de juego con curses
    
        	fprintf(stderr, "Error en la creacio del taulell de joc:\t");
        	switch (retwin) {
        	case -1: fprintf(stderr, "camp de joc ja creat!\n"); break;
        	case -2: fprintf(stderr, "no s'ha pogut inicialitzar l'entorn de curses!\n"); break;
        	case -3: fprintf(stderr, "les mides del camp demanades son massa grans!\n"); break;
        	case -4: fprintf(stderr, "no s'ha pogut crear la finestra!\n"); break;
        	}
   	 
        	exit(2);
   	 
	}
    
	p_usu = calloc(n_fil * n_col / 2, sizeof(pos)); // Pedir memoria dinámica
	p_opo = calloc(n_fil * n_col / 2, sizeof(pos)); // Para las posiciones anteriores
    
	if (!p_usu || !p_opo) { // Si no hay suficiente memoria para los vectores de posiciones
    
        	win_fi(); // Cerrar curses
        	if (p_usu) free(p_usu);
        	if (p_opo) free(p_opo); // Liberar lo que se haya podido obtener
            	fprintf(stderr, "Error en alocatacion de memoria dinamica.\n");
            	exit(3);
	}
    
	inicialitza_joc(); // Inicializar el juego
    
	fitxer1 = ll_args[3];
    
	int fd = open(fitxer1, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    
   	if (fd == -1) {
        	perror("open");
        	return 1;
    	}

	pid1 = fork(); // Crear proceso hijo para el usuario
	if (pid1 == 0) {
    
        	mou_usuari();
       	 
       	 
       	 
       	 
	} else if (pid1 > 0) {
    
        	for (int index = 0; index <= n_oponents; index++) {
       	 
            	pid_t pid_oponent = fork(); // Crear proceso hijo para cada oponente
           	 
            	if (pid_oponent == 0) {
           	 
                	mou_oponent(index); // Proceso hijo ejecuta el movimiento del oponente
               	 
               	 
                	exit(0); // Terminar el proceso hijo después de ejecutar
            	}
            	else if (pid_oponent < 0) {
           	 
                	perror("Error al crear el proceso hijo para el oponente"); // Error en el fork
                	exit(1);
            	}
        	}
       	 
       	 
        	// Esperar a que todos los procesos hijos terminen
        	for (int i = 1; i <= n_oponents; i++) {
                	waitpid(pid1,NULL,0);
        	}
       	 
	} else {
        	perror("Error al crear el proceso hijo para el usuario"); // Error en el fork
        	exit(1);
	}


    
	win_fi(); // Destruir el entorno de dibujo
	free(p_usu);
	free(p_opo);

	if (fi1 == -1) printf("S'ha aturat el joc amb tecla RETURN!\n\n");
	else {
    	if (fi2) printf("Ha guanyat l'usuari!\n\n");
    	else printf("Ha guanyat l'ordinador!\n\n");
	}

	return 0;
}





