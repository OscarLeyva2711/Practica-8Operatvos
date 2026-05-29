#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

typedef struct Process {
    char name[100];
    int burst;
    int id;
    int size;
    char state[15];     // "new", "ready", "terminated"
    struct Process *next;
} Process_t;

typedef struct Bloque {
    int direccionBase;
    Process_t *procesoAlojado;
    int tamano;
    bool estado; // true = ocupado, false = libre
    struct Bloque *siguiente;
} Bloque_t;

void mkProcessFunction(char *name, int burst, int size, int id, Process_t **head);
Process_t* findByID(Process_t **head, int id);
void insertFinal(Process_t **head, Process_t *aux);
void lstProcessFunction(Process_t **head);
void allocFunction(Process_t **head, int id, char *estrategia, Bloque_t **memoria);
void freeFunction(Process_t **head, int id, Bloque_t **memoria);
void mstatusFunction(Bloque_t **memoria);
void compactFunction(Bloque_t **memoria, int memoriaTotal);

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Uso: %s <memoria>\n", argv[0]);
        return 1;
    }

    int memoriaTotal = atoi(argv[1]);
    if (memoriaTotal <= 0) {
        printf("Error: el tamano de memoria debe ser un entero positivo\n");
        return 1;
    }

    // Inicializacion del bloque principal de la memoria
    Bloque_t *memoria = malloc(sizeof(Bloque_t));
    memoria->direccionBase = 0;
    memoria->tamano = memoriaTotal;
    memoria->estado = false;
    memoria->procesoAlojado = NULL;
    memoria->siguiente = NULL;

    Process_t *head = NULL;
    char opcion[100];

    while (1) {
        printf(">");
        if (fgets(opcion, sizeof(opcion), stdin) == NULL) break;
        
        opcion[strcspn(opcion, "\n")] = '\0';
        
        char *args[10];
        int argc_cmd = 0;
        char *token = strtok(opcion, " ");

        while (token != NULL && argc_cmd < 10) {
            args[argc_cmd++] = token;
            token = strtok(NULL, " ");
        }

        if (argc_cmd == 0) continue;
        char *comando = args[0];

        if (strcmp(comando, "exit") == 0) {
            break;
        } else if (strcmp(comando, "mkprocess") == 0) {
            if (argc_cmd < 4) {
                printf("Uso: mkprocess <id> <burst> <size>\n");
                continue;
            }
            int id    = atoi(args[1]);
            int burst = atoi(args[2]);
            int size  = atoi(args[3]);

            if (id <= 0 || burst <= 0 || size <= 0) {
                printf("Error: Argumentos deben ser enteros positivos\n");
            } else if (findByID(&head, id) != NULL) {
                printf("Error: ya existe un proceso con id %d\n", id);
            } else {
                char autoName[20];
                snprintf(autoName, sizeof(autoName), "P%d", id);
                mkProcessFunction(autoName, burst, size, id, &head);
            }
        } else if (strcmp(comando, "lsprocess") == 0) {
            lstProcessFunction(&head);
        } else if (strcmp(comando, "alloc") == 0) {
            if (argc_cmd < 3) {
                printf("Uso: alloc <id> <estrategia>\n");
            } else {
                int id = atoi(args[1]);
                allocFunction(&head, id, args[2], &memoria);
            }
        } else if (strcmp(comando, "free") == 0) {
            if (argc_cmd < 2) {
                printf("Uso: free <id>\n");
            } else {
                int id = atoi(args[1]);
                freeFunction(&head, id, &memoria);
            }
        } else if (strcmp(comando, "mstatus") == 0) {
            mstatusFunction(&memoria);
        } else if (strcmp(comando, "compact") == 0) {
            compactFunction(&memoria, memoriaTotal);
        } else {
            printf("Comando no reconocido en modulo de memoria.\n");
        }
    }
    return 0;
}

void mkProcessFunction(char *name, int burst, int size, int id, Process_t **head) {
    Process_t *node = malloc(sizeof(Process_t));
    strncpy(node->name, name, sizeof(node->name) - 1);
    node->name[sizeof(node->name) - 1] = '\0';
    node->burst = burst;
    node->id = id;
    node->size = size;
    strcpy(node->state, "new");
    node->next = NULL;
    insertFinal(head, node);
    printf("Process %s created with id %d state new\n", name, id);
}

Process_t* findByID(Process_t **head, int id) {
    Process_t *rec = *head;
    while (rec != NULL) {
        if (rec->id == id) return rec;
        rec = rec->next;
    }
    return NULL;
}

void insertFinal(Process_t **head, Process_t *aux) {
    if (*head == NULL) { *head = aux; return; }
    Process_t *rec = *head;
    while (rec->next != NULL) rec = rec->next;
    rec->next = aux;
}

void lstProcessFunction(Process_t **head) {
    if (*head == NULL) { printf("Empty list\n"); return; }
    Process_t *rec = *head;
    printf("ID | NAME | BURST | SIZE | STATE\n");
    while (rec != NULL) {
        printf("%d %s %d %d %s\n", rec->id, rec->name, rec->burst, rec->size, rec->state);
        rec = rec->next;
    }
}

void allocFunction(Process_t **head, int id, char *estrategia, Bloque_t **memoria) {
    Process_t *proc = findByID(head, id);
    if (proc == NULL) { printf("Process %d not found\n", id); return; }
    if (strcmp(proc->state, "ready") == 0) { printf("Process %d ya en memoria\n", id); return; }
    if (strcmp(proc->state, "new") != 0) { printf("Process %d no esta en estado new\n", id); return; }

    char est[20];
    strncpy(est, estrategia, sizeof(est) - 1);
    est[sizeof(est) - 1] = '\0';
    for (int i = 0; est[i]; i++) est[i] = tolower((unsigned char)est[i]);

    int tamano = proc->size;
    Bloque_t *bloque = NULL;

    if (strcmp(est, "firstfit") == 0) {
        Bloque_t *actual = *memoria;
        while (actual != NULL) {
            if (!actual->estado && actual->tamano >= tamano) {
                bloque = actual;
                break;
            }
            actual = actual->siguiente;
        }
    } else if (strcmp(est, "worstfit") == 0) {
        Bloque_t *actual = *memoria;
        while (actual != NULL) {
            if (!actual->estado && actual->tamano >= tamano)
                if (bloque == NULL || actual->tamano > bloque->tamano)
                    bloque = actual;
            actual = actual->siguiente;
        }
    } else if (strcmp(est, "bestfit") == 0) {
        Bloque_t *actual = *memoria;
        while (actual != NULL) {
            if (!actual->estado && actual->tamano >= tamano)
                if (bloque == NULL || actual->tamano < bloque->tamano)
                    bloque = actual;
            actual = actual->siguiente;
        }
    } else {
        printf("Estrategia invalida.\n");
        return;
    }

    if (bloque == NULL) {
        printf("No hay espacio disponible para proceso %d (size: %d)\n", id, tamano);
        return;
    }

    int sobrante = bloque->tamano - tamano;
    if (sobrante > 0) {
        Bloque_t *nuevo = malloc(sizeof(Bloque_t));
        nuevo->direccionBase = bloque->direccionBase + tamano;
        nuevo->tamano = sobrante;
        nuevo->estado = false;
        nuevo->procesoAlojado = NULL;
        nuevo->siguiente = bloque->siguiente;
        bloque->siguiente = nuevo;
    }

    bloque->tamano = tamano;
    bloque->estado = true;
    bloque->procesoAlojado = proc;
    strcpy(proc->state, "ready");
    printf("Process %d loaded to memory at base %d\n", id, bloque->direccionBase);
}

void freeFunction(Process_t **head, int id, Bloque_t **memoria) {
    Process_t *proc = findByID(head, id);
    if (proc == NULL) { printf("Process %d not found\n", id); return; }

    Bloque_t *actual = *memoria;
    while (actual != NULL) {
        if (actual->estado && actual->procesoAlojado != NULL && actual->procesoAlojado->id == id) {
            strcpy(actual->procesoAlojado->state, "new");
            actual->estado = false;
            actual->procesoAlojado = NULL;
            printf("Process %d freed from memory\n", id);
            return;
        }
        actual = actual->siguiente;
    }
    printf("Process %d not found in memory\n", id);
}

void mstatusFunction(Bloque_t **memoria) {
    Bloque_t *actual = *memoria;
    printf("~~~ Memory Status ~~~\n");
    while (actual != NULL) {
        printf("Base: %d | Limit: %d | Size: %d | ",
            actual->direccionBase,
            actual->direccionBase + actual->tamano - 1,
            actual->tamano);
        if (actual->estado)
            printf("Occupied by: %s\n", actual->procesoAlojado->name);
        else
            printf("Free\n");
        actual = actual->siguiente;
    }
    printf("~~~~~~~~~~~~~~~~~~~~~\n");
}

void compactFunction(Bloque_t **memoria, int memoriaTotal) {
    int direccion = 0;
    Bloque_t *actual = *memoria;
    while (actual != NULL) {
        if (actual->estado) {
            actual->direccionBase = direccion;
            direccion += actual->tamano;
        }
        actual = actual->siguiente;
    }

    Bloque_t **ptr = memoria;
    while (*ptr != NULL) {
        if (!(*ptr)->estado) {
            Bloque_t *temp = *ptr;
            *ptr = (*ptr)->siguiente;
            free(temp);
        } else {
            ptr = &(*ptr)->siguiente;
        }
    }

    int memoriaUsada = 0;
    actual = *memoria;
    Bloque_t *ultimo = NULL;
    while (actual != NULL) {
        memoriaUsada += actual->tamano;
        ultimo = actual;
        actual = actual->siguiente;
    }

    int libreRestante = memoriaTotal - memoriaUsada;
    if (libreRestante > 0) {
        Bloque_t *libre = malloc(sizeof(Bloque_t));
        libre->direccionBase = memoriaUsada;
        libre->tamano = libreRestante;
        libre->estado = false;
        libre->procesoAlojado = NULL;
        libre->siguiente = NULL;
        if (ultimo != NULL)
            ultimo->siguiente = libre;
        else
            *memoria = libre;
    }
    printf("Memory compacted\n");
}