-- Direct port of StackGame.cpp and the Foundry drawing routines in Renderer.cpp.
-- Native float operations are rounded at the same boundaries, not redesigned.
local f32, min, max, abs = arcade.f32, math.min, math.max, math.abs
local READY, PLAYING, DYING, OVER = 0, 1, 2, 3
local state, elapsed, dead_time, flash, scroll, score, best
local count, moving_x, moving_width, direction, dirty
local block_x, block_width = {}, {}
for i=1,64 do block_x[i], block_width[i] = 0, 0 end

local function reset()
    state, elapsed, dead_time, flash, scroll, score = READY, 0, 0, 0, 0, 0
    count, block_x[1], block_width[1] = 1, 79, 82
    moving_x, moving_width, direction = 8, 82, 1
end
local function speed()
    return min(140, f32(58 + f32((score // 3) * 5)))
end
local function move(dt)
    moving_x = f32(moving_x + f32(f32(direction * speed()) * dt))
    if moving_x < 7 then moving_x, direction = 7, 1 end
    if f32(moving_x + moving_width) > 233 then
        moving_x, direction = f32(233 - moving_width), -1
    end
end
local function die()
    if state ~= PLAYING then return end
    state, dead_time = DYING, 0
    if score > best then best, dirty = score, score end
end
local function drop()
    if state ~= PLAYING then return end
    local x = max(block_x[count], moving_x)
    local right = min(f32(block_x[count] + block_width[count]), f32(moving_x + moving_width))
    local width = f32(right - x)
    if abs(f32(block_x[count] - moving_x)) <= 2.5 then
        x, width = block_x[count], block_width[count]
    end
    if width < 7 or count >= 64 then die(); return end
    count = count + 1
    block_x[count], block_width[count] = x, width
    score, flash = score + 1, f32(0.4)
    moving_width = width
    if score % 2 == 1 then moving_x, direction = f32(233 - width), -1
    else moving_x, direction = 7, 1 end
end
local function tick(dt)
    if dt <= 0 then return end
    dt = min(dt, f32(0.05))
    elapsed = f32(elapsed + dt)
    flash = max(0, f32(flash - dt))
    if state == READY then move(f32(dt * f32(0.55))); return end
    if state == DYING then
        dead_time = f32(dead_time + dt)
        if dead_time >= f32(0.32) then state = OVER end
        return
    end
    if state == PLAYING then scroll = f32(scroll + f32(speed() * dt)); move(dt) end
end

local function rgb(c) return (((c >> 19) & 31) << 11) | (((c >> 10) & 63) << 5) | ((c >> 3) & 31) end
local white, black, yellow = rgb(0xf8f4df), rgb(0x101321), rgb(0xffe36a)
local trim, hud_bg = rgb(0xf781e6), rgb(0x2c164a)
local fill, outline, text = arcade.fill_rect, arcade.draw_rect, arcade.text
local function trunc(n) local whole=math.modf(n); return whole end
local function div(n,d) return trunc(n/d) end
local function chunky(x,y,w,h,body,top,shadow)
    if w <= 0 or h <= 0 then return end
    fill(x,y,w,h,body)
    fill(x,y,w,1,top); fill(x,y,1,h,top)
    fill(x,y+h-1,w,1,shadow); fill(x+w-1,y,1,h,shadow)
end
local function background()
    local shift = trunc(scroll)
    arcade.clear(rgb(0x120927))
    fill(0,14,240,33,rgb(0x211040)); fill(0,47,240,48,rgb(0x3a2062)); fill(0,95,240,29,rgb(0x4c2466))
    for i=-1,6 do
        local x = i*48+3-(div(shift,14)%48)
        fill(x+3,62,28,62,rgb(0x201238)); fill(x+7,56,20,8,rgb(0x74419d))
        fill(x+11,73,5,13,rgb(0xf45bc4)); fill(x+21,84,4,7,rgb(0x9d5ec4))
        fill(x+16,25,4,35,rgb(0x351953)); fill(x+13,22,11,5,rgb(0xbd68e5))
    end
    for i=0,7 do
        local x = (i*53+22-div(shift,4))%240
        fill(x,109,10,10,rgb(0xc54de7)); fill(x+3,110,3,8,rgb(0xffa7e1))
    end
end
local function block(x,y,w,h,placed,level)
    local body = rgb(level%2 == 1 and 0xab64d7 or 0x8242b9)
    chunky(x,y,w,h,body,rgb(0xf98fe5),rgb(0x392151))
    for k=4,w-3,11 do fill(x+k,y+3,3,2,rgb(0xd68dfa)) end
    if not placed then fill(x,y-2,w,2,rgb(0xffb2f3)) end
end
local function hud()
    fill(0,0,240,14,hud_bg); fill(0,13,240,1,trim); fill(3,3,16,9,trim)
    text(7,4,1,0,black,trim,"5")
    text(24,4,1,0,white,hud_bg,"FOUNDRY")
    local available, percent = arcade.battery()
    local fg = rgb(not available and 0xa7b1ba or percent<=20 and 0xff6d67 or percent<=45 and 0xf5be62 or 0x8ef0a0)
    outline(90,3,15,9,fg); fill(105,5,2,5,fg)
    if available then
        local filled=(percent*11+50)//100
        if filled>0 then fill(92,5,filled,5,fg) end
    else fill(96,6,2,3,fg) end
    text(109,4,1,0,fg,hud_bg,available and tostring(percent).."%" or "--")
    -- The native HUD retains the battery text color for BEST.
    text(209,4,1,2,fg,hud_bg,"BEST")
    text(237,4,1,2,yellow,hud_bg,tostring(best))
    text(174,4,1,2,flash>0 and yellow or white,hud_bg,tostring(score))
end
local function panel()
    local bg=rgb(0x111827)
    fill(23,26,198,92,rgb(0x101420))
    chunky(20,24,200,92,bg,trim,rgb(0x44516c)); fill(24,28,192,3,trim)
    text(120,35,2,1,white,bg,state==OVER and "GAME OVER" or "BLOCKY ARCADE")
    text(120,57,2,1,trim,bg,"TOWER STACK")
    if state == OVER then
        text(120,76,1,1,white,bg,"SCORE "..tostring(score).."  BEST "..tostring(best))
        text(120,90,1,1,yellow,bg,"LOWER: RETRY")
    else
        text(120,74,1,1,white,bg,"CLOCKWORK FOUNDRY")
        text(120,89,1,1,yellow,bg,"LOWER: DROP")
    end
    text(120,103,1,1,white,bg,"HOLD BOTH 1s: MENU"); fill(24,112,192,2,trim)
end
local function render()
    background()
    local cam=max(0,(count-9)*8)
    fill(0,121,240,14,rgb(0x251238)); fill(0,121,240,2,rgb(0xff73d5))
    for i=1,count do
        local y=116-(i-1)*8+cam
        if y>=14 and y<=132 then block(trunc(block_x[i]),y,trunc(block_width[i]),8,true,i-1) end
    end
    local y=116-count*8+cam
    if y>=14 and y<=132 then block(trunc(moving_x),y,trunc(moving_width),8,false,count) end
    if state==PLAYING then
        local bg=rgb(0x21182c)
        fill(5,18,111,10,bg); text(8,19,1,0,white,bg,"DROP WHEN ALIGNED")
    end
    hud()
    if state==READY or state==OVER then panel()
    elseif state==DYING then
        local bg=rgb(0x3c1b2a)
        chunky(77,52,86,27,bg,rgb(0xf18a62),rgb(0x3b1b23))
        text(120,59,2,1,white,bg,"MISSED!")
    end
end

return {
    api_version=1,
    init=function(world_id,variant,seed,saved_best,previous_session)
        assert(variant==0)
        best, dirty = saved_best, nil
        reset()
    end,
    input=function(event,_)
        if event~=1 then return end
        if state==READY or state==OVER then reset(); state=PLAYING
        elseif state==PLAYING then drop() end
    end,
    tick=tick, render=render,
    snapshot=function() return state,score,best end,
    take_record=function() local record=dirty; dirty=nil; return record end,
    export_session=function() return "" end
}
