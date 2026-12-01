-- Direct port of DinoGame.cpp and its two active Renderer.cpp worlds.
local f32,min,max=arcade.f32,math.min,math.max
local READY,PLAYING,DYING,OVER=0,1,2,3
local IDLE,WARNING,FLYING,DONE=0,1,2,3
local MASK,DEFAULT_SEED=0xffffffff,0xD103F5
local levels={
    {title="FOSSIL BADLANDS",short="BADLAND",speed=49,width=17,height=15,spacing=120},
    {title="MOONBASE SIEGE",short="MOONBASE",speed=66,width=20,height=20,spacing=106}
}
local level,biome,rng,state,feet,vy,scroll,elapsed,score,best,flash,dead_time,dirty
local grounded,jumps,danger
local rocks,threat={},{}
for i=1,5 do rocks[i]={} end
local function random()
    rng=(rng ~ (rng<<13)) & MASK
    rng=(rng ~ (rng>>17)) & MASK
    rng=(rng ~ (rng<<5)) & MASK
    return rng
end
local function reset()
    state,feet,vy,scroll,elapsed,score,flash,dead_time=READY,124,0,0,0,0,0,0
    grounded,jumps,danger=true,0,biome==0 and 8 or 7
    for i=1,5 do local r=rocks[i]; r.x,r.height,r.width,r.active,r.scored=0,15,17,false,false end
    threat.stage,threat.alien,threat.clock,threat.progress,threat.scored=IDLE,false,0,0,false
    threat.sx,threat.sy,threat.ex,threat.ey,threat.x,threat.y=224,21,55,117,224,21
    threat.duration=f32(2.85)
end
local function spawn(x)
    for i=1,5 do
        local r=rocks[i]
        if not r.active then
            local h=max(13,min(23,level.height+random()%5-2))
            local w=max(15,min(23,level.width+random()%5-2))
            r.x,r.height,r.width,r.active,r.scored=x,h,w,true,false
            return
        end
    end
end
local function die()
    if state~=PLAYING then return end
    state,dead_time=DYING,0
    if score>best then best,dirty=score,true end
end
local function shot_position(u)
    u=max(0,min(1,u))
    local x=f32(threat.sx+f32(f32(threat.ex-threat.sx)*u))
    local y=f32(f32(threat.sy+f32(f32(threat.ey-threat.sy)*u))-f32(13*f32(math.sin(f32(f32(3.14159265)*u)))))
    return x,y
end
local function create_threat()
    local alien=biome==1 and random()%100<65
    threat.alien,threat.stage,threat.clock,threat.progress,threat.scored=alien,WARNING,0,0,false
    threat.sx,threat.sy=alien and 218 or 224,alien and 32 or 21
    threat.ex,threat.ey=8+random()%112,117
    threat.duration=f32(alien and 2.55 or 2.85)
    threat.x,threat.y=threat.sx,threat.sy
end
local function update_threat(dt)
    if threat.stage~=WARNING and threat.stage~=FLYING then return end
    threat.clock=f32(threat.clock+dt)
    if threat.stage==WARNING then
        if threat.clock>=1.25 then threat.stage,threat.clock=FLYING,0 end
        return
    end
    threat.progress=min(1,f32(threat.clock/threat.duration))
    threat.x,threat.y=shot_position(threat.progress)
    local hw,hh=threat.alien and 7 or 5,threat.alien and 3 or 5
    if f32(threat.x+hw)>36 and f32(threat.x-hw)<54 and f32(threat.y+hh)>f32(feet-19) and f32(threat.y-hh)<f32(feet-1) then
        die(); return
    end
    if threat.progress>=1 then
        threat.stage=DONE
        if not threat.scored then score=(score+2)&MASK; flash=f32(0.4); threat.scored=true end
    end
end
local function tick(dt)
    if dt<=0 then return end
    dt=min(dt,f32(0.05)); elapsed=f32(elapsed+dt); flash=max(0,f32(flash-dt))
    if state==DYING then dead_time=f32(dead_time+dt); if dead_time>=f32(0.32) then state=OVER end; return end
    if state~=PLAYING then return end
    scroll=f32(scroll+f32(level.speed*dt))
    local previous_feet,was_grounded=feet,grounded
    grounded=false
    vy=min(215,f32(vy+f32(420*dt))); feet=f32(feet+f32(vy*dt))
    if feet<37 then feet,vy=37,max(0,vy) end
    local farthest,any,landed=-10000,false,10000
    for i=1,5 do
        local r=rocks[i]
        if r.active then
            r.x=f32(r.x-f32(level.speed*dt))
            local edge=f32(r.x+r.width)
            if edge < -2 then r.active=false
            else
                any=true; farthest=max(farthest,r.x)
                local top=124-r.height
                if 54>f32(r.x+1) and 36<f32(edge-1) then
                    local above=previous_feet<=top+1.5
                    local down=vy>=0 and feet>=top-0.5
                    if above and down then landed=min(landed,top)
                    elseif feet>top+1.5 and f32(feet-19)<123 then die(); return end
                end
                if not r.scored and edge<36 then r.scored=true; score=(score+1)&MASK; flash=f32(0.35) end
            end
        end
    end
    if landed<10000 then feet,vy,grounded,jumps=landed,0,true,0
    elseif feet>=124 then feet,vy,grounded,jumps=124,0,true,0 end
    if was_grounded and not grounded and previous_feet<123 and jumps==0 then jumps=1 end
    if not any then spawn(245)
    elseif farthest<240-level.spacing then spawn(f32(farthest+level.spacing)) end
    danger=f32(danger-dt)
    if danger<=0 and (threat.stage==IDLE or threat.stage==DONE) then
        local nearby=false
        for i=1,5 do local r=rocks[i]; if r.active and r.x<133 and f32(r.x+r.width)>10 then nearby=true end end
        if nearby then danger=f32(0.38)
        else create_threat(); danger=f32((biome==0 and 8.5 or 7)+f32((random()%350)*f32(0.01))) end
    end
    update_threat(dt)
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
local function background()
    local s=trunc(scroll)
    if biome==0 then
        arcade.clear(rgb(0xF7C57C))
        fill(0,14,240,39,0xF9D18E); fill(0,53,240,71,0xF3B575); fill(184,25,18,18,0xFFF1B3)
        for i=-1,5 do
            local x=i*70+10-div(s,8)%70
            fill(x+8,68,43,56,0xB25B40); fill(x+15,55,29,13,0xC97648)
            fill(x+20,45,18,12,0xE29A61); fill(x+8,79,43,5,0xE2945D); fill(x+10,96,38,4,0x8C463D)
        end
        for i=-1,6 do
            local x=i*49+18-div(s,3)%49
            fill(x+5,104,3,20,0x356A50); fill(x+1,109,5,3,0x4B8755); fill(x+1,103,3,11,0x4B8755)
            fill(x+10,107,4,3,0x4B8755); fill(x+11,101,3,10,0x4B8755)
            if i%3==0 then
                fill(x+25,115,17,3,0xF6E2BD); fill(x+27,108,4,8,0xF6E2BD); fill(x+36,108,4,8,0xF6E2BD)
            end
        end
        for i=0,7 do pixel((i*43+5-div(s,2))%240,91+(i*7)%27,0xFADEAC) end
    else
        arcade.clear(rgb(0x0B102A))
        fill(0,14,240,40,0x12183C); fill(0,54,240,70,0x22294B)
        fill(195,23,17,17,0xB1DBDD); fill(200,26,5,5,0x6D9AA5)
        for i=0,28 do
            fill((i*53+13-div(s,14))%240,16+(i*29)%88,i%6~=0 and 1 or 2,1,i%3~=0 and 0x8FBAE0 or 0xE8FFE2)
        end
        for i=-1,6 do
            local x=i*61+15-div(s,6)%61
            fill(x+12,82,37,42,0x303A58); fill(x+17,67,27,15,0x3F4B68); fill(x+23,59,14,10,0x688296)
            fill(x+21,84,6,5,0x6ED8EA); fill(x+34,84,6,5,0xA6EA65); fill(x+16,102,28,3,0x6278A2)
            fill(x+28,52,3,8,0xB5FC9E); fill(x+26,50,7,3,0xB5FC9E)
        end
        for i=-1,5 do
            local x=i*51+10-div(s,3)%51
            fill(x,114,43,10,0x5A7184); fill(x+9,111,17,4,0x84A7A9); fill(x+34,113,3,2,0x8EEFEA)
        end
    end
end
local function ground()
    local base,rim,accent=0x9B5E3C,0xE7AD68,0x6B4538
    if biome==1 then base,rim,accent=0x38455F,0x8FE8EC,0x617999 end
    fill(0,124,240,11,base); fill(0,124,240,2,rim)
    for x=-16-trunc(scroll)%16,239,16 do
        fill(x+2,129,7,2,accent); fill(x+11,132,3,2,rim)
    end
end
local function rock(x,h,w)
    x=trunc(x); local y=124-h
    if x+w<0 or x>240 then return end
    if biome==0 then
        chunky(x,y+2,w,h-2,0x9F513E,0xCB7C54,0x6B392F)
        fill(x+2,y,4,7,0xDDA16C); fill(x+6,y+4,7,3,0xE9BA81); fill(x+w-4,y+8,2,3,0x6C4338)
    else
        chunky(x,y,w,h,0x46526A,0x7AA0B9,0x192438)
        fill(x+3,y+4,w-6,3,0x94F0BD); fill(x+3,y+9,w-6,2,0x214A67)
        fill(x+1,y+2,2,2,0xA9EBF1); fill(x+w-4,y+2,2,2,0xA9EBF1)
    end
end
local function dino()
    local foot=state==READY and f32(122.5+f32(1.5*f32(math.sin(f32(elapsed*3.5))))) or feet
    local x,y=34,trunc(foot)-21
    local body,light,shade=0x77CB5A,0xB8ED71,0x396E51
    fill(x+4,y+8,14,11,black); fill(x+10,y+1,10,15,black)
    fill(x+11,y+2,8,12,body); fill(x+13,y+2,6,3,light); fill(x+5,y+9,12,9,body)
    fill(x+2,y+12,5,5,shade); fill(x,y+14,5,3,shade); fill(x+5,y+10,3,5,shade)
    fill(x+18,y+8,5,4,body); fill(x+18,y+11,5,2,black); fill(x+17,y+5,3,3,black)
    pixel(x+18,y+5,white); fill(x+12,y+15,3,2,shade)
    if grounded and trunc(f32(elapsed*11))%2==0 then
        fill(x+6,y+18,4,3,black); fill(x+15,y+16,4,5,shade)
    else fill(x+6,y+16,4,5,shade); fill(x+15,y+18,4,3,black) end
    if state==DYING then fill(x+17,y+5,3,3,0xEE544A); fill(x-3,y+1,3,3,yellow) end
    if state==PLAYING and jumps==2 and vy<0 then
        fill(37,trunc(foot)+1,3,2,yellow); fill(44,trunc(foot)+3,2,2,white)
    end
end
local function draw_threat()
    if threat.stage==IDLE or threat.stage==DONE then return end
    local accent=threat.alien and 0xFB95BC or 0xFFC17D
    if threat.stage==WARNING then
        for i=0,24,2 do
            local x,y=shot_position(f32(i/24))
            fill(trunc(x)-1,trunc(y)-1,3,2,accent)
        end
        fill(trunc(threat.ex)-6,121,12,3,trunc(f32(elapsed*8))%2~=0 and accent or white)
        text(trunc(threat.sx)-11,17,2,0,accent,0x182035,"!")
    else
        local px,py=shot_position(max(0,f32(threat.progress-f32(0.045))))
        local x,y=trunc(threat.x),trunc(threat.y)
        px,py=trunc(px),trunc(py)
        if not threat.alien then
            fill(px-3,py-3,6,6,0xFF9F59); fill(x-6,y-5,12,10,0xC36D4B)
            fill(x-4,y-7,8,4,0xFFC778); fill(x-2,y-2,4,4,0x833A36)
        else
            fill(px-3,py-1,6,3,0xF9E4FF); fill(x-7,y-2,14,5,0xFB81A7); fill(x-5,y-1,10,2,0xFFF5CC)
        end
    end
    if threat.alien then
        local x,y=trunc(threat.sx),trunc(threat.sy)
        fill(x-12,y-8,23,6,0x557D98); fill(x-7,y-12,13,5,0x8CDAEB)
        fill(x-5,y-5,4,2,0xB9FF8A); fill(x+3,y-5,4,2,0xB9FF8A)
    end
end
local function trim() return biome==0 and 0xF9B56A or 0x95ECB6 end
local function hud()
    local accent,bg=trim(),biome==0 and 0x554038 or 0x152138
    fill(0,0,240,14,bg); fill(0,13,240,1,accent); fill(3,3,16,9,accent)
    text(7,4,1,0,black,accent,tostring(biome+3)); text(24,4,1,0,white,bg,level.short)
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
    text(120,57,2,1,accent,bg,"DINO DASH")
    if state==OVER then
        text(120,76,1,1,white,bg,"SCORE "..score.."  BEST "..best); text(120,90,1,1,yellow,bg,"LOWER: RETRY")
    else
        text(120,74,1,1,white,bg,level.title); text(120,89,1,1,yellow,bg,"LOWER: JUMP x2")
    end
    text(120,103,1,1,white,bg,"HOLD BOTH 1s: MENU"); fill(24,112,192,2,accent)
end
local function render()
    background()
    if state==READY then rock(205,level.height,level.width)
    else for i=1,5 do local r=rocks[i]; if r.active then rock(r.x,r.height,r.width) end end end
    if state==PLAYING or state==DYING then draw_threat() end
    ground(); dino(); hud()
    if state==READY or state==OVER then panel()
    elseif state==DYING then
        chunky(77,52,86,27,0x3C1B2A,0xF18A62,0x3B1B23)
        text(120,59,2,1,white,0x3C1B2A,"OUCH!")
    end
end
return {
    api_version=1,
    init=function(world_id,variant,seed,saved_best,session)
        assert((variant==0 or variant==1) and (#session==0 or #session==4))
        biome,level,best,dirty,rng=variant,levels[variant+1],saved_best,false,DEFAULT_SEED
        if #session==4 then local a,b,c,d=string.byte(session,1,4); rng=a|(b<<8)|(c<<16)|(d<<24); assert(rng~=0) end
        reset()
    end,
    input=function(event,_)
        if event~=1 then return end
        if state==READY or state==OVER then
            reset(); state,jumps,grounded,vy=PLAYING,1,false,-195; spawn(218)
        elseif state==PLAYING then
            if grounded or jumps==0 then jumps,grounded,vy=1,false,-195
            elseif jumps==1 then jumps,vy=2,-170 end
        end
    end,
    tick=tick,render=render,
    snapshot=function() return state,score,best end,
    take_record=function() if not dirty then return nil end; dirty=false; return best end,
    export_session=function() return string.char(rng&255,(rng>>8)&255,(rng>>16)&255,(rng>>24)&255) end
}
