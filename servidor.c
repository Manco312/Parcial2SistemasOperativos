// servidor.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>

#define MAX_SALAS 10
#define MAX_USUARIOS_POR_SALA 20
#define MAX_TEXTO 256
#define MAX_NOMBRE 50

// Mensaje general
struct mensaje {
    long mtype;
    char remitente[MAX_NOMBRE];
    char texto[MAX_TEXTO];
    char sala[MAX_NOMBRE];
    key_t cola_personal; // clave de la cola personal del cliente
};

// Estructura de sala
struct sala {
    char nombre[MAX_NOMBRE];
    int num_usuarios;
    char usuarios[MAX_USUARIOS_POR_SALA][MAX_NOMBRE];
    int colas_usuarios[MAX_USUARIOS_POR_SALA]; // IDs de colas personales
};

struct sala salas[MAX_SALAS];
int num_salas = 0;

// Crear sala (devuelve índice)
int crear_sala(const char *nombre) {
    if (num_salas >= MAX_SALAS) return -1;
    strncpy(salas[num_salas].nombre, nombre, MAX_NOMBRE-1);
    salas[num_salas].nombre[MAX_NOMBRE-1] = '\0';
    salas[num_salas].num_usuarios = 0;
    num_salas++;
    return num_salas - 1;
}

// Buscar sala por nombre (devuelve índice o -1)
int buscar_sala(const char *nombre) {
    for (int i = 0; i < num_salas; i++) {
        if (strcmp(salas[i].nombre, nombre) == 0) return i;
    }
    return -1;
}

// Eliminar sala (por índice) desplazando el array
void eliminar_sala_por_indice(int indice) {
    if (indice < 0 || indice >= num_salas) return;
    for (int k = indice; k < num_salas - 1; k++) {
        salas[k] = salas[k+1]; // asignación de struct (está bien)
    }
    num_salas--;
}

// Eliminar usuario de todas las salas (si está en alguna)
void eliminar_usuario_de_todas_las_salas(const char *usuario) {
    for (int i = 0; i < num_salas; i++) {
        struct sala *s = &salas[i];
        for (int j = 0; j < s->num_usuarios; j++) {
            if (strcmp(s->usuarios[j], usuario) == 0) {
                // desplazar hacia la izquierda
                for (int k = j; k < s->num_usuarios - 1; k++) {
                    strncpy(s->usuarios[k], s->usuarios[k+1], MAX_NOMBRE);
                    s->colas_usuarios[k] = s->colas_usuarios[k+1];
                }
                s->num_usuarios--;
                j--; // revisar nuevo elemento en esta posición
            }
        }
        // si la sala quedó vacía, eliminarla
        if (s->num_usuarios == 0) {
            eliminar_sala_por_indice(i);
            i--; // volver a verificar la misma posición (se desplazó)
        }
    }
}

// Agregar usuario a sala (si ya existe en esa sala, actualiza su cola)
int agregar_usuario_a_sala(int indice_sala, const char *usuario, int cola_usuario) {
    if (indice_sala < 0 || indice_sala >= num_salas) return -1;
    struct sala *s = &salas[indice_sala];

    // Si ya existe en esta sala, actualizar su cola
    for (int i = 0; i < s->num_usuarios; i++) {
        if (strcmp(s->usuarios[i], usuario) == 0) {
            s->colas_usuarios[i] = cola_usuario;
            return 0;
        }
    }

    if (s->num_usuarios >= MAX_USUARIOS_POR_SALA) return -1;

    strncpy(s->usuarios[s->num_usuarios], usuario, MAX_NOMBRE-1);
    s->usuarios[s->num_usuarios][MAX_NOMBRE-1] = '\0';
    s->colas_usuarios[s->num_usuarios] = cola_usuario;
    s->num_usuarios++;
    return 0;
}

// Enviar mensaje a todos en la sala, excepto al remitente
void enviar_a_todos_en_sala(int indice_sala, struct mensaje *msg) {
    if (indice_sala < 0 || indice_sala >= num_salas) return;

    struct sala *s = &salas[indice_sala];
    for (int i = 0; i < s->num_usuarios; i++) {
        // evitar enviar al remitente
        if (strcmp(s->usuarios[i], msg->remitente) == 0) continue;

        int cola_dest = s->colas_usuarios[i];
        if (cola_dest <= 0) continue;

        if (msgsnd(cola_dest, msg, sizeof(struct mensaje) - sizeof(long), 0) == -1) {
            perror("Error al enviar mensaje al usuario");
        }
    }
}

int main() {
    key_t key_global = ftok("/tmp", 'A');
    int cola_global = msgget(key_global, IPC_CREAT | 0666);
    if (cola_global == -1) {
        perror("Error al crear cola global");
        exit(1);
    }

    printf("Servidor iniciado...\n");

    struct mensaje msg;
    while (1) {
        ssize_t r = msgrcv(cola_global, &msg, sizeof(struct mensaje) - sizeof(long), 0, 0);
        if (r == -1) {
            perror("Error al recibir mensaje");
            continue;
        }

        if (msg.mtype == 1) { // JOIN
            // normalizar nombre de sala (quitar \n si viene)
            msg.sala[strcspn(msg.sala, "\n")] = '\0';

            printf("JOIN de %s en sala %s\n", msg.remitente, msg.sala);

            // abrir la cola personal del usuario (key enviada en cola_personal)
            int cola_usuario = msgget(msg.cola_personal, 0666);
            if (cola_usuario == -1) {
                perror("Error al abrir cola personal");
                continue;
            }

            // remover al usuario de cualquier sala anterior
            eliminar_usuario_de_todas_las_salas(msg.remitente);

            // buscar o crear la sala destino (después de eliminar)
            int indice = buscar_sala(msg.sala);
            if (indice == -1) {
                indice = crear_sala(msg.sala);
                if (indice == -1) {
                    fprintf(stderr, "No se pueden crear más salas\n");
                    continue;
                }
                printf("Sala creada: %s\n", msg.sala);
            }

            if (agregar_usuario_a_sala(indice, msg.remitente, cola_usuario) == 0) {
                printf("Usuario %s agregado a sala %s\n", msg.remitente, msg.sala);
                // confirmación (enviar a la cola personal)
                struct mensaje confirm;
                confirm.mtype = 2;
                strncpy(confirm.remitente, "Servidor", MAX_NOMBRE-1);
                confirm.remitente[MAX_NOMBRE-1] = '\0';
                snprintf(confirm.texto, MAX_TEXTO, "Te has unido a la sala: %s", msg.sala);
                // no hace falta llenar confirm.sala ni confirm.cola_personal
                if (msgsnd(cola_usuario, &confirm, sizeof(struct mensaje) - sizeof(long), 0) == -1) {
                    perror("Error al enviar confirmación");
                }
            } else {
                fprintf(stderr, "No se pudo agregar %s a %s (sala llena o error)\n", msg.remitente, msg.sala);
            }

        } else if (msg.mtype == 3) { // MSG normal
            msg.sala[strcspn(msg.sala, "\n")] = '\0';
            int indice = buscar_sala(msg.sala);
            if (indice != -1) {
                printf("[%s][%s]: %s\n", msg.sala, msg.remitente, msg.texto);
                enviar_a_todos_en_sala(indice, &msg);
            } else {
                fprintf(stderr, "Mensaje para sala inexistente: %s\n", msg.sala);
            }
        } else {
            // tipos no esperados
            fprintf(stderr, "Tipo de mensaje no manejado: %ld\n", msg.mtype);
        }
    }
    return 0;
}
