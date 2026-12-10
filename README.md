# Sistemas Informáticos Industriales

![UPM](https://img.shields.io/badge/UPM-ETSIDI-red)
![Curso](https://img.shields.io/badge/Curso-2026--2027-blue)
![Lenguaje](https://img.shields.io/badge/C-Programming-00599C?logo=c)
![Linux](https://img.shields.io/badge/Linux-Ubuntu-E95420?logo=ubuntu)
![Git](https://img.shields.io/badge/Git-Version%20Control-F05032?logo=git)

Material docente de la asignatura **Sistemas Informáticos Industriales** de la **Escuela Técnica Superior de Ingeniería y Diseño Industrial (ETSIDI)** de la **Universidad Politécnica de Madrid (UPM)**.

---

## 📖 Descripción

Este repositorio contiene el material utilizado en las prácticas de la asignatura **Sistemas Informáticos Industriales**, incluyendo los guiones y el código de inicio.

El objetivo de la asignatura es introducir en el desarrollo de aplicaciones para sistemas informáticos industriales, haciendo especial énfasis en el uso del lenguaje C y del sistema operativo Linux.

---

## 📚 Wiki

La documentación detallada de cada una de las prácticas se encuentra en la Wiki del repositorio.

➡️ **Acceso a la Wiki:**  
https://github.com/raquelcedazo/sistemas-informaticos-industriales/wiki

---

## 🎓 Profesorado

Asignatura impartida por el **Departamento de Ingeniería Eléctrica, Electrónica, Automática y Física Aplicada** de la **Universidad Politécnica de Madrid**:

- **Raquel Cedazo** *(coordinadora de las prácticas)*
- **David Álvarez**
- **Imanol Izcara**

---

## 🤝 Contribuciones

Este repositorio tiene finalidad exclusivamente docente.

Si detectas algún error o tienes alguna sugerencia de mejora, puedes comunicarlo al profesorado de la asignatura.


**Practica 1**: Entorno de desarrollo Linux
Esta practica consiste en configurar el entorno de desarrollo en Linux, utilizar Git para controlar las versiones, compilar y ejecutar un programa en C++
Modificaremos el codigo del ./tenis y le daremos movimiento a las raquetas y la esfera.


**Practica 2** 
Comunicación mediante tuberías con nombre (FIFO)
Esta practica usamos dos procesos mediante una tubería con nombre (FIFO).
Se ha añadido un nuevo programa, ./logger, que crea la tubería "tenis_fifo", la abre en modo lectura y muestra por pantalla los mensajes que recibe. Cada vez que un jugador marca un punto, el programa ./tenis envía por la tubería el jugador que ha marcado y el total de puntos que lleva.
La partida termina cuando uno de los jugadores alcanza 3 puntos: ./tenis cierra la tubería y finaliza, y ./logger detecta el cierre, borra la tubería y también finaliza.
Si se crease mal la tuberia o se abriese antes ./tenis que ./logger, da un error. 
Para ejecutarlo, hay que lanzar primero el logger y después el tenis, ambos desde la carpeta build:
    ./logger
    ./tenis
    
    
**Practica 3**
Comunicación mediante ficheros proyectados en memoria
En esta práctica se añade un tercer proceso, ./bot, que controla de forma automática la raqueta del jugador 1. La comunicación entre ./tenis y ./bot se realiza mediante un fichero proyectado en memoria (mmap).
Se ha creado la clase DatosMemCompartida (include/DatosMemCompartida.h), que contiene la esfera, la raqueta1 y la acción a realizar (1 arriba, 0 nada, -1 abajo). El programa ./tenis crea el fichero /tmp/datosBot.txt, lo proyecta en memoria y, en cada ciclo, escribe en él la posición de la pelota y de la raqueta1. El programa ./bot abre ese mismo fichero, lo proyecta y cada 25 ms compara la altura de la pelota con el centro de la raqueta para decidir la acción. ./tenis lee la acción y mueve la raqueta1 en consecuencia.
Cuando ./tenis termina, elimina la proyección y borra el fichero. El ./bot no finaliza solo: hay que pararlo con Ctrl+C.
Si se lanza ./bot antes que ./tenis da un error, porque el fichero todavía no existe.
Para ejecutarlo, hay que lanzar primero el logger, después el tenis y por último el bot, desde la carpeta build:
    ./logger
    ./tenis
    ./bot
    
    
    
    **Practica 4**
    ## Práctica 4: concurrencia (cliente-servidor)

El programa `tenis` se ha dividido en dos: `servidor` y `cliente`.

- servidor: calcula la física del juego y los puntos. Se comunica con el `logger` por la tubería `tenis_fifo`.
- cliente: dibuja el juego y se comunica con el `bot` mediante el fichero proyectado en memoria `/tmp/datosBot.txt`.

Comunicación entre servidor y cliente (dos tuberías con nombre):

- `/tmp/fifo_coordenadas` (servidor -> cliente): en cada timer el servidor envía las coordenadas de la pelota, las raquetas y los puntos.
- `/tmp/fifo_teclas` (cliente -> servidor): el cliente envía las teclas pulsadas (`w`, `s`, `o`, `l`) y la acción del bot. El servidor las lee con un hilo (`RecibeComandosJugador`) para no bloquearse. Cuando el bot decide no mover la raqueta, el cliente envía `x` y el servidor la detiene.

Orden de ejecución (cada uno en una terminal, desde `workspace/build`):

    ./logger
    ./servidor
    ./cliente
    ./bot
    
## Práctica 5: comunicación por sockets

Las dos tuberías entre cliente y servidor se han sustituido por sockets TCP, con la clase `Socket` proporcionada.

- servidor: escucha en el puerto 4000. Un hilo (`GestionaConexiones`) ejecuta `Accept()` en bucle; cada cliente recibe un hilo propio (`RecibeComandosJugador`) que lee sus teclas. Admite dos clientes: el primero controla la raqueta 1 (`w`, `s`) y el segundo la raqueta 2 (`o`, `l`). Envía las coordenadas a todos los clientes en cada timer.
- cliente: pide un nombre por teclado, se conecta y lo envía al servidor. Recibe las coordenadas y envía las teclas por el socket. Sigue comunicado con el `bot` por memoria compartida.
- logger y bot: sin cambios.

Orden de ejecución (cada uno en una terminal, desde `workspace/build`):

    ./logger
    ./servidor
    ./cliente    (dos veces, con nombres distintos)
    ./bot

Pruebas realizadas en local, con servidor y clientes en la misma máquina (127.0.0.1).
    
    
    
