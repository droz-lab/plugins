// Le moteur, dans son propre fil : la page ne l'attend jamais. La page colle ce fichier a la suite de banc.js.
/* global creerBanc */
{
  const TAILLE = 2048;
  let m, tampon, joue = false, compte = 0;
  const c = (nom, ...a) => m.ccall(nom, 'string', a.map(x => typeof x === 'string' ? 'string' : 'number'), a);
  const vide = n => { for (let i = 0; i < n; i++) m.ccall('banc_rendre', null, ['number'], [TAILLE]); };

  const actions = {
    async creer({ wasm, frequence }) {
      m = await creerBanc({ wasmBinary: wasm });
      m.ccall('banc_creer', null, ['number'], [frequence]);
      tampon = m.ccall('banc_tampon', 'number', ['number'], [TAILLE]) / 4;
      return JSON.parse(c('banc_catalogue'));
    },
    preset({ voix, indice }) {
      const erreur = c('banc_preset', voix, indice);
      // A l'arret rien n'avance : on laisse passer un court silence, le temps que Humus recoive ses sons.
      if (!joue) vide(6);
      return { erreur, etat: JSON.parse(c('banc_etat')) };
    },
    lecture({ oui, debut }) { joue = oui; m.ccall('banc_lecture', null, ['number', 'number'], [+oui, +debut]); },
    tempo({ bpm }) { m.ccall('banc_tempo', null, ['number'], [bpm]); },
    gain({ voix, g }) { m.ccall('banc_gain', null, ['number', 'number'], [voix, g]); },
    reglages({ qui }) { return JSON.parse(c('banc_reglages', qui)); },
    regler({ qui, id, v }) { const r = JSON.parse(c('banc_regler', qui, id, v)); if (!joue) vide(1); return r; },
    rendreSon({ voix }) { c('banc_rendre_son', voix); if (!joue) vide(2); },
    etat() { return JSON.parse(c('banc_etat')); },
    bloc() {
      const t = performance.now();
      m.ccall('banc_rendre', null, ['number'], [TAILLE]);
      const h = m.HEAPF32, son = new Float32Array(h.subarray(tampon, tampon + 2 * TAILLE));
      const etat = compte++ % 2 ? null : JSON.parse(c('banc_etat'));
      return { son, etat, ms: performance.now() - t };
    },
  };
  onmessage = async e => {
    const { n, action, args } = e.data;
    try {
      const r = await actions[action](args || {});
      postMessage({ n, r }, r && r.son ? [r.son.buffer] : []);
    } catch (x) { postMessage({ n, erreur: String(x && x.message || x) }); }
  };
}
