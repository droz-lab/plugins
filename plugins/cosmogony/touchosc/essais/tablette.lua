-- Fausse tablette : joue racine.lua et les scripts des controles comme TouchOSC, en UDP, contre un vrai Cosmogony.
--   lua5.1 essais/tablette.lua plan.lua scenario.lua   (plan.lua : ecrit par essais/plan_lua.py)
local socket = require "socket"
io.stdout:setvbuf("line")
local plan, scenario = dofile(arg[1]), arg[2]
local udp = assert(socket.udp()); assert(udp:setsockname("127.0.0.1", 9101)); udp:settimeout(0)
local ffi_pack = {}
local function be32(n) n = n % 4294967296; return string.char(math.floor(n / 16777216) % 256, math.floor(n / 65536) % 256, math.floor(n / 256) % 256, n % 256) end
local function flottant(x)
  if x == 0 then return "\0\0\0\0" end
  local s = 0; if x < 0 then s = 1; x = -x end
  local m, e = math.frexp(x); m = math.floor((m * 2 - 1) * 8388608 + 0.5); e = e + 126
  return be32(s * 2147483648 + e * 8388608 + m)
end
local function chaine(s) return s .. string.rep("\0", 4 - #s % 4) end
envoyes = {}
local function sendOSC(chemin, ...)
  assert(type(chemin) == "string", "sendOSC : chemin"); assert(not chemin:find("[{}?]"), "adresse non resolue : " .. chemin)
  local t, d = ",", ""
  assert(select("#", ...) > 0, "sans argument : " .. chemin)
  for i = 1, select("#", ...) do
    local v = select(i, ...)
    if type(v) == "number" then t = t .. "f"; d = d .. flottant(v) elseif type(v) == "string" then t = t .. "s"; d = d .. chaine(v) else error("sendOSC : argument " .. tostring(v) .. " pour " .. chemin) end
  end
  envoyes[#envoyes + 1] = { chemin, ... }
  udp:sendto(chaine(chemin) .. chaine(t) .. d, "127.0.0.1", 9100)
end
local function lire(d)
  local function s(i) local f = d:find("\0", i, true); return d:sub(i, f - 1), i + math.floor((f - i + 4) / 4) * 4 end
  local a, i = s(1); local t; t, i = s(i); local r = {}
  for c in t:sub(2):gmatch(".") do
    if c == "s" then local v; v, i = s(i); r[#r + 1] = { tag = "s", value = v }
    else
      local b1, b2, b3, b4 = d:byte(i, i + 3); i = i + 4; local n = ((b1 * 256 + b2) * 256 + b3) * 256 + b4
      if c == "i" then r[#r + 1] = { tag = "i", value = n >= 2147483648 and n - 4294967296 or n }
      else
        local e = math.floor(n / 8388608) % 256; local m = n % 8388608
        local v = e == 0 and 0 or math.ldexp(1 + m / 8388608, e - 127); if n >= 2147483648 then v = -v end
        r[#r + 1] = { tag = "f", value = v }
      end
    end
  end
  return { a, r }
end

local function Color(r, g, b, a) for _, v in ipairs { r, g, b, a } do assert(v >= 0 and v <= 1) end; return { r = r, g = g, b = b, a = a } end
local PROPS = { LABEL = { textColor = true }, GROUP = {}, PAGER = {}, BUTTON = {}, FADER = {}, XY = {}, BOX = {} }
tousControles = {}
local ordre = {}
local racine
local function monter(n)
  local etat = { name = n.nom, tag = n.tag or "", visible = true, color = n.couleur, textColor = n.encre }
  local vals = {}; for k, v in pairs(n.valeurs) do vals[k] = v end
  local c, env
  local proxy = setmetatable({}, { __index = function(_, k) assert(n.valeurs[k] ~= nil, "valeur inconnue " .. k .. " sur " .. n.type); return vals[k] end,
    __newindex = function(_, k, v)
      assert(n.valeurs[k] ~= nil, "valeur inconnue " .. k .. " sur " .. n.type); assert(type(v) == type(n.valeurs[k]), "type de " .. k)
      if vals[k] == v then return end
      vals[k] = v; if env and env.onValueChanged then env.onValueChanged(k) end end })
  local enfants = {}
  local pointeurs = {}
  local methodes = { pointers = pointeurs, frame = n.frame, values = proxy, children = enfants, notify = function(_, cle, v) if env and env.onReceiveNotify then env.onReceiveNotify(cle, v) end end }
  c = setmetatable({}, { __index = function(_, k) if methodes[k] then return methodes[k] end; assert(etat[k] ~= nil or k == "textColor", "propriete inconnue " .. tostring(k)); return etat[k] end,
    __newindex = function(_, k, v) assert(k == "color" or k == "visible" or k == "tag" or PROPS[n.type][k], "propriete " .. k .. " sur " .. n.type); etat[k] = v end })
  if not racine then racine = c end
  if n.script then
    env = setmetatable({ self = c, root = racine, sendOSC = sendOSC, Color = Color, getMillis = function() return math.floor(socket.gettime() * 1000) % 100000000 end }, { __index = _G })
    local f = assert(loadstring(n.script, n.nom)); setfenv(f, env); f()
  end
  assert(not tousControles[n.nom], "deux controles nommes " .. n.nom)
  ordre[#ordre + 1] = n.nom
  tousControles[n.nom] = { c = c, n = n, etat = etat, vals = vals, pointeurs = pointeurs }
  for i, e in ipairs(n.enfants) do enfants[i] = monter(e) end
  if c == racine then racineEnv = env end
  return c
end
monter(plan)
racineEnv.init()

function attendre(s)
  local fin = socket.gettime() + s
  repeat
    while true do local d = udp:receive(); if not d then break end; racineEnv.onReceiveOSC(lire(d), {}) end
    racineEnv.update(); socket.sleep(0.008)
  until socket.gettime() >= fin
end
pages = {} -- celles du fichier : nom -> rang
for i, p in ipairs(tousControles.pages.n.enfants) do pages[p.nom:sub(6)] = i end
function allerPage(nom) tousControles.pages.c.values.page = assert(pages[nom], "pas de page " .. nom) - 1 end
--- Un controle par son tag (morceaux exacts « cle=valeur »), sur la page n.
function trouver(...)
  local cherche = { ... }
  for _, nom in ipairs(ordre) do
    local x = tousControles[nom]
    if x and x.n.tag then
      local ok = true
      for _, m in ipairs(cherche) do if not (";" .. x.n.tag .. ";"):find(";" .. m .. ";", 1, true) then ok = false end end
      if ok then return x end
    end
  end
  error("pas de controle " .. table.concat(cherche, " "))
end
function appuyer(x, duree) local v = x.c.values; v.touch = true; v.x = 1; if duree then attendre(duree) end; v.x = 0; v.touch = false end
function glisser(x, a) local v = x.c.values; v.touch = true; local d = v.x; for k = 1, 10 do v.x = d + (a - d) * k / 10; attendre(0.02) end; v.touch = false end
--- Un doigt sur un pad, y vers le haut. Y_EN_HAUT=1 : une appli ou y = 0 est en haut.
local enHaut = os.getenv("Y_EN_HAUT") == "1"
function promener(x, a, b, tenir)
  local v, h = x.c.values, x.n.frame.h
  for k = 0, 10 do
    local py = (1 - b) * h * k / 10 + h * 0.5 * (1 - k / 10)
    x.pointeurs[1] = { ID = 0, x = 0, y = py }
    v.x = a * k / 10 + 0.5 * (1 - k / 10); v.y = enHaut and py / h or 1 - py / h
    if k == 0 then v.touch = true end
    attendre(0.02)
  end
  if tenir then attendre(tenir) end
  x.pointeurs[1] = nil; v.touch = false
end
echecs = 0
function verifier(ok, quoi) if not ok then echecs = echecs + 1 end; print((ok and "  OK     " or "  ECHEC  ") .. quoi) end
function photo(fichier)
  local f = assert(io.open(fichier, "w"))
  for nom, x in pairs(tousControles) do
    local function hex(c) if type(c) == "table" then return string.format("%02X%02X%02X", c.r * 255 + .5, c.g * 255 + .5, c.b * 255 + .5) end; return c or "" end
    f:write(nom, "\t", hex(x.etat.color), "\t", hex(x.etat.textColor), "\t", tostring(x.etat.visible), "\t", tostring(x.vals.x or ""), "\t", (tostring(x.vals.text or ""):gsub("\n", "\\n")), "\t", x.n.type == "XY" and tostring(enHaut and 1 - x.vals.y or x.vals.y) or "", "\n")
  end
  f:close()
end
dofile(scenario)
print(echecs == 0 and "tablette : tout passe" or "tablette : ECHEC")
os.exit(echecs == 0 and 0 or 1)
