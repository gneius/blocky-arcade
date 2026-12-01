-- Direct port of BirdGame.cpp and active Bird drawing routines in Renderer.cpp.
local f32,min,max=arcade.f32,math.min,math.max
local READY,PLAYING,DYING,OVER=0,1,2,3
local MASK,DEFAULT_SEED=0xffffffff,0xA17253
local levels={
    {title="OVERWORLD MEADOW",short="MEADOW",speed=42,width=20,gap=82,spacing=112,minimum=54,maximum=90},
    {title="NETHER CAVERNS",short="NETHER",speed=55,width=22,gap=78,spacing=102,minimum=50,maximum=103}
}
local level,biome,rng,previous_gap,state,y,velocity,score,best,elapsed,scroll,flash,dead_time,dirty
local pipes={}
for i=1,5 do pipes[i]={} end
local function random()
    rng=(rng ~ (rng<<13)) & MASK
    rng=(rng ~ (rng>>17)) & MASK
    rng=(rng ~ (rng<<5)) & MASK
    return rng
end
local function opening()
    return max(level.minimum,level.gap-min(score//2,(level.gap-level.minimum+1)//2)*2)
end
local function speed()
    local at_min=((level.gap-level.minimum+1)//2)*2
    if score<=at_min then return level.speed end
    return min(level.maximum,level.speed+min((score-at_min)//4,1000)*3)
end
local function reset()
    state,y,velocity,score,flash,dead_time,previous_gap,scroll,elapsed=READY,69,0,0,0,0,69,0,0
    for i=1,5 do
        local p=pipes[i]
        p.x,p.gap_y,p.active,p.scored,p.opening=0,69,false,false,0
    end
end
local function spawn(x)
    local gap=opening()
    for i=1,5 do
        local p=pipes[i]
        if not p.active then
            local half=gap//2
            previous_gap=max(14+half+7,min(124-(gap-half)-7,previous_gap+random()%43-21))
            p.x,p.gap_y,p.active,p.scored,p.opening=x,previous_gap,true,false,gap
            return
        end
    end
end
local function die()
    if state~=PLAYING then return end
    state,dead_time=DYING,0
    if score>best then best,dirty=score,true end
end
local function tick(dt)
    if dt<=0 then return end
    dt=min(dt,f32(0.05)); elapsed=f32(elapsed+dt)
    if state==PLAYING then scroll=f32(scroll+f32(speed()*dt)) end
    flash=max(0,f32(flash-dt))
    if state==READY then
        y=f32(69+f32(f32(2.4)*f32(math.sin(f32(elapsed*f32(3.2)))))); return
    end
    if state==DYING then
        dead_time=f32(dead_time+dt); y=min(117,f32(y+f32(25*dt)))
        if dead_time>=f32(0.32) then state=OVER end
        return
    end
    if state~=PLAYING then return end
    velocity=min(180,f32(velocity+f32(390*dt))); y=f32(y+f32(velocity*dt))
    local left,right,top,bottom=49.5,60.5,f32(f32(y-5.5)+1),f32(f32(y+5.5)-1)
    if top<=14 or bottom>=124 then die(); return end
    local v,furthest,any=speed(),-10000,false
    for i=1,5 do
        local p=pipes[i]
        if p.active then
            p.x=f32(p.x-f32(v*dt))
            local edge=f32(p.x+level.width)
            if edge < -2 then p.active=false
            else
                any=true; furthest=max(furthest,p.x)
                local gap=p.opening>0 and p.opening or level.gap
                local t=p.gap_y-gap//2
                if right>p.x and left<edge and (top<t or bottom>t+gap) then die(); return end
                if not p.scored and edge<left then p.scored=true; score=(score+1)&MASK; flash=f32(0.38) end
            end
        end
    end
    if not any then spawn(244)
    elseif furthest<240-level.spacing then spawn(f32(furthest+level.spacing)) end
end

local function rgb(c) return (((c>>19)&31)<<11)|(((c>>10)&63)<<5)|((c>>3)&31) end
local function fill(x,y,w,h,c) arcade.fill_rect(x,y,w,h,rgb(c)) end
local function rect(x,y,w,h,c) arcade.draw_rect(x,y,w,h,rgb(c)) end
local function pixel(x,y,c) arcade.pixel(x,y,rgb(c)) end
local function text(x,y,font,align,fg,bg,s) arcade.text(x,y,font,align,rgb(fg),rgb(bg),s) end
local function trunc(n) local whole=math.modf(n); return whole end
local function div(n,d) return trunc(n/d) end
local function rem(n,d) return n-div(n,d)*d end
local white,black,yellow=0xF8F4DF,0x101321,0xFFE36A
local function chunky(x,y,w,h,body,hi,shadow)
    if w<=0 or h<=0 then return end
    fill(x,y,w,h,body)
    fill(x,y,w,1,hi); fill(x,y,1,h,hi)
    fill(x,y+h-1,w,1,shadow); fill(x+w-1,y,1,h,shadow)
end
local function cloud(x,y)
    fill(x+5,y+6,32,5,0xDAF4F8); fill(x+12,y,16,7,0xFFFFFF)
    fill(x+1,y+7,40,4,0xFFFFFF); fill(x+9,y+10,24,3,0xDAF4F8)
end
local function trees(x,y)
    fill(x+11,y-8,5,32,0x67452E); fill(x+12,y-7,2,28,0xA87648)
    fill(x+3,y-17,22,13,0x387D59); fill(x+8,y-23,14,9,0x387D59)
    fill(x,y-12,29,8,0x387D59); fill(x+9,y-19,8,3,0x7CD27A)
end
local function background()
    local s=trunc(scroll)
    if biome==0 then
        arcade.clear(rgb(0x68BFF5)); fill(0,14,240,44,0x76C7F5); fill(0,58,240,66,0xACDFDC)
        for i=-1,4 do cloud(12+i*87-div(s,9)%87,25+(i%2~=0 and 12 or 0)) end
        for i=-1,4 do
            local x=14+i*95-div(s,7)%95
            fill(x+12,90,70,34,0x8EBFC0); fill(x+27,76,37,15,0xA5CECF); fill(x+38,65,19,12,0xBADCDC)
        end
        for i=-1,5 do
            local x=8+i*62-div(s,3)%62
            trees(x,105+(i%2~=0 and 6 or 0))
            fill(x+37,119,3,4,white); fill(x+35,121,7,2,white); pixel(x+38,121,0xF3B34E)
        end
    else
        arcade.clear(rgb(0x29111D)); fill(0,14,240,38,0x431721)
        fill(0,52,240,51,0x71232C); fill(0,103,240,21,0xBA3928)
        for i=-1,5 do
            local x=11+i*53-div(s,7)%53
            fill(x,14,21,32+rem(i,3)*9,0x231A27)
            fill(x+4,61+rem(i,3)*12,30,64,0x4D2632)
            fill(x+27,48,5,75,0xF06928); fill(x+28,57,2,64,0xFFC150)
        end
        for i=0,20 do
            fill((i*61+17-div(s,3))%240,20+(i*31+trunc(f32(elapsed*17)))%98,2,2,i%2~=0 and 0xF0A34D or 0xAC3D36)
        end
    end
end
local function ground()
    local a,edge,speck=0x945A37,0x60B54C,0xAC7949
    if biome==1 then a,edge,speck=0x401F2A,0xEF6C27,0xF2A64D end
    fill(0,124,240,11,a); fill(0,124,240,3,edge)
    for x=-14-trunc(scroll)%14,239,14 do
        fill(x+2,129,6,3,speck); fill(x+10,132,3,3,0x383041)
    end
end
local function pipe_part(x,y0,y1,top_part)
    if y1<=y0 then return end
    local w=level.width
    local a,hi,edge,cap=0x93603A,0xC38B53,0x70402D,0x5CAD42
    if biome==1 then a,hi,edge,cap=0x51404B,0x8B6671,0x261F2D,0xA74743 end
    chunky(x,y0,w,y1-y0,a,hi,edge); fill(x+3,y0,2,y1-y0,hi)
    for py=y0+4,y1-4,9 do fill(x+7,py,6,3,hi); fill(x+13,py+4,4,3,edge) end
    chunky(x-2,top_part and y1-5 or y0,w+4,5,cap,hi,edge)
    if biome==0 then fill(x+2,top_part and y1-5 or y0,7,2,0xA1DC63)
    else fill(x+3,top_part and y1-3 or y0+2,4,2,0xFA7A35) end
end
local function pipe(x,gap_y,gap)
    x=trunc(x)
    if x+level.width < -3 or x>243 then return end
    local top=gap_y-gap//2
    pipe_part(x,14,top,true); pipe_part(x,top+gap,124,false)
end
local function bird()
    local x,by=49,trunc(y)-5
    local wing=velocity<0 or trunc(f32(elapsed*9))%2==0
    fill(x+2,by+1,9,8,black); fill(x+4,by,6,2,black)
    fill(x+4,by+2,6,6,0xFBF9F0); fill(x+2,by+4,3,4,0xE3EFFF)
    fill(x+9,by+3,2,2,black); pixel(x+9,by+3,white)
    fill(x+9,by+5,4,3,0xF8B13B); fill(x+10,by+7,3,1,0xD86C26)
    if wing then fill(x+1,by,4,3,white); fill(x,by-2,3,3,0xDAEAF8)
    else fill(x,by+5,5,4,0xDEE9F3); fill(x+2,by+8,3,2,white) end
    fill(x+4,by+9,2,2,0xE97328); fill(x+8,by+9,2,2,0xE97328)
    if state==DYING then pixel(x+8,by+4,0xE8454F); fill(x-5,by-4,2,2,yellow) end
end
local function trim() return biome==0 and 0x8DE873 or 0xFF8658 end
local function hud()
    local accent,bg=trim(),biome==0 and 0x193C4A or 0x31151E
    fill(0,0,240,14,bg); fill(0,13,240,1,accent); fill(3,3,16,9,accent)
    text(7,4,1,0,black,accent,tostring(biome+1)); text(24,4,1,0,white,bg,level.short)
    local available,percent=arcade.battery()
    local fg=not available and 0xA7B1BA or percent<=20 and 0xFF6D67 or percent<=45 and 0xF5BE62 or 0x8EF0A0
    rect(90,3,15,9,fg); fill(105,5,2,5,fg)
    if available then
        local filled=(percent*11+50)//100
        if filled>0 then fill(92,5,filled,5,fg) end
    else fill(96,6,2,3,fg) end
    text(109,4,1,0,fg,bg,available and tostring(percent).."%" or "--")
    text(209,4,1,2,fg,bg,"BEST"); text(237,4,1,2,yellow,bg,tostring(best))
    text(174,4,1,2,flash>0 and yellow or white,bg,tostring(score))
end
local function panel()
    local accent,bg=trim(),0x111827
    fill(23,26,198,92,0x101420); chunky(20,24,200,92,bg,accent,0x44516C); fill(24,28,192,3,accent)
    text(120,35,2,1,white,bg,state==OVER and "GAME OVER" or "BLOCKY ARCADE")
    text(120,57,2,1,accent,bg,"BLOCKY BIRD")
    if state==OVER then
        text(120,76,1,1,white,bg,"SCORE "..score.."  BEST "..best); text(120,90,1,1,yellow,bg,"LOWER: RETRY")
    else
        text(120,74,1,1,white,bg,level.title); text(120,89,1,1,yellow,bg,"LOWER: FLAP / START")
    end
    text(120,103,1,1,white,bg,"HOLD BOTH 1s: MENU"); fill(24,112,192,2,accent)
end
local function render()
    background()
    if state==READY then pipe(208,74,opening())
    else
        for i=1,5 do local p=pipes[i]; if p.active then pipe(p.x,p.gap_y,p.opening>0 and p.opening or opening()) end end
    end
    ground(); bird(); hud()
    if state==READY or state==OVER then panel()
    elseif state==DYING then
        chunky(77,52,86,27,0x3C1B2A,0xF18A62,0x3B1B23)
        text(120,59,2,1,white,0x3C1B2A,"CRASH!")
    end
end
return {
    api_version=1,
    init=function(world_id,variant,seed,saved_best,session)
        assert((variant==0 or variant==1) and (#session==0 or #session==4))
        biome,level,best,dirty,rng=variant,levels[variant+1],saved_best,false,DEFAULT_SEED
        if #session==4 then
            local a,b,c,d=string.byte(session,1,4)
            rng=a|(b<<8)|(c<<16)|(d<<24)
            assert(rng~=0)
        end
        reset()
    end,
    input=function(event,_)
        if event~=1 then return end
        if state==READY or state==OVER then reset(); state,velocity=PLAYING,-145; spawn(210)
        elseif state==PLAYING then velocity=-145 end
    end,
    tick=tick,render=render,
    snapshot=function() return state,score,best end,
    take_record=function() if not dirty then return nil end; dirty=false; return best end,
    export_session=function() return string.char(rng&255,(rng>>8)&255,(rng>>16)&255,(rng>>24)&255) end
}
