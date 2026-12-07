// Estado global do player e objeto de áudio HTML5
let estado = null;
let tocando = false;
let progresso = 0;
let duracaoAtual = 0;
const mediaCache = {};
const audio = new Audio();

// Atualiza barra de progresso durante a reprodução da prévia
audio.addEventListener('timeupdate', () => {
  progresso = audio.currentTime;
  if (audio.duration && !isNaN(audio.duration)) duracaoAtual = audio.duration;
  atualizarBarra();
});

// Avança automaticamente para o próximo nó ao fim da prévia
audio.addEventListener('ended', () => {
  if (estado?.tem_prox) {
    acao('/api/avancar', 'fim da prévia -> atual = atual->prox');
  } else {
    tocando = false;
    progresso = duracaoAtual;
    document.getElementById('btn-play').innerText = '▶';
    atualizarBarra();
  }
});

// Funções utilitárias de formatação, ponteiro NULL e normalização de texto
const fmtTempo = seg => {
  const s = Math.max(0, Math.floor(seg || 0));
  return `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`;
};

const isNullAddr = addr => !addr || addr === '0x0' || addr === '(nil)';
const norm = s => (s || '').toLowerCase().replace(/[^a-z0-9]/g, '');

// Registra uma nova linha no painel de Log de Operações em C
function addLog(msg) {
  const box = document.getElementById('log');
  const hora = new Date().toLocaleTimeString('pt-BR');
  box.innerHTML = `<div><span>[${hora}]</span> ${msg}</div>` + box.innerHTML;
}

// Busca capa, duração e prévia oficial na iTunes Search API (com cache)
async function buscarMidia(titulo, artista) {
  const key = `${norm(titulo)}-${norm(artista)}`;
  if (key in mediaCache) return mediaCache[key];

  try {
    const q = encodeURIComponent(`${titulo} ${artista}`);
    const res = await fetch(`https://itunes.apple.com/search?term=${q}&media=music&limit=1`);
    const { results } = await res.json();
    const item = results?.[0];

    if (item) {
      mediaCache[key] = {
        titulo: item.trackName || titulo,
        artista: item.artistName || artista,
        capa: item.artworkUrl100?.replace('100x100bb', '600x600bb') || null,
        duracao: item.trackTimeMillis ? Math.round(item.trackTimeMillis / 1000) : 180,
        preview: item.previewUrl || null
      };
      return mediaCache[key];
    }
  } catch (e) {
    console.warn('Erro na iTunes API:', e);
  }
  mediaCache[key] = null;
  return null;
}

// Controles de progresso, clique na barra e Play/Pause
function atualizarBarra() {
  const pct = duracaoAtual > 0 ? Math.min(100, (progresso / duracaoAtual) * 100) : 0;
  document.getElementById('bar-fill').style.width = `${pct}%`;
  document.getElementById('tempo-atual').innerText = fmtTempo(progresso);
  document.getElementById('tempo-total').innerText = fmtTempo(duracaoAtual);
  if (estado) document.getElementById('btn-ant').disabled = !estado.tem_ant && progresso <= 5;
}

function seekProgress(e) {
  if (duracaoAtual <= 0 || !audio.src) return;
  const rect = e.currentTarget.getBoundingClientRect();
  const pct = Math.max(0, Math.min(1, (e.clientX - rect.left) / rect.width));
  progresso = pct * duracaoAtual;
  audio.currentTime = progresso;
  atualizarBarra();
}

function togglePlay() {
  if (!estado?.musicas.length || !audio.src) return;
  tocando = !tocando;
  document.getElementById('btn-play').innerText = tocando ? '⏸' : '▶';
  tocando ? audio.play().catch(() => {}) : audio.pause();
}

// Renderiza o estado atual da LDDE no player e no Raio-X da playlist
async function render(d) {
  const mudouMusica = !estado || estado.atual_id !== d.atual_id;
  estado = d;

  document.getElementById('contador').innerText = `${d.tamanho} música(s) na memória`;
  document.getElementById('btn-ant').disabled = !d.tem_ant && progresso <= 5;
  document.getElementById('btn-prox').disabled = !d.tem_prox;

  const midias = await Promise.all(d.musicas.map(m => buscarMidia(m.titulo, m.artista)));
  const atualIdx = d.musicas.findIndex(m => m.is_atual === 1);
  const atual = atualIdx >= 0 ? d.musicas[atualIdx] : null;
  const img = document.getElementById('cover-img');
  const ph = document.getElementById('cover-placeholder');
  const bg = document.getElementById('player-bg');

  if (atual) {
    const midiaAtual = midias[atualIdx];
    document.getElementById('atual-titulo').innerText = atual.titulo;
    document.getElementById('atual-artista').innerText = atual.artista;

    if (mudouMusica) {
      progresso = 0;
      audio.src = midiaAtual?.preview || '';
      duracaoAtual = midiaAtual?.preview ? 30 : atual.duracao;
      if (tocando && audio.src) audio.play().catch(() => {});
    }

    const capa = midiaAtual?.capa;
    img.src = capa || '';
    img.style.display = capa ? 'block' : 'none';
    ph.style.display = capa ? 'none' : 'block';
    bg.style.backgroundImage = capa ? `url('${capa}')` : 'none';
  } else {
    document.getElementById('atual-titulo').innerText = 'Playlist vazia';
    document.getElementById('atual-artista').innerText = 'Adicione uma música abaixo';
    img.style.display = 'none'; ph.style.display = 'block'; bg.style.backgroundImage = 'none';
    audio.pause(); audio.src = '';
    progresso = 0; duracaoAtual = 0; tocando = false;
    document.getElementById('btn-play').innerText = '▶';
  }
  atualizarBarra();

  const lista = document.getElementById('lista');
  if (!d.musicas.length) {
    lista.innerHTML = '<p style="color: var(--muted); padding: 16px 0; font-size: 13px;">Nenhum nó alocado (inicio = NULL, fim = NULL).</p>';
    return;
  }

  lista.innerHTML = d.musicas.map((m, idx) => {
    const antNull = isNullAddr(m.ant);
    const proxNull = isNullAddr(m.prox);
    const capa = midias[idx]?.capa;
    const dur = midias[idx]?.duracao || m.duracao;
    const tags = [
      idx === 0 ? '<span class="tag-pos">INÍCIO</span>' : '',
      idx === d.musicas.length - 1 ? '<span class="tag-pos">FIM</span>' : '',
      m.is_atual ? '<span class="tag-pos" style="background: rgba(139,92,246,0.2); color: #a78bfa;">ATUAL</span>' : ''
    ].join('');

    return `
      <div class="node ${m.is_atual ? 'active' : ''}">
        <div class="node-top">
          <div class="node-left" onclick="acao('/api/selecionar/${m.id}', 'selecionar_musica(ID=${m.id})')">
            ${capa ? `<img class="thumb" src="${capa}" alt="">` : `<div class="thumb" style="display:flex;align-items:center;justify-content:center;">🎵</div>`}
            <div style="min-width: 0;">
              <div class="node-title">${tags} ${idx + 1}. ${m.titulo}</div>
              <div class="node-sub">${m.artista} • ${fmtTempo(dur)} • ID #${m.id}</div>
            </div>
          </div>
          <button class="btn-danger" onclick="acao('/api/remover/${m.id}', 'remover_musica(ID=${m.id}) -> free(no)')">✕</button>
        </div>
        <div class="mem-row">
          <span class="ptr ${antNull ? 'null' : ''}">ant: ${antNull ? 'NULL' : m.ant}</span>
          <span class="ptr self">nó: ${m.endereco}</span>
          <span class="ptr ${proxNull ? 'null' : ''}">prox: ${proxNull ? 'NULL' : m.prox}</span>
        </div>
      </div>`;
  }).join('');
}

// Função unificada para enviar requisições POST à API Flask/C
async function acao(url, desc, body = null) {
  const opts = { method: 'POST' };
  if (body) {
    opts.headers = { 'Content-Type': 'application/json' };
    opts.body = JSON.stringify(body);
  }
  const d = await (await fetch(url, opts)).json();
  render(d);
  addLog(`[C] ${desc}`);
}

const navegar = acao;
const limpar = () => acao('/api/limpar', 'limpar_playlist() -> nós liberados com free().');

// Regra do botão Voltar: reinicia a faixa se >= 5s, senão move para atual->ant
function voltarOuReiniciar() {
  if (!estado?.musicas.length) return;
  if (progresso >= 5) {
    progresso = 0;
    if (audio.src) audio.currentTime = 0;
    atualizarBarra();
    addLog('[Player] Faixa reiniciada (>= 5s reproduzidos).');
  } else if (estado.tem_ant) {
    acao('/api/voltar', 'atual = atual->ant');
  }
}

// Busca a mídia no iTunes, bloqueia musicas duplicadas e insere a faixa na LDDE
async function inserir(posicao) {
  const titulo = document.getElementById('titulo').value.trim();
  const artista = document.getElementById('artista').value.trim();
  if (!titulo || !artista) return;

  const midia = await buscarMidia(titulo, artista);
  const nomeFinal = midia?.titulo || titulo;
  const artistaFinal = midia?.artista || artista;
  const duracaoFinal = midia?.duracao || 180;

  const jaExiste = estado?.musicas.some(
    m => norm(m.titulo) === norm(nomeFinal) && norm(m.artista) === norm(artistaFinal)
  );
  if (jaExiste) {
    addLog(`[Playlist] "${nomeFinal} - ${artistaFinal}" já está na playlist.`);
    alert('Essa música já está na playlist.');
    return;
  }

  await acao('/api/inserir', `inserir_${posicao}("${nomeFinal}") -> malloc()`, {
    titulo: nomeFinal,
    artista: artistaFinal,
    duracao: duracaoFinal,
    posicao
  });
  document.getElementById('titulo').value = '';
  document.getElementById('artista').value = '';
}

// Carregamento inicial do estado da memória C
fetch('/api/estado').then(r => r.json()).then(d => {
  render(d);
  addLog('Estado carregado da memória C via ctypes.');
});