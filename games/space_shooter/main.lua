-- Direct port of ShooterGame.cpp and Renderer::shooter.
local f32,min,max,abs=arcade.f32,math.min,math.max,math.abs
local READY,PLAYING,OVER=0,1,3
local MASK,DEFAULT=0xffffffff,0x857C45D3
local state,playerX,formationX,formationY,direction,elapsed,flash,invulnerable,score,best,wave,lives,fireTimer,enemyTimer,rng,dirty
local enemies,playerShots,enemyShots={},{},{}
for i=1,20 do enemies[i]=false end
for i=1,12 do playerShots[i]={x=0,y=0,active=false} end
for i=1,9 do enemyShots[i]={x=0,y=0,active=false} end
local function index(row,col) return row*5+col+1 end
local function enemyX(col) return f32(formationX+col*21) end
local function enemyY(row) return f32(formationY+row*22) end
local function random()
  local x=rng
  x=(x~(x<<13))&MASK; x=(x~(x>>17))&MASK; x=(x~(x<<5))&MASK
  rng=x~=0 and x or DEFAULT; return rng
end
local function startWave()
  formationX,formationY,direction=18,39,1
  for i=1,20 do enemies[i]=true end
  for i=1,9 do enemyShots[i].active=false end
  enemyTimer=f32(0.9)
end
local function ready()
  state,playerX,elapsed,flash,invulnerable=READY,67,0,0,0
  score,wave,lives,fireTimer=0,1,3,0
  for i=1,12 do playerShots[i].active=false end
  startWave(); dirty=false
end
local function start() ready(); state=PLAYING; fireTimer=f32(0.13) end
local function input(event,_)
  if state~=PLAYING then
    if event==1 or event==2 or event==3 then start() end
    return
  end
  if event==2 then playerX=max(10,playerX-5)
  elseif event==3 then playerX=min(125,playerX+5) end
end
local function aliveCount()
  local n=0; for i=1,20 do if enemies[i] then n=n+1 end end; return n
end
local function fire()
  for i=1,12 do
    local s=playerShots[i]
    if not s.active then s.x,s.y,s.active=playerX,196,true; return end
  end
end
local function enemyFire()
  local alive=aliveCount(); if alive==0 then return end
  local target=random()%alive
  for row=3,0,-1 do for col=0,4 do
    if enemies[index(row,col)] then
      if target==0 then
        for i=1,9 do
          local s=enemyShots[i]
          if not s.active then s.x,s.y,s.active=f32(enemyX(col)+6),f32(enemyY(row)+11),true; return end
        end
        return
      end
      target=target-1
    end
  end end
end
local function finish()
  state=OVER
  if score>best then best,dirty=score,true end
end
local function hit()
  if invulnerable>0 or state~=PLAYING then return end
  flash,invulnerable=f32(0.3),1.25
  if lives>0 then lives=lives-1 end
  if lives==0 then finish() end
end
local function moveFormation(dt)
  local velocity=f32(19+min(30,f32((wave-1)*f32(3.8))))
  formationX=f32(formationX+f32(direction*velocity*dt))
  local left,right=1000,-1000
  for row=0,3 do for col=0,4 do
    if enemies[index(row,col)] then left=min(left,enemyX(col)); right=max(right,f32(enemyX(col)+13)) end
  end end
  if right>=128 and direction>0 then formationX=f32(formationX-f32(right-128)); direction=-1; formationY=f32(formationY+8) end
  if left<=7 and direction<0 then formationX=f32(formationX+f32(7-left)); direction=1; formationY=f32(formationY+8) end
  for row=0,3 do for col=0,4 do
    if enemies[index(row,col)] and f32(enemyY(row)+12)>=192 then finish(); return false end
  end end
  return true
end
local function updatePlayerShots(dt)
  for i=1,12 do
    local s=playerShots[i]
    if s.active then
      s.y=f32(s.y-f32(188*dt))
      if s.y<29 then s.active=false
      else
        for row=0,3 do
          for col=0,4 do
            local id=index(row,col)
            if enemies[id] and s.x>=f32(enemyX(col)-1) and s.x<=f32(enemyX(col)+14)
               and s.y>=f32(enemyY(row)-3) and s.y<=f32(enemyY(row)+12) then
              enemies[id],s.active=false,false
              score=(score+(row+1)*10*wave)&MASK
              if score>best then best,dirty=score,true end
              flash=f32(0.08); break
            end
          end
          if not s.active then break end
        end
      end
    end
  end
end
local function tick(dt)
  if dt<=0 then return end
  dt=min(dt,f32(0.1)); elapsed=f32(elapsed+dt); flash=max(0,f32(flash-dt))
  if state~=PLAYING then return end
  invulnerable=max(0,f32(invulnerable-dt)); fireTimer=f32(fireTimer-dt)
  if fireTimer<=0 then
    fire(); fireTimer=f32(fireTimer+max(f32(0.16),f32(f32(0.29)-f32((wave-1)*f32(0.008)))))
  end
  if not moveFormation(dt) then return end
  updatePlayerShots(dt)
  if aliveCount()==0 then
    wave=(wave+1)&255; if wave==0 then wave=1 end
    startWave(); for i=1,12 do playerShots[i].active=false end; return
  end
  enemyTimer=f32(enemyTimer-dt)
  if enemyTimer<=0 then
    enemyFire(); enemyTimer=f32(enemyTimer+max(f32(0.40),f32(f32(1.18)-f32((wave-1)*f32(0.045)))))
  end
  for i=1,9 do
    local s=enemyShots[i]
    if s.active then
      s.y=f32(s.y+f32(f32(66+min(36,f32(wave*2.5)))*dt))
      if s.y>230 then s.active=false
      elseif invulnerable<=0 and abs(f32(s.x-playerX))<8 and s.y>=202 and s.y<=222 then
        s.active=false; hit()
      end
    end
  end
end
local function init(_,variant,seed,previousBest,session)
  assert(variant==0 and (#session==0 or #session==4))
  rng=seed~=0 and seed or DEFAULT
  if #session==4 then
    local a,b,c,d=string.byte(session,1,4); rng=a|(b<<8)|(c<<16)|(d<<24); assert(rng~=0)
  end
  best=previousBest; ready()
end
local function exportSession() return string.char(rng&255,(rng>>8)&255,(rng>>16)&255,(rng>>24)&255) end
local function takeRecord()
  if not dirty then return nil end
  dirty=false; return best
end
local function rgb(c) return (((c>>19)&31)<<11)|(((c>>10)&63)<<5)|((c>>3)&31) end
local function fill(x,y,w,h,c) arcade.fill_rect(x,y,w,h,rgb(c)) end
local function rect(x,y,w,h,c) arcade.draw_rect(x,y,w,h,rgb(c)) end
local function text(x,y,font,align,fg,bg,s) arcade.text(x,y,font,align,rgb(fg),rgb(bg),s) end
local colors={0xE8789C,0xFFCE69,0x88E2A2,0xA5A6F8}
local function render()
  local ink,dark,cyan=0xEAF9FF,0x15253D,0x53E3DB
  arcade.clear(rgb(0x0A1025)); fill(0,28,135,198,0x0C1832)
  for i=0,46 do
    local x=(11+i*71+math.modf(f32(elapsed*(6+i%3*5))))%135
    local y=29+(i*37)%193
    fill(x,y,i%8~=0 and 1 or 2,i%6~=0 and 1 or 2,i%3~=0 and 0x5C789F or 0xA7D7F5)
  end
  for row=0,3 do for col=0,4 do
    if enemies[index(row,col)] then
      local x,y=math.modf(enemyX(col)),math.modf(enemyY(row)); local c=colors[row+1]
      fill(x+3,y,7,2,c); fill(x+1,y+2,11,5,c); fill(x,y+4,13,3,c)
      fill(x+1,y+8,3,3,c); fill(x+9,y+8,3,3,c)
      fill(x+3,y+4,2,2,0x16213D); fill(x+8,y+4,2,2,0x16213D)
    end
  end end
  for i=1,12 do
    local s=playerShots[i]
    if s.active then local x,y=math.modf(s.x),math.modf(s.y); fill(x-1,y-5,3,7,0x5ED5F1); fill(x,y-5,1,4,ink) end
  end
  for i=1,9 do
    local s=enemyShots[i]
    if s.active then local x,y=math.modf(s.x),math.modf(s.y); fill(x-2,y-1,5,5,0xF18E62); fill(x,y,1,3,0xFFEB9B) end
  end
  if (state~=OVER or lives~=0) and not (invulnerable>0 and math.modf(f32(elapsed*12))%2~=0) then
    local x,y=math.modf(playerX),214
    fill(x-3,y-10,7,11,0xA9F8F2); fill(x-1,y-12,3,6,ink)
    fill(x-9,y-4,19,6,cyan); fill(x-8,y-5,5,3,0x267EA2); fill(x+4,y-5,5,3,0x267EA2)
    fill(x-2,y-6,5,4,0x164C7C); fill(x-5,y+1,3,3,0xFFAF62); fill(x+3,y+1,3,3,0xFFAF62)
  end
  fill(0,0,135,28,dark); fill(0,27,135,1,cyan); text(4,1,2,0,ink,dark,"SHOOTER")
  local available,percent=arcade.battery()
  local fg=not available and 0xA7B1BA or (percent<=20 and 0xFF6D67 or (percent<=45 and 0xF5BE62 or 0x8EF0A0))
  rect(78,3,15,9,fg); fill(93,5,2,5,fg)
  if available then local n=(percent*11+50)//100; if n>0 then fill(80,5,n,5,fg) end
  else fill(84,6,2,3,fg) end
  text(97,4,1,0,fg,dark,available and (percent.."%") or "--")
  text(4,18,1,0,0xFFDF9E,dark,"S:"..score); text(132,18,1,2,0xACF7E3,dark,"B:"..best)
  fill(0,226,135,14,dark); text(4,230,1,0,0xFFD9AA,dark,"HP "..lives); text(132,230,1,2,cyan,dark,"WAVE "..wave)
  if state==READY or state==OVER then
    local pane=0x14243C
    fill(8,98,119,68,pane); rect(8,98,119,68,0x56DACC)
    text(67,105,2,1,ink,pane,state==READY and "SPACE" or "GAME OVER")
    if state==READY then
      text(67,120,2,1,ink,pane,"SHOOTER"); text(67,140,1,1,0xFFDB9C,pane,"AUTO FIRE")
      text(67,152,1,1,0x9EEDE0,pane,"A LEFT / B RIGHT")
    else
      text(67,134,1,1,0xFFDB9C,pane,"SCORE "..score); text(67,148,1,1,0x9EEDE0,pane,"A/B: RETRY")
    end
  end
end
return {api_version=1,init=init,input=input,tick=tick,render=render,
  snapshot=function() return state,score,best end,take_record=takeRecord,export_session=exportSession}
