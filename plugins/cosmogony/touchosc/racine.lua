-- Droz Live : toute la logique est ici. Chaque controle dit ce qu'il fait dans son « tag » (cle=valeur;...), ce script
-- le lit a l'ouverture. Rien n'est envoye par les messages OSC de TouchOSC : pas de boucle avec les retours.
--   k   b bouton, f fader, l texte, g groupe visible selon une valeur
--   a   adresse envoyee, v valeur (plus=t : v + numero de la piste) ; pas=1/-1 : /pas, repete tant que le doigt reste ; do : action de la tablette
--   d   valeur de repos, posee par deux touches rapides ; def : texte quand le plugin n'en donne pas ; court=1 : sans parentheses
--   p   adresse lue ; i : numero de l'argument ; lit : adresse qui allume, eq / bit / ne : comment ; c : couleur allumee
-- Entre accolades, ce qui est choisi : {ds} {dm} {orb} {bio} la place, {t} la piste du kit, {o} la courbe, {s1}..{s16}
-- la piste de chaque case de la page Kit.
local PAGES = { "cosmo", "cosmo", "cosmo,{ds}", "cosmo,{dm}", "cosmo,{orb}", "cosmo,{bio}", "cosmo,ore1,ore2,ore3,ore4,ore5,ore6" }
local NOMBRE = { ds = 2, dm = 2, orb = 12, bio = 8 }
local TITRES = { ds = "Drum Sequencer", dm = "Drum Machine", orb = "Orbiter", bio = "Biocycles" }
local PHASES = { [0] = "DROP", "MONTÉE", "RESPIRATION", "IMPACT" }
local NOTES = { [0] = "Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" }
local GESTES = { [0] = "Enregistrer un geste", "Attend la mesure", "Enregistre", "En boucle" }

local choix = { ds = 1, dm = 1, orb = 1, bio = 1, t = 1, o = 1 }
local choisi = {}                             -- familles ou la personne a choisi : on ne change plus a sa place
local garder = false
local tous, parNom, parAdresse = {}, {}, {}   -- controles ; par nom ; adresse resolue -> controles qui la lisent
local V = {}                                  -- derniere valeur recue par adresse
local pager, page = nil, -1
local salut, entendu = -10000, -10000
local appui = nil                             -- bouton + / - tenu
local enLigne = nil

local function couleur(h, a)
  return Color(tonumber(h:sub(1, 2), 16) / 255, tonumber(h:sub(3, 4), 16) / 255, tonumber(h:sub(5, 6), 16) / 255, a or 1)
end

local function jeton(n)
  if NOMBRE[n] then return n .. choix[n] end
  if n == "t" or n == "o" then return tostring(choix[n]) end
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
function FN.geste(e)
  local g = nombre("/cosmo/etat/geste")
  ecrire(e, GESTES[g] or "")
  teindre(e, g > 0 and "FF5C1F" or "2A2E34", "FFFFFF")
end
function FN.mesure(e) ecrire(e, "Mesure " .. nombre("/droz/live/mesure")) end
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
  elseif nom ~= "" then teindre(e, "3A3F47", "FFFFFF") else teindre(e, "15171A", "565C65") end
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
  if not enLigne then ecrire(e, "Cosmogony ne répond pas"); teindre(e, "7A1F1F", "FFFFFF"); return end
  if f then
    local a = V["/droz/" .. f .. choix[f] .. "/nom"]
    if not a or a[3] ~= 1 then ecrire(e, "Pas de " .. TITRES[f] .. " ouvert ici"); teindre(e, "5A4312", "FFFFFF"); return end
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
  elseif t.k == "l" then
    if e.p then
      local a = V[e.p]
      local s = a and tostring(a[tonumber(t.i or 1)] or "") or ""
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
  grille = { "/droz/live/grilles" }, galaxie = { "/droz/live/galaxie" }, geste = { "/cosmo/etat/geste" }, mesure = { "/droz/live/mesure" },
}
local function lectures(e)
  local t = e.t
  if t.fn == "scene" then
    if t.m then return { t.m .. "memoires", t.m .. "memoire/" .. t.n } end
    return { "/cosmo/etat/pleins", "/cosmo/etat/snapshot", "/cosmo/etat/arme", "/droz/live/scene/" .. t.n }
  elseif t.fn == "piste" then return { "/droz/piste/" .. t.n }
  elseif t.fn == "place" then return { "/droz/" .. t.f .. t.n .. "/nom" }
  elseif t.fn == "kit" then return { "/droz/{dm}/etiquette/{e" .. t.n .. "}" }
  elseif t.fn == "musicien" then return { "/droz/musicien/" .. t.n }
  elseif t.fn == "proposition" then return { "/droz/proposition/" .. t.n }
  elseif t.fn == "etat" then return t.f and { "/droz/{" .. t.f .. "}/nom" } or {}
  end
  return LIT[t.fn] or {}
end

local function relier() -- a chaque choix : les controles lisent les adresses du nouveau choix
  parAdresse = {}
  local function lire(e, a)
    local l = parAdresse[a]
    if not l then l = {}; parAdresse[a] = l end
    l[#l + 1] = e
  end
  for _, e in ipairs(tous) do
    e.p = e.t.p and resoudre(e.t.p) or nil
    e.lit = e.t.lit and resoudre(e.t.lit) or nil
    if e.p then lire(e, e.p) end
    if e.lit and e.lit ~= e.p then lire(e, e.lit) end
    for _, a in ipairs(lectures(e)) do lire(e, resoudre(a)) end
    rafraichir(e)
  end
end

local function saluer(t)
  salut = t
  sendOSC("/droz/bonjour", resoudre(PAGES[page + 1] or "cosmo"))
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
  elseif t.pas then sendOSC(resoudre(t.a) .. "/pas", tonumber(t.pas))
  elseif t.a then sendOSC(resoudre(t.a), tonumber(t.v or 1) + (t.plus and tonumber(jeton(t.plus)) - 1 or 0)) end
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
  if appui and t > appui.quand then appui.quand = t + 110; agir(appui.e) end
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
    if x.touch then
      agir(e)
      if e.t.pas then appui = { e = e, quand = getMillis() + 450 } end
    elseif appui and appui.e == e then appui = nil end
  elseif e.t.k == "f" then
    if quoi == "touch" then
      e.touche = x.touch
      e.pose = nil
      if x.touch then
        e.centre = doubleTouche(e)
      elseif e.centre then -- deux touches rapides : la valeur de repos, posee quand le doigt s'en va
        e.centre, e.dernier = false, nil
        x.x = tonumber(e.t.d)
        sendOSC(e.p, x.x)
        return
      end
    end
    if (e.touche or quoi == "touch") and not e.centre then
      if e.dernier ~= x.x and e.p then e.dernier = x.x; sendOSC(e.t.a and resoudre(e.t.a) or e.p, x.x) end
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
  -- la case d'une piste du kit a change : ses reglages sont a une autre adresse
  local place, n = adresse:match("^/droz/(dm%d)/etiquette/(%d+)$")
  if place == "dm" .. choix.dm and tonumber(n) >= 130 and tonumber(n) <= 145 and (not avant or avant[1] ~= args[1]) then relier(); return true end
  -- rien de choisi encore, place vide, une autre est ouverte : on y va
  local f, k = adresse:match("^/droz/(%a+)(%d+)/nom$")
  if f and NOMBRE[f] and args[3] == 1 then
    local a = V["/droz/" .. f .. choix[f] .. "/nom"]
    if a and a[3] ~= 1 and not choisi[f] then choisir(f, tonumber(k)) end
  end
  local l = parAdresse[adresse]
  if l then for i = 1, #l do rafraichir(l[i]) end end
  return true
end
