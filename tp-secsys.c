/*
* Sistemas Operativos 2026 2C
*
* SecSys (Security System ;)
* Propósito:
*	Sandbox de seguridad de lanzamientos de programas
* Precondiciones:
*	Deben pasarse al menos un argumento.
*	Argumento no puede ser NULL
*/

# include <stdio.h>
# include <unistd.h>		// Para funciones fork, exec, etc.
# include <sys/types.h>		// Para tipo pid_t. Ya la incluye stdlib, se mantiene por portabilidad.
# include <stdlib.h>		// Para códigos EXIT...
# include <sys/wait.h>		// Para wait4(), WNOHANG (no esperar hasta detencion de ejecucion)
# include <sys/prctl.h>		// Para manejo de privilegios
# include <sys/stat.h>		// Para usar la funcion umask, restriccion de privilegios
# include <sys/resource.h>	// Para setrlimit y el struct rlimit para asignacion de recursos
# include <string.h>		// Para imprimir errores en texto strsignal()
# include <sys/time.h>		// Para struct timeval (en la suma de ciclos de cpu usuario/sistema)
# include <time.h>		// Para clock_gettime, CLOCK_MONOTONIC
# include <errno.h>		// Para errno, EINTR
# include <stdbool.h>
# include <signal.h>		// Para kill, SIGKILL

// Seccion de mensajes
void mensaje_principal(void) {
	printf( "=============================================\n"
		"	Bienvenido al programa SecSys\n"
		"=============================================\n" );
	printf( " Ejecutando programa inseguro, que la fuerza le acompañe!... \n" );
}

// Seccion de Limitacion de recursos
int setear_limite_recursos(int constante, rlim_t current, rlim_t max, const char *mensaje_error) {
	struct rlimit recursos;

	recursos.rlim_cur = current;
	recursos.rlim_max = max;
	if(setrlimit(constante, &recursos) != 0) {
		perror(mensaje_error);
		return -1;
	}

	return 0;
}

int limitar_recursos(void) {
	int resultado;

	// Set CPU
	resultado = setear_limite_recursos(RLIMIT_CPU, 2, 2, " Error de configuracion de CPU");
	if(resultado != 0) { return -1; }

	// Set Memoria
	resultado = setear_limite_recursos(RLIMIT_AS, 128*1024*1024, 128*1024*1024, " Error de configuracion de memoria");
	if(resultado != 0) { return -1; }

	// Cantidad de procesos
	resultado = setear_limite_recursos(RLIMIT_NPROC, 16, 16, " Error de configuracion de cantidad de procesos");
	if(resultado != 0) { return -1; }

	// Tamaño máximo de archivo
	resultado = setear_limite_recursos(RLIMIT_FSIZE, 1*1024*1024, 1*1024*1024, " Error de configuracion de tamaño de archivo");
	if(resultado != 0) { return -1; }

	// Cantidad máxima de descriptores de archivos
	resultado = setear_limite_recursos(RLIMIT_NOFILE, 10, 10, " Error de configuracion de capacidad de descriptores abiertos");
	if(resultado != 0) { return -1; }

	return 0;
}

// Seccion de Monitor
struct timeval calcular_tiempo_cpu_total(struct timeval tiempo_a, struct timeval tiempo_b) {
	struct timeval resultado;

	resultado.tv_usec = tiempo_a.tv_usec + tiempo_b.tv_usec;
	resultado.tv_sec = tiempo_a.tv_sec + tiempo_b.tv_sec + (resultado.tv_usec / 1000000L);
	resultado.tv_usec = resultado.tv_usec % 1000000L;

	return resultado;
}

void monitor_recursos(const struct rusage *consumo) {
	struct timeval cpu_total = calcular_tiempo_cpu_total(consumo->ru_utime, consumo->ru_stime);

	printf( "\n============= Reporte de consumo ============\n"
		" CPU Usuario: %ld.%06ld s \n"
		" CPU Sistema: %ld.%06ld s \n"
		" CPU Total: %ld.%06ld s \n"
		" Pico memoria residente: %ld KB \n",
		(long)consumo->ru_utime.tv_sec, (long)consumo->ru_utime.tv_usec,
		(long)consumo->ru_stime.tv_sec, (long)consumo->ru_stime.tv_usec,
		(long)cpu_total.tv_sec, (long)cpu_total.tv_usec,
		consumo->ru_maxrss );
}

// Seccion de Seguridad
int restringir_privilegios(void) {
	if(prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
		perror(" Error al configurar privilegios");
		return -1;
	}
	umask(0077);

	return 0;
}

int restringir_directorio(void) {
	const char *carpeta = "estrella_de_la_muerte";
	const char *ruta = "estrella_de_la_muerte/bloque_detencion_AA23";

	if(mkdir(carpeta, 0700) != 0 && errno != EEXIST) {
		perror(" Error al crear estrella de la muerte");
		return -1;
	}

	if(mkdir(ruta, 0700) != 0 && errno != EEXIST) {
		perror(" Error al crear el bloque de detencion AA23");
		return -1;
	}

	if(chdir(ruta) != 0) {
		perror(" Error al ingresar al bloque de detencion AA23");
		return -1;
	}

	if(chroot(".") != 0) {
		if(errno == EPERM) {
			printf(" Aviso: chroot requiere permisos elevados. Trabajando en %s...\n", ruta);
			return 0;
		}
		perror(" Error al aplicar chroot");
		return -1;
	}

	if(chdir("/") != 0) {
		perror(" Error al ubicarse en la nueva raiz");
		return -1;
	}

	return 0;
}

// Seccion de Reloj
void anotar_tiempo(struct timespec *marca) {
	clock_gettime(CLOCK_MONOTONIC, marca);
}

int tiempo_transcurrido(struct timespec inicio, struct timespec actual) {
	int tiempo = (int)(actual.tv_sec - inicio.tv_sec);
	if(actual.tv_nsec < inicio.tv_nsec) {
		tiempo -= 1;
	}
	return tiempo;
}

// Seccion Principal
int main(int argc, char *argv[]) {	//  Convenciones de lenguaje -> argc: cantidad de argumentos, argv: tipo de argumento,
					//  [] vector de char es el equivalente de un string. * es el puntero.
	if(argc < 2) {
		printf(" Error en la carga de argumentos \n");
		return EXIT_FAILURE;
	}

	mensaje_principal();
	fflush(stdout);			// Limpiar salida del buffer de print antes del fork
	sleep(3);

	pid_t proceso = fork();

	if(proceso == -1) {
		perror(" Error en la ejecucion del hijo \n");
		return EXIT_FAILURE;

	} else if(proceso == 0) {
		printf( "\n*********************************************\n"
			" Ejecutando a Luke! Se fuerza es de %d \n"
			"*********************************************\n", getpid() );

		printf(" Configurando parametros de ejecucion... \n");
		if(limitar_recursos() != 0) {
			return EXIT_FAILURE;
		}

		if(restringir_privilegios() != 0){
			return EXIT_FAILURE;
		}

		if(restringir_directorio() != 0) {
			return EXIT_FAILURE;
		}

		printf( " Inyectando código... \n"
			" --- \n" );
		fflush(stdout);

		execvp(argv[1],&argv[1]);	// argv[0] claramente es el programa, argv[1] comando o programa -> &argv adress de vector
		perror(" Error al ejecutar execvp");
		return EXIT_FAILURE;		// Fallback

	} else {
		printf( "\n*********************************************\n"
			" Ejecutando a Darth Vader! \n"
			"*********************************************\n" );

		int status;
		struct rusage consumo;
		struct timespec inicio;
		struct timespec actual;
		int tiempo_maximo = 5;
		int hijo_finalizado = false;
		pid_t resultado_espera = 0;

		anotar_tiempo(&inicio);
		anotar_tiempo(&actual);

		printf(" Esperando a su proceso hijo... \n");
		while(tiempo_transcurrido(inicio, actual) < tiempo_maximo) {
			resultado_espera = wait4(proceso, &status, WNOHANG, &consumo);

			if(resultado_espera == -1) {
				if(errno == EINTR) {
					anotar_tiempo(&actual);
					continue;
				} else {
					perror(" Error al esperar a Luke con wait4");
					return EXIT_FAILURE;
				}
			}

			if(resultado_espera > 0) {
				hijo_finalizado = true;
				break;
			}

			anotar_tiempo(&actual);
			sleep(1);
		}

		printf(" --- \n");
		if(!hijo_finalizado) {
			printf(" Tiempo maximo transcurrido. Terminando la vida de Luke...\n");
			if(kill(proceso, SIGKILL) != 0) {
				perror(" Error al matar a Luke");
			}

			while(wait4(proceso, &status, 0, &consumo) == -1) {
				if (errno != EINTR) {
					perror(" Error al recuperar a Luke tras matarlo");
					return EXIT_FAILURE;
				}
			}
			printf(" Luke ha muerto por SIGKILL\n");
		} else {
			if(WIFEXITED(status)) {
				printf(" Luke finalizo correctamente con codigo %d \n", WEXITSTATUS(status));
			} else if (WIFSIGNALED(status)) {
				printf(" Luke finalizo por la señal %s \n", strsignal(WTERMSIG(status)));
			}
		}

		monitor_recursos(&consumo);
	}

	return EXIT_SUCCESS;
}
