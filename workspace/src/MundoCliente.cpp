// Mundo.cpp: implementation of the CMundoCliente class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoCliente.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

//includes de open, write y read
#include <fcntl.h>
#include <unistd.h>

#include <sys/mman.h>  //para usar mmap munmap
#include <sys/stat.h> // para usar familia de funciones de stat
#include <sys/types.h> //para usar size_t 

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundoCliente::CMundoCliente()
{
	Init();
}

CMundoCliente::~CMundoCliente()
{
	//close(fd_coord);
	//close(fd_teclas);
	//unlink("/tmp/fifo_teclas");
	
	comunicacion.Close();
	
	munmap(pMemCompartida, sizeof(DatosMemCompartida));  //deshace la proyeccion en memoria 
	unlink("/tmp/datosBot.txt"); //borra /tmp/datosBot
	
}

void CMundoCliente::InitGL()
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
void CMundoCliente::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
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

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundoCliente::OnTimer(int value)
{  //leer las coordenadas que envia el servidor
	char cad[200];
	//int n = read(fd_coord, cad, sizeof(cad) - 1);
	
	int n = comunicacion.Receive(cad, sizeof(cad) - 1);
	
	if (n <= 0) {
		//el servidor ha cerrado la tuberia: fin de la partida
		exit(0);
	}
	cad[n] = '\0';
	sscanf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
		&esfera.centro.x, &esfera.centro.y,
		&jugador1.x1, &jugador1.y1, &jugador1.x2, &jugador1.y2,
		&jugador2.x1, &jugador2.y1, &jugador2.x2, &jugador2.y2,
		&puntos1, &puntos2);

	//pasar al bot la posicion de la pelota y de la raqueta1
	pMemCompartida->esfera = esfera;
	pMemCompartida->raqueta1 = jugador1;

	//enviar al servidor la accion que ha decidido el bot, como si fuera una tecla
	char tecla;
	switch (pMemCompartida->accion) {
		//case 1:  tecla = 'w'; write(fd_teclas, &tecla, 1); break;   // arriba
		//case -1: tecla = 's'; write(fd_teclas, &tecla, 1); break;   // abajo
		//default: tecla = 'x'; write(fd_teclas, &tecla, 1); break;   // nada: parar
		
	case 1:  tecla = 'w'; comunicacion.Send(&tecla, 1); break;   // arriba
	case -1: tecla = 's'; comunicacion.Send(&tecla, 1); break;   // abajo
	default: tecla = 'x'; comunicacion.Send(&tecla, 1); break;   // nada: parar
		
		
		
		
		
		
		
	}	
}

void CMundoCliente::OnKeyboardDown(unsigned char key, int x, int y)
{//enviar la tecla pulsada al servidor
	char cad[10];
	sprintf(cad, "%c", key);
	//write(fd_teclas, cad, strlen(cad) + 1);
	
	comunicacion.Send(cad, strlen(cad) + 1);
	
}

void CMundoCliente::Init()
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

	
	
	//pide el nombre por teclado
	char nombre[100];
	printf("Introduce tu nombre: ");
	scanf("%99s", nombre);

	//se conecta a la IP y al puerto del servidor
	char ip[] = "127.0.0.1";
	if (comunicacion.Connect(ip, 4000) < 0){
		printf("No se puede conectar con el servidor (hay que lanzar antes el servidor)\n");
		exit(1);
	}

	//envia el nombre al servidor
	comunicacion.Send(nombre, strlen(nombre) + 1);
	
	
	
	
		
	//fichero proyectado en memoria compartido con el bot
	int fd_mem = open("/tmp/datosBot.txt", O_RDWR | O_CREAT | O_TRUNC, 0666);
	if (fd_mem < 0){
		perror("No se puede crear el fichero de memoria compartida");
		exit(1);
	}
	ftruncate(fd_mem, sizeof(DatosMemCompartida));
	pMemCompartida = (DatosMemCompartida*) mmap(NULL, sizeof(DatosMemCompartida),
			PROT_READ | PROT_WRITE, MAP_SHARED, fd_mem, 0);
	if (pMemCompartida == MAP_FAILED){
		perror("Error en la proyeccion mmap");
		exit(1);
	}
	close(fd_mem);
	pMemCompartida->accion = 0;
	
}
