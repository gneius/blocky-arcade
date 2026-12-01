-- Dragon Rider: Escape from the Hidden World | unofficial fan game
-- Blocky Arcade SDK v1 | portrait 135x240 | top cycles, bottom confirms.
local min,max,abs=math.min,math.max,math.abs
local READY,PLAY,OVER=0,1,3
local W,H,N=5,6,30
local EMPTY,WALL,KEY,CAGE,GATE,CHEST,FISH,TRAP=0,1,2,3,4,5,6,7
local MOVE,STRIKE,POWER,RESCUE,EXIT,HEAL,WAIT=1,2,3,4,5,6,7
local names={"Toothless","Gronckle","Nadder"}
local abilities={"PLASMA","ROCK GUARD","SPINE SHOT"}
local directions={"N","E","S","W"}
local biomes={"BERK","ICE CAVES","VOLCANIC","HIDDEN WORLD"}
local palettes={{0x2945,0x39C7,0x5A89},{0x194B,0x2A10,0x5475},{0x4104,0x59C7,0x9A87},{0x1928,0x2A4D,0x536F}}
local BG,HUD,INK,MUTED,GOLD,CYAN,RED,GREEN=0x0862,0x1907,0xEF9E,0x9CF3,0xFE46,0x5F7F,0xF2AA,0x6F91
local S={}; local board,foes,actions={},{},{}
for i=1,N do board[i]=EMPTY end
for i=1,3 do foes[i]={p=0,hp=0,maxhp=0,kind=0} end
for i=1,12 do actions[i]={kind=0,p=0,label="",detail="",enemy=0} end
local function x(p) return (p-1)%W end
local function y(p) return (p-1)//W end
local function distance(a,b) return abs(x(a)-x(b))+abs(y(a)-y(b)) end
local function adjacent(p,d)
    local a,b=x(p),y(p)
    if d==1 then b=b-1 elseif d==2 then a=a+1 elseif d==3 then b=b+1 else a=a-1 end
    if a<0 or a>=W or b<0 or b>=H then return 0 end
    return b*W+a+1
end
local function random(n)
    local r=S.rng; r=(r~(r<<13))&0xffffffff; r=(r~(r>>17))&0xffffffff; r=(r~(r<<5))&0xffffffff
    S.rng=r; return r%n+1
end
local function award(v)
    S.score=min(9999999,S.score+v)
    if S.score>S.best then S.best=S.score; S.dirty=true end
end
local function enemyAt(p)
    for i=1,3 do if foes[i].hp>0 and foes[i].p==p then return i end end
    return 0
end
local function bossAlive()
    for i=1,3 do if foes[i].hp>0 and foes[i].kind==3 then return true end end
    return false
end
local function add(kind,p,label,detail,e)
    S.count=S.count+1; local a=actions[S.count]
    a.kind,a.p,a.label,a.detail,a.enemy=kind,p,label,detail,e or 0
end
local function rebuild()
    S.count,S.sel=0,1
    for d=1,4 do
        local p=adjacent(S.p,d)
        if p~=0 then
            local e=enemyAt(p); local tile=board[p]; local dir=directions[d]
            if e>0 then add(STRIKE,p,"STRIKE "..dir,"Damage "..S.weapon,e)
            elseif tile==CAGE then
                if S.key then add(RESCUE,p,"FREE DRAGON","Use cage key") end
            elseif tile==GATE then
                if S.rescued and not bossAlive() then add(EXIT,p,"NEXT FLOOR","Enter the gate") end
            elseif tile~=WALL then
                local desc="Move one tile"
                if tile==KEY then desc="Collect cage key" elseif tile==CHEST then desc="Open treasure" elseif tile==FISH then desc="Heal / store fish" elseif tile==TRAP then desc="CAUTION: -1 HP" end
                add(MOVE,p,"MOVE "..dir,desc)
            end
        end
    end
    if S.cool==0 then
        if S.dragon==2 then add(POWER,S.p,"ROCK GUARD","Block 2 enemy turns")
        else
            local reach=S.dragon==1 and 3 or 5
            for i=1,3 do
                local e=foes[i]
                if e.hp>0 and distance(S.p,e.p)<=reach then
                    add(POWER,e.p,abilities[S.dragon],"Target HP "..e.hp,i)
                end
            end
        end
    end
    if S.fish>0 and S.hp<S.maxhp then add(HEAL,S.p,"FEED / HEAL","Recover 3 HP") end
    add(WAIT,S.p,"WAIT","Pass one turn")
end
-- Keep the left and bottom corridors connected. All fixed goal tiles have
-- at least one non-wall neighbor; shuffled wall/item slots never overlap.
local function floorSetup()
    for i=1,N do board[i]=EMPTY end
    for i=1,3 do foes[i].p,foes[i].hp,foes[i].maxhp,foes[i].kind=0,0,0,0 end
    S.p,S.key,S.rescued,S.cool,S.guard,S.turn=27,false,false,0,0,0
    S.biome=(S.floor-1)%4+1
    board[3]=GATE; board[13]=CAGE
    -- Walls at independent positions, not a solid row or corridor.
    board[7]=WALL
    if random(2)==1 then board[19]=WALL else board[9]=WALL end
    if S.floor>=3 and random(2)==1 then board[24]=WALL end
    local keyPos=random(2)==1 and 21 or 26
    board[keyPos]=KEY
    board[random(2)==1 and 11 or 16]=CHEST
    board[random(2)==1 and 22 or 28]=FISH
    if S.floor>=2 then board[14]=TRAP end
    if S.floor>=5 then board[8]=TRAP end
    local e=foes[1]; e.p=random(2)==1 and 12 or 18; e.kind=1; e.hp=min(4,2+(S.floor-1)//5); e.maxhp=e.hp
    if S.floor>=2 then e=foes[2]; e.p=5; e.kind=2; e.hp=min(4,2+(S.floor-2)//6); e.maxhp=e.hp end
    if S.floor%4==0 then e=foes[3]; e.p=4; e.kind=3; e.hp=min(8,4+S.floor//4); e.maxhp=e.hp end
    S.msg="Find key, free dragon"; S.flash=0; S.target=0; S.pick=false; rebuild()
end
local function newRun()
    S.state,S.score,S.floor,S.hp,S.maxhp,S.weapon=READY,0,1,6,6,2
    S.fish,S.dragon,S.unlocked,S.rescues=1,1,1,0
    S.pick,S.win,S.flash,S.target=false,false,0,0
    floorSetup()
end
local function hurt(n)
    if S.guard>0 then S.msg="Dragon blocks hit"; return end
    S.hp=max(0,S.hp-n); S.flash=0.22; S.target=S.p; S.effect=RED
    S.msg="Hunter hits: -"..n.." HP"
    if S.hp==0 then S.state=OVER; S.pick=false end
end
local function hit(i,n)
    local e=foes[i]; e.hp=max(0,e.hp-n); S.target=e.p; S.flash=0.22; S.effect=CYAN
    if e.hp==0 then award(e.kind==3 and 120 or 25); S.msg=e.kind==3 and "Chief defeated!" or "Hunter defeated"
    else S.msg="Hit for "..n end
end
local function foeTurn()
    S.turn=S.turn+1
    for i=1,3 do
        local e=foes[i]
        if e.hp>0 and S.state==PLAY then
            local dist=distance(S.p,e.p)
            if dist==1 then
                -- Chief alternates warning and a stronger hit; scouts attack each turn.
                if e.kind==3 and S.turn%2==1 then S.msg="Chief winds up!"
                else hurt(e.kind==3 and 2 or 1) end
            elseif e.kind~=2 and dist<=3 then
                -- Chasing hunters only step onto empty ground, never onto items.
                -- New adjacency is a warning, not an immediate attack.
                for d=1,4 do
                    local p=adjacent(e.p,d)
                    if p~=0 and board[p]==EMPTY and enemyAt(p)==0 and p~=S.p and distance(p,S.p)<dist then e.p=p; break end
                end
            end
        end
    end
    if S.guard>0 then S.guard=S.guard-1 end
    if S.cool>0 then S.cool=S.cool-1 end
end
local function nextFloor()
    award(50+min(20,S.floor)*5)
    if S.floor==12 then S.win=true; S.state=OVER; S.msg="Dragons are free!"; return end
    S.floor=S.floor+1
    if (S.floor-1)%4==0 then S.weapon=min(4,S.weapon+1); S.maxhp=min(8,S.maxhp+1) end
    S.hp=min(S.maxhp,S.hp+2); S.fish=min(3,S.fish+1)
    S.pick=true; S.choice=S.dragon; S.msg="Choose your dragon"; S.flash=0
end
local function execute(a)
    local k,p,e=a.kind,a.p,a.enemy
    S.msg=""; S.target=p; S.effect=GOLD; S.flash=0.15
    if k==MOVE then
        S.p=p; local t=board[p]; board[p]=EMPTY
        if t==KEY then S.key=true; award(10); S.msg="Cage key found"
        elseif t==CHEST then award(40); S.msg="Viking treasure!"
        elseif t==FISH then
            if S.hp<S.maxhp then S.hp=min(S.maxhp,S.hp+2); S.msg="Fresh fish: +HP"
            else S.fish=min(3,S.fish+1); S.msg="Fish stored" end
        elseif t==TRAP then hurt(1); if S.guard==0 then S.msg="Trap: -1 HP" end
        else S.msg="Moved" end
    elseif k==STRIKE then hit(e,S.weapon)
    elseif k==POWER then
        if S.dragon==2 then S.guard=2; S.cool=4; S.msg="Rock armor active"; S.effect=GREEN
        else S.cool=S.dragon==1 and 3 or 2; hit(e,S.dragon==1 and 3 or 2) end
    elseif k==RESCUE then
        S.key=false; S.rescued=true; S.rescues=S.rescues+1; board[p]=EMPTY; award(100)
        S.unlocked=min(3,1+S.rescues); S.msg=S.rescues<=2 and "New dragon trained!" or "Dragon rescued!"; S.effect=GREEN
    elseif k==EXIT then nextFloor(); return
    elseif k==HEAL then S.fish=S.fish-1; S.hp=min(S.maxhp,S.hp+3); S.msg="Fish restores HP"; S.effect=GREEN
    else S.msg="Waiting" end
    if S.state==PLAY then foeTurn() end
    if S.state==PLAY then rebuild() end
end
local function input(event,held)
    if event~=1 and event~=2 and event~=3 then return end
    if S.state~=PLAY then
        if event==1 or event==3 then newRun(); S.state=PLAY end
        return
    end
    if event==1 then return end
    if S.pick then
        if event==2 then S.choice=S.choice%S.unlocked+1 else S.dragon=S.choice; floorSetup() end
    elseif event==2 then S.sel=S.sel%S.count+1
    else execute(actions[S.sel]) end
end
local function tick(dt) S.flash=max(0,S.flash-dt) end
local fill,rect,line,text,circle=arcade.fill_rect,arcade.draw_rect,arcade.line,arcade.text,arcade.circle
local function tx(p) return 12+x(p)*22 end
local function ty(p) return 36+y(p)*22 end
local function heart(a,b,c)
    fill(a+1,b,3,2,c); fill(a+5,b,3,2,c); fill(a,b+2,9,3,c); fill(a+2,b+5,5,2,c); fill(a+4,b+7,1,1,c)
end
local function dragon(a,b,d)
    local c=d==1 and 0x2167 or (d==2 and 0xAA65 or 0x45BC)
    local hi=d==1 and 0x5B6E or (d==2 and 0xD4A9 or 0x87DF)
    fill(a+2,b+5,13,8,c); fill(a+5,b+2,8,5,c); fill(a+4,b+1,2,4,hi); fill(a+11,b+1,2,4,hi)
    line(a+3,b+7,a,b+3,hi); line(a+14,b+7,a+17,b+3,hi); fill(a+1,b+6,4,5,c); fill(a+13,b+6,4,5,c)
    fill(a+6,b+5,2,2,0xAFE5); fill(a+10,b+5,2,2,0xAFE5); fill(a+7,b+13,4,3,c); line(a+9,b+15,a+15,b+17,hi)
end
local function rider(a,b)
    fill(a+6,b+1,7,5,0x79E4); fill(a+5,b+4,10,5,0xE64E)
    fill(a+4,b+9,12,7,0x4926); fill(a+8,b+9,4,6,0xB38A)
    fill(a+5,b+16,4,3,0x9C71); fill(a+12,b+16,4,3,0x9C71)
    line(a+15,b+12,a+19,b+5,INK); fill(a+13,b+12,5,2,GOLD)
end
local function hunter(a,b,e)
    local c=e.kind==3 and 0xB8C7 or (e.kind==2 and 0x8A65 or 0x7B6B)
    fill(a+5,b+2,10,5,c); fill(a+4,b+3,3,2,INK); fill(a+13,b+3,3,2,INK)
    fill(a+6,b+7,8,4,0xE54E); fill(a+8,b+8,1,1,BG); fill(a+12,b+8,1,1,BG)
    fill(a+4,b+11,12,7,c); fill(a+2,b+12,3,6,0xB5B6); fill(a+15,b+10,3,8,INK)
    fill(a+3,b+19,14,2,0x6945); fill(a+3,b+19,max(1,14*e.hp//e.maxhp),2,RED)
end
local function tile(p)
    local a,b=tx(p),ty(p); local t=board[p]; local pal=palettes[S.biome]
    fill(a,b,21,21,(x(p)+y(p))%2==0 and pal[1] or pal[2])
    if t==WALL then fill(a+1,b+1,19,18,pal[3]); line(a+1,b+9,a+19,b+9,BG); line(a+10,b+1,a+10,b+8,BG); line(a+6,b+10,a+6,b+18,BG)
    elseif t==KEY then circle(a+6,b+7,3,GOLD,false); fill(a+8,b+7,9,2,GOLD); fill(a+13,b+9,2,4,GOLD); fill(a+16,b+9,2,2,GOLD)
    elseif t==CAGE then dragon(a+2,b+2,min(3,S.unlocked+1)); rect(a+1,b+1,19,19,INK); for k=5,17,6 do fill(a+k,b+1,1,19,INK) end
    elseif t==GATE then local c=S.rescued and not bossAlive() and GREEN or MUTED; fill(a+4,b+2,13,17,BG); rect(a+3,b+1,15,19,c); line(a+6,b+6,a+14,b+6,c); line(a+6,b+12,a+14,b+12,c); fill(a+9,b+9,3,3,c)
    elseif t==CHEST then fill(a+3,b+6,15,11,0x9A65); fill(a+3,b+5,15,5,GOLD); rect(a+3,b+5,15,12,0x5A86); fill(a+9,b+9,3,4,GOLD)
    elseif t==FISH then fill(a+5,b+8,11,6,CYAN); fill(a+3,b+6,3,10,0x3AEE); fill(a+13,b+9,2,2,BG)
    elseif t==TRAP then for k=3,15,6 do line(a+k,b+15,a+k+2,b+6,RED); line(a+k+2,b+6,a+k+4,b+15,RED) end end
end
local function renderField()
    arcade.clear(BG); fill(0,0,135,34,HUD)
    text(3,2,1,0,GOLD,HUD,biomes[S.biome]); text(132,2,1,2,INK,HUD,"F"..S.floor.."/12")
    for i=1,S.maxhp do heart(3+(i-1)*11,13,i<=S.hp and RED or 0x4A49) end
    text(132,13,1,2,CYAN,HUD,"K:"..(S.key and "1" or "0")); text(3,25,1,0,INK,HUD,"S:"..S.score); text(132,25,1,2,MUTED,HUD,"FISH:"..S.fish)
    for p=1,N do tile(p) end
    for i=1,3 do local e=foes[i]; if e.hp>0 then hunter(tx(e.p),ty(e.p),e) end end
    rider(tx(S.p),ty(S.p)); fill(tx(S.p)+1,ty(S.p)+1,3,3,CYAN)
    if S.guard>0 then rect(tx(S.p)+1,ty(S.p)+1,19,19,GREEN) end
    if S.state==PLAY and not S.pick then local a=actions[S.sel]; rect(tx(a.p),ty(a.p),21,21,GOLD); rect(tx(a.p)+1,ty(a.p)+1,19,19,GOLD) end
    if S.flash>0 and S.target>0 then rect(tx(S.target)+2,ty(S.target)+2,17,17,S.effect) end
    fill(0,169,135,22,HUD); dragon(3,170,S.dragon)
    text(24,171,1,0,INK,HUD,names[S.dragon]); text(132,171,1,2,CYAN,HUD,S.cool==0 and "RDY" or "CD:"..S.cool)
    text(24,181,1,0,MUTED,HUD,S.rescued and "Dragon free!" or (S.key and "Find cage" or "Find cage key"))
    text(67,194,1,1,INK,BG,S.msg)
    if S.state==PLAY and not S.pick then
        local a=actions[S.sel]; fill(3,205,129,24,HUD); rect(3,205,129,24,GOLD)
        text(67,207,1,1,GOLD,HUD,a.label); text(67,218,1,1,INK,HUD,a.detail)
        text(67,232,1,1,MUTED,BG,"TOP NEXT / BOT OK")
    end
end
local function panel()
    fill(4,49,127,140,HUD); rect(4,49,127,140,CYAN)
    if S.state==READY then
        text(67,58,2,1,GOLD,HUD,"DRAGON"); text(67,75,2,1,INK,HUD,"RIDER")
        dragon(57,96,1); text(67,119,1,1,INK,HUD,"Free captive dragons")
        text(67,133,1,1,MUTED,HUD,"Top: next action"); text(67,145,1,1,MUTED,HUD,"Bottom: confirm")
        text(67,162,1,1,GOLD,HUD,"BOTTOM TO START")
    elseif S.pick then
        text(67,58,2,1,GOLD,HUD,"CHOOSE"); text(67,76,2,1,INK,HUD,"DRAGON")
        dragon(57,99,S.choice); text(67,122,1,1,INK,HUD,names[S.choice]); text(67,136,1,1,CYAN,HUD,abilities[S.choice])
        text(67,150,1,1,MUTED,HUD,S.choice==1 and "3 DMG / range 3" or (S.choice==2 and "Block 2 turns" or "2 DMG / range 5"))
        text(67,169,1,1,GOLD,HUD,"TOP NEXT / BOT OK")
    else
        text(67,58,2,1,GOLD,HUD,S.win and "VICTORY!" or "GAME OVER")
        dragon(57,84,S.dragon); text(67,110,1,1,INK,HUD,"Rescued: "..S.rescues)
        text(67,124,1,1,INK,HUD,"Score: "..S.score); text(67,138,1,1,CYAN,HUD,"Best: "..S.best)
        text(67,158,1,1,GOLD,HUD,"BOTTOM RETRY"); text(67,172,1,1,MUTED,HUD,"RESET: MENU")
    end
end
local function render() renderField(); if S.state~=PLAY or S.pick then panel() end end
return {api_version=1,
    init=function(world,variant,seed,best,previous)
        assert(world=="hidden_world" and variant==0)
        S.rng=seed~=0 and seed or 0xD2A60261; S.best,S.dirty=best,false; newRun()
    end,
    input=input,tick=tick,render=render,
    snapshot=function() return S.state,S.score,S.best end,
    take_record=function() if not S.dirty then return nil end; S.dirty=false; return S.best end,
    export_session=function() return "" end}
