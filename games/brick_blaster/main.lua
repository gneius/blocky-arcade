-- Brick Blaster v1 | Blocky Arcade Lua SDK v1
-- Portrait, shooter controls: top left, bottom right; automatic serve.
local min,max,abs,floor,sqrt=math.min,math.max,math.abs,math.floor,math.sqrt
local READY,PLAYING,OVER=0,1,3
local COLS,ROWS=6,5
local LEFT,RIGHT,CEILING=3,132,35
local PADDLE_Y,PADDLE_H,RADIUS=211,5,2
local NORMAL_W,WIDE_W=36,52
local BG,HUD,INK,MUTED,CYAN,GOLD=0x0842,0x10A5,0xF79E,0x8C93,0x57BF,0xFE68
local palette={0xFBC8,0xFD64,0xFEE7,0x57D1,0x4E9F}
local shade={0xA1C5,0xB2A2,0xB443,0x2B69,0x234E}
local state,score,best,dirty,level,lives,paddle,x,y,vx,vy
local serve,wide,slow,flash,cleared,remaining,rng,dropCount
local bricks,drops={},{}
for i=1,COLS*ROWS do bricks[i]=0 end
for i=1,3 do drops[i]={active=false,x=0,y=0,kind=1} end

local function clamp(n,lo,hi) return max(lo,min(hi,n)) end
local function random()
    rng=(rng ~ (rng<<13))&0xffffffff
    rng=(rng ~ (rng>>17))&0xffffffff
    rng=(rng ~ (rng<<5))&0xffffffff
    return rng
end
local function halfWidth() return (wide>0 and WIDE_W or NORMAL_W)/2 end
local function clampPaddle() paddle=clamp(paddle,LEFT+halfWidth(),RIGHT-halfWidth()) end
local function ballSpeed() return min(124,73+(level-1)*7)*(slow>0 and 0.76 or 1) end
local function award(points)
    score=min(9999999,score+points)
    if score>best then best,dirty=score,true end
end
local function brickX(i) return 5+((i-1)%COLS)*21 end
local function brickY(i) return 43+((i-1)//COLS)*12 end
local function clearDrops()
    for i=1,#drops do drops[i].active=false end
end
local function formation()
    remaining,cleared=0,0
    local pattern=(level-1)%4
    for i=1,#bricks do
        local row,col=(i-1)//COLS,(i-1)%COLS
        local present=true
        if pattern==0 then present=row<4 or level>=5
        elseif pattern==1 then present=row<4 or col==0 or col==5
        elseif pattern==2 then present=(row+col)%3~=0 or row==0
        else present=row<2 or (col>=1 and col<=4) end
        local armored=level>=2 and ((row+col+level)%5==0 or (level>=5 and row==0))
        bricks[i]=present and (armored and 2 or 1) or 0
        if present then remaining=remaining+1 end
    end
end
local function dock(delay)
    serve=delay; x=paddle; y=PADDLE_Y-RADIUS-2; vx,vy=0,0
end
local function newLevel()
    clearDrops(); formation(); wide,slow=0,0
    clampPaddle(); dock(1.15)
end
local function reset()
    score,level,lives,paddle,flash,dropCount=0,1,3,67,0,0
    newLevel()
end
local function launch()
    local horizontal=(random()%2==0 and -1 or 1)*0.42
    vx,vy=horizontal,-sqrt(1-horizontal*horizontal)
    serve=0
end
local function spawnDrop(bx,by)
    -- Every fifth destroyed brick drops a cycling, useful bonus, if a slot is free.
    if cleared%5~=0 then return end
    for i=1,#drops do
        local d=drops[i]
        if not d.active then
            d.active,d.x,d.y=true,bx+9,by+4
            d.kind=dropCount%3+1; dropCount=dropCount+1
            return
        end
    end
end
local function hitBrick(i)
    bricks[i]=bricks[i]-1; flash=0.12
    if bricks[i]>0 then award(5); return end
    remaining=remaining-1; cleared=cleared+1
    award(10+min(20,level-1)*2)
    spawnDrop(brickX(i),brickY(i))
end
local function updateDrops(dt)
    for i=1,#drops do
        local d=drops[i]
        if d.active then
            local previous=d.y; d.y=d.y+43*dt
            if previous+4<=PADDLE_Y and d.y+4>=PADDLE_Y and abs(d.x-paddle)<=halfWidth()+5 then
                d.active=false; award(25)
                if d.kind==1 then wide=12
                elseif d.kind==2 then slow=10
                else lives=min(5,lives+1) end
                clampPaddle()
            elseif d.y>225 then d.active=false end
        end
    end
end
local function bouncePaddle()
    local offset=clamp((x-paddle)/halfWidth(),-1,1)
    vx=offset*0.82
    -- A small horizontal component prevents endless straight vertical loops.
    if abs(vx)<0.18 then vx=vx<0 and -0.18 or 0.18 end
    vy=-sqrt(1-vx*vx); y=PADDLE_Y-RADIUS-0.01
end
local function collideBricks(oldX,oldY)
    -- Swept substeps are shorter than one pixel, smaller than ball and brick.
    -- Resolve only one brick per substep and push outside its expanded box.
    for i=1,#bricks do
        if bricks[i]>0 then
            local bx,by=brickX(i),brickY(i)
            local l,r,t,b=bx-RADIUS,bx+19+RADIUS,by-RADIUS,by+9+RADIUS
            if x>=l and x<=r and y>=t and y<=b then
                if oldY<=t and vy>0 then y=t-0.01; vy=-abs(vy)
                elseif oldY>=b and vy<0 then y=b+0.01; vy=abs(vy)
                elseif oldX<=l and vx>0 then x=l-0.01; vx=-abs(vx)
                elseif oldX>=r and vx<0 then x=r+0.01; vx=abs(vx)
                else
                    local dx=min(x-l,r-x); local dy=min(y-t,b-y)
                    if dx<dy then
                        if x-l<r-x then x=l-0.01; vx=-abs(vx) else x=r+0.01; vx=abs(vx) end
                    else
                        if y-t<b-y then y=t-0.01; vy=-abs(vy) else y=b+0.01; vy=abs(vy) end
                    end
                end
                hitBrick(i); return
            end
        end
    end
end
local function loseBall()
    lives=lives-1; clearDrops(); wide,slow=0,0; clampPaddle()
    if lives==0 then state=OVER; serve=0 else dock(1.15) end
end
local function moveBall(dt)
    local step=ballSpeed()*dt/3
    for _=1,3 do
        local oldX,oldY=x,y
        x,y=x+vx*step,y+vy*step
        if x<LEFT+RADIUS then x=LEFT+RADIUS; vx=abs(vx)
        elseif x>RIGHT-RADIUS then x=RIGHT-RADIUS; vx=-abs(vx) end
        if y<CEILING+RADIUS then y=CEILING+RADIUS; vy=abs(vy) end
        if vy>0 and oldY+RADIUS<=PADDLE_Y and y+RADIUS>=PADDLE_Y and abs(x-paddle)<=halfWidth()+RADIUS then
            bouncePaddle()
        end
        collideBricks(oldX,oldY)
        if remaining==0 then
            award(100+min(level,50)*20)
            level=min(999,level+1); newLevel(); return
        end
        if y-RADIUS>225 then loseBall(); return end
    end
end
local function tick(dt)
    if state~=PLAYING then return end
    dt=min(dt,1/30)
    flash=max(0,flash-dt); wide=max(0,wide-dt); slow=max(0,slow-dt)
    clampPaddle(); updateDrops(dt)
    if serve>0 then
        x=paddle; y=PADDLE_Y-RADIUS-2
        serve=max(0,serve-dt)
        if serve==0 then launch() end
        return
    end
    moveBall(dt)
end
local function input(event,_held)
    if event~=1 and event~=2 and event~=3 then return end
    if state~=PLAYING then reset(); state=PLAYING; return end
    if event==2 then paddle=paddle-6 elseif event==3 then paddle=paddle+6 end
    clampPaddle()
    if serve>0 then x=paddle end
end

local fill,rect,text=arcade.fill_rect,arcade.draw_rect,arcade.text
local digits={"0","1","2","3","4","5","6","7","8","9"}
-- Render existing string constants rather than allocating score strings during play.
local function number(px,py,value,fg,bg,right)
    value=min(9999999,value)
    local divisor=1
    while value//divisor>=10 do divisor=divisor*10; if right then px=px-6 end end
    while divisor>0 do
        text(px,py,1,0,fg,bg,digits[value//divisor%10+1])
        px=px+6; divisor=divisor//10
    end
end
local function drawBrick(i)
    local bx,by=brickX(i),brickY(i)
    local row=(i-1)//COLS+1
    fill(bx,by,19,9,palette[row]); fill(bx,by+7,19,2,shade[row])
    fill(bx+1,by+1,17,1,INK)
    if bricks[i]==2 then rect(bx+5,by+3,9,3,BG) end
end
local function drawField()
    arcade.clear(BG)
    fill(0,0,135,32,HUD); fill(0,31,135,2,CYAN)
    text(4,3,2,0,INK,HUD,"BLASTER")
    local available,percent=arcade.battery()
    if available then
        number(119,6,percent,MUTED,HUD,true); text(125,6,1,0,MUTED,HUD,"%")
    else text(131,6,1,2,MUTED,HUD,"--") end
    text(4,22,1,0,GOLD,HUD,"S:"); number(16,22,score,GOLD,HUD,false)
    text(74,22,1,0,CYAN,HUD,"B:"); number(125,22,best,CYAN,HUD,true)
    fill(1,35,2,190,0x294A); fill(132,35,2,190,0x294A)
    for i=1,#bricks do if bricks[i]>0 then drawBrick(i) end end
    -- A sparse grid keeps motion legible without full-screen pixel loops.
    for gy=112,200,22 do for gx=12,123,22 do arcade.pixel(gx,gy,0x18C6) end end
    for i=1,#drops do
        local d=drops[i]
        if d.active then
            local dx,dy=floor(d.x),floor(d.y)
            local c=d.kind==1 and CYAN or (d.kind==2 and GOLD or 0x57D1)
            fill(dx-5,dy-4,11,9,c)
            text(dx,dy-3,1,1,BG,c,d.kind==1 and "W" or (d.kind==2 and "S" or "+"))
        end
    end
    if state~=OVER then
        local p,w=floor(paddle-halfWidth()),floor(2*halfWidth())
        fill(p,PADDLE_Y,w,PADDLE_H,wide>0 and GOLD or CYAN)
        fill(p+2,PADDLE_Y+1,w-4,1,INK)
        arcade.circle(floor(x+0.5),floor(y+0.5),RADIUS,0xFFFF,true)
    end
    fill(0,226,135,14,HUD)
    text(4,230,1,0,INK,HUD,"LV"); number(22,230,level,INK,HUD,false)
    for i=1,lives do fill(42+(i-1)*7,231,5,5,0xFBC8) end
    text(131,230,1,2,MUTED,HUD,wide>0 and (slow>0 and "W+S" or "WIDE") or (slow>0 and "SLOW" or "LIVES"))
    if flash>0 then fill(0,33,135,1,GOLD) end
end
local function render()
    drawField()
    if state==READY or state==OVER then
        local panel=0x1927
        fill(8,112,119,82,panel); rect(8,112,119,82,CYAN)
        text(67,119,2,1,INK,panel,state==READY and "BRICK" or "GAME OVER")
        if state==READY then
            text(67,136,2,1,CYAN,panel,"BLASTER")
            text(67,156,1,1,GOLD,panel,"CLEAR EVERY BRICK")
        else
            text(25,139,1,0,CYAN,panel,"SCORE"); number(61,139,score,CYAN,panel,false)
            text(25,156,1,0,GOLD,panel,"BEST"); number(61,156,best,GOLD,panel,false)
        end
        text(67,170,1,1,INK,panel,state==READY and "TOP <  > BOTTOM" or "A/B: RETRY")
        text(67,182,1,1,MUTED,panel,state==READY and "AUTO SERVE" or "RESET: MENU")
    elseif serve>0 then
        text(67,177,1,1,GOLD,BG,"GET READY")
    end
end
return {
    api_version=1,
    init=function(world_id,variant,seed,saved_best,previous_session)
        assert(world_id=="classic" and variant==0)
        rng=seed~=0 and seed or 0xB12C2026
        best,dirty=saved_best,false
        reset(); state=READY
    end,
    input=input,tick=tick,render=render,
    snapshot=function() return state,score,best end,
    take_record=function() if not dirty then return nil end; dirty=false; return best end,
    export_session=function() return "" end
}
