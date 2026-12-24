-- @nom Toile
-- @aide Sans arme : un appui sur R2 lance une toile là où tu regardes, au sol ou en l'air. Croix pour lâcher.
--
-- TOILE, un plugin du menu CHAMPION, écrit pour Krimo. Notre code, nos réglages : rien n'est repris d'un autre mod.
-- Version 7 : la toile se voit, le corps pend au bout, grande vrille quand tu lâches haut.
-- Version 6 : un appui sur R2 = une toile, quand tu veux. Rien à tenir.
-- Version 5 : après le saut, le jeu freine le perso tout seul (mesuré en jeu). Le menu tient maintenant la vitesse à chaque image
-- quand sa ligne « Pose toile » existe, et ton élan continue après avoir lâché.
-- Les poses du corps passent par le menu (nos dessins, joués par son moteur de danses).
-- Tu vises un mur au-dessus de toi : la toile s'accroche dessus. Tu vises le sol ou le vide : elle part en hauteur, dans cette direction.

------------------------------------------------------------ réglages
local LOIN     = 90     -- accroche sur un mur : distance maximum
local DECOLLE  = 13     -- élan vers le haut quand tu pars du sol
local PORTEE   = 22     -- accroche à combien de mètres devant toi
local GRAVITE  = 15     -- plus petit : plus lent et plus flottant
local ELAN     = 7      -- poussée pendant le balancement
local VIRAGE   = 14     -- force du stick gauche
local ENVOL    = 6      -- coup de pouce vers le haut quand tu lâches
local V_MAX    = 32     -- vitesse maximum, en m/s (115 km/h)
local GRIMPE   = 9      -- vitesse contre un mur
local MARGE    = 4      -- mètres gardés au-dessus du sol
local HAUTEUR  = 25     -- en dessous, la toile te tire vers le haut

local TENSION  = 8      -- plus grand : la corde se tend plus sec
local ECART    = 12     -- écart permis entre la vitesse voulue et la vraie, en m/s
local SAUT     = 6      -- hauteur du saut de départ, de 1 à 10 (6 : environ 16 m)
local DOUCEUR  = .3     -- durée du coup de pouce, en secondes : réparti, il ne secoue pas le perso

------------------------------------------------------------ outils
local sqrt, max, min, sin, cos, rad = math.sqrt, math.max, math.min, math.sin, math.cos, math.rad
local function long(x, y, z) return sqrt(x * x + y * y + z * z) end
local function libre()
  return not (player.dead() or player.in_vehicle() or player.swimming() or player.noclip() or menu.is_open())
end

local etat = "rien"                 -- rien, toile, mur, vol
local vx, vy, vz = 0, 0, 0          -- la vitesse que l'on veut
local ax, ay, az, corde = 0, 0, 0, 0
local depuis, bloque = 0, 0
local appuis, lx, ly, porte = nil, 0, 1, 22   -- appuis déjà vus ; direction de la toile, distance à plat de l'accroche
local elan, monte = 0, 0              -- coup de pouce qui reste à donner : vers l'avant, vers le haut
local avant_r, chocs = 0, 0           -- vitesse à plat au dernier passage, arrêts nets
local cx, cy                        -- direction de la caméra, à plat
local vu = -9
local lignes = 0
local viseur = "rien"
local function note(quoi)                                    -- trace dans plugins.log, pour les réglages
  if lignes >= 400 then return end
  lignes = lignes + 1
  local a, b, c = player.velocity()
  print(string.format("%.2f %s h=%.1f jeu=%.1f,%.1f,%.1f voulu=%.1f,%.1f,%.1f", time(), quoi, player.height(), a, b, c, vx, vy, vz))
end

------------------------------------------------------------ où regarde la caméra
every(.25, function()
  if etat == "rien" or lignes >= 400 then return end
  note(etat .. (native.call("IS_PED_RAGDOLL", native.ME) and " mou" or "") .. (native.call("IS_PED_JUMPING", native.ME) and " saut" or ""))
end)
every(.1, function()
  if etat == "rien" then return end
  local x, y = native.call("GET_FINAL_RENDERED_CAM_COORD")
  if not y then return end
  local px, py = player.pos()
  local dx, dy = px - x, py - y
  local d = sqrt(dx * dx + dy * dy)
  if d > .8 and d < 30 then cx, cy, vu = dx / d, dy / d, time() end
end)
local function devant()
  if cx and time() - vu < 1 then return cx, cy end
  local h = rad(player.heading())
  return -sin(h), cos(h)
end

------------------------------------------------------------ les poses du corps (ligne « Pose toile » du menu, si elle existe)
local TIR, BALANCE, JAMBES, SALTO, CHUTE, PIQUE, RECEPTION, MUR, TIR_G, BALANCE_G, VRILLE = 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
local poses, posee, fin = false, 0, 0                        -- fin : une pose qui joue une seule fois n'est pas coupée avant
local tour = false
local gauche = false                                         -- une toile sur deux part de la main gauche
local function pose(n, duree)
  if not poses or n == posee then return end
  posee, fin = n, time() + (duree or 0)
  menu.set("Pose toile", n)
end
local function pose_toile(passe)
  if passe > -5 and depuis > .5 then pose(JAMBES)
  elseif depuis > .28 then pose(gauche and BALANCE_G or BALANCE) end
end
local function pose_vol(rz, h)
  if rz < -4 and h < 2 - rz * .12 then if posee ~= RECEPTION then pose(RECEPTION, .8) end
  elseif time() < fin then return
  elseif rz < -24 and h > 25 then pose(PIQUE)
  elseif posee ~= PIQUE or rz > -18 or h < 18 then pose(CHUTE) end
end

------------------------------------------------------------ les gestes
local function borne()
  local v = long(vx, vy, vz)
  if v > V_MAX then local k = V_MAX / v; vx, vy, vz = vx * k, vy * k, vz * k end
end
local function change(e)
  if poses and etat == "toile" and e ~= "toile" then world.rope() end
  note(etat .. " -> " .. e); etat, depuis, bloque, chocs = e, 0, 0, 0 end

local function lance(qx, qy, qz, solide)
  local x, y, z = player.pos()
  local dx, dy = qx - x, qy - y
  local plat = sqrt(dx * dx + dy * dy)
  if plat < 1 then dx, dy = devant() else dx, dy = dx / plat, dy / plat end
  lx, ly, cx, cy, vu = dx, dy, dx, dy, time()
  vx, vy, vz = player.velocity()
  local haut = max(0, player.height())
  elan, avant_r = 6, 0
  -- hauteur de l'accroche : le bas du balancement doit rester au-dessus du sol
  local creux = max(3, min(12, haut - MARGE))
  local dessus = max(16, min(55, (PORTEE * PORTEE - creux * creux) / (2 * creux)))
  ax, ay, az, porte = x + dx * PORTEE, y + dy * PORTEE, z + dessus, PORTEE
  if solide and qz > z + 3 and long(qx - x, qy - y, qz - z) < LOIN then ax, ay, az, porte = qx, qy, qz, max(6, plat) end   -- un vrai mur
  if haut < 1.4 then vx, vy, vz = vx + dx * 5, vy + dy * 5, max(vz, DECOLLE) end
  corde = long(ax - x, ay - y, az - z)
  world.sound(5)
  if poses then world.rope(ax, ay, az) end
  gauche = not gauche
  pose(gauche and TIR_G or TIR)
  change("toile")
end

local function saute(x, y, z)                                -- quitter un mur : une seule vraie poussée
  vx, vy, vz, monte = x, y, z, 0
  player.set_velocity(vx, vy, vz)
  change("vol")
end

local function lache()                                       -- on garde l'élan ; le coup de pouce vient en douceur
  monte = vz > -4 and ENVOL + 5 * max(0, 1 - player.height() / HAUTEUR) or 0
  if vz > -1 and player.height() > 14 then                    -- une fois sur deux : grande vrille, ou salto en boule
    tour = not tour; pose(tour and VRILLE or SALTO, tour and 1.55 or .85)
  elseif vz > -1 and player.height() > 7 then pose(SALTO, .85) end
  change("vol")
end

local function balance(dt)
  if depuis > .3 and player.height() < .6 then change("rien"); return end   -- retombé au sol : plus de poussée
  local x, y, z = player.pos()
  local rx, ry, rz = player.velocity()
  -- un arrêt net alors qu'on pousse : il y a un mur. Une vitesse qui baisse peu à peu n'en est pas un.
  local plat = sqrt(rx * rx + ry * ry)
  if depuis > .3 and player.height() > 3 and avant_r > 10 and plat < avant_r * .35 then chocs = .15 end
  if poses and chocs <= 0 and depuis > .3 and player.height() > 3 and plat < 2 and long(vx, vy, 0) > 5 then chocs = .15 end   -- déjà contre le mur au départ
  avant_r = max(plat, avant_r - 60 * dt)
  if chocs > 0 then
    chocs = chocs - dt
    if plat > 6 then chocs = 0 elseif chocs <= 0 then world.sound(3); pose(MUR); change("mur"); return end
  end
  -- le jeu n'a pas suivi : on repart de sa vraie vitesse, sinon tout arrive d'un coup quand il reprend la main
  if long(vx - rx, vy - ry, vz - rz) > ECART then
    local k = ECART / long(vx - rx, vy - ry, vz - rz)
    vx, vy, vz = rx + (vx - rx) * k, ry + (vy - ry) * k, rz + (vz - rz) * k
  end

  local dx, dy = devant()
  local sx, sy = pad.stick("left")
  if sx * sx + sy * sy < .04 then sx, sy = 0, 0 end
  vz = vz - GRAVITE * dt
  local e = min(elan, 20 * dt); elan = elan - e; vx, vy = vx + dx * e, vy + dy * e
  vx = vx + (dx * ELAN + (dy * sx - dx * sy * .5) * VIRAGE) * dt
  vy = vy + (dy * ELAN + (-dx * sx - dy * sy * .5) * VIRAGE) * dt

  -- la corde : on garde la vitesse autour de l'accroche, pas celle qui s'en éloigne
  local bas = max(0, 1 - player.height() / HAUTEUR)          -- 1 au ras du sol, 0 en hauteur
  corde = max(8, corde - bas * 14 * dt)
  local ux, uy, uz = ax - x, ay - y, az - z
  local d = long(ux, uy, uz)
  if d > .1 and d >= corde - .3 then
    ux, uy, uz = ux / d, uy / d, uz / d
    local vers = vx * ux + vy * uy + vz * uz
    local veut = min(12, max(0, d - corde) * 4)
    if vers < veut then
      local k = (veut - vers) * min(1, dt * TENSION)          -- la corde se tend sans coup sec
      vx, vy, vz = vx + ux * k, vy + uy * k, vz + uz * k
    end
  end
  if player.height() < MARGE and vz < 2 then vz = 4 end
  borne()
  player.set_velocity(vx, vy, vz)

  local passe = (x - ax) * lx + (y - ay) * ly                -- dépassé l'accroche, de combien
  pose_toile(passe)
  if depuis > .5 and (passe > porte * .55 or (passe > 2 and vz < 0)) or depuis > 4 then lache() end
end

local function grimpe(dt)
  local dx, dy = devant()
  local rx, ry, rz = player.velocity()
  if depuis > .3 and sqrt(rx * rx + ry * ry) > 2.5 then       -- plus rien devant : on passe par-dessus le toit
    saute(dx * 12, dy * 12, 11); return
  end
  bloque = (depuis > .4 and rz < 2) and bloque + dt or 0
  vx, vy, vz = dx * 4, dy * 4, GRIMPE
  if bloque > .4 or depuis > 12 then saute(-dx * 5, -dy * 5, 6); return end
  player.set_velocity(vx, vy, vz)
end

local function vol(dt)
  local rx, ry, rz = player.velocity()
  local h = player.height()
  if depuis > .3 and h < 1.4 then change("rien"); return end
  pose_vol(rz, h)
  if poses then                                              -- le menu tient la vitesse : c'est nous qui faisons voler le perso
    if long(rx, ry, 0) < .5 * long(vx, vy, 0) then vx, vy = rx, ry end   -- un mur nous a arrêtés
    local dx, dy = devant()
    local sx, sy = pad.stick("left")
    if sx * sx + sy * sy < .04 then sx, sy = 0, 0 end
    vx = vx * (1 - .12 * dt) + (dy * sx - dx * sy) * VIRAGE * .6 * dt
    vy = vy * (1 - .12 * dt) + (-dx * sx - dy * sy) * VIRAGE * .6 * dt
    local e = min(monte, (ENVOL + 5) / DOUCEUR * dt); monte = monte - e
    vz = vz - GRAVITE * dt + e
    if vz < -7 and h < 3 - vz * .1 + vz * vz / 80 then vx, vy, vz = vx * .93, vy * .93, min(-5, vz + 70 * dt) end
    borne(); player.set_velocity(vx, vy, vz)
    return
  end
  if monte > 0 then                                          -- le coup de pouce, en plusieurs petits morceaux
    vx, vy, vz = rx, ry, rz + min(monte, (ENVOL + 5) / DOUCEUR * dt)
    monte = max(0, monte - (ENVOL + 5) / DOUCEUR * dt)
    borne(); player.set_velocity(vx, vy, vz)
  elseif rz < -7 and h < 3 - rz * .1 + rz * rz / 80 then       -- on freine avant le sol, de plus en plus
    player.set_velocity(rx * .95, ry * .95, min(-5, rz + 55 * dt))
  end
end

------------------------------------------------------------ à chaque instant
on("tick", function(dt)
  if etat == "rien" and posee ~= 0 and (time() > fin or not libre()) then pose(0) end
  if not libre() then if etat ~= "rien" then hud.clear(); viseur = "rien"; change("rien") end return end
  dt = min(dt, .1)
  depuis = depuis + dt
  local n, qx, qy, qz, solide = player.aim()
  if n ~= appuis then
    local neuf = appuis; appuis = n
    if neuf then lance(qx, qy, qz, solide); player.set_velocity(vx, vy, vz); return end
  end
  if etat == "toile" then balance(dt)
  elseif etat == "mur" then grimpe(dt)                       -- il grimpe tout seul
  elseif etat == "vol" then vol(dt) end
  if etat ~= viseur then                                     -- un viseur rond, seulement en l'air
    viseur = etat
    for i = 0, 12 do
      if etat == "rien" then hud.remove("p" .. i)
      elseif i == 0 then hud.rect("p0", 958, 538, 4, 4, "#FFFFFF")
      else hud.rect("p" .. i, 958.5 + 13 * cos(i * .5236), 538.5 + 13 * sin(i * .5236), 3, 3, etat == "toile" and "#DA1A2C" or "#FFFFFF") end
    end
  end
end)

on("press", function(b)                                      -- Croix : lâcher la toile, ou sauter du mur
  if b ~= "CROSS" or depuis < .25 or not libre() then return end
  if etat == "toile" then lache()
  elseif etat == "mur" then local dx, dy = devant(); saute(-dx * 9, -dy * 9, 15) end
end)

------------------------------------------------------------ départ et arrêt
local avant = menu.get("Pas de chute")
local saut, haut = menu.get("Super saut"), menu.get("Hauteur", "Sauts et vitesse")
menu.set("Hauteur", SAUT, "Sauts et vitesse")
menu.on("Super saut")
menu.on("Pas de chute")                                      -- ton perso ne part pas en poupée de chiffon
poses = menu.get("Pose toile") ~= nil                        -- sans cette ligne, Toile marche sans les poses
on("stop", function()
  pose(0)
  if haut then menu.set("Hauteur", haut, "Sauts et vitesse") end
  if saut == 0 then menu.off("Super saut") end
  if avant == 0 then menu.off("Pas de chute") end hud.clear() end)
notify("Range ton arme. Un appui sur R2 lance une toile là où tu regardes")
