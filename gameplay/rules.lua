-- Gameplay policy for both modes. C handles SDL, rendering, movement and AI.
-- This module and the Lua interpreter are embedded in the WebAssembly engine.
local rules = {
    max_health = 100,
    magazine = 30,
    match_seconds = 180,
    reload_seconds = 1.5,
    shot_seconds = 0.115,
    initial_points = 500,
    initial_reserve = 150,
    max_reserve = 210,
    ammo_price = 500,
    prep_seconds = 5,
    between_seconds = 9,
    active_limit = 24,
    max_drops = 4,
    drop_chance = 0.18,
    drop_lifetime = 22,
    instant_seconds = 20,
    double_seconds = 25,
    notice_seconds = 2.5,
    melee_damage = 25,
    melee_seconds = 1.1,
    regen_delay = 5,
    regen_rate = 18,
}

function rules.wave(round)
    return {
        count = math.min(200, 6 + round * 2 + math.floor(round * round / 3)),
        health = 80 + (round - 1) * 30 + math.max(0, round - 5) * 25,
        speed = math.min(3.6, 0.95 + round * 0.17),
        spawn_interval = math.max(0.32, 1.8 - round * 0.13),
    }
end

function rules.damage(mode, headshot, instant)
    if mode == 1 and instant then return 100000 end
    if headshot then return mode == 1 and 100 or 70 end
    return 34
end

function rules.hit_points(headshot, killed, double_points)
    local points = 10
    if killed then points = points + (headshot and 100 or 60) end
    return points * (double_points and 2 or 1)
end

function rules.pickup(kind)
    if kind == 1 then
        return {ammo = rules.magazine, reserve = rules.max_reserve,
                instant = 0, double = 0, sound = 600, duration = 0.2}
    elseif kind == 2 then
        return {ammo = 0, reserve = 0, instant = rules.instant_seconds,
                double = 0, sound = 160, duration = 0.25}
    elseif kind == 3 then
        return {ammo = 0, reserve = 0, instant = 0,
                double = rules.double_seconds, sound = 800, duration = 0.15}
    end
    error("Unknown pickup: " .. tostring(kind))
end

function rules.can_buy_ammo(points, reserve, nearby, playing)
    return playing and nearby and points >= rules.ammo_price
        and reserve < rules.max_reserve
end

return rules
