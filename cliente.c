#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>
#include <pthread.h>

#define MAX_TEXTO 256
#define MAX_NOMBRE 50

struct mensaje {
    long mtype;
    char remitente[MAX_NOMBRE];
    char texto[MAX_TEXTO];
    char sala[MAX_NOMBRE];
    key_t cola_personal;
};

int cola_global;
int cola_personal;
char nombre_usuario[MAX_NOMBRE];
char sala_actual[MAX_NOMBRE] = "";

void *recibir_mensajes(void *arg) {
    struct mensaje msg;
    while (1) {
        if (msgrcv(cola_personal, &msg, sizeof(struct mensaje) - sizeof(long), 0, 0) != -1) {
            // Si es mensaje de otro usuario
            if (strcmp(msg.remitente, nombre_usuario) != 0 && msg.mtype == 3) {
                printf("%s dice: %s\n", msg.remitente, msg.texto);
            }
            else if (msg.mtype == 2) {
                printf("%s\n", msg.texto);
            }
        }
    }
    return NULL;
}


int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Uso: %s <usuario>\n", argv[0]);
        exit(1);
    }
    strcpy(nombre_usuario, argv[1]);

    key_t key_global = ftok("/tmp", 'A');
    cola_global = msgget(key_global, 0666);
    if (cola_global == -1) {
        perror("Error al conectar con cola global");
        exit(1);
    }

    key_t key_personal = ftok("/tmp", getpid());
    cola_personal = msgget(key_personal, IPC_CREAT | 0666);
    if (cola_personal == -1) {
        perror("Error al crear cola personal");
        exit(1);
    }

    pthread_t hilo;
    pthread_create(&hilo, NULL, recibir_mensajes, NULL);

    printf("Bienvenido, %s. Usa 'join <sala>' para unirte.\n", nombre_usuario);

    struct mensaje msg;
    char comando[MAX_TEXTO];

    while (1) {
        fgets(comando, MAX_TEXTO, stdin);
        comando[strcspn(comando, "\n")] = '\0';

        if (strncmp(comando, "join ", 5) == 0) {
            sscanf(comando, "join %s", sala_actual);

            msg.mtype = 1;
            strcpy(msg.remitente, nombre_usuario);
            strcpy(msg.sala, sala_actual);
            strcpy(msg.texto, "");
            msg.cola_personal = key_personal;

            if (msgsnd(cola_global, &msg, sizeof(struct mensaje) - sizeof(long), 0) == -1) {
                perror("Error al enviar JOIN");
            }

        } else if (strlen(comando) > 0) {
            if (strlen(sala_actual) == 0) {
                printf("No estás en ninguna sala.\n");
                continue;
            }

            msg.mtype = 3;
            strcpy(msg.remitente, nombre_usuario);
            strcpy(msg.sala, sala_actual);
            strcpy(msg.texto, comando);
            msg.cola_personal = key_personal;

            if (msgsnd(cola_global, &msg, sizeof(struct mensaje) - sizeof(long), 0) == -1) {
                perror("Error al enviar MSG");
            }
        }
    }
    return 0;
}
