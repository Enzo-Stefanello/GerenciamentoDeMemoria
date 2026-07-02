#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

//------------ Circular-Fit / Particionamento Variavel -------------------
typedef struct Bloco {
    char id;            // ID do processo (ou ' ' para livre)
    int tam;            // Tamanho em KB
    int end_ini;        // Endereco inicial
    bool alocado;       // True se alocado, False se livre
    struct Bloco *prox; // Proximo bloco na lista
    struct Bloco *ant;  // Bloco anterior na lista
} Bloco;

Bloco *primeiro = NULL;
Bloco *ultimo_alocado = NULL;

// Cria um novo bloco
Bloco* criar_bloco(char id, int tam, int end_ini, bool alocado) {
    Bloco *novo = (Bloco *)malloc(sizeof(Bloco));
    if (novo == NULL) {
        perror("Erro ao alocar memoria para o bloco");
        exit(EXIT_FAILURE);
    }

    novo->id = id;
    novo->tam = tam;
    novo->end_ini = end_ini;
    novo->alocado = alocado;
    novo->prox = NULL;
    novo->ant = NULL;

    return novo;
}

// Inicializa a memoria com um unico bloco grande e livre
void iniciar_memoria(int tam_total) {
    if (tam_total <= 0) {
        printf("Erro: O tamanho da memoria deve ser positivo.\n");
        exit(EXIT_FAILURE);
    }

    primeiro = criar_bloco(' ', tam_total, 0, false);
    primeiro->prox = primeiro;
    primeiro->ant = primeiro;
    ultimo_alocado = primeiro;

    printf("Memoria inicializada com %d KB.\n", tam_total);
}

void mostrar_memoria() {
    printf("\n--- Estado da Memoria ---\n");

    if (primeiro == NULL) {
        printf("Memoria vazia.\n");
        return;
    }

    Bloco *atual = primeiro;

    printf("|");
    do {
        printf(" %d KB ", atual->tam);

        if (atual->alocado) {
            printf("(Proc %c) ", atual->id);
        } else {
            printf("(Livre) ");
        }

        printf("End: %d |", atual->end_ini);
        atual = atual->prox;
    } while (atual != primeiro);

    printf("\n");
    printf("-------------------------\n");

    printf("\n--- Blocos Livres Contiguos ---\n");

    Bloco *p_atual = primeiro;
    int contador_contiguos_livres = 0;

    do {
        if (!p_atual->alocado) {
            Bloco *inicio_sequencia = p_atual;
            int tamanho_total_sequencia = 0;
            int num_blocos_na_sequencia = 0;

            Bloco *temp = inicio_sequencia;

            do {
                if (!temp->alocado) {
                    tamanho_total_sequencia += temp->tam;
                    num_blocos_na_sequencia++;
                    temp = temp->prox;
                } else {
                    break;
                }
            } while (temp != primeiro && temp != inicio_sequencia);

            if (num_blocos_na_sequencia > 0) {
                contador_contiguos_livres++;
                printf(
                    "Sequencia %d: %d KB livres (comeca em End: %d)\n",
                    contador_contiguos_livres,
                    tamanho_total_sequencia,
                    inicio_sequencia->end_ini
                );
            }

            p_atual = temp;
        } else {
            p_atual = p_atual->prox;
        }
    } while (p_atual != primeiro);

    if (contador_contiguos_livres == 0) {
        printf("Nenhum bloco livre contiguo encontrado.\n");
    }

    printf("-----------------------------------\n");
}

// Junta blocos livres adjacentes no particionamento variavel
void coalescer_blocos_livres() {
    if (primeiro == NULL) {
        return;
    }

    bool houve_juncao;

    do {
        houve_juncao = false;
        Bloco *atual = primeiro;

        do {
            Bloco *proximo = atual->prox;

            if (proximo != primeiro &&
                !atual->alocado &&
                !proximo->alocado &&
                atual->end_ini + atual->tam == proximo->end_ini) {

                atual->tam += proximo->tam;
                atual->prox = proximo->prox;
                proximo->prox->ant = atual;

                if (ultimo_alocado == proximo) {
                    ultimo_alocado = atual;
                }

                free(proximo);
                houve_juncao = true;
                break;
            }

            atual = atual->prox;
        } while (atual != primeiro);
    } while (houve_juncao);
}

// Aloca memoria usando a politica Circular-Fit
void alocar_memoria_circular(char id_proc, int tam_req) {
    printf("\nRequisicao: IN(%c, %d) - Circular-Fit\n", id_proc, tam_req);

    if (primeiro == NULL) {
        printf("Erro: Memoria nao inicializada.\n");
        return;
    }

    Bloco *busca_atual = ultimo_alocado;
    Bloco *bloco_encontrado = NULL;
    int nos_verificados = 0;
    int total_nos = 0;

    Bloco *temp = primeiro;

    do {
        total_nos++;
        temp = temp->prox;
    } while (temp != primeiro);

    while (nos_verificados < total_nos) {
        if (!busca_atual->alocado && busca_atual->tam >= tam_req) {
            bloco_encontrado = busca_atual;
            break;
        }

        busca_atual = busca_atual->prox;
        nos_verificados++;
    }

    if (bloco_encontrado != NULL) {
        if (bloco_encontrado->tam == tam_req) {
            bloco_encontrado->id = id_proc;
            bloco_encontrado->alocado = true;
            printf("Alocado %d KB para o processo %c (encaixe perfeito).\n", tam_req, id_proc);
        } else {
            Bloco *novo_bloco_livre = criar_bloco(
                ' ',
                bloco_encontrado->tam - tam_req,
                bloco_encontrado->end_ini + tam_req,
                false
            );

            novo_bloco_livre->prox = bloco_encontrado->prox;
            novo_bloco_livre->ant = bloco_encontrado;
            bloco_encontrado->prox->ant = novo_bloco_livre;
            bloco_encontrado->prox = novo_bloco_livre;

            bloco_encontrado->id = id_proc;
            bloco_encontrado->tam = tam_req;
            bloco_encontrado->alocado = true;

            printf("Alocado %d KB para o processo %c (bloco dividido).\n", tam_req, id_proc);
        }

        ultimo_alocado = bloco_encontrado;
    } else {
        printf("ESPACO INSUFICIENTE DE MEMORIA para o processo %c.\n", id_proc);
    }

    mostrar_memoria();
}

// Libera memoria de um processo
void liberar_memoria(char id_proc) {
    printf("\nRequisicao: OUT(%c)\n", id_proc);

    if (primeiro == NULL) {
        printf("Erro: Memoria nao inicializada.\n");
        return;
    }

    Bloco *atual = primeiro;
    Bloco *bloco_liberado = NULL;

    do {
        if (atual->id == id_proc && atual->alocado) {
            atual->alocado = false;
            atual->id = ' ';
            bloco_liberado = atual;
            printf("Memoria liberada para o processo %c.\n", id_proc);
            break;
        }

        atual = atual->prox;
    } while (atual != primeiro);

    if (bloco_liberado == NULL) {
        printf("Processo %c nao encontrado na memoria.\n", id_proc);
    } else {
        coalescer_blocos_livres();
    }

    mostrar_memoria();
}

// Processa requisicoes de arquivo para Circular-Fit
void processar_requisicoes_arquivo(const char *nome_arquivo) {
    FILE *arquivo = fopen(nome_arquivo, "r");

    if (arquivo == NULL) {
        perror("Erro ao abrir o arquivo de requisicoes");
        return;
    }

    char linha[100];
    char id_processo;
    int tamanho;

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        linha[strcspn(linha, "\n")] = 0;

        if (sscanf(linha, "IN(%c,%d)", &id_processo, &tamanho) == 2 ||
            sscanf(linha, "IN(%c, %d)", &id_processo, &tamanho) == 2) {
            alocar_memoria_circular(id_processo, tamanho);
        } else if (sscanf(linha, "OUT(%c)", &id_processo) == 1) {
            liberar_memoria(id_processo);
        } else {
            printf("Linha invalida no arquivo: %s\n", linha);
        }
    }

    fclose(arquivo);
}

// Libera toda a memoria alocada dinamicamente
void limpar_memoria() {
    if (primeiro == NULL) {
        return;
    }

    Bloco *atual = primeiro->prox;

    while (atual != primeiro) {
        Bloco *temp = atual;
        atual = atual->prox;
        free(temp);
    }

    free(primeiro);
    primeiro = NULL;
    ultimo_alocado = NULL;

    printf("\nMemoria limpa.\n");
}

void Runcircularfit(int tam_total_memoria) {
    iniciar_memoria(tam_total_memoria);
    processar_requisicoes_arquivo("entrada.txt");
    limpar_memoria();
}

//------------ Worst-Fit -------------------
void alocar_memoria_worst_fit(char id_proc, int tam_req) {
    printf("\nRequisicao: IN(%c, %d) - Worst-Fit\n", id_proc, tam_req);

    if (primeiro == NULL) {
        printf("Erro: Memoria nao inicializada.\n");
        return;
    }

    Bloco *atual = primeiro;
    Bloco *bloco_worst_fit = NULL;
    int maior_tam_livre = -1;

    do {
        if (!atual->alocado && atual->tam >= tam_req) {
            if (atual->tam > maior_tam_livre) {
                maior_tam_livre = atual->tam;
                bloco_worst_fit = atual;
            }
        }

        atual = atual->prox;
    } while (atual != primeiro);

    if (bloco_worst_fit != NULL) {
        if (bloco_worst_fit->tam == tam_req) {
            bloco_worst_fit->id = id_proc;
            bloco_worst_fit->alocado = true;
            printf("Alocado %d KB para o processo %c (encaixe perfeito no maior bloco).\n", tam_req, id_proc);
        } else {
            Bloco *novo_bloco_livre = criar_bloco(
                ' ',
                bloco_worst_fit->tam - tam_req,
                bloco_worst_fit->end_ini + tam_req,
                false
            );

            novo_bloco_livre->prox = bloco_worst_fit->prox;
            novo_bloco_livre->ant = bloco_worst_fit;
            bloco_worst_fit->prox->ant = novo_bloco_livre;
            bloco_worst_fit->prox = novo_bloco_livre;

            bloco_worst_fit->id = id_proc;
            bloco_worst_fit->tam = tam_req;
            bloco_worst_fit->alocado = true;

            printf(
                "Alocado %d KB para o processo %c (maior bloco dividido, %d KB restantes).\n",
                tam_req,
                id_proc,
                novo_bloco_livre->tam
            );
        }
    } else {
        printf("ESPACO INSUFICIENTE DE MEMORIA para o processo %c.\n", id_proc);
    }

    mostrar_memoria();
}

void processar_requisicoes_arquivo_worst_fit(const char *nome_arquivo) {
    FILE *arquivo = fopen(nome_arquivo, "r");

    if (arquivo == NULL) {
        perror("Erro ao abrir o arquivo de requisicoes");
        return;
    }

    char linha[100];
    char id_processo;
    int tamanho;

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        linha[strcspn(linha, "\n")] = 0;

        if (sscanf(linha, "IN(%c,%d)", &id_processo, &tamanho) == 2 ||
            sscanf(linha, "IN(%c, %d)", &id_processo, &tamanho) == 2) {
            alocar_memoria_worst_fit(id_processo, tamanho);
        } else if (sscanf(linha, "OUT(%c)", &id_processo) == 1) {
            liberar_memoria(id_processo);
        } else {
            printf("Linha invalida no arquivo: %s\n", linha);
        }
    }

    fclose(arquivo);
}

void Runworst_fit(int tam_mem) {
    iniciar_memoria(tam_mem);
    processar_requisicoes_arquivo_worst_fit("entrada.txt");
    limpar_memoria();
}

//------------- BUDDY -------------------
int tam_mem;

// Estrutura de bloco de memoria do Buddy
typedef struct BlockBuddy {
    int inicio;
    int tam;
    int status;          // 1 livre, 0 alocado
    char pid[10];
    int tam_pedido;
    char lado;
    struct BlockBuddy* next;
} BlockBuddy;

// Cria e inicializa o primeiro bloco do Buddy
BlockBuddy* InitBlock(int tam_total) {
    BlockBuddy* Block = malloc(sizeof(BlockBuddy));

    if (Block == NULL) {
        perror("Erro ao alocar memoria para o bloco Buddy");
        exit(EXIT_FAILURE);
    }

    Block->inicio = 0;
    Block->tam = tam_total;
    Block->lado = '-';
    Block->status = 1;
    strcpy(Block->pid, "");
    Block->tam_pedido = 0;
    Block->next = NULL;

    return Block;
}

// Divide recursivamente o bloco ate chegar no tamanho desejado
void SplitBlock(BlockBuddy* Block, int target) {
    while (Block->tam / 2 >= target) {
        BlockBuddy* buddy = malloc(sizeof(BlockBuddy));

        if (buddy == NULL) {
            perror("Erro ao alocar memoria para o bloco Buddy");
            exit(EXIT_FAILURE);
        }

        buddy->tam = Block->tam / 2;
        buddy->inicio = Block->inicio + buddy->tam;
        buddy->status = 1;
        strcpy(buddy->pid, "");
        buddy->tam_pedido = 0;
        buddy->lado = 'R';
        buddy->next = Block->next;

        Block->tam = buddy->tam;
        Block->next = buddy;
        Block->lado = 'L';

        printf(
            "Dividindo Block de %d KB em %d L e %d R\n",
            Block->tam * 2,
            Block->tam,
            buddy->tam
        );
    }
}

// Aloca memoria usando Buddy
int AllocBlock(BlockBuddy* head, char* pid, int tam_req) {
    int tam_alocado = 1;

    while (tam_alocado < tam_req) {
        tam_alocado <<= 1;
    }

    BlockBuddy* atual = head;

    while (atual) {
        if (atual->status && atual->tam > tam_alocado) {
            SplitBlock(atual, tam_alocado);
        }

        if (atual->status && atual->tam == tam_alocado) {
            atual->status = 0;
            atual->tam_pedido = tam_req;
            strcpy(atual->pid, pid);

            printf(
                "> Alocando %s com tamanho %d para Block [%d %c]\n",
                pid,
                tam_req,
                atual->tam,
                atual->lado
            );

            return atual->inicio;
        }

        atual = atual->next;
    }

    printf("ESPACO INSUFICIENTE DE MEMORIA\n");
    return -1;
}

// Libera memoria associada a um processo e tenta juntar blocos
void FreeBlock(BlockBuddy *head, char *pid) {
    BlockBuddy *atual = head;
    int encontrado = 0;

    while (atual) {
        if (!atual->status && strcmp(atual->pid, pid) == 0) {
            atual->status = 1;
            atual->tam_pedido = 0;
            strcpy(atual->pid, "");
            encontrado = 1;
            printf("Memoria liberada para o processo %s.\n", pid);
            break;
        }

        atual = atual->next;
    }

    if (!encontrado) {
        printf("Processo %s nao encontrado na memoria.\n", pid);
        return;
    }

    atual = head;

    while (atual && atual->next) {
        if (atual->status &&
            atual->next->status &&
            atual->tam == atual->next->tam &&
            atual->inicio % (2 * atual->tam) == 0) {
            atual->tam *= 2;

            BlockBuddy *temp = atual->next;
            atual->next = temp->next;
            free(temp);

            atual = head;
            continue;
        }

        atual = atual->next;
    }
}

// Calcula fragmentacao interna
int InnerFrag(BlockBuddy* head) {
    int frag = 0;

    while (head) {
        if (!head->status && head->tam_pedido > 0) {
            frag += head->tam - head->tam_pedido;
        }

        head = head->next;
    }

    return frag;
}

void PrintBuddy(BlockBuddy* head) {
    printf("-----------------------------------------------------------------------\n");
    printf("Path:                        Size:      Allocated (PID): Int. Frag.\n");
    printf("-----------------------------------------------------------------------\n");

    BlockBuddy* current = head;
    int total_allocated = 0;
    int total_frag = 0;
    int total_memory = 0;

    while (current) {
        int path_start = current->inicio;
        int path_size = current->tam;
        char path[256] = "";
        char seg[32];
        int rev[10];
        int depth = 0;

        while (path_size < tam_mem) {
            int parent_size = path_size * 2;
            int is_left = (path_start % parent_size == 0);

            rev[depth++] = is_left;
            path_size = parent_size;

            if (!is_left) {
                path_start = path_start - path_size / 2;
            }
        }

        int tmp_size = tam_mem;

        for (int i = depth - 1; i >= 0; i--) {
            tmp_size /= 2;
            snprintf(seg, sizeof(seg), "%d%s -> ", tmp_size, rev[i] ? "L" : "R");
            strcat(path, seg);
        }

        int len = strlen(path);

        if (len >= 4) {
            path[len - 4] = '\0';
        }

        char size_str[16];
        snprintf(size_str, sizeof(size_str), "%d KB", current->tam);

        total_memory += current->tam;

        char alloc_str[32] = "-";
        char frag_str[16] = "-";

        if (!current->status) {
            snprintf(alloc_str, sizeof(alloc_str), "%d KB (%s)", current->tam_pedido, current->pid);
            snprintf(frag_str, sizeof(frag_str), "%d KB", current->tam - current->tam_pedido);

            total_allocated += current->tam_pedido;
            total_frag += current->tam - current->tam_pedido;
        }

        printf("%-27s %-10s %-17s %s\n", path, size_str, alloc_str, frag_str);

        current = current->next;
    }

    printf("-----------------------------------------------------------------------\n");
    printf("Total                       %3d KB      %3d KB           %d KB\n", total_memory, total_allocated, total_frag);
    printf("-----------------------------------------------------------------------\n");
    printf("\n\n");
}

// Executa um comando lido da entrada
void execBuddy(BlockBuddy* memoria, const char* linha) {
    char pid[10];
    int tam;

    if (sscanf(linha, "IN(%9[^,],%d)", pid, &tam) == 2 ||
        sscanf(linha, "IN(%9[^,], %d)", pid, &tam) == 2) {
        printf("> Requisicao: IN(%s, %d)\n", pid, tam);
        AllocBlock(memoria, pid, tam);
    } else if (sscanf(linha, "OUT(%9[^)])", pid) == 1) {
        printf("> Requisicao: OUT(%s)\n", pid);
        FreeBlock(memoria, pid);
    } else {
        printf("> Linha invalida: %s\n", linha);
    }

    PrintBuddy(memoria);
}

void liberar_buddy(BlockBuddy* head) {
    BlockBuddy* atual = head;

    while (atual) {
        BlockBuddy* temp = atual;
        atual = atual->next;
        free(temp);
    }
}

// Roda o particionamento Buddy
void Runbuddy(int tam_memoria) {
    BlockBuddy* memoria = InitBlock(tam_memoria);
    FILE* arq = fopen("entrada.txt", "r");

    if (!arq) {
        perror("Erro ao abrir entrada.txt");
        liberar_buddy(memoria);
        return;
    }

    char linha[50];

    while (fgets(linha, sizeof(linha), arq)) {
        linha[strcspn(linha, "\n")] = 0;
        execBuddy(memoria, linha);
    }

    fclose(arq);

    printf("Fragmentacao interna total: %d KB\n", InnerFrag(memoria));

    liberar_buddy(memoria);
}

// Leitura segura de numeros inteiros no menu
int ler_inteiro(const char *mensagem) {
    char linha[100];
    int valor;

    while (1) {
        printf("%s", mensagem);

        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            printf("Erro ao ler entrada.\n");
            continue;
        }

        if (sscanf(linha, "%d", &valor) == 1) {
            return valor;
        }

        printf("Entrada invalida. Digite apenas numeros.\n\n");
    }
}

// Funcao principal
int main() {
    int tipo_part;
    int politica = 0;
    int menu = 1;

    while (menu == 1) {
        printf("Escolha o tipo de gerenciamento de memoria:\n");
        printf("1 - Particionamento Variavel\n");
        printf("2 - Sistema Buddy\n");

        tipo_part = ler_inteiro("> ");

        if (tipo_part != 1 && tipo_part != 2) {
            printf("Tipo de gerenciamento invalido.\n\n");
            continue;
        }

        if (tipo_part == 1) {
            printf("Escolha a politica:\n");
            printf("1 - Worst-Fit\n");
            printf("2 - Circular-Fit\n");

            politica = ler_inteiro("> ");

            if (politica != 1 && politica != 2) {
                printf("Politica invalida.\n\n");
                continue;
            }

            tam_mem = ler_inteiro("Informe o tamanho da memoria principal em KB:\n> ");

            if (tam_mem <= 0) {
                printf("Erro: O tamanho da memoria deve ser positivo.\n\n");
                continue;
            }

            menu = 0;
        } else if (tipo_part == 2) {
            tam_mem = ler_inteiro("Informe o tamanho da memoria principal em KB, potencia de 2:\n> ");

            if (tam_mem <= 0 || (tam_mem & (tam_mem - 1)) != 0) {
                printf("Erro: Para o Buddy System, o tamanho da memoria deve ser uma potencia de dois e positivo.\n\n");
                continue;
            }

            menu = 0;
        }
    }

    switch (tipo_part) {
        case 1:
            if (politica == 1) {
                printf("[!] Particionamento Worst-Fit.\n");
                Runworst_fit(tam_mem);
            } else if (politica == 2) {
                printf("[!] Particionamento Circular-Fit.\n");
                Runcircularfit(tam_mem);
            }
            break;

        case 2:
            printf("[!] Sistema Buddy.\n");
            Runbuddy(tam_mem);
            break;

        default:
            printf("Tipo de gerenciamento invalido.\n");
            break;
    }

    return 0;
}