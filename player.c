#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "player.h"

// Aloca e inicializa uma Playlist (LDDE) vazia.
Playlist* criar_playlist(void) {
    Playlist *p = (Playlist*) malloc(sizeof(Playlist));
    if (p != NULL) {
        p->inicio = NULL;
        p->fim = NULL;
        p->atual = NULL;
        p->tamanho = 0;
        p->proximo_id = 1;
    }
    return p;
}

// Verifica se a playlist está vazia (1 = vazia, 0 = possui elementos).
int playlist_vazia(const Playlist *p) {
    return (p == NULL || p->inicio == NULL);
}

// Função interna para alocar um novo nó de música.
static No* criar_no(Playlist *p, const char *titulo, const char *artista, int duracao_seg) {
    No *novo = (No*) malloc(sizeof(No));
    if (novo == NULL) return NULL;

    novo->dado.id = p->proximo_id++;
    strncpy(novo->dado.titulo, titulo, sizeof(novo->dado.titulo) - 1);
    novo->dado.titulo[sizeof(novo->dado.titulo) - 1] = '\0';
    strncpy(novo->dado.artista, artista, sizeof(novo->dado.artista) - 1);
    novo->dado.artista[sizeof(novo->dado.artista) - 1] = '\0';
    novo->dado.duracao_seg = (duracao_seg > 0) ? duracao_seg : 180;

    novo->ant = NULL;
    novo->prox = NULL;
    return novo;
}

// Insere uma nova música no início.
int inserir_inicio(Playlist *p, const char *titulo, const char *artista, int duracao_seg) {
    if (p == NULL) return 0;

    No *novo = criar_no(p, titulo, artista, duracao_seg);
    if (novo == NULL) return 0;

    novo->ant = NULL;
    novo->prox = p->inicio;

    if (p->inicio != NULL) {
        p->inicio->ant = novo;
    } else {
        p->fim = novo;
        p->atual = novo;
    }

    p->inicio = novo;
    p->tamanho++;
    return 1;
}

// Insere uma nova música no final.
int inserir_final(Playlist *p, const char *titulo, const char *artista, int duracao_seg) {
    if (p == NULL) return 0;

    No *novo = criar_no(p, titulo, artista, duracao_seg);
    if (novo == NULL) return 0;

    novo->prox = NULL;
    novo->ant = p->fim;

    if (p->fim != NULL) {
        p->fim->prox = novo;
    } else {
        p->inicio = novo;
        p->atual = novo;
    }

    p->fim = novo;
    p->tamanho++;
    return 1;
}

// Remove uma música pelo ID, religando os ponteiros ant e prox dos vizinhos.
int remover_musica(Playlist *p, int id) {
    if (playlist_vazia(p)) return 0;

    No *no = p->inicio;
    while (no != NULL && no->dado.id != id) {
        no = no->prox;
    }
    if (no == NULL) return 0;

    // Religa o nó anterior ao próximo
    if (no->ant != NULL) {
        no->ant->prox = no->prox;
    } else {
        p->inicio = no->prox;
    }

    // Religa o próximo nó ao anterior
    if (no->prox != NULL) {
        no->prox->ant = no->ant;
    } else {
        p->fim = no->ant;
    }

    // Ajusta o ponteiro 'atual' caso a música removida estivesse tocando
    if (p->atual == no) {
        p->atual = (no->prox != NULL) ? no->prox : no->ant;
    }

    free(no);
    p->tamanho--;
    return 1;
}

// Avança o ponteiro 'atual' para a próxima música (atual = atual->prox).
int avancar_musica(Playlist *p) {
    if (p == NULL || p->atual == NULL || p->atual->prox == NULL) return 0;
    p->atual = p->atual->prox;
    return 1;
}

// Retrocede o ponteiro 'atual' para a música anterior (atual = atual->ant).
int voltar_musica(Playlist *p) {
    if (p == NULL || p->atual == NULL || p->atual->ant == NULL) return 0;
    p->atual = p->atual->ant;
    return 1;
}

// Seleciona diretamente uma música da playlist pelo ID.
int selecionar_musica(Playlist *p, int id) {
    if (playlist_vazia(p)) return 0;

    No *aux = p->inicio;
    while (aux != NULL) {
        if (aux->dado.id == id) {
            p->atual = aux;
            return 1;
        }
        aux = aux->prox;
    }
    return 0;
}

// Remove e libera todos os nós da playlist, mantendo a struct ativa.
void limpar_playlist(Playlist *p) {
    if (p == NULL) return;

    No *aux = p->inicio;
    while (aux != NULL) {
        No *prox = aux->prox;
        free(aux);
        aux = prox;
    }
    p->inicio = NULL;
    p->fim = NULL;
    p->atual = NULL;
    p->tamanho = 0;
}

// Libera todos os nós e a própria estrutura Playlist da memória.
void liberar_playlist(Playlist *p) {
    if (p == NULL) return;
    limpar_playlist(p);
    free(p);
}

// Exibe a playlist completa no terminal com os ponteiros ant e prox.
void exibir_playlist(const Playlist *p) {
    if (p == NULL) return;

    printf("\n=================================================================\n");
    if (p->atual != NULL) {
        printf(" TOCANDO AGORA: [%d] %s - %s (%d:%02d)\n",
               p->atual->dado.id, p->atual->dado.titulo, p->atual->dado.artista,
               p->atual->dado.duracao_seg / 60, p->atual->dado.duracao_seg % 60);
    } else {
        printf(" TOCANDO AGORA: (Playlist vazia)\n");
    }
    printf("=================================================================\n");

    printf(" Playlist (LDDE) — %d música(s):\n", p->tamanho);
    if (playlist_vazia(p)) {
        printf(" (Nenhuma música cadastrada)\n");
    } else {
        No *aux = p->inicio;
        int pos = 1;
        while (aux != NULL) {
            printf(" %s %d. [ID:%d] %s - %s (%d:%02d) | No: %p (ant: %p | prox: %p)\n",
                   (aux == p->atual) ? ">>" : "  ", pos++,
                   aux->dado.id, aux->dado.titulo, aux->dado.artista,
                   aux->dado.duracao_seg / 60, aux->dado.duracao_seg % 60,
                   (void*)aux, (void*)aux->ant, (void*)aux->prox);
            aux = aux->prox;
        }
    }
    printf("=================================================================\n");
}

// Serializa o estado da Playlist (LDDE) em JSON com endereços de memória para o Python.
void exportar_estado_json(const Playlist *p, char *buffer, int max_len) {
    if (p == NULL || buffer == NULL || max_len <= 0) return;

    int offset = 0;
    offset += snprintf(buffer + offset, max_len - offset,
        "{\"tamanho\":%d,\"atual_id\":%d,\"tem_ant\":%d,\"tem_prox\":%d,\"musicas\":[",
        p->tamanho,
        (p->atual != NULL) ? p->atual->dado.id : -1,
        (p->atual != NULL && p->atual->ant != NULL) ? 1 : 0,
        (p->atual != NULL && p->atual->prox != NULL) ? 1 : 0);

    No *aux = p->inicio;
    while (aux != NULL) {
        offset += snprintf(buffer + offset, max_len - offset,
            "{\"id\":%d,\"titulo\":\"%s\",\"artista\":\"%s\",\"duracao\":%d,"
            "\"endereco\":\"%p\",\"ant\":\"%p\",\"prox\":\"%p\",\"is_atual\":%d}%s",
            aux->dado.id, aux->dado.titulo, aux->dado.artista, aux->dado.duracao_seg,
            (void*)aux, (void*)aux->ant, (void*)aux->prox,
            (aux == p->atual) ? 1 : 0,
            (aux->prox != NULL) ? "," : "");
        aux = aux->prox;
    }

    snprintf(buffer + offset, max_len - offset, "]}");
}