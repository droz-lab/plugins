-- Droz Live : toute la logique est ici. Chaque controle dit ce qu'il fait dans son « tag » (cle=valeur;...), ce script
-- le lit a l'ouverture. Rien n'est envoye par les messages OSC de TouchOSC : pas de boucle avec les retours.
--   k   p page (vue : les places qu'elle montre, a dire a Cosmogony), b bouton, f fader, x pad XY (p : adresse de x, q : de y, toujours vers le haut), l texte, g groupe visible selon une valeur
--   a   adresse envoyee, v valeur (plus=t : v + numero de la piste) ; pas=1/-1 : /pas, repete tant que le doigt reste ; ord : l'ordre des choix a l'ecran ; do : action de la tablette
--   rel valeur envoyee quand le doigt s'en va (fill tenu) ; tenir=1 : agit seulement apres 0,7 s ; res=1 : pad a ressort
--   d   valeur de repos, posee par deux touches rapides (macro : celle de la macro montree) ; apres=1 : le texte apres « | » ; def : texte quand le plugin n'en donne pas ; court=1 : sans parentheses
--   p   adresse lue ; i : numero de l'argument ; lit : adresse qui allume, eq / bit / ne : comment ; c : couleur allumee
-- Entre accolades, ce qui est choisi : {ds} {dm} {orb} {bio} la place, {t} la piste du kit, {o} la courbe, {s1}..{s16}
-- la piste de chaque case de la page Kit, {c1}..{c6} les macros que sa piste montre, {L1}..{L8} et {X1} {Y1}.. les macros
-- et les pads de la page Live. MACROS et PADS : le tableau de Live.h, ecrit ici par generer.py.
--@LIVE@
local TEINTES = { [0] = "5A2412", "1F3560", "34502A", "55502A", "5A2D42", "4A3424", "4A463C", "39424A" } -- couleur d'une piste, sombre
local NOMBRE = { ds = 4, dm = 2, orb = 12, bio = 8 }
local TITRES = { ds = "Drum Sequencer", dm = "Drum Machine", orb = "Orbiter", bio = "Biocycles" }
local PHASES = { [0] = "DROP", "MONTÉE", "RESPIRATION", "IMPACT" }
local NOTES = { [0] = "Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" }
local PARTIES = { [0] = "Libre", "Intro", "Couplet", "Montée", "Drop", "Respiration", "Pont", "Outro" }

local choix = { ds = 1, dm = 1, orb = 1, bio = 1, t = 1, o = 1 }
local choisi = {}                             -- familles ou la personne a choisi : on ne change plus a sa place
local garder = false
local tous, parNom, parAdresse = {}, {}, {}   -- controles ; par nom ; adresse resolue -> controles qui la lisent
local V = {}                                  -- derniere valeur recue par adresse
local pager, page = nil, -1
local salut, entendu = -10000, -10000
local appui = nil                             -- bouton + / - tenu
local enLigne = nil
local tenus = {}                              -- boutons « tenir » : adresse au moment de l'appui, prochain rappel
local aRelier = false                         -- une adresse a change de sens : relier au prochain tour, une seule fois
local yBas = nil                              -- vrai : y = 0 en bas du pad. Vu au premier toucher, en comparant au doigt

local function couleur(h, a)
  return Color(tonumber(h:sub(1, 2), 16) / 255, tonumber(h:sub(3, 4), 16) / 255, tonumber(h:sub(5, 6), 16) / 255, a or 1)
end

local function etiquette(k) -- un texte de la Drum Machine choisie
  local e = V["/droz/dm" .. choix.dm .. "/etiquette/" .. k]
  return e and tostring(e[1] or "") or ""
end
local function teinte(piste) -- piste : a partir de 0
  return TEINTES[tonumber(etiquette(159):sub(piste + 1, piste + 1)) or -1]
end
local function macroLive(n) return MACROS[(tonumber(etiquette(145 + n)) or -1) + 1] end
local function padLive(n) return PADS[(tonumber(etiquette(153 + n)) or -1) + 1] end
local function macroDe(id) for _, m in ipairs(MACROS) do if m[1] == id then return m end end end

local function jeton(n)
  if NOMBRE[n] then return choix[n] > 0 and n .. choix[n] or "?" end
  if n == "t" or n == "o" then return tostring(choix[n]) end
  local lettre, rang = n:sub(1, 1), tonumber(n:sub(2))
  if lettre == "L" then local m = macroLive(rang); return m and "live_" .. m[1] or "?" end
  if lettre == "X" or lettre == "Y" then local p = padLive(rang); local id = p and p[lettre == "X" and 2 or 3] or ""; return id ~= "" and "live_" .. id or "?" end
  if lettre == "c" then return etiquette(32 + (choix.t - 1) * 6 + rang - 1):match("^(m%d+)|") or "?" end
  if n:sub(1, 1) == "s" then
    local e = V["/droz/dm" .. choix.dm .. "/etiquette/" .. (129 + tonumber(n:sub(2)))]
    local piste = e and tonumber(e[1])
    return tostring((piste or (tonumber(n:sub(2)) - 1)) + 1)
  end
  if n:sub(1, 1) == "n" then -- etiquettes du kit : {n16} = son de la piste, {m0}..{m5} = ses macros, {e1} = nom de la case 1
    return tostring(tonumber(n:sub(2)) + choix.t - 1)
  end
  if n:sub(1, 1) == "m" then return tostring(32 + (choix.t - 1) * 6 + tonumber(n:sub(2))) end
  if n:sub(1, 1) == "e" then return tostring(tonumber(jeton("s" .. n:sub(2))) - 1) end
  return "?"
end
local function resoudre(a) return (a:gsub("{(%w+)}", jeton)) end
local function envoyer(a, ...) if not a:find("?", 1, true) then sendOSC(a, ...) end end -- « ? » : rien a cette place

local function repos(e, a) -- la valeur de repos d'un curseur ou d'un axe
  if e.t.d ~= "macro" then return tonumber(e.t.d) end
  local m = macroDe((a or ""):match("/live_(%w+)$"))
  return m and m[3] and 0.5 or 0
end

local function nombre(p, i)
  local a = V[p]
  local v = a and a[i or 1]
  return type(v) == "number" and v or 0
end

local function allume(e)
  local t = e.t
  if t["do"] == "choisir" then return choix[t.f] == tonumber(t.n) end
  if t["do"] == "piste" then return tostring(choix.t) == jeton("s" .. t.n) end
  if t["do"] == "garder" then return garder end
  if not e.lit then return false end
  local v = nombre(e.lit, tonumber(t.i or 1))
  if t.eq then return math.floor(v + 0.5) == tonumber(t.eq) end
  if t.ne then return math.floor(v + 0.5) ~= tonumber(t.ne) and V[e.lit] ~= nil end
  return v > 0.5
end

local function ecrire(e, texte)
  if e.dit ~= texte then e.dit = texte; e.c.values.text = texte end
end
local function teindre(e, fond, texte)
  if e.fond ~= fond then e.fond = fond; e.c.color = couleur(fond) end
  if texte and e.encre ~= texte then e.encre = texte; e.c.textColor = couleur(texte) end
end

-- Textes calcules (tag « fn »)
local FN = {}
function FN.drop(e)
  local ph, arme = nombre("/cosmo/etat/drop"), nombre("/droz/live/drop/arme")
  if e.t.m then -- celui de la Drum Machine
    if choix.ds == 0 then ecrire(e, "séquenceur\néteint"); teindre(e, "1B1D21", "6F757E"); return end
    ecrire(e, "DROP"); teindre(e, "5A2412", "FFFFFF"); return
  end
  ecrire(e, ph == 0 and arme > 0 and "ARMÉ" or PHASES[ph] or "DROP")
  teindre(e, (ph > 0 or arme > 0) and "FF5C1F" or "5A2412", "FFFFFF")
end
function FN.scene(e)
  local n = tonumber(e.t.n)
  local base = e.t.m and resoudre(e.t.m) or nil
  local pleins, actif, arme, nom
  if base then
    pleins, actif, arme = nombre(base .. "memoires"), nombre(base .. "memoires", 2), 0
    nom = V[base .. "memoire/" .. n]
  else
    pleins, actif, arme = nombre("/cosmo/etat/pleins"), nombre("/cosmo/etat/snapshot"), nombre("/cosmo/etat/arme")
    nom = V["/droz/live/scene/" .. n]
  end
  local plein = math.floor(pleins / 2 ^ (n - 1)) % 2 == 1
  local t = nom and nom[1] or ""
  ecrire(e, t ~= "" and t ~= tostring(n) and (n .. "\n" .. t) or tostring(n))
  if arme == n then teindre(e, "FFFFFF", "0E0F11")
  elseif actif == n then teindre(e, "FF5C1F", "FFFFFF")
  elseif plein then teindre(e, "6B3A22", "FFFFFF")
  else teindre(e, "1B1D21", "6F757E") end
end
function FN.partie(e)
  local n = tonumber(e.t.n)
  local c, a = nombre("/cosmo/etat/partie"), V["/droz/live/partie/armee"] and nombre("/droz/live/partie/armee") or -1
  if a == n and c ~= n then teindre(e, "FFFFFF", "0E0F11")
  elseif c == n then teindre(e, "38C6D9", "0E0F11") else teindre(e, "2A2E34", "D5D8DC") end
end
function FN.grille(e)
  local n = tonumber(e.t.n)
  local c, a = nombre("/droz/live/grilles"), nombre("/droz/live/grilles", 2)
  if a == n then teindre(e, "FFFFFF", "0E0F11")
  elseif c == n then teindre(e, "35B59B", "0E0F11") else teindre(e, "2A2E34", "D5D8DC") end
end
function FN.galaxie(e)
  local a = V["/droz/live/galaxie"]
  ecrire(e, a and tostring(a[3] or "") or "")
end
-- Le bandeau
function FN.rec(e)
  local oui = nombre("/droz/live/looper") > 0
  ecrire(e, oui and "● REC" or "REC"); teindre(e, oui and "E0443E" or "4A1F20", "FFFFFF")
end
function FN.longueur(e) local n = nombre("/droz/live/looper", 2); ecrire(e, n > 0 and n .. (n > 1 and " mesures" or " mesure") or "") end
function FN.prise(e) -- une boucle : toucher la coupe ou la rend
  local a = V["/droz/live/prise/" .. e.t.n]
  local etat = a and a[3] or 0
  local mot = etat == 1 and "attend" or etat == 2 and "enregistre" or etat == 4 and "coupée" or nil
  local nom = a and tostring(a[2]):gsub("^Piste (%d+) : ", "P%1 "):gsub("^Live : ", "") or ""
  ecrire(e, etat == 0 and "" or (nom .. "\n" .. (mot or a[1])))
  if etat == 2 then teindre(e, "E0443E", "FFFFFF") elseif etat == 1 then teindre(e, "FFFFFF", "0E0F11")
  elseif etat == 3 then teindre(e, "35B59B", "0E0F11") elseif etat == 4 then teindre(e, "2A2E34", "8A9099") else teindre(e, "15171A", "565C65") end
end
-- La page Live de la Drum Machine
function FN.macro(e) local m = macroLive(tonumber(e.t.n)); ecrire(e, m and m[2] or "") end
function FN.pad(e) -- ax : 1 son nom, 2 l'axe vers la droite, 3 l'axe vers le haut
  local p, q = padLive(tonumber(e.t.n)), tonumber(e.t.ax)
  if p == nil then ecrire(e, "") elseif q == 1 then ecrire(e, p[1])
  else
    local m = macroDe(p[q])
    if p[2] == "" then ecrire(e, q == 2 and "Plus vite →" or "↑ Monte"); return end -- Rolls
    ecrire(e, m == nil and "" or q == 2 and m[2] .. " →" or "↑ " .. m[2])
  end
end
function FN.choix_live(e) -- n : 1 ressort, 2 « Agit sur », 4 Build
  local k, v = 0, nil
  for x in etiquette(158):gmatch("%d+") do k = k + 1; if k == tonumber(e.t.n) then v = x end end
  if v == e.t.v then teindre(e, "FF5C1F", "FFFFFF") else teindre(e, "2A2E34", "D5D8DC") end
end
function FN.coupe(e) -- une piste de la page Live
  local s = "s" .. e.t.n
  local nom = etiquette(tonumber(jeton(s)) - 1)
  ecrire(e, nom)
  if nom == "" then teindre(e, "15171A", "565C65")
  elseif nombre("/droz/dm" .. choix.dm .. "/p" .. jeton(s) .. "_coupe") > 0.5 then teindre(e, "E0443E", "FFFFFF")
  else teindre(e, teinte(tonumber(jeton(s)) - 1) or "17352C", "FFFFFF") end
end
local function build() -- son chemin et son etape, de 1 a 5
  local c, n = etiquette(158):match("(%d+),(%d+)$")
  return CHEMINS[(tonumber(c) or -1) + 1], (tonumber(n) or 0) + 1
end
function FN.chemin(e) local c = build(); ecrire(e, c and c[1] or "") end
function FN.etape(e) local c, n = build(); ecrire(e, c and c[n + 1] and n .. " · " .. c[n + 1] or "") end
function FN.piste(e) -- nom et role d'une ligne du panneau Pistes
  local a = V["/droz/piste/" .. e.t.n]
  local la = a and a[1] == 1
  ecrire(e, la and ((a[2] or "") .. ((a[3] or "") ~= "" and a[3] ~= a[2] and "  ·  " .. a[3] or "")) or "")
  teindre(e, la and "2A2E34" or "15171A", "FFFFFF")
end
function FN.place(e) -- un bouton de choix : nom du plugin a cette place
  local f, n = e.t.f, tonumber(e.t.n)
  local a = V["/droz/" .. f .. n .. "/nom"]
  local la = a and a[3] == 1
  local nom = la and a[1] or tostring(n)
  if la and (a[2] or "") ~= "" and a[2] ~= a[1] then nom = nom .. "\n" .. a[2] end
  ecrire(e, nom)
  if choix[f] == n then teindre(e, "FF5C1F", "FFFFFF")
  elseif la then teindre(e, "3A3F47", "FFFFFF") else teindre(e, "15171A", "565C65") end
end
function FN.kit(e) -- le nom d'une case de la page Kit
  local s = jeton("s" .. e.t.n)
  local a = V[resoudre("/droz/{dm}/etiquette/{e" .. e.t.n .. "}")]
  local nom = a and a[1] or ""
  ecrire(e, nom ~= "" and nom or "·")
  if tostring(choix.t) == s and nom ~= "" then teindre(e, "FF5C1F", "FFFFFF")
  elseif nom ~= "" then teindre(e, teinte(tonumber(s) - 1) or "3A3F47", "FFFFFF") else teindre(e, "15171A", "565C65") end
end
function FN.musicien(e)
  local a = V["/droz/musicien/" .. e.t.n]
  local la = a and a[1] == 1
  local note = la and a[5] and a[5] >= 0 and NOTES[a[5] % 12] or ""
  ecrire(e, la and (a[2] .. (a[4] == 1 and "  ·  silence" or note ~= "" and "  ·  " .. note or "")) or "Aucun musicien " .. e.t.n)
  teindre(e, la and "3A3F47" or "15171A", la and "FFFFFF" or "565C65")
end
function FN.proposition(e)
  local n = tonumber(e.t.n)
  local a = V["/droz/proposition/" .. n]
  local v = a and a[1] or -1
  local t
  if v < 0 then t = "rien à proposer"
  elseif n == 1 then t = NOTES[v % 12] .. (v >= 12 and " mineur" or " majeur")
  else t = v .. " %" end
  ecrire(e, t)
  teindre(e, a and a[2] == 1 and "FFFFFF" or v >= 0 and "35B59B" or "15171A", v >= 0 and "0E0F11" or "8A9099")
end
function FN.etat(e)
  local f = e.t.f
  if not enLigne then ecrire(e, "Cosmogony\nne répond pas"); teindre(e, "7A1F1F", "FFFFFF"); return end
  if f then
    local a = V["/droz/" .. f .. choix[f] .. "/nom"]
    if e.t.s and a and a[3] == 1 and choix.ds == 0 then ecrire(e, "Séquenceur éteint"); teindre(e, "5A4312", "FFFFFF"); return end
    if not a or a[3] ~= 1 then ecrire(e, "Pas de " .. TITRES[f] .. "\nouvert ici"); teindre(e, "5A4312", "FFFFFF"); return end
  end
  ecrire(e, "Connecté"); teindre(e, "17352C", "9FE3CF")
end

local function rafraichir(e)
  local t = e.t
  if t.fn then FN[t.fn](e); return end
  if t.k == "f" then
    if e.touche then return end
    local v = e.p and nombre(e.p, tonumber(t.i or 1)) or 0
    if v < 0 then v = 0 elseif v > 1 then v = 1 end
    if e.pose ~= v then e.pose = v; e.c.values.x = v end
  elseif t.k == "x" then
    if e.touche then return end
    local x, y = nombre(e.p), nombre(e.q)
    if yBas == false then y = 1 - y end
    if e.pose ~= x then e.pose = x; e.c.values.x = x end
    if e.poseY ~= y then e.poseY = y; e.c.values.y = y end
  elseif t.k == "l" then
    if e.p then
      local a = V[e.p]
      local s = a and tostring(a[tonumber(t.i or 1)] or "") or ""
      if t.apres then s = s:match("|(.*)$") or s end
      if t.court then s = s:gsub("%s*%(.-%)", "") end -- place etroite : sans la precision entre parentheses
      ecrire(e, s ~= "" and s or t.def or "")
    end
    if t.c then
      if allume(e) then teindre(e, t.c, t.ec or "FFFFFF") else teindre(e, t.z or "2A2E34", "D5D8DC") end
    end
  elseif t.k == "g" then
    local a = V[e.p]
    local r = a and math.floor(a[tonumber(t.i or 1)] * (tonumber(t.nb or 2) - 1) + 0.5) or -1
    local oui = ("," .. t.dans .. ","):find("," .. r .. ",", 1, true) ~= nil
    if e.vu ~= oui then e.vu = oui; e.c.visible = oui end
  end
end

-- Adresses que lit chaque texte calcule
local LIT = {
  drop = { "/cosmo/etat/drop", "/droz/live/drop/arme" }, partie = { "/cosmo/etat/partie", "/droz/live/partie/armee" },
  rec = { "/droz/live/looper" }, longueur = { "/droz/live/looper" }, nom_partie = { "/cosmo/etat/partie", "/droz/live/partie/armee" },
  choix_live = { "/droz/{dm}/etiquette/158" }, chemin = { "/droz/{dm}/etiquette/158" }, etape = { "/droz/{dm}/etiquette/158" },
  grille = { "/droz/live/grilles" }, galaxie = { "/droz/live/galaxie" }, mesure = { "/droz/live/mesure" },
}
local function lectures(e)
  local t = e.t
  if t.fn == "scene" then
    if t.m then return { t.m .. "memoires", t.m .. "memoire/" .. t.n } end
    return { "/cosmo/etat/pleins", "/cosmo/etat/snapshot", "/cosmo/etat/arme", "/droz/live/scene/" .. t.n }
  elseif t.fn == "prise" then return { "/droz/live/prise/" .. t.n }
  elseif t.fn == "coupe" then return { "/droz/{dm}/etiquette/{e" .. t.n .. "}", "/droz/{dm}/p{s" .. t.n .. "}_coupe", "/droz/{dm}/etiquette/159" }
  elseif t.fn == "piste" then return { "/droz/piste/" .. t.n }
  elseif t.fn == "place" then return { "/droz/" .. t.f .. t.n .. "/nom" }
  elseif t.fn == "kit" then return { "/droz/{dm}/etiquette/{e" .. t.n .. "}", "/droz/{dm}/etiquette/159" }
  elseif t.fn == "musicien" then return { "/droz/musicien/" .. t.n }
  elseif t.fn == "proposition" then return { "/droz/proposition/" .. t.n }
  elseif t.fn == "etat" then return t.f and { "/droz/{" .. t.f .. "}/nom" } or {}
  end
  return LIT[t.fn] or {}
end

PLACE_DS = nil -- la place du sequenceur de la Drum Machine choisie : 0 = eteint, nil = pas encore dit
local function relier() -- a chaque choix : les controles lisent les adresses du nouveau choix
  aRelier = false
  parAdresse = {}
  local seq = V["/droz/dm" .. choix.dm .. "/seq"]
  PLACE_DS = seq and seq[1] or nil
  if PLACE_DS and PLACE_DS > 0 then choix.ds = PLACE_DS
  else -- eteint, ou pas encore dit : un Drum Sequencer ouvert a cote, jamais celui d'une autre Drum Machine ; sinon rien
    choix.ds = 0
    for n = NOMBRE.ds, 1, -1 do
      local a, pris = V["/droz/ds" .. n .. "/nom"], false
      for m = 1, NOMBRE.dm do pris = pris or nombre("/droz/dm" .. m .. "/seq") == n end
      if a and a[3] == 1 and not pris then choix.ds = n end
    end
  end
  local function lire(e, a)
    local l = parAdresse[a]
    if not l then l = {}; parAdresse[a] = l end
    l[#l + 1] = e
  end
  for _, e in ipairs(tous) do
    e.p = e.t.p and resoudre(e.t.p) or nil
    e.lit = e.t.lit and resoudre(e.t.lit) or nil
    e.q = e.t.q and e.t.k == "x" and resoudre(e.t.q) or nil
    if e.p then lire(e, e.p) end
    if e.q then lire(e, e.q) end
    if e.lit and e.lit ~= e.p then lire(e, e.lit) end
    for _, a in ipairs(lectures(e)) do lire(e, resoudre(a)) end
    rafraichir(e)
  end
end

local function saluer(t)
  salut = t
  local p = pager and pager.children[page + 1]
  sendOSC("/droz/bonjour", (resoudre(p and p.tag:match("vue=([^;]+)") or "cosmo"):gsub(",%?", "")))
end

local function choisir(f, n)
  if choix[f] == n then return end
  choix[f] = n
  relier()
  saluer(getMillis())
end

local function agir(e)
  local t = e.t
  local quoi = t["do"]
  if quoi == "choisir" then choisi[t.f] = true; choisir(t.f, tonumber(t.n))
  elseif quoi == "piste" then choisir("t", tonumber(jeton("s" .. t.n)))
  elseif quoi == "garder" then garder = not garder; for _, x in ipairs(tous) do if x.t["do"] == "garder" then rafraichir(x) end end
  elseif quoi == "scene" then
    sendOSC(garder and "/cosmo/garder" or "/cosmo/snapshot", tonumber(t.n))
    if garder then garder = false; for _, x in ipairs(tous) do if x.t["do"] == "garder" then rafraichir(x) end end end
  elseif quoi == "galaxie" then
    local g, nb = nombre("/droz/live/galaxie"), nombre("/droz/live/galaxie", 2)
    if nb > 0 then sendOSC("/droz/cosmo/cmd/note", 200 + (g - 1 + tonumber(t.n)) % nb) end
  elseif quoi == "bascule" then -- voyant 0 / 1 lu ici : on envoie l'inverse
    sendOSC(resoudre(t.a), nombre(resoudre(t.lit), tonumber(t.i or 1)) > 0.5 and 0 or 1)
  elseif t.pas and t.ord then
    local o, ici = {}, 1
    for n in t.ord:gmatch("%d+") do o[#o + 1] = tonumber(n) end
    local v = math.floor(nombre(resoudre(t.a)) * (#o - 1) + 0.5)
    for i, n in ipairs(o) do if n == v then ici = i end end
    local neuf, vu = o[math.max(1, math.min(#o, ici + tonumber(t.pas)))] / (#o - 1), V[resoudre(t.a)]
    if vu then vu[1] = neuf end -- un second appui rapide part d'ici, sans attendre le retour
    envoyer(resoudre(t.a), neuf)
  elseif t.pas then envoyer(resoudre(t.a) .. "/pas", tonumber(t.pas))
  elseif t.a then envoyer(resoudre(t.a), tonumber(t.v or 1) + (t.plus and tonumber(jeton(t.plus)) - 1 or 0)) end
end

function init()
  local function visiter(c)
    if c.name == "pages" then pager = c end
    local tag = c.tag
    if tag and tag:sub(1, 2) == "k=" then
      local e = { c = c, t = {} }
      for cle, val in tag:gmatch("([^=;]+)=([^;]*)") do e.t[cle] = val end
      tous[#tous + 1] = e
      parNom[c.name] = e
    end
    for i = 1, #c.children do visiter(c.children[i]) end
  end
  visiter(self)
  relier()
end

function update()
  local t = getMillis()
  local pg = pager and pager.values.page or 0
  if pg ~= page then page = pg; saluer(t) elseif t - salut > 2000 then saluer(t) end
  local la = t - entendu < 5000
  if la ~= enLigne then
    enLigne = la
    for _, e in ipairs(tous) do if e.t.fn == "etat" then rafraichir(e) end end
  end
  if appui and t > appui.quand then
    agir(appui.e)
    if appui.e.t.tenir then appui = nil else appui.quand = t + 110 end
  end
  for e, x in pairs(tenus) do
    if t > x.quand then x.quand = t + 500; sendOSC(x.a, x.v or tonumber(e.t.v)) end
  end
  if aRelier then
    local avant = choix.ds
    relier()
    if choix.ds ~= avant then saluer(t) end
  end
end

--- Un pad : le doigt, et ou est le haut. L'appli peut compter y depuis le haut ou le bas : le doigt tranche, une fois.
local function sensY(c)
  if yBas ~= nil then return end
  local d = c.pointers and c.pointers[1]
  local h = c.frame and c.frame.h or 0
  if not d or h <= 0 then return end
  local doigt, y = d.y / h, c.values.y
  if doigt < 0.35 and doigt >= 0 or doigt > 0.65 and doigt <= 1 then
    if math.abs(y - (1 - doigt)) < 0.15 then yBas = true elseif math.abs(y - doigt) < 0.15 then yBas = false; aRelier = true end
  end
end
local function envoyerPad(e, x, y)
  if e.dernier ~= x then e.dernier = x; envoyer(e.p, x) end
  if e.dernierY ~= y then e.dernierY = y; envoyer(e.q, y) end
end

-- Le pad Rolls : pas deux macros, un roll tant que le doigt reste. 300 + 21 * (coups - 2) + montee (0 a 20), 233 : lache
local function jouerRolls(e, x, y)
  local a = tenus[e] and tenus[e].a or resoudre("/droz/{dm}/cmd/note")
  if a:find("?", 1, true) then return end
  local v = 300 + 21 * math.floor(math.max(0, math.min(1, x)) * 4 + 0.5) + math.floor(math.max(0, math.min(1, y)) * 20 + 0.5)
  if tenus[e] and tenus[e].v == v then return end
  tenus[e] = { a = a, v = v, quand = getMillis() + 500 }
  sendOSC(a, v)
end

--- Le doigt s'en va. Le bouton ROLL et un pad Rolls font le meme roll : celui qui reste tenu le garde.
local function relacher(e, v)
  local a = tenus[e].a
  tenus[e] = nil
  if v == 233 then
    for autre, x in pairs(tenus) do
      local w = x.v or tonumber(autre.t.v)
      if x.a == a and (w == 232 or w >= 300) then sendOSC(a, w); return end
    end
  end
  sendOSC(a, v)
end

local function doubleTouche(e)
  local t = getMillis()
  local double = e.t.d ~= nil and e.tape ~= nil and t - e.tape < 300
  e.tape = t
  return double
end

function onReceiveNotify(quoi, nom)
  local e = parNom[nom]
  if not e then return end
  local x = e.c.values
  if e.t.k == "b" then
    if quoi ~= "touch" then return end
    if e.t.rel then
      if x.touch then tenus[e] = { a = resoudre(e.t.a), quand = getMillis() + 500 }; sendOSC(tenus[e].a, tonumber(e.t.v))
      elseif tenus[e] then relacher(e, tonumber(e.t.rel)) end
    elseif x.touch then
      if e.t.tenir then appui = { e = e, quand = getMillis() + 700 }; return end
      agir(e)
      if e.t.pas then appui = { e = e, quand = getMillis() + 450 } end
    elseif appui and appui.e == e then appui = nil end
  elseif e.t.k == "x" then
    local n = tonumber((e.t.p or ""):match("{X(%d)}"))
    local p = n and padLive(n)
    if tenus[e] and not x.touch then relacher(e, 233); return end
    if tenus[e] or quoi == "touch" and x.touch and p and p[2] == "" then -- un roll ne part qu'au moment ou le doigt se pose
      sensY(e.c); jouerRolls(e, x.x, yBas == false and 1 - x.y or x.y)
      return
    end
    if quoi == "touch" then
      e.touche, e.pose, e.poseY = x.touch, nil, nil
      if x.touch then e.centre = doubleTouche(e)
      elseif e.centre or (e.t.res and etiquette(158):sub(1, 1) == "1") then -- deux touches rapides, ou le ressort : au repos
        e.centre = false
        envoyerPad(e, repos(e, e.p), repos(e, e.q))
        e.dernier, e.dernierY = nil, nil
        return
      end
    end
    if e.touche and not e.centre then
      sensY(e.c)
      envoyerPad(e, x.x, yBas == false and 1 - x.y or x.y)
    end
    if not e.touche then e.dernier, e.dernierY = nil, nil end
  elseif e.t.k == "f" then
    if quoi == "touch" then
      e.touche = x.touch
      e.pose = nil
      if x.touch then
        e.centre = doubleTouche(e)
      elseif e.centre then -- deux touches rapides : la valeur de repos, posee quand le doigt s'en va
        e.centre, e.dernier = false, nil
        x.x = repos(e, e.p)
        envoyer(e.p, x.x)
        return
      end
    end
    if (e.touche or quoi == "touch") and not e.centre then
      if e.dernier ~= x.x and e.p then e.dernier = x.x; envoyer(e.t.a and resoudre(e.t.a) or e.p, x.x) end
    end
    if not e.touche then e.dernier = nil end
  end
end

function onReceiveOSC(message, connections)
  local adresse = message[1]
  if adresse:sub(1, 6) ~= "/droz/" and adresse:sub(1, 7) ~= "/cosmo/" then return false end
  entendu = getMillis()
  local args = {}
  for i, a in ipairs(message[2] or {}) do args[i] = a.value end
  local avant = V[adresse]
  V[adresse] = args
  -- une place montre autre chose (case du kit, macro, pad, sequenceur) : ses reglages sont a une autre adresse
  if not avant or avant[1] ~= args[1] then
    local place, n = adresse:match("^/droz/(dm%d)/etiquette/(%d+)$")
    n = tonumber(n)
    if place == "dm" .. choix.dm and (n >= 130 and n <= 157 or n >= 26 + choix.t * 6 and n < 32 + choix.t * 6) or adresse == "/droz/dm" .. choix.dm .. "/seq" or adresse:match("^/droz/dm%d/seq$") and (PLACE_DS or 0) == 0 then aRelier = true end
  end
  -- rien de choisi encore, place vide, une autre est ouverte : on y va
  local f, k = adresse:match("^/droz/(%a+)(%d+)/nom$")
  if f == "ds" and (PLACE_DS or 0) == 0 and (not avant or avant[3] ~= args[3]) then aRelier = true end
  if f and NOMBRE[f] and args[3] == 1 then
    local a = V["/droz/" .. f .. choix[f] .. "/nom"]
    if a and a[3] ~= 1 and not choisi[f] then choisir(f, tonumber(k)) end
  end
  local l = parAdresse[adresse]
  if l then for i = 1, #l do rafraichir(l[i]) end end
  return true
end
