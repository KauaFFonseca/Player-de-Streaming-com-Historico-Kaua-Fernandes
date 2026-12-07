# Player de Streaming — Lista Dinâmica Duplamente Encadeada (LDDE)

Projeto desenvolvido para a **Prova Prática 2** da disciplina de **Estrutura de Dados** (Prof. Jean Nunes — IDP), aplicando uma **Lista Dinâmica Duplamente Encadeada (LDDE)** em C a um player de música com navegação bidirecional e integração Web via **CPython (`ctypes`)**.

- **Aluno:** Kauã Fernandes da Fonseca de Oliveira -25201120
- **Estrutura de Dados:** Lista Dinâmica Duplamente Encadeada (LDDE) com struct descritora
- **Aplicação Prática:** Player de Streaming com Playlist Interativa (avançar, voltar, seleção direta e remoção dinâmica)
- **Modalidades Implementadas:** Modalidade 1 (CLI em C) + Modalidade 2 / Desafio Extra (Interface Web em Python/Flask + CPython)

---

## Por que Lista Dinâmica Duplamente Encadeada?

Em um player de música real, o usuário precisa navegar livremente para a **próxima faixa** e para a **faixa anterior** sem perder as músicas já tocadas, além de poder adicionar faixas no início ou no final da fila e remover qualquer música do meio da playlist.

Na **LDDE**, cada nó armazena dois ponteiros (`ant` e `prox`), permitindo:
- **Avançar música:** `atual = atual->prox` — O(1)
- **Voltar música:** `atual = atual->ant` — O(1)
- **Inserir no início ou no final:** uso dos ponteiros `inicio` e `fim` na struct descritora — O(1)
- **Remover qualquer faixa por ID:** religação direta de `no->ant->prox` e `no->prox->ant`, seguida de `free(no)` — O(n) na busca, O(1) na religação
- **Alocação 100% dinâmica:** crescimento e liberação sob demanda na memória Heap (`malloc` e `free`), sem limite fixo de tamanho

---

## Arquitetura do Projeto

```text
.
├── player.h              # Definições das structs (Musica, No, Playlist) e protótipos
├── player.c              # Implementação da LDDE em C + serialização JSON com endereços de memória
├── main.c                # Modalidade 1: Interface interativa via terminal (CLI)
├── app.py                # Modalidade 2: Servidor Flask conectado à lib C via ctypes
├── templates/
│   └── index.html        # Estrutura HTML da interface Web
├── static/
│   ├── style.css         # Estilização Dark Mode e layout responsivo
│   └── app.js            # Lógica do player, prévias de áudio e comunicação com a API Flask
├── .gitignore            # Ignora binários compilados, libs dinâmicas e venv
└── README.md             # Documentação e instruções de execução
```

### Estruturas em C (`player.h`)
- **`Musica`**: armazena `id`, `titulo`, `artista` e `duracao_seg`.
- **`No`**: nó da LDDE contendo `struct No *ant`, `Musica dado` e `struct No *prox`.
- **`Playlist`**: struct descritora com `No *inicio`, `No *fim`, `No *atual`, `int tamanho` e `int proximo_id`.

---

## Complexidade das Operações

| Operação | Função em C | Complexidade | Descrição |
| :--- | :--- | :---: | :--- |
| Criar playlist | `criar_playlist()` | O(1) | Aloca a struct descritora inicializada com `NULL`. |
| Inserir no início | `inserir_inicio()` | O(1) | Aloca novo nó e ajusta `inicio` e `ant`. |
| Inserir no final | `inserir_final()` | O(1) | Aloca novo nó diretamente após `fim` e ajusta `prox`/`ant`. |
| Avançar / Voltar | `avancar_musica()` / `voltar_musica()` | O(1) | Move o ponteiro `atual` para `atual->prox` ou `atual->ant`. |
| Selecionar por ID | `selecionar_musica()` | O(n) | Percorre a lista até encontrar o ID e move `atual`. |
| Remover por ID | `remover_musica()` | O(n) | Localiza o nó, religa os vizinhos (`ant`/`prox`) e chama `free()`. |
| Limpar / Liberar | `limpar_playlist()` / `liberar_playlist()` | O(n) | Percorre todos os nós liberando a memória alocada. |

---

## Como Compilar e Executar

### Modalidade 1: Terminal (CLI em C)

#### macOS e Linux
```bash
gcc -std=c11 -Wall -Wextra -pedantic main.c player.c -o player
./player
```

#### Windows (MinGW / GCC)
```powershell
gcc -std=c11 -Wall -Wextra -pedantic main.c player.c -o player.exe
.\player.exe
```

O menu permite inserir no início/final, avançar (`atual->prox`), voltar (`atual->ant`), selecionar ou remover por ID e visualizar os endereços reais de memória (`No`, `ant` e `prox`) de cada faixa.

---

### Modalidade 2: Interface Web com CPython (Desafio Extra)

Nesta modalidade, o motor em C é compilado como uma biblioteca dinâmica compartilhada e consumido pelo backend em Python/Flask através da biblioteca padrão `ctypes`. O `app.py` detecta automaticamente o sistema operacional para carregar `.dylib`, `.so` ou `.dll`.

#### 1. Compilar a biblioteca dinâmica em C

- **macOS (`.dylib`):**
  ```bash
  gcc -shared -fPIC -std=c11 player.c -o libplayer.dylib
  ```
- **Linux (`.so`):**
  ```bash
  gcc -shared -fPIC -std=c11 player.c -o libplayer.so
  ```
- **Windows (`.dll` via MinGW / GCC):**
  ```powershell
  gcc -shared -std=c11 player.c -o libplayer.dll
  ```

#### 2. Configurar o ambiente virtual Python e instalar o Flask

- **macOS e Linux:**
  ```bash
  python3 -m venv venv
  source venv/bin/activate
  pip install flask
  ```
- **Windows (PowerShell):**
  ```powershell
  python -m venv venv
  .\venv\Scripts\Activate.ps1
  pip install flask
  ```

#### 3. Iniciar o servidor Web

- **macOS e Linux:**
  ```bash
  python3 app.py
  ```
- **Windows:**
  ```powershell
  python app.py
  ```

#### 4. Acessar no navegador

Abra: **`http://127.0.0.1:5001`** *(porta `5001` utilizada para evitar conflito com o AirPlay Receiver no macOS)*.

### Recursos da Interface Web
- **Player interativo:** controles de Play/Pause com prévias reais de áudio, botão Voltar inteligente (reinicia a faixa após 5s ou retorna para `atual->ant`), Próxima (`atual->prox`), barra de progresso clicável e busca automática de capas em HD via iTunes Search API.
- **Raio-X da Playlist (LDDE):** exibe em tempo real o endereço hexadecimal de cada nó na memória C, juntamente com os ponteiros `ant` e `prox` (destacando `NULL` nas extremidades e as tags `INÍCIO`, `FIM` e `ATUAL`).
- **Log de Operações em C:** registra cada chamada enviada do Flask para a biblioteca C via `ctypes`.