// Mundo.cpp: implementation of the CMundoServidor class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <signal.h>

#include <sys/types.h>
#include <sys/stat.h>

//includes de open, write y read
#include <fcntl.h>
#include <unistd.h>

//protege los vectores de sockets, que usan varios hilos a la vez
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

//datos que se le pasan al hilo de cada cliente
struct DatosHilo {
	CMundoServidor* mundo;
	int indice;
};


CMundoServidor::CMundoServidor()
{
	Init();
}

CMundoServidor::~CMundoServidor()
{
	close(fd_fifo);
	for (size_t i = 0; i < conexiones.size(); i++)
		conexiones[i].Close();
	conexion.Close();
}

void CMundoServidor::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundoServidor::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	
	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();


	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundoServidor::OnTimer(int value)
{
	//si todavia no se ha conectado ningun cliente, el juego espera
	pthread_mutex_lock(&mtx);
	int numClientes = conexiones.size();
	pthread_mutex_unlock(&mtx);
	if (numClientes == 0) return;

	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
		
		//Sacar mensaje por terminal, traza de ejecucion del logger
		char msg[200];
		sprintf(msg, "Jugador 2 marca 1 punto, lleva un total de %d puntos.", puntos2);
		write(fd_fifo, msg, strlen(msg)+1);
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		
		//Saca mensaje por terminal
		char msg[200];
		sprintf(msg, "Jugador 1 marca 1 punto, lleva un total de %d puntos.", puntos1);
		write(fd_fifo, msg, strlen(msg)+1);
	}
	
	//enviar las coordenadas a todos los clientes conectados
	char cad[200];
	sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
		esfera.centro.x, esfera.centro.y,
		jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
		puntos1, puntos2);
	pthread_mutex_lock(&mtx);
	for (size_t k = 0; k < conexiones.size(); k++)
		conexiones[k].Send(cad, strlen(cad) + 1);
	pthread_mutex_unlock(&mtx);
	
	//Ejercicio propuesto max 3 puntos 
	if (puntos1 >=3 || puntos2>=3){
	
		close(fd_fifo);
		exit(0);
	
	}
}

void CMundoServidor::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;

	}
}

//funcion que ejecuta el hilo de cada cliente
void* hilo_cliente(void* d)
{
	DatosHilo* datos = (DatosHilo*) d;
	datos->mundo->RecibeComandosJugador(datos->indice);
	delete datos;
	return NULL;
}

//funcion que ejecuta el hilo que acepta las conexiones
void* hilo_conexiones(void* d)
{
	CMundoServidor* p = (CMundoServidor*) d;
	p->GestionaConexiones();
	return NULL;
}

void CMundoServidor::GestionaConexiones()
{
	while (1) {
		//espera a que se conecte un cliente (se bloquea hasta que llegue)
		Socket s = conexion.Accept();

		//recibe el nombre del cliente
		char nombre[100] = {0};
		int n = s.Receive(nombre, sizeof(nombre) - 1);
		if (n <= 0) {
			s.Close();
			usleep(100000);
			continue;
		}

		//solo hay dos raquetas, asi que no se admiten mas de dos clientes
		pthread_mutex_lock(&mtx);
		int indice = conexiones.size();
		if (indice >= 2) {
			pthread_mutex_unlock(&mtx);
			printf("Cliente %s rechazado: ya hay dos jugadores\n", nombre);
			s.Close();
			continue;
		}
		conexiones.push_back(s);
		nombres.push_back(nombre);
		pthread_mutex_unlock(&mtx);

		printf("Cliente conectado: %s (raqueta %d)\n", nombre, indice + 1);

		//crea un hilo que recibe las teclas de este cliente
		DatosHilo* datos = new DatosHilo;
		datos->mundo = this;
		datos->indice = indice;
		pthread_t th;
		pthread_create(&th, NULL, hilo_cliente, datos);
		pthread_detach(th);
	}
}

void CMundoServidor::RecibeComandosJugador(int indice)
{
	pthread_mutex_lock(&mtx);
	Socket* s = &conexiones[indice];
	pthread_mutex_unlock(&mtx);

	while (1) {
		usleep(10);
		char cad[100];
		int n = s->Receive(cad, sizeof(cad));
		if (n <= 0) break;   //el cliente se ha desconectado
		for (int i = 0; i < n; i++) {
			if (indice == 0) {   //primer cliente: raqueta 1
				if (cad[i] == 's') jugador1.velocidad.y = -4;
				if (cad[i] == 'w') jugador1.velocidad.y = 4;
				if (cad[i] == 'x') jugador1.velocidad.y = 0;   //parar (lo usara el bot)
			}
			if (indice == 1) {   //segundo cliente: raqueta 2
				if (cad[i] == 'l') jugador2.velocidad.y = -4;
				if (cad[i] == 'o') jugador2.velocidad.y = 4;
			}
		}
	}
	printf("Cliente %s desconectado\n", nombres[indice].c_str());
}

void CMundoServidor::Init()
{
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;
	
	//puntos de cada jugador 
	puntos1 = 0;
	puntos2 = 0;

	//abrir la tuberia del logger en modo escritura
	fd_fifo = open("tenis_fifo", O_WRONLY);
	//si devuelve negativo da error 
	//(por ejemplo si se abre el servidor antes que el logger) 
	if (fd_fifo < 0){
		perror("El FIFO no puede abrirse");
		exit(1);
	}

	//si un cliente se desconecta, que no mate al servidor al escribirle
	signal(SIGPIPE, SIG_IGN);

	//socket de conexion: el servidor escucha en la IP y el puerto
	char ip[] = "127.0.0.1";
	if (conexion.InitServer(ip, 4000) < 0){
		printf("No se puede iniciar el servidor\n");
		exit(1);
	}

	//reserva sitio para que los vectores no se muevan de memoria
	conexiones.reserve(10);
	nombres.reserve(10);

	//hilo que acepta las conexiones de los clientes
	pthread_create(&thid_conexiones, NULL, hilo_conexiones, this);
}
