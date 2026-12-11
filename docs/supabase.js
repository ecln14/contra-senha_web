// ============================================================
//  supabase.js — ranking compartilhado do ContraSenha
//  Usado pelo jogo (jogar/) e pelo placar ao vivo (placar/).
//  A chave abaixo é a chave PÚBLICA do Supabase: ela pode ficar no
//  site. Nunca coloque aqui a chave secreta (service_role / secret).
// ============================================================
var SUPABASE_URL = 'https://vslsdxxflzjipafqckze.supabase.co';
var SUPABASE_CHAVE = 'sb_publishable_RQsVIsxKeh7nLMmtlumC_g_DlgPQNOY';

var NOMES_NIVEIS = { 1: 'Fácil', 2: 'Normal', 3: 'Difícil', 4: 'Extremo' };

function cabecalhosSupabase(extra) {
    var h = { 'apikey': SUPABASE_CHAVE };
    // chave antiga (anon, formato JWT) também precisa ir no Authorization
    if (SUPABASE_CHAVE.indexOf('sb_') !== 0) h['Authorization'] = 'Bearer ' + SUPABASE_CHAVE;
    for (var k in extra) h[k] = extra[k];
    return h;
}

// Os 10 melhores tempos de um nível: [{nome, tempo, criado_em}, ...]
async function buscarTop(nivel) {
    var url = SUPABASE_URL + '/rest/v1/ranking?select=nome,tempo,criado_em' +
              '&nivel=eq.' + nivel + '&order=tempo.asc,criado_em.asc&limit=10';
    var resp = await fetch(url, { headers: cabecalhosSupabase({}) });
    if (!resp.ok) throw new Error('Supabase respondeu ' + resp.status);
    return resp.json();
}

// Salva um tempo novo
async function enviarTempo(nome, tempo, nivel) {
    var resp = await fetch(SUPABASE_URL + '/rest/v1/ranking', {
        method: 'POST',
        headers: cabecalhosSupabase({ 'Content-Type': 'application/json', 'Prefer': 'return=minimal' }),
        body: JSON.stringify({ nome: nome.slice(0, 30), tempo: tempo, nivel: nivel })
    });
    if (!resp.ok) throw new Error('Supabase respondeu ' + resp.status);
}
