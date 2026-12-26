-- @nom Toile
-- @aide R2 lance une toile de la main droite, L2 de la main gauche, sur le crochet affiché. Croix : lâcher, puis salto. Stick en arrière + Croix : saut arrière. Mur : il grimpe, stick bas pour tenir ou descendre, Croix pour sauter.
--
-- TOILE, un plugin du menu CHAMPION, écrit pour Krimo. Notre code, nos réglages : rien n'est repris d'un autre mod.
-- Version 17 : quand il plane sans toile, il enchaîne : bras ouverts, corps allongé, une figure (deux au plus par vol) ; pendant la montée d'un grand saut aussi.
-- Version 16 : chute libre redessinée (bras ouverts et pliés, jambes vivantes), aussi quand il tombe d'un toit sans avoir tiré de toile.
-- Version 15 : tant que Toile tourne, L2 et R2 ne servent qu'à elle : l'arme est rangée, ni visée, ni tir, ni roue d'armes. Coupe Toile pour retrouver tes armes.
-- Version 14 : une toile relancée au bon moment (quand il remonte) fait gagner de l'élan, de plus en plus à chaque toile bien enchaînée.
-- Version 12 : L2 = main gauche, R2 = main droite ; bras relâchés, jambes vivantes ; mouvements redessinés en regardant les mods Spider-Man de GTA V, IV et San Andreas.
-- Version 11 : le corps tourne autour du vrai point où la toile est collée et il est tiré vers lui ; il lâche en haut de la courbe.
-- Version 10 : plus de faux contact avec un mur (l'écart se mesure sur les vrais ordres envoyés), un appui sur R2 = une seule toile,
-- saltos espacés, plus de coup sec quand il lâche ou frôle le sol.
-- Version 9 : le corps suit la physique (pente du vol, force, virage) ; l'air freine au lieu d'une vitesse coupée net ;
-- course le long des murs, escalade au stick (côtés, tenir, descendre).
-- Version 8 : des crochets se posent sur les murs que tu vises, la toile part dessus. Plus vite, plus haut, saut et salto arrière,
-- chute libre, traction vers un point plus bas ou droit devant.
-- Version 7 : la toile se voit, le corps pend au bout, grande vrille quand tu lâches haut.
-- Version 6 : un appui sur R2 = une toile, quand tu veux. Rien à tenir.
-- Version 5 : après le saut, le jeu freine le perso tout seul (mesuré en jeu). Le menu tient maintenant la vitesse à chaque image
-- quand sa ligne « Pose toile » existe, et ton élan continue après avoir lâché.
-- Les poses du corps passent par le menu (nos dessins, joués par son moteur de danses).
-- Tu vises un mur au-dessus de toi : la toile s'accroche dessus. Tu vises le sol ou le vide : elle part en hauteur, dans cette direction.

------------------------------------------------------------ réglages
local LOIN     = 122    -- accroche sur un mur : distance maximum
local DECOLLE  = 16     -- élan vers le haut quand tu pars du sol
local PORTEE   = 22     -- accroche à combien de mètres devant toi
local GRAVITE  = 17     -- plus petit : plus lent et plus flottant
local ELAN     = 16     -- poussée pendant le balancement
local VIRAGE   = 20     -- force du stick gauche
local ENVOL    = 8      -- coup de pouce vers le haut quand tu lâches
local AIR      = .0038  -- freinage de l'air : la vitesse se stabilise toute seule vers 57 m/s (205 km/h)
local V_MAX    = 64     -- garde-fou, en m/s
local COURSE   = 2.2    -- course sur un mur : durée de l'adhérence, en secondes
local TIRE     = 44     -- traction vers un crochet plus bas ou droit devant
local GRIMPE   = 14     -- vitesse contre un mur
local SUITE    = 2.5    -- élan gagné par toile bien enchaînée, en m/s (4 fois au plus)
local MARGE    = 4      -- mètres gardés au-dessus du sol
local HAUTEUR  = 25     -- en dessous, la toile te tire vers le haut

local ECARTE   = .15    -- 0 : il tourne pile autour du point collé ; 1 : pivot droit devant, comme avant
local TIRAGE   = 20     -- force qui l'attire vers le point collé, au début de la toile
local ENROULE  = 11      -- la toile raccourcit de tant de mètres par seconde
local TENSION  = 8      -- plus grand : la corde se tend plus sec
local ECART    = 12     -- écart permis entre la vitesse voulue et la vraie, en m/s
local SAUT     = 6      -- hauteur du saut de départ, de 1 à 10 (6 : environ 16 m)
local DOUCEUR  = .45    -- durée du coup de pouce, en secondes : réparti, il ne secoue pas le perso

------------------------------------------------------------ outils
local sqrt, max, min, sin, cos, rad = math.sqrt, math.max, math.min, math.sin, math.cos, math.rad
local function long(x, y, z) return sqrt(x * x + y * y + z * z) end
-- La vitesse lue a un ou deux pas de retard. En l'air, elle est exactement l'un des derniers ordres ; sinon, un mur en a repris une partie.
local ordres, oi = {}, 0
local touche, tox, toy = false, 0, 0                         -- un mur le retient ; ce qu'il a repris, à plat
local function va(x, y, z)
  oi = oi % 5 + 1; ordres[oi] = { x, y, z }
  player.set_velocity(x, y, z)
end
local function contact()
  local rx, ry, rz = player.velocity()
  local m = 1e9; tox, toy = 0, 0
  for _, o in pairs(ordres) do
    local d = long(rx - o[1], ry - o[2], rz - o[3])
    if d < m then m, tox, toy = d, rx - o[1], ry - o[2] end
  end
  touche = m > .06 and m < 1e8
end
local function libre()
  return not (player.dead() or player.in_vehicle() or player.swimming() or player.noclip() or menu.is_open())
end

local etat = "rien"                 -- rien, toile, tire, mur, court (le long d'un mur), vol
local vx, vy, vz = 0, 0, 0          -- la vitesse que l'on veut
local ax, ay, az, corde = 0, 0, 0, 0
local colle, monta = false, false      -- toile posée sur un vrai mur ; il est déjà remonté pendant ce balancement
local qx_, qy_, qz_ = 0, 0, 0          -- le point collé
local depuis, bloque = 0, 0
local appuis, lx, ly, porte = {}, 0, 1, 22   -- appuis déjà vus ; direction de la toile, distance à plat de l'accroche
local nx, ny, perdu, serre = 0, 0, 0, 0   -- le mur qu'il longe : vers le dehors ; temps sans contact, temps de contact
local mx, my = 0, 1                 -- vers où est le mur qu'il grimpe
local ex, ey = 0, 0                 -- glissement de côté sur le mur
local suite = 0                       -- toiles bien enchaînées
local elan, monte = 0, 0              -- coup de pouce qui reste à donner : vers l'avant, vers le haut
local appui, leve, figure_t = { -9, -9 }, { true, true }, -9     -- par main (1 : R2, 2 : L2) : dernier appui pris, gâchette relevée depuis ; dernière figure
local avant_r, chocs = 0, 0           -- vitesse à plat au dernier passage, arrêts nets
local cx, cy                        -- direction de la caméra, à plat
local vu = -9
local lignes = 0
local viseur = "rien"
local garde = 0
local function nu() local w = player.weapon(); return w == 0 or w == 0xa2719263 or w == 0x5595784f end   -- mains nues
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
  local x, y, z = native.call("GET_FINAL_RENDERED_CAM_COORD")
  if not y then return end
  local px, py, pz = player.pos()
  local dx, dy = px - x, py - y
  local d = sqrt(dx * dx + dy * dy)
  plonge = z and z - pz > 1.1 * d and 1 or 0                  -- caméra bien au-dessus de lui : tu regardes en bas
  if d > .8 and d < 30 then cx, cy, vu = dx / d, dy / d, time() end
end)
local function devant()
  if cx and time() - vu < 1 then return cx, cy end
  local h = rad(player.heading())
  return -sin(h), cos(h)
end

------------------------------------------------------------ les poses du corps (ligne « Pose toile » du menu, si elle existe)
local TIR, BALANCE, COURIR, SALTO, CHUTE, PIQUE, RECEPTION, MUR, TIR_G, BALANCE_G, VRILLE, SALTO_ARR, ZIP, ETOILE, ZIP_G, BALANCE_2, BALANCE_2G, TIR_2, TIR_2G = 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19
local poses, posee, fin = false, 0, 0                        -- fin : une pose qui joue une seule fois n'est pas coupée avant
local tour, tombe = 0, 0
local figures, vols = 0, 0                                   -- figures faites pendant ce vol ; vols comptés, pour ne pas commencer toujours pareil
local pirouette, plonge = false, 0                           -- salto déjà fait pendant ce vol ; 1 : il regarde vers le bas
local essor = 0                                              -- toiles lancées : une sur trois se tient à deux mains
local gauche = false                                         -- la toile est tenue par la main gauche (L2)
local function pose(n, duree)
  if not poses or n == posee then return end
  posee, fin = n, time() + (duree or 0)
  menu.set("Pose toile", n)
end
local function acro(n, duree)                                -- figure automatique : jamais deux de suite
  if time() - figure_t < 3.5 then pose(CHUTE); return end
  figure_t = time(); pose(n, duree)
end
local function pose_toile()
  if depuis > .28 then 
    if essor % 3 == 0 then pose(gauche and BALANCE_2G or BALANCE_2) else pose(gauche and BALANCE_G or BALANCE) end
  end
end
local function pose_vol(rz, h)
  if rz < -4 and h < 2 - rz * .12 then if posee ~= RECEPTION then pose(RECEPTION, .8) end
  elseif time() < fin then return
  elseif h > 25 and rz < -10 and plonge > 0 then pose(PIQUE)
  elseif figures < 2 and depuis > 1.2 and time() - figure_t > 2.8 and h > 34 - 1.6 * min(0, rz) then      -- assez haut pour la finir
    figures, figure_t, tour = figures + 1, time(), tour % 3 + 1
    pose(({ VRILLE, SALTO_ARR, SALTO })[tour], ({ 1.55, 1.1, .85 })[tour])
  elseif h > 30 and rz < -20 then pose(ETOILE)                -- longue chute : à plat ventre sur l'air, bras ouverts
  elseif (posee == PIQUE or posee == ETOILE) and rz < -9 and h >= 20 then return
  elseif h > 12 and long(vx, vy, 0) > 14 and (vols + math.floor(depuis / 1.7)) % 2 == 1 then pose(ETOILE)   -- il file : corps allongé sur l'air
  else pose(CHUTE) end
end

------------------------------------------------------------ les gestes
local function borne(dt)                                     -- l'air freine comme le carré de la vitesse : jamais d'arrêt net
  local v = long(vx, vy, vz)
  local k = dt and 1 / (1 + AIR * v * dt) or 1
  if v * k > V_MAX then k = V_MAX / v end
  vx, vy, vz = vx * k, vy * k, vz * k
end
local function change(e)
  if poses and (etat == "toile" or etat == "tire") and e ~= "toile" and e ~= "tire" then world.rope() end
  if e == "vol" then figures, vols = 0, vols + 1 end
  note(etat .. " -> " .. e); etat, depuis, bloque, chocs, perdu, serre = e, 0, 0, 0, 0, 0 end

local function lance(qx, qy, qz, solide, main)
  gauche = main == 2
  local x, y, z = player.pos()
  local kx, ky = devant()
  local dx, dy = qx - x, qy - y
  local plat = sqrt(dx * dx + dy * dy)
  if plat < 1 then dx, dy = devant() else dx, dy = dx / plat, dy / plat end
  lx, ly, cx, cy, vu = dx, dy, dx, dy, time()
  vx, vy, vz = player.velocity()
  local haut = max(0, player.height())
  -- bon moment : la toile tenue de .55 à 1.8 s et il remonte, ou il vient juste de la lâcher
  if etat == "toile" and depuis > .55 and depuis < 1.8 and vz > -1 or etat == "vol" and depuis < .6 then suite = min(4, suite + 1)
  elseif etat ~= "toile" or depuis > .3 then suite = 0 end
  elan, avant_r = 9 * max(0, 1 - long(vx, vy, 0) / 45) + SUITE * suite, 0      -- lancé au sol : un vrai départ ; déjà vite : l'élan suffit
  -- hauteur de l'accroche : le bas du balancement doit rester au-dessus du sol
  local creux = max(3, min(12, haut - MARGE))
  local dessus = max(16, min(55, (PORTEE * PORTEE - creux * creux) / (2 * creux)))
  ax, ay, az, porte = x + dx * PORTEE, y + dy * PORTEE, z + dessus, PORTEE
  pirouette = false
  if solide and haut > 1.4 and qz <= z + 3 and (haut > 8 or qz > z - 3) and long(qx - x, qy - y, qz - z) > 10 then             -- plus bas que lui, ou droit devant : il se tire dessus
    ax, ay, az = qx, qy, qz
    world.sound(5)
    if poses then world.rope(ax, ay, az) end
    pose(gauche and ZIP_G or ZIP); change("tire"); return
  end
  colle, monta = false, false
  local tx, ty, tz = ax, ay, az                              -- où la toile est collée ; le balancement, lui, pivote devant lui
  if solide and qz > z + 3 and long(qx - x, qy - y, qz - z) < LOIN then
    tx, ty, tz = qx, qy, qz
    dx, dy = kx * .8 + dx * .2, ky * .8 + dy * .2             -- il passe le long de la façade, pas dedans
    local l = max(.1, sqrt(dx * dx + dy * dy)); dx, dy = dx / l, dy / l
    -- pivot : le vrai point, un peu ramené devant lui pour passer à côté de la façade
    local p = max(12, min(30, plat))
    ax, ay = tx + (x + dx * p - tx) * ECARTE, ty + (y + dy * p - ty) * ECARTE
    az = z + max(9, min(60, qz - z))
    dx, dy = ax - x, ay - y
    porte = max(1, sqrt(dx * dx + dy * dy)); dx, dy = dx / porte, dy / porte
    lx, ly, cx, cy, porte = dx, dy, kx, ky, min(porte, 24)
    colle, qx_, qy_, qz_ = true, tx, ty, tz
  end
  if haut < 1.4 then vx, vy, vz = vx + dx * 8, vy + dy * 8, max(vz, DECOLLE) end
  corde = long(ax - x, ay - y, az - z)
  world.sound(5)
  if poses then world.rope(tx, ty, tz) end
  essor = essor + 1
  if essor % 3 == 0 then pose(gauche and TIR_2G or TIR_2) else pose(gauche and TIR_G or TIR) end
  change("toile")
end

local function saute(x, y, z)                                -- quitter un mur : une seule vraie poussée
  vx, vy, vz, monte = x, y, z, 0
  va(vx, vy, vz)
  change("vol")
end

local function lache()                                       -- on garde l'élan ; le coup de pouce vient en douceur
  monte = vz > -6 and ENVOL + 5 * max(0, 1 - player.height() / HAUTEUR) or 0
  if vz > -6 and player.height() > 13 then                      -- chacun son tour : grande vrille, salto arrière, salto avant
    tour = tour % 3 + 1; acro(({ VRILLE, SALTO_ARR, SALTO })[tour], ({ 1.55, 1.1, .85 })[tour])
  else pose(CHUTE) end
  change("vol")
end

local function recule()                                      -- saut arrière : il repart d'où il vient en tournant
  local dx, dy = devant()
  vx, vy, vz, monte, pirouette = -dx * 15, -dy * 15, 17, 0, true
  va(vx, vy, vz)
  posee = 0; pose(SALTO_ARR, 1.1); change("vol")
end
local function figure()                                      -- en l'air sans toile : un petit rebond et un salto, une fois par vol
  if pirouette then return end
  pirouette, vz, monte = true, max(vz, 0) + 9, 0
  va(vx, vy, vz)
  posee = 0; tour = tour % 3 + 1; pose(({ VRILLE, SALTO_ARR, SALTO })[tour], ({ 1.55, 1.1, .85 })[tour])
end

local function tire(dt)                                      -- droit sur le crochet, puis il rebondit par-dessus
  local x, y, z = player.pos()
  local ux, uy, uz = ax - x, ay - y, az - z
  local d = long(ux, uy, uz)
  local rx, ry, rz = player.velocity()
  local cogne = depuis > .35 and long(rx, ry, rz) < 6
  local sol = az < z - 3 and player.height() < 7             -- il arrive en bas : on redresse avant le sol
  if d < 5 or cogne or sol or depuis > 4 then
    local p = max(1, sqrt(ux * ux + uy * uy))
    ux, uy = ux / p, uy / p
    if cogne and not sol then vx, vy = ux * 5, uy * 5; mx, my = ux, uy; vz, ex, ey = 5, 0, 0; world.sound(3); pose(MUR); change("mur"); return end
    vx, vy, vz, monte = ux * 20, uy * 20, 15, 0
    va(vx, vy, vz)
    pose(SALTO, .85); change("vol"); return
  end
  local k, v = min(1, dt * 7), min(TIRE, 14 + d * 1.2)
  vx, vy, vz = vx + (ux / d * v - vx) * k, vy + (uy / d * v - vy) * k, vz + (uz / d * v - vz) * k
  borne(); va(vx, vy, vz)
end

local function au_mur()                                      -- il se colle au mur, face à lui
  local l = long(vx, vy, 0)
  if l > 1 then mx, my = vx / l, vy / l else mx, my = devant() end
  vz, ex, ey = max(vz, 5, min(26, .65 * max(l, avant_r))), 0, 0  -- l'élan ne se perd pas : il bascule vers le haut du mur
  world.sound(3); pose(MUR); change("mur")
end

local function longe(dt, rx, ry)                              -- il frotte un mur de biais, assez vite : il se met à courir dessus
  local ox, oy = tox, toy
  local o, plat = long(ox, oy, 0), long(rx, ry, 0)
  serre = (touche and o > .4 and plat > 9 and player.height() > 3) and serre + dt or 0
  if serre < .09 then return false end
  nx, ny = ox / o, oy / o
  local garde_z = max(-3, min(11, vz))
  change("court"); vx, vy, vz = rx - nx * 5, ry - ny * 5, garde_z + 3; pose(COURIR); return true
end
local function court(dt)
  local rx, ry = player.velocity()
  local plat = long(rx, ry, 0)
  local pousse = touche and tox * nx + toy * ny or 0                -- ce que le mur a repris : il est encore là
  if pousse > .4 then perdu = 0; local t = rx * nx + ry * ny; vx, vy = rx - nx * t, ry - ny * t else perdu = perdu + dt; vx, vy = vx + nx * 5, vy + ny * 5 end
  if player.height() < 1.4 then change("rien"); return end
  if perdu > .14 then                                          -- fin du mur : il en sort avec tout son élan
    vz, monte = max(vz, 2) + 5, 0; tour = 0; acro(VRILLE, 1.55); change("vol"); va(vx, vy, vz); return
  end
  if depuis > COURSE or vz < -11 then vx, vy, vz = vx + nx * 7, vy + ny * 7, vz + 3; pose(CHUTE); change("vol"); va(vx, vy, vz); return end
  local dx, dy = devant()
  local sx, sy = pad.stick("left")
  if sx * sx + sy * sy < .04 then sx, sy = 0, 0 end
  if plat < 6 then                                             -- angle rentrant : stick vers le mur = il grimpe, sinon il rebondit
    if (dx * -sy + dy * sx) * -nx + (dy * -sy - dx * sx) * -ny > .5 then mx, my = -nx, -ny; vz, ex, ey = max(vz, 5), 0, 0; pose(MUR); change("mur")
    else local g = max(12, .6 * long(vx, vy, 0)); vx, vy, vz, monte = nx * 10 + dx * g, ny * 10 + dy * g, max(vz, 2) + 9, 0; tour = 0; acro(VRILLE, 1.55); change("vol"); va(vx, vy, vz) end
    return
  end
  local tx, ty = vx / max(1, plat), vy / max(1, plat)
  local veut = (dy * sx - dx * sy) * tx + (-dx * sx - dy * sy) * ty             -- stick dans le sens de la course : il accélère un peu
  local g = depuis / COURSE
  vx, vy = vx + tx * veut * 9 * dt, vy + ty * veut * 9 * dt
  vz = vz - GRAVITE * (.25 + .75 * g * g) * dt                                -- l'adhérence s'use : la pesanteur revient peu à peu
  borne(dt)
  vx, vy = vx - nx * 5, vy - ny * 5                                          -- appuyé contre le mur
  va(vx, vy, vz)
end

local function balance(dt)
  if depuis > .3 and player.height() < .6 then change("rien"); return end   -- retombé au sol : plus de poussée
  local x, y, z = player.pos()
  local rx, ry, rz = player.velocity()
  -- un arrêt net alors qu'on pousse : il y a un mur. Une vitesse qui baisse peu à peu n'en est pas un.
  local plat = sqrt(rx * rx + ry * ry)
  if touche and depuis > .3 and player.height() > 3 and avant_r > 10 and plat < avant_r * .35 then chocs = .15 end
  if poses and touche and chocs <= 0 and depuis > .3 and player.height() > 3 and plat < 2 and long(vx, vy, 0) > 5 then chocs = .15 end   -- déjà contre le mur au départ
  avant_r = max(plat, avant_r - 60 * dt)
  if chocs > 0 then
    chocs = chocs - dt
    if plat > 6 then chocs = 0 elseif chocs <= 0 then au_mur(); return end
  elseif poses and longe(dt, rx, ry) then va(vx, vy, vz); return
  elseif poses and touche and plat > 4 and plat < .92 * long(vx, vy, 0) then vx, vy = rx, ry   -- il glisse le long d'un mur : on suit
  end
  -- le jeu n'a pas suivi : on repart de sa vraie vitesse, sinon tout arrive d'un coup quand il reprend la main
  if (touche or not poses) and long(vx - rx, vy - ry, vz - rz) > ECART then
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
  corde = max(8, corde - (bas * 14 + (colle and ENROULE or 0)) * dt)
  if colle and depuis < .7 then                              -- la toile tire : fort au départ, puis elle le laisse filer
    local tx, ty, tz = qx_ - x, qy_ - y, qz_ - z
    local l = max(1, long(tx, ty, tz))
    local f = TIRAGE * (1 - depuis / .7) * dt / l
    vx, vy, vz = vx + tx * f, vy + ty * f, vz + tz * f
  end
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
  local sol = MARGE + max(0, -vz) * .3                       -- plus il descend vite, plus tôt il se redresse : une courbe, pas un rebond
  if player.height() < sol and vz < 3 then vz = vz + min(3 - vz, (25 + 85 * min(1, (sol - player.height()) / MARGE)) * dt) end
  borne(dt)
  va(vx, vy, vz)

  local passe = (x - ax) * lx + (y - ay) * ly                -- dépassé l'accroche, de combien
  pose_toile()
  if vz > 3 then monta = true end
  local raide = d > 1 and (az - z) / d or 1                  -- 1 : la toile est verticale ; 0 : à plat
  if depuis > .5 and (passe > porte * .55 or (passe > 2 and vz < 0) or (monta and depuis > .8 and (vz < 1 or raide < .35))) or depuis > 2.8 then lache() end
end

local function grimpe(dt)
  local dx, dy = mx, my
  local rx, ry, rz = player.velocity()
  local ox, oy = tox, toy                                       -- ce que le mur a repris donne sa vraie direction : il se met bien en face
  local o = long(ox, oy, 0)
  if touche and o > 1.5 and depuis > .06 then mx, my = -ox / o, -oy / o; dx, dy = mx, my end
  local vers = rx * dx + ry * dy
  local sx, sy = pad.stick("left")
  if sx * sx + sy * sy < .06 then sx, sy = 0, 0 end
  local haut = GRIMPE * (1 - 2 * max(0, sy))                   -- il grimpe tout seul ; stick en bas à moitié : il tient, à fond : il descend
  if haut < 0 then haut = haut * .7; if player.height() < 1.2 then change("rien"); return end end
  if depuis > .3 and vers > 2.5 then                           -- plus rien devant : on passe par-dessus le toit
    if vz > 4 then tour = 0; acro(SALTO, .85); saute(dx * 20, dy * 20, max(15, vz * .8)) else saute(dx * 5, dy * 5, 6) end
    return
  end
  bloque = (depuis > .4 and haut > 6 and vz > 6 and rz < 2) and bloque + dt or 0
  if bloque > .4 then saute(-dx * 5, -dy * 5, 6); return end     -- un rebord au-dessus : il s'écarte
  local k = min(1, dt * 9)                                      -- il démarre et s'arrête en douceur
  local cote = sx * 7
  local gx, gy = dy * cote, -dx * cote
  ex, ey = ex + (gx - ex) * k, ey + (gy - ey) * k
  vx, vy, vz = dx * 4 + ex, dy * 4 + ey, vz + (haut - vz) * (vz > haut and haut > 0 and min(1, dt * 2.2) or k)
  va(vx, vy, vz)
end

local function vol(dt)
  local rx, ry, rz = player.velocity()
  local h = player.height()
  if depuis > .3 and h < 1.4 then change("rien"); return end
  pose_vol(rz, h)
  if poses then                                              -- le menu tient la vitesse : c'est nous qui faisons voler le perso
    local veut, fait = long(vx, vy, 0), long(rx, ry, 0)
    if touche and depuis > .2 and veut > 5 and fait < 2 and h > 4 then bloque = bloque + dt; if bloque > .09 then au_mur(); return end   -- mur en face : il s'y colle et grimpe
    elseif depuis > .35 and longe(dt, rx, ry) then va(vx, vy, vz); return
    else bloque = 0; if touche and fait < .92 * veut then vx, vy = rx, ry end end   -- de biais : il glisse
    local dx, dy = devant()
    local sx, sy = pad.stick("left")
    if sx * sx + sy * sy < .04 then sx, sy = 0, 0 end
    vx = vx + (dy * sx - dx * sy) * VIRAGE * .6 * dt
    vy = vy + (-dx * sx - dy * sy) * VIRAGE * .6 * dt
    local e = min(monte, (ENVOL + 5) / DOUCEUR * dt); monte = monte - e
    vz = vz - (GRAVITE + (plonge > 0 and vz < 4 and h > 25 and 16 or 0)) * dt + e       -- tu regardes en bas : il plonge
    if vz < -7 and h < 3 - vz * .1 + vz * vz / 80 then vx, vy, vz = vx * .95, vy * .95, min(-5, vz + 85 * dt) end
    borne(dt); va(vx, vy, vz)
    return
  end
  if monte > 0 then                                          -- le coup de pouce, en plusieurs petits morceaux
    vx, vy, vz = rx, ry, rz + min(monte, (ENVOL + 5) / DOUCEUR * dt)
    monte = max(0, monte - (ENVOL + 5) / DOUCEUR * dt)
    borne(); va(vx, vy, vz)
  elseif rz < -7 and h < 3 - rz * .1 + rz * rz / 80 then       -- on freine avant le sol, de plus en plus
    va(rx * .95, ry * .95, min(-5, rz + 55 * dt))
  end
end

------------------------------------------------------------ à chaque instant
on("tick", function(dt)
  if etat == "rien" and posee ~= 0 and (time() > fin or not libre()) then pose(0) end
  if poses and time() > garde and not (player.dead() or player.in_vehicle() or player.swimming() or player.noclip()) then garde = time() + .5; world.hooks() end   -- crochets affichés, et L2 / R2 réservés à Toile par le menu (même menu ouvert)
  if not libre() then if etat ~= "rien" then hud.clear(); viseur = "rien"; change("rien") end return end
  dt = min(dt, .1)
  depuis = depuis + dt; contact()
  local n, qx, qy, qz, solide, l = player.aim()
  for m, k in ipairs({ n, l or 0 }) do                         -- R2 : main droite ; L2 : main gauche
    local g = m == 1 and "R2" or "L2"
    if not pad.down(g) then leve[m] = true end
    if k ~= appuis[m] then
      local neuf = appuis[m]; appuis[m] = k
      -- une gâchette tenue tremble et compte plusieurs appuis : il faut l'avoir vue relevée
      if neuf and (poses or nu()) and (leve[m] or time() - appui[m] > 1.2) and time() - appui[m] > .25 then
        appui[m], leve[m] = time(), not pad.down(g); lance(qx, qy, qz, solide, m); va(vx, vy, vz); return
      end
    end
  end
  if etat == "rien" and poses then                             -- il tombe sans avoir tiré : la chute est à nous aussi
    local rx, ry, rz = player.velocity()
    local h = player.height()
    if rz > 5 and h > 2.5 then pose(CHUTE); fin = time() + .3 end            -- montée d'un grand saut : le jeu garde la vitesse, nous la pose
    tombe = (rz < -2 and h > 4.5 or posee == CHUTE and rz < 4 and h > 4.5) and tombe + dt or 0
    if posee == CHUTE and h > 2.5 then fin = time() + .3 end
    if tombe > .06 then vx, vy, vz, monte, pirouette, tombe = rx, ry, rz, 0, false, 0; change("vol") end
  end
  if etat == "toile" then balance(dt)
  elseif etat == "tire" then tire(dt)
  elseif etat == "court" then court(dt)
  elseif etat == "mur" then grimpe(dt)
  elseif etat == "vol" then vol(dt) end
  if etat ~= viseur then                                     -- un viseur rond, seulement en l'air
    viseur = etat
    for i = 0, 12 do
      if etat == "rien" then hud.remove("p" .. i)
      elseif i == 0 then hud.rect("p0", 958, 538, 4, 4, "#FFFFFF")
      else hud.rect("p" .. i, 958.5 + 26 * cos(i * .5236), 538.5 + 26 * sin(i * .5236), 3, 3, etat == "toile" and "#DA1A2C" or "#FFFFFF") end
    end
  end
end)

on("press", function(b)                                      -- Croix : lâcher la toile, sauter du mur, ou salto en plein vol
  if b ~= "CROSS" or depuis < .2 or not libre() then return end
  local _, sy = pad.stick("left")
  local arriere = sy > .5
  if etat == "court" then                                      -- grand saut loin du mur, élan gardé
    vx, vy, vz, monte = vx + nx * 16, vy + ny * 16, max(vz, 0) + 13, 0; posee = 0; pose(VRILLE, 1.55); change("vol"); va(vx, vy, vz)
  elseif etat == "mur" then saute(-mx * 15, -my * 15, 17); posee = 0; pose(SALTO_ARR, 1.1)
  elseif (arriere and (etat == "toile" or etat == "tire" or (etat == "vol" and not pirouette))) then recule()
  elseif etat == "toile" or etat == "tire" then lache()
  elseif etat == "vol" then figure() end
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
notify("Armes rangées. R2 : toile main droite, L2 : main gauche")
