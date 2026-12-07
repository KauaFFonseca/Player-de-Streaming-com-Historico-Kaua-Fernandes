#ifndef PLAYER_H
#define PLAYER_H

// Representa uma música na playlist.
typedef struct {
    int id;
    char titulo[100];
    char artista[100];
    int duracao_seg;
} Musica;

// Nó da Lista Dinâmica Duplamente Encadeada (LDDE).
typedef struct No {
    struct No *ant;
    Musica dado;
    struct No *prox;
} No;

// Estrutura descritora da Playlist (LDDE) com ponteiro para a faixa atual.
typedef struct {
    No *inicio;
    No *fim;
    No *atual;
    int tamanho;
    int proximo_id;
} Playlist;

// Operações Essenciais da Lista Duplamente Encadeada
Playlist* criar_playlist(void);
int playlist_vazia(const Playlist *p);
int inserir_inicio(Playlist *p, const char *titulo, const char *artista, int duracao_seg);
int inserir_final(Playlist *p, const char *titulo, const char *artista, int duracao_seg);
int remover_musica(Playlist *p, int id);
void limpar_playlist(Playlist *p);
void liberar_playlist(Playlist *p);

// Operações de Navegação do Player
int avancar_musica(Playlist *p);
int voltar_musica(Playlist *p);
int selecionar_musica(Playlist *p, int id);

// Visualização e Integração CPython
void exibir_playlist(const Playlist *p);
void exportar_estado_json(const Playlist *p, char *buffer, int max_len);

#endif