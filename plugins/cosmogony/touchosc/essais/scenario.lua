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
verifier(val("/droz/orb2/nom", 3) == 1 and val("/droz/ds1/nom", 3) == 1 and val("/droz/dm1/nom", 3) == 1 and val("/droz/bio1/nom", 3) == 1 and val("/droz/ore1/nom", 3) == 1, "les plugins ouverts sont annonces")

-- Chaque adresse lue par une page existe vraiment
local places = { ds = "ds1", dm = "dm1", orb = "orb1", bio = "bio1", t = "1", o = "1" }
local absentes, nb = {}, 0
for pg = 1, 7 do allerPage(pg); attendre(2.5) end
for nom, x in pairs(tousControles) do
  for cle, a in (x.n.tag or ""):gmatch("([^=;]+)=([^;]*)") do
    if (cle == "p" or cle == "lit" or cle == "a") and not a:find("/cmd/", 1, true) and not a:find("{[semn]%d") and not a:find("/etiquette/", 1, true) and not a:find("^/droz/ore[2-6]") and not a:find("^/droz/musicien/[2-6]") and not (cle == "a" and (a:find("^/cosmo/") or a:find("^/droz/piste/"))) then
      local r = a:gsub("{(%w+)}", places); nb = nb + 1
      if cle == "a" and x.n.type == "BUTTON" and not x.n.tag:find("pas=", 1, true) then r = r:gsub("/bascule$", "") end
      if not V[r] then absentes[r] = true end
    end
  end
end
local l = {}; for a in pairs(absentes) do l[#l + 1] = a end; table.sort(l)
verifier(#l == 0, nb .. " adresses de la tablette, inconnues des plugins : " .. table.concat(l, " "))

-- Live
allerPage(1); attendre(1)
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
verifier(val("/cosmo/etat/drop") ~= 0 or val("/droz/live/drop/arme") ~= 0, "drop lance"); photo(sortie .. "/etat1.tsv")
appuyer(trouver("k=b", "a=/droz/cosmo/cmd/annuler")); attendre(1); verifier(val("/cosmo/etat/drop") == 0 and val("/droz/live/drop/arme") == 0, "drop annule")

local bpm = tonumber((val("/droz/cosmo/tempo", 2):match("^[%d.]+")))
appuyer(trouver("k=b", "a=/droz/cosmo/tempo", "pas=1")); attendre(1); verifier(tonumber((val("/droz/cosmo/tempo", 2):match("^[%d.]+"))) == bpm + 1, "tempo : 1 BPM par appui")

-- Pistes
allerPage(2); attendre(1)
appuyer(trouver("k=b", "a=/droz/piste/2/coupe")); attendre(1); verifier(val("/droz/piste/2", 4) == 1, "piste 2 coupee"); photo(sortie .. "/etat2.tsv")
appuyer(trouver("k=b", "a=/droz/piste/2/coupe")); attendre(1); verifier(val("/droz/piste/2", 4) == 0, "piste 2 revenue")

-- Drum Sequencer
allerPage(3); attendre(1.5)
local style = val("/droz/ds1/style", 2)
appuyer(trouver("k=b", "a=/droz/{ds}/style", "pas=1"), 1.2); attendre(0.8); verifier(val("/droz/ds1/style", 2) ~= style, "style : tenir + fait defiler (" .. tostring(style) .. " puis " .. tostring(val("/droz/ds1/style", 2)) .. ")")
glisser(trouver("k=f", "p=/droz/{ds}/densite"), 0.7); attendre(0.8); verifier(math.abs(val("/droz/ds1/densite") - 0.7) < 0.02, "densite du Drum Sequencer")
appuyer(trouver("k=b", "a=/droz/{ds}/muet_3/bascule")); attendre(0.8); verifier(val("/droz/ds1/muet_3") == 1, "snare coupee")
appuyer(trouver("k=b", "a=/droz/{ds}/cmd/garder")); attendre(1)
appuyer(trouver("k=b", "a=/droz/{ds}/freeze/bascule")); attendre(0.8); verifier(val("/droz/ds1/freeze") == 1, "freeze"); photo(sortie .. "/etat3.tsv")
appuyer(trouver("k=b", "a=/droz/{ds}/freeze/bascule")); attendre(0.5)

-- Drum Machine
allerPage(4); attendre(2)
local kit = val("/droz/dm1/etiquette/128")
appuyer(trouver("k=b", "a=/droz/{dm}/cmd/note", "v=101")); attendre(1.5); verifier(val("/droz/dm1/etiquette/128") ~= kit, "kit suivant (" .. tostring(kit) .. " puis " .. tostring(val("/droz/dm1/etiquette/128")) .. ")")
appuyer(trouver("k=b", "do=piste", "n=3")); attendre(0.5)
local piste = tonumber(val("/droz/dm1/etiquette/132"))
local son = val("/droz/dm1/etiquette/" .. (16 + piste))
appuyer(trouver("k=b", "v=150", "plus=t")); attendre(1); verifier(val("/droz/dm1/etiquette/" .. (16 + piste)) ~= son, "son suivant sur la piste de la case 3 (" .. tostring(son) .. " puis " .. tostring(val("/droz/dm1/etiquette/" .. (16 + piste))) .. ")")
glisser(trouver("k=f", "p=/droz/{dm}/p{t}_m2"), 0.9); attendre(0.8); verifier(math.abs(val("/droz/dm1/p" .. (piste + 1) .. "_m2") - 0.9) < 0.02, "macro 2 de cette piste")
glisser(trouver("k=f", "p=/droz/{dm}/p{s3}_niveau"), 0.5); attendre(0.8); verifier(math.abs(val("/droz/dm1/p" .. (piste + 1) .. "_niveau") - 0.5) < 0.03, "niveau de la case 3")
glisser(trouver("k=f", "p=/droz/{dm}/kit_filtre"), 0.2); attendre(0.6)
do local v = trouver("k=f", "p=/droz/{dm}/kit_filtre").c.values; v.touch = true; v.touch = false; attendre(0.08); v.touch = true; v.touch = false end
attendre(0.8); verifier(val("/droz/dm1/kit_filtre") == 0.5, "deux touches rapides : le filtre du kit revient au centre")
glisser(trouver("k=f", "p=/droz/{dm}/kit_filtre"), 0.4); attendre(0.8); photo(sortie .. "/etat4.tsv")

-- Orbiter
allerPage(5); attendre(1)
appuyer(trouver("k=b", "do=choisir", "f=orb", "n=2")); attendre(1.5)
local role = val("/droz/orb2/role", 2)
for _ = 1, 5 do appuyer(trouver("k=b", "a=/droz/{orb}/role", "pas=1")); attendre(0.05) end
attendre(1); verifier(role == "Basse" and val("/droz/orb2/role", 2) == "Lead" and val("/droz/orb1/role", 2) == "Basse", "Orbiter 2 : cinq appuis rapides, de Basse a Lead ; l'autre ne bouge pas")
verifier(trouver("k=g", "dans=6").etat.visible and not trouver("k=g", "dans=0,1").etat.visible, "les reglages du Lead apparaissent")
local jeu = val("/droz/orb2/etiquette/0"); appuyer(trouver("k=b", "a=/droz/{orb}/cmd/note", "v=101")); attendre(1); verifier(val("/droz/orb2/etiquette/0") ~= jeu, "jeu suivant (" .. tostring(jeu) .. " puis " .. tostring(val("/droz/orb2/etiquette/0")) .. ")")
glisser(trouver("k=f", "p=/droz/{orb}/vie"), 0.65); attendre(0.8); verifier(math.abs(val("/droz/orb2/vie") - 0.65) < 0.02 and math.abs(val("/droz/orb1/vie") - 0.4) < 0.02, "Vie de l'Orbiter 2 seulement")
appuyer(trouver("k=b", "a=/droz/{orb}/cmd/memoire", "v=4")); attendre(0.5); appuyer(trouver("k=b", "a=/droz/{orb}/cmd/garder")); attendre(1.5)
-- (la case 3 est deja prise partout : la scene gardee dans Cosmogony)
verifier(val("/droz/orb2/memoires", 1) >= 8 and val("/droz/orb1/memoires", 1) < 8, "case 4 gardee dans l'Orbiter 2 seulement : " .. val("/droz/orb2/memoires", 1) .. ", case " .. val("/droz/orb2/memoires", 2)); photo(sortie .. "/etat5.tsv")

-- Biocycles
allerPage(6); attendre(1.5)
appuyer(trouver("k=b", "do=choisir", "f=o", "n=2")); attendre(0.3)
glisser(trouver("k=f", "p=/droz/{bio}/o{o}_max"), 0.6); attendre(0.8); verifier(math.abs(val("/droz/bio1/o2_max") - 0.6) < 0.02, "maximum de la courbe 2")
appuyer(trouver("k=b", "a=/droz/{bio}/eco_type", "pas=1")); attendre(1); verifier(val("/droz/bio1/eco_type", 2) ~= "Aucun", "ecosysteme : " .. tostring(val("/droz/bio1/eco_type", 2)))
appuyer(trouver("k=b", "a=/droz/{bio}/cmd/varier")); attendre(2); photo(sortie .. "/etat6.tsv")

-- Oreille
allerPage(7); attendre(1.5)
glisser(trouver("k=f", "p=/droz/ore1/seuil"), 0.5); attendre(0.8); verifier(math.abs(val("/droz/ore1/seuil") - 0.5) < 0.02, "seuil de l'Oreille"); photo(sortie .. "/etat7.tsv")
