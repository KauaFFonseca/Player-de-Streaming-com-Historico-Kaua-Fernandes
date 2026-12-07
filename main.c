#include <stdio.h>
#include <string.h>
#include "player.h"

// Descarta caracteres residuais do stdin após leituras com scanf
static void limpar_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// Lê uma linha de texto com espaços de forma segura e remove o '\n' final
static void ler_texto(char *destino, int tamanho) {
    if (fgets(destino, tamanho, stdin) != NULL) {
        size_t len = strlen(destino);
        if (len > 0 && destino[len - 1] == '\n') {
            destino[len - 1] = '\0';
        }
    }
}

int main(void) {
    // Aloca e inicializa a struct descritora da playlist (inicio = fim = atual = NULL)
    Playlist *playlist = criar_playlist();
    if (playlist == NULL) {
        printf("Erro ao inicializar a playlist.\n");
        return 1;
    }

    // Faixas iniciais para teste das operações da LDDE
    inserir_final(playlist, "The Color Violet", "Tory Lanez", 226);
    inserir_final(playlist, "FE!N", "Travis Scott", 191);
    inserir_final(playlist, "Too Many Nights", "Metro Boomin & Don Toliver", 199);

    int opcao = -1;
    while (opcao != 0) {
        // Exibe a lista atual com endereços de memória e ponteiros (ant, nó, prox)
        exibir_playlist(playlist);
        printf("\nMenu (Lista Duplamente Encadeada):\n");
        printf(" 1. Inserir música no INÍCIO\n");
        printf(" 2. Inserir música no FINAL\n");
        printf(" 3. Avançar música (atual->prox)\n");
        printf(" 4. Voltar música (atual->ant)\n");
        printf(" 5. Selecionar música por ID\n");
        printf(" 6. Remover música por ID\n");
        printf(" 7. Limpar playlist\n");
        printf(" 0. Sair\n");
        printf("Escolha: ");

        if (scanf("%d", &opcao) != 1) {
            limpar_buffer();
            printf("\nOpção inválida.\n");
            continue;
        }
        limpar_buffer();

        // Inserção dinâmica (malloc) no início ou no final da LDDE — O(1)
        if (opcao == 1 || opcao == 2) {
            char titulo[100], artista[100];
            int duracao = 0;

            printf("Título da música: ");
            ler_texto(titulo, sizeof(titulo));
            printf("Artista: ");
            ler_texto(artista, sizeof(artista));
            printf("Duração (em segundos): ");
            if (scanf("%d", &duracao) != 1) duracao = 180;
            limpar_buffer();

            int ok = (opcao == 1)
                ? inserir_inicio(playlist, titulo, artista, duracao)
                : inserir_final(playlist, titulo, artista, duracao);

            if (ok) {
                printf("\n>> '%s' adicionada no %s da playlist!\n",
                       titulo, (opcao == 1) ? "início" : "final");
            }
        // Navegação bidirecional pelo ponteiro atual — O(1)
        } else if (opcao == 3) {
            if (!avancar_musica(playlist)) {
                printf("\n>> Você já está na última música da playlist (prox == NULL).\n");
            }
        } else if (opcao == 4) {
            if (!voltar_musica(playlist)) {
                printf("\n>> Você já está na primeira música da playlist (ant == NULL).\n");
            }
        // Busca por ID para mover o ponteiro atual — O(n)
        } else if (opcao == 5) {
            int id;
            printf("Digite o ID da música: ");
            if (scanf("%d", &id) == 1) {
                if (!selecionar_musica(playlist, id)) {
                    printf("\n>> Música com ID %d não encontrada.\n", id);
                }
            }
            limpar_buffer();
        // Remoção por ID com religação dos ponteiros vizinhos e free(no) — O(n)
        } else if (opcao == 6) {
            int id;
            printf("Digite o ID da música para remover: ");
            if (scanf("%d", &id) == 1) {
                if (remover_musica(playlist, id)) {
                    printf("\n>> Música ID %d removida e ponteiros religados!\n", id);
                } else {
                    printf("\n>> Música com ID %d não encontrada.\n", id);
                }
            }
            limpar_buffer();
        // Libera todos os nós mantendo a struct Playlist ativa — O(n)
        } else if (opcao == 7) {
            limpar_playlist(playlist);
            printf("\n>> Playlist esvaziada.\n");
        } else if (opcao != 0) {
            printf("\nOpção inválida.\n");
        }
    }

    // Libera todos os nós restantes e a própria struct descritora antes de encerrar
    liberar_playlist(playlist);
    printf("\nMemória liberada. Player encerrado!\n");
    return 0;
}