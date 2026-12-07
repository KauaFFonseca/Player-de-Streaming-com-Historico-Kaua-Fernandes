import ctypes
import json
import os
import platform
from flask import Flask, jsonify, render_template, request

app = Flask(__name__)

# Detecta automaticamente .dylib (macOS) ou .so (Linux)
sistema = platform.system()
ext = "dylib" if sistema == "Darwin" else ("dll" if sistema == "Windows" else "so")
lib_path = os.path.abspath(f"./libplayer.{ext}")
lib = ctypes.CDLL(lib_path)

# Mapeamento das funções C (player.h)
lib.criar_playlist.restype = ctypes.c_void_p

lib.inserir_inicio.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
lib.inserir_inicio.restype = ctypes.c_int

lib.inserir_final.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
lib.inserir_final.restype = ctypes.c_int

lib.remover_musica.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.remover_musica.restype = ctypes.c_int

lib.avancar_musica.argtypes = [ctypes.c_void_p]
lib.avancar_musica.restype = ctypes.c_int

lib.voltar_musica.argtypes = [ctypes.c_void_p]
lib.voltar_musica.restype = ctypes.c_int

lib.selecionar_musica.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.selecionar_musica.restype = ctypes.c_int

lib.limpar_playlist.argtypes = [ctypes.c_void_p]
lib.limpar_playlist.restype = None

lib.exportar_estado_json.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.exportar_estado_json.restype = None

# Inicializa a Playlist em C com faixas de exemplo
playlist_ptr = lib.criar_playlist()
lib.inserir_final(playlist_ptr, b"The Color Violet", b"Tory Lanez", 226)
lib.inserir_final(playlist_ptr, b"FE!N", b"Travis Scott", 191)
lib.inserir_final(playlist_ptr, b"Too Many Nights", b"Metro Boomin & Don Toliver", 199)


def obter_estado():
    buf = ctypes.create_string_buffer(32768)
    lib.exportar_estado_json(playlist_ptr, buf, len(buf))
    return json.loads(buf.value.decode("utf-8"))


@app.route("/")
def index():
    return render_template("index.html")


@app.route("/api/estado")
def api_estado():
    return jsonify(obter_estado())


@app.route("/api/inserir", methods=["POST"])
def api_inserir():
    dados = request.json or {}
    titulo = dados.get("titulo", "").strip().encode("utf-8")
    artista = dados.get("artista", "").strip().encode("utf-8")
    duracao = int(dados.get("duracao", 180))
    posicao = dados.get("posicao", "final")

    if titulo and artista:
        if posicao == "inicio":
            lib.inserir_inicio(playlist_ptr, titulo, artista, duracao)
        else:
            lib.inserir_final(playlist_ptr, titulo, artista, duracao)
    return jsonify(obter_estado())


@app.route("/api/avancar", methods=["POST"])
def api_avancar():
    lib.avancar_musica(playlist_ptr)
    return jsonify(obter_estado())


@app.route("/api/voltar", methods=["POST"])
def api_voltar():
    lib.voltar_musica(playlist_ptr)
    return jsonify(obter_estado())


@app.route("/api/selecionar/<int:musica_id>", methods=["POST"])
def api_selecionar(musica_id):
    lib.selecionar_musica(playlist_ptr, musica_id)
    return jsonify(obter_estado())


@app.route("/api/remover/<int:musica_id>", methods=["POST"])
def api_remover(musica_id):
    lib.remover_musica(playlist_ptr, musica_id)
    return jsonify(obter_estado())


@app.route("/api/limpar", methods=["POST"])
def api_limpar():
    lib.limpar_playlist(playlist_ptr)
    return jsonify(obter_estado())


if __name__ == "__main__":
    app.run(debug=True, host="0.0.0.0", port=5001)