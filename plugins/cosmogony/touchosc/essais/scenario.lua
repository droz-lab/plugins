-- Ouvrir : Cosmogony, un Drum Sequencer, une Drum Machine, deux Orbiter, un Biocycles, une Oreille.
local sortie = os.getenv("SORTIE") or "/tmp"
local V = {}
do -- espion : tout ce qui arrive
  local vrai = racineEnv.onReceiveOSC
  racineEnv.onReceiveOSC = function(m, c) local a = {}; for i, x in ipairs(m[2]) do a[i] = x.value end; V[m[1]] = a; return vrai(m, c) end
end
local function val(a, i) return V[a] and V[a][i or 1] end
local function dernier(chemin) for i = #envoyes, 1, -1 do if envoyes[i][1] == chemin then return envoyes[i][2] end end end
attendre(4)
verifier((not pages.orbiter or val("/droz/orb2/nom", 3) == 1) and val("/droz/ds1/nom", 3) == 1 and val("/droz/dm1/nom", 3) == 1 and (not pages.biocycles or val("/droz/bio1/nom", 3) == 1) and (not pages.oreille or val("/droz/ore1/nom", 3) == 1), "les plugins ouverts sont annonces")

-- Chaque adresse lue par une page existe vraiment
local places = { ds = "ds" .. (val("/droz/dm1/seq") or 1), dm = "dm1", orb = "orb1", bio = "bio1", t = "1", o = "1" }
local absentes, nb = {}, 0
attendre(0.5)
for pg in pairs(pages) do allerPage(pg); attendre(2.5) end
for nom, x in pairs(tousControles) do
  for cle, a in (x.n.tag or ""):gmatch("([^=;]+)=([^;]*)") do
    if (cle == "p" or cle == "q" or cle == "lit" or cle == "a") and not a:find("/cmd/", 1, true) and not a:find("{[semncLXY]%d") and not a:find("^/droz/looper/") and not a:find("/etiquette/", 1, true) and not a:find("^/droz/ore[2-6]") and not a:find("^/droz/musicien/[2-6]") and not (cle == "a" and (a:find("^/cosmo/") or a:find("^/droz/piste/"))) then
      local r = a:gsub("{(%w+)}", places); nb = nb + 1
      if cle == "a" and x.n.type == "BUTTON" and not x.n.tag:find("pas=", 1, true) then r = r:gsub("/bascule$", "") end
      if not V[r] then absentes[r] = true end
    end
  end
end
local l = {}; for a in pairs(absentes) do l[#l + 1] = a end; table.sort(l)
verifier(#l == 0, nb .. " adresses de la tablette, inconnues des plugins : " .. table.concat(l, " "))

if pages.live then
-- Live
allerPage("live"); attendre(1)
glisser(trouver("k=f", "p=/droz/cosmo/energie"), 0.8); attendre(1)
verifier(math.abs(val("/droz/cosmo/energie") - 0.8) < 0.02, "energie de Cosmogony : 80 %")
verifier(math.abs(trouver("k=f", "p=/droz/cosmo/energie").vals.x - 0.8) < 0.02, "le curseur reste ou il a ete pose")
glisser(trouver("k=f", "a=/cosmo/bus/2"), 0.3); attendre(0.6)
verifier(math.abs(val("/cosmo/etat/bus/2") - 0.3) < 0.02 and val("/cosmo/etat/verrou/2") == 1, "bus 2 regle et verrouille")
appuyer(trouver("k=b", "a=/cosmo/verrou/2")); attendre(0.6); verifier(val("/cosmo/etat/verrou/2") == 0, "bus 2 deverrouille")
appuyer(trouver("k=b", "do=garder")); appuyer(trouver("k=b", "do=scene", "n=3")); attendre(0.8)
verifier(val("/cosmo/etat/pleins") == 4, "scene gardee dans la case 3")
appuyer(trouver("k=b", "do=scene", "n=3")); attendre(0.3); verifier(dernier("/cosmo/snapshot") == 3, "scene 3 rappelee"); attendre(2.2)
verifier(val("/cosmo/etat/snapshot") == 3, "scene 3 active")
appuyer(trouver("k=b", "a=/droz/cosmo/tonique", "pas=1")); attendre(2.5); verifier(val("/cosmo/etat/tonique") == 10, "tonalite : un demi-ton plus haut")
appuyer(trouver("k=b", "a=/cosmo/partie", "v=2")); attendre(2.5); verifier(val("/cosmo/etat/partie") == 2, "partie Couplet")
appuyer(trouver("k=b", "a=/droz/cosmo/effet1/bascule")); attendre(0.8); verifier(val("/droz/cosmo/effet1") == 1, "effet 1 allume")
appuyer(trouver("k=b", "a=/droz/cosmo/effet1/bascule")); attendre(0.6)
appuyer(trouver("k=b", "a=/droz/cosmo/cmd/drop")); attendre(0.6)
verifier(val("/cosmo/etat/drop") ~= 0 or val("/droz/live/drop/arme") ~= 0, "drop lance"); photo(sortie .. "/etat_live.tsv")
appuyer(trouver("k=b", "a=/droz/cosmo/cmd/annuler")); attendre(1); verifier(val("/cosmo/etat/drop") == 0 and val("/droz/live/drop/arme") == 0, "drop annule")

local bpm = tonumber((val("/droz/cosmo/tempo", 2):match("^[%d.]+")))
appuyer(trouver("k=b", "a=/droz/cosmo/tempo", "pas=1")); attendre(1); verifier(tonumber((val("/droz/cosmo/tempo", 2):match("^[%d.]+"))) == bpm + 1, "tempo : 1 BPM par appui")
end

if pages.pistes then
-- Pistes
allerPage("pistes"); attendre(1)
appuyer(trouver("k=b", "a=/droz/piste/2/coupe")); attendre(1); verifier(val("/droz/piste/2", 4) == 1, "piste 2 coupee"); photo(sortie .. "/etat_pistes.tsv")
appuyer(trouver("k=b", "a=/droz/piste/2/coupe")); attendre(1); verifier(val("/droz/piste/2", 4) == 0, "piste 2 revenue")
end

if pages.machine then
-- Drum Machine : la page Live
allerPage("machine"); attendre(2.5)
local DS = "/droz/ds" .. val("/droz/dm1/seq") .. "/"
verifier(val("/droz/dm1/seq") >= 1 and val(DS .. "nom", 3) == 1, "la Drum Machine dit ou est son sequenceur (" .. DS .. ")")
local style = val(DS .. "style", 2)
appuyer(trouver("k=b", "a=/droz/{ds}/style", "pas=1"), 1.2); attendre(0.8); verifier(val(DS .. "style", 2) ~= style, "style : tenir + fait defiler (" .. tostring(style) .. " puis " .. tostring(val(DS .. "style", 2)) .. ")")
local function suivant(quoi, adresse, ...)
  local avant = val(adresse); appuyer(trouver("k=b", ...)); attendre(1.5)
  verifier(val(adresse) ~= avant, quoi .. " suivant (" .. tostring(avant) .. " puis " .. tostring(val(adresse)) .. ")")
end
suivant("kit", "/droz/dm1/etiquette/128", "a=/droz/{dm}/cmd/note", "v=101")
suivant("rythme", DS .. "etiquette/12", "a=/droz/{ds}/cmd/note", "v=101")
suivant("rythme", DS .. "etiquette/12", "a=/droz/{ds}/cmd/note", "v=101")
local titre = trouver("fn=macro", "n=1").vals.text
suivant("macro 1", "/droz/dm1/etiquette/146", "a=/droz/{dm}/cmd/note", "v=208")
verifier(trouver("fn=macro", "n=1").vals.text ~= titre, "son nom change aussi : " .. titre .. " puis " .. trouver("fn=macro", "n=1").vals.text)
appuyer(trouver("k=b", "a=/droz/{dm}/cmd/note", "v=200")); attendre(1)
verifier(trouver("fn=macro", "n=1").vals.text == titre, "et revient")
glisser(trouver("k=f", "p=/droz/{dm}/{L2}"), 0.8); attendre(0.8); verifier(math.abs(val("/droz/dm1/live_vivant") - 0.8) < 0.02, "macro Vivant : " .. tostring(val("/droz/dm1/live_vivant", 2)))
do -- la longueur du freeze suit l'ordre de l'ecran, pas celui du parametre
  local lu = {}
  for _ = 1, 9 do appuyer(trouver("k=b", "a=/droz/{ds}/freeze_longueur", "pas=-1")); attendre(0.1) end; attendre(0.8)
  for i = 1, 8 do lu[i] = tostring(val(DS .. "freeze_longueur", 2)); appuyer(trouver("k=b", "a=/droz/{ds}/freeze_longueur", "pas=1")); attendre(0.8) end
  verifier(table.concat(lu, ", ") == "½ temps, 1 temps, 2 temps, ½ mesure, 1 mesure, 2 mesures, 4 mesures, 4 mesures", "longueur du freeze : " .. table.concat(lu, ", "))
end
verifier(trouver("fn=macro", "n=2").vals.text == "Vivant", "les macros ont leur nom")
do -- Build, son chemin et ses etapes, les gestes
  local function etats() return val("/droz/dm1/etiquette/158") end
  appuyer(trouver("k=b", "v=249")); attendre(0.8); verifier(etats():match("^%d,%d,%d,1,") ~= nil, "Build allume (" .. etats() .. ")")
  appuyer(trouver("k=b", "v=251")); attendre(0.8); verifier(trouver("fn=etape").vals.text == "2 · + hat", "Build : etape suivante (" .. trouver("fn=etape").vals.text .. ")")
  appuyer(trouver("k=b", "v=255")); attendre(0.8); verifier(trouver("fn=chemin").vals.text == "Tribal", "Build : chemin suivant (" .. trouver("fn=chemin").vals.text .. ")")
  appuyer(trouver("k=b", "v=254")); attendre(0.5)
  appuyer(trouver("k=b", "v=250")); appuyer(trouver("k=b", "v=249")); attendre(0.8); verifier(etats():match("^%d,%d,%d,0,0,0$") ~= nil, "Build rendu")
  for n, v in ipairs { 246, 247, 248 } do
    local avant = val("/droz/dm1/etiquette/16") .. val(DS .. "densite") .. val(DS .. "complexite") .. val(DS .. "energie") .. val(DS .. "etiquette/12")
    appuyer(trouver("k=b", "v=" .. v)); attendre(4.5)
    print("         geste " .. v .. (avant ~= val("/droz/dm1/etiquette/16") .. val(DS .. "densite") .. val(DS .. "complexite") .. val(DS .. "energie") .. val(DS .. "etiquette/12") and " : change" or " : rien de visible"))
  end
  verifier(val("/droz/dm1/etiquette/159"):match("^%d+$") and #val("/droz/dm1/etiquette/159") == 16, "une couleur par piste : " .. val("/droz/dm1/etiquette/159"))
end
suivant("pad 2", "/droz/dm1/etiquette/155", "a=/droz/{dm}/cmd/note", "v=221")
appuyer(trouver("k=b", "a=/droz/{dm}/cmd/note", "v=217")); attendre(1)
local pad = trouver("k=x", "p=/droz/{dm}/{X1}")
promener(pad, 0.7, 0.9); attendre(0.8)
verifier(math.abs(val("/droz/dm1/live_ouverture") - 0.7) < 0.02 and math.abs(val("/droz/dm1/live_energie") - 0.9) < 0.02, "pad Energie : vers le haut = plus d'energie")
verifier(trouver("fn=pad", "n=1", "ax=3").vals.text == "↑ Frappe", "l'axe porte le nom de sa macro")
appuyer(trouver("k=b", "v=239")); attendre(0.8); promener(pad, 0.2, 0.3); attendre(0.8)
verifier(val("/droz/dm1/live_ouverture") == 0.5 and val("/droz/dm1/live_energie") == 0.5, "ressort : le pad lache revient au neutre")
appuyer(trouver("k=b", "v=239")); attendre(0.5); promener(pad, 0.65, 0.8); attendre(0.5)
do
  local avant = #envoyes
  appuyer(trouver("k=b", "v=230"), 3.2); attendre(0.2)
  local n = 0
  for i = avant + 1, #envoyes do if envoyes[i][1] == "/droz/dm1/cmd/note" and envoyes[i][2] == 230 then n = n + 1 end end
  verifier(n >= 4, "fill : repete tant que le doigt reste (" .. n .. ")")
end
 verifier(dernier("/droz/dm1/cmd/note") == 231, "fill : lache avec le doigt")
do -- le pad Rolls : le 4e, jusqu'a le trouver avec sa fleche
  local rolls, tours = trouver("k=x", "p=/droz/{dm}/{X4}"), 0
  local depart = val("/droz/dm1/etiquette/157")
  while val("/droz/dm1/etiquette/157") ~= "16" and tours < 25 do appuyer(trouver("k=b", "a=/droz/{dm}/cmd/note", "v=223")); attendre(0.4); tours = tours + 1 end
  verifier(trouver("fn=pad", "n=4", "ax=1").vals.text == "Rolls" and trouver("fn=pad", "n=4", "ax=2").vals.text == "Plus vite →", "la fleche montre le pad Rolls")
  local avant = #envoyes
  promener(rolls, 1, 1, 1.2); attendre(0.2)
  local n, autres = 0, 0
  for i = avant + 1, #envoyes do
    if envoyes[i][1]:find("/live_") or envoyes[i][1]:find("?", 1, true) then autres = autres + 1 elseif envoyes[i][1] == "/droz/dm1/cmd/note" and envoyes[i][2] == 404 then n = n + 1 end
  end
  verifier(n >= 3 and autres == 0, "pad Rolls : en haut a droite = 404, repete tant que le doigt reste (" .. n .. ", autres " .. autres .. ")")
  verifier(dernier("/droz/dm1/cmd/note") == 233, "pad Rolls : lache avec le doigt")
  local roll = trouver("k=b", "v=232"); roll.c.values.touch = true; roll.c.values.x = 1; attendre(0.1)
  promener(rolls, 1, 1); verifier(dernier("/droz/dm1/cmd/note") == 232, "pad Rolls lache, bouton ROLL encore tenu : le roll continue")
  roll.c.values.x = 0; roll.c.values.touch = false; verifier(dernier("/droz/dm1/cmd/note") == 233, "ROLL lache : il s'arrete")
  photo(sortie .. "/etat_rolls.tsv")
  for _ = 1, tours do appuyer(trouver("k=b", "a=/droz/{dm}/cmd/note", "v=219")); attendre(0.15) end; attendre(0.8)
  verifier(val("/droz/dm1/etiquette/157") == depart, "la fleche de gauche ramene le pad d'avant")
end
appuyer(trouver("k=b", "do=choisir", "f=dm", "n=2")); attendre(0.5)
do
  local avant = #envoyes
  appuyer(trouver("k=b", "a=/droz/{ds}/cmd/drop")); attendre(0.3)
  local faux = false
  for i = avant + 1, #envoyes do faux = faux or tostring(envoyes[i][1]):find("cmd/drop") and envoyes[i][1] == DS .. "cmd/drop" end
  verifier(not faux, "l'autre place : son DROP ne part pas vers le sequenceur de la premiere")
end
appuyer(trouver("k=b", "do=choisir", "f=dm", "n=1")); attendre(1.5)

appuyer(trouver("k=b", "v=234")); attendre(1); verifier(val("/droz/dm1/p1_coupe") == 1, "sans kick")
verifier(trouver("fn=coupe", "n=1").etat.color.r > 0.8, "la piste coupee est rouge"); appuyer(trouver("k=b", "v=234")); attendre(1); verifier(val("/droz/dm1/p1_coupe") == 0, "le kick revient")
appuyer(trouver("k=b", "a=/droz/{dm}/p{s3}_coupe/bascule")); attendre(0.8)
appuyer(trouver("k=b", "a=/droz/{dm}/cmd/note", "v=242")); attendre(0.8); verifier(val("/droz/dm1/etiquette/158"):match("^0,2,2,") ~= nil, "Agit sur : les sons seulement, memoires et Varier")
appuyer(trouver("k=b", "a=/droz/{dm}/cmd/note", "v=240")); attendre(0.5)
appuyer(trouver("k=b", "a=/droz/{ds}/cmd/garder")); attendre(1.5); verifier(val(DS .. "memoires") > 0, "une memoire gardee"); photo(sortie .. "/etat_machine.tsv")
appuyer(trouver("k=b", "a=/droz/{dm}/p{s3}_coupe/bascule")); appuyer(trouver("k=b", "v=238")); attendre(1); verifier(val("/droz/dm1/live_vivant") == 0.5, "tout au neutre")

-- Le bandeau, depuis n'importe quel onglet : le looper enregistre un reglage d'un autre plugin
appuyer(trouver("k=b", "a=/droz/looper/rec")); attendre(0.6); verifier(val("/droz/live/looper") == 1, "REC allume")
appuyer(trouver("k=b", "a=/droz/looper/longueur", "v=-1")); attendre(0.5); verifier(val("/droz/live/looper", 2) == 1, "boucles d'une mesure")
appuyer(trouver("k=b", "a=/droz/{dm}/cmd/note", "v=101")); attendre(0.8); appuyer(trouver("k=b", "a=/droz/{ds}/cmd/note", "v=101")); attendre(0.8); appuyer(trouver("k=b", "a=/droz/{ds}/style", "pas=1")); attendre(1)
verifier(val("/droz/live/looper", 3) == 0, "REC : un kit, un rythme ou un style ne deviennent pas des boucles")
promener(pad, 0.9, 0.1, 0.5)
do local v = pad.c.values; for k = 1, 40 do pad.pointeurs[1] = nil; v.x = 0.5 + 0.4 * math.sin(k / 4); if k == 1 then v.touch = true end; attendre(0.08) end; v.touch = false end
attendre(1.5)
local prises = 0
for n = 1, 6 do if (val("/droz/live/prise/" .. n, 3) or 0) > 0 then prises = prises + 1 end end
verifier(prises == 2 and val("/droz/live/prise/1", 2) ~= "", "deux boucles, une par axe : " .. tostring(val("/droz/live/prise/1", 1)) .. " / " .. tostring(val("/droz/live/prise/1", 2)) .. ", " .. tostring(val("/droz/live/prise/2", 2)))
appuyer(trouver("k=b", "a=/droz/looper/rec")); attendre(4.5); verifier(val("/droz/live/looper") == 0, "REC eteint")
verifier(val("/droz/live/prise/1", 3) == 3 and val("/droz/live/prise/2", 3) == 3, "elles tournent")
do
  local min, max = 1, 0
  for _ = 1, 40 do attendre(0.06); local x = val("/droz/dm1/live_ouverture"); min, max = math.min(min, x), math.max(max, x) end
  verifier(max - min > 0.2, ("le reglage bouge tout seul (%.2f a %.2f)"):format(min, max))
end
appuyer(trouver("k=b", "a=/droz/looper/prise/1/muet")); attendre(0.6); verifier(val("/droz/live/prise/1", 3) == 4, "boucle 1 coupee")
if pages.kit then allerPage("kit"); attendre(1.5) end; photo(sortie .. "/etat_looper.tsv")
appuyer(trouver("k=b", "a=/droz/looper/prise/1/effacer")); attendre(0.6); verifier(val("/droz/live/prise/1", 3) == 0 and val("/droz/live/prise/2", 3) == 3, "boucle 1 effacee, la 2 garde sa place")
appuyer(trouver("k=b", "a=/droz/looper/vider")); attendre(0.5); verifier(val("/droz/live/prise/2", 3) == 3, "Vider : un appui court ne fait rien")
appuyer(trouver("k=b", "a=/droz/looper/vider"), 1); attendre(0.6); verifier(val("/droz/live/looper", 3) == 0, "Vider : tenir efface tout")
end

if pages.kit then
-- Kit
attendre(0.5)
appuyer(trouver("k=b", "do=piste", "n=3")); attendre(0.5)
local piste = tonumber(val("/droz/dm1/etiquette/132"))
local son = val("/droz/dm1/etiquette/" .. (16 + piste))
appuyer(trouver("k=b", "v=150", "plus=t")); attendre(1); verifier(val("/droz/dm1/etiquette/" .. (16 + piste)) ~= son, "son suivant sur la piste de la case 3 (" .. tostring(son) .. " puis " .. tostring(val("/droz/dm1/etiquette/" .. (16 + piste))) .. ")")
glisser(trouver("k=f", "p=/droz/{dm}/p{t}_{c2}"), 0.9); attendre(0.8); verifier(math.abs(val("/droz/dm1/p" .. (piste + 1) .. "_m2") - 0.9) < 0.02, "macro 2 de cette piste")
glisser(trouver("k=f", "p=/droz/{dm}/p{s3}_niveau"), 0.5); attendre(0.8); verifier(math.abs(val("/droz/dm1/p" .. (piste + 1) .. "_niveau") - 0.5) < 0.03, "niveau de la case 3")
glisser(trouver("k=f", "p=/droz/{dm}/kit_filtre"), 0.2); attendre(0.6)
do local v = trouver("k=f", "p=/droz/{dm}/kit_filtre").c.values; v.touch = true; v.touch = false; attendre(0.08); v.touch = true; v.touch = false end
attendre(0.8); verifier(val("/droz/dm1/kit_filtre") == 0.5, "deux touches rapides : le filtre du kit revient au centre")
glisser(trouver("k=f", "p=/droz/{dm}/kit_filtre"), 0.4); attendre(0.8); photo(sortie .. "/etat_kit.tsv")
end

if pages.orbiter then
-- Orbiter
allerPage("orbiter"); attendre(1)
appuyer(trouver("k=b", "do=choisir", "f=orb", "n=2")); attendre(1.5)
local role = val("/droz/orb2/role", 2)
for _ = 1, 5 do appuyer(trouver("k=b", "a=/droz/{orb}/role", "pas=1")); attendre(0.05) end
attendre(1); verifier(role == "Basse" and val("/droz/orb2/role", 2) == "Lead" and val("/droz/orb1/role", 2) == "Basse", "Orbiter 2 : cinq appuis rapides, de Basse a Lead ; l'autre ne bouge pas")
local jeu = val("/droz/orb2/etiquette/0"); appuyer(trouver("k=b", "a=/droz/{orb}/cmd/note", "v=101")); attendre(1); verifier(val("/droz/orb2/etiquette/0") ~= jeu, "jeu suivant (" .. tostring(jeu) .. " puis " .. tostring(val("/droz/orb2/etiquette/0")) .. ")")
local idee = val("/droz/orb2/etiquette/1"); appuyer(trouver("k=b", "a=/droz/{orb}/cmd/note", "v=103")); attendre(2); verifier(val("/droz/orb2/etiquette/1") ~= idee and val("/droz/orb2/etiquette/1"):find("%d") ~= nil, "idee suivante (" .. tostring(idee) .. " puis " .. tostring(val("/droz/orb2/etiquette/1")) .. ")")
promener(trouver("k=x", "p=/droz/{orb}/vie"), 0.65, 0.6); attendre(0.8); verifier(math.abs(val("/droz/orb2/vie") - 0.65) < 0.02 and math.abs(val("/droz/orb1/vie") - 0.4) < 0.02, "Vie de l'Orbiter 2 seulement")
appuyer(trouver("k=b", "a=/droz/{orb}/cmd/memoire", "v=4")); attendre(0.5); appuyer(trouver("k=b", "a=/droz/{orb}/cmd/garder")); attendre(1.5)
-- (la case 3 est deja prise partout : la scene gardee dans Cosmogony)
verifier(val("/droz/orb2/memoires", 1) >= 8 and val("/droz/orb1/memoires", 1) < 8, "case 4 gardee dans l'Orbiter 2 seulement : " .. val("/droz/orb2/memoires", 1) .. ", case " .. val("/droz/orb2/memoires", 2)); photo(sortie .. "/etat_orbiter.tsv")
end

if pages.biocycles then
-- Biocycles
allerPage("biocycles"); attendre(1.5)
local ens = val("/droz/bio1/etiquette/8"); appuyer(trouver("k=b", "a=/droz/{bio}/cmd/note", "v=101")); attendre(1.5); verifier(val("/droz/bio1/etiquette/8") ~= ens, "ensemble suivant (" .. tostring(ens) .. " puis " .. tostring(val("/droz/bio1/etiquette/8")) .. ")")
glisser(trouver("k=f", "p=/droz/{bio}/o2_max"), 0.6); attendre(0.8); verifier(math.abs(val("/droz/bio1/o2_max") - 0.6) < 0.02, "maximum de la courbe 2")
appuyer(trouver("k=b", "a=/droz/{bio}/eco_type", "pas=1")); attendre(1); verifier(val("/droz/bio1/eco_type", 2) ~= "Aucun", "ecosysteme : " .. tostring(val("/droz/bio1/eco_type", 2)))
appuyer(trouver("k=b", "a=/droz/{bio}/cmd/varier")); attendre(2); photo(sortie .. "/etat_biocycles.tsv")
end

if pages.oreille then
-- Oreille
allerPage("oreille"); attendre(1.5)
glisser(trouver("k=f", "p=/droz/ore1/seuil"), 0.5); attendre(0.8); verifier(math.abs(val("/droz/ore1/seuil") - 0.5) < 0.02, "seuil de l'Oreille"); photo(sortie .. "/etat_oreille.tsv")
end

