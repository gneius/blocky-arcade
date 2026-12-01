-- Direct port of TetrisGame.cpp and Renderer::tetris.
local f32,min,max=arcade.f32,math.min,math.max
local READY,PLAYING,OVER=0,1,3
local MASK,DEFAULT=0xffffffff,0xA4B3C2D1
local masks={0x00F0,0x0660,0x0720,0x0360,0x0630,0x0710,0x0740}
local shapes={}
for k=0,6 do
  local m=masks[k+1]; shapes[k]={}
  for r=0,3 do
    shapes[k][r]=m
    if k~=1 then
      local nextMask=0
      for y=0,3 do for x=0,3 do
        if m & (1<<(y*4+x))~=0 then nextMask=nextMask | (1<<(x*4+3-y)) end
      end end
      m=nextMask
    end
  end
end
local cells,bag={},{}
for y=0,19 do cells[y]={} end
local rng,bagPosition,kind,rotation,px,py,nextKind,state,score,best,lines,elapsed,flash,fallAccum,dirty
local function random()
  local x=rng
  x=(x ~ (x<<13)) & MASK; x=(x ~ (x>>17)) & MASK; x=(x ~ (x<<5)) & MASK
  rng=x~=0 and x or DEFAULT
  return rng
end
local function draw()
  if bagPosition==7 then
    for i=0,6 do bag[i]=i end
    for i=6,1,-1 do local j=random()%(i+1); bag[i],bag[j]=bag[j],bag[i] end
    bagPosition=0
  end
  local k=bag[bagPosition]; bagPosition=bagPosition+1; return k
end
local function ready()
  for y=0,19 do for x=0,9 do cells[y][x]=0 end end
  state,score,lines,elapsed,flash,fallAccum=READY,0,0,0,0,0
  kind,rotation,px,py=draw(),0,3,-1; nextKind=draw(); dirty=false
end
local function fits(x0,y0,r)
  local m=shapes[kind][r]
  for y=0,3 do for x=0,3 do
    if m & (1<<(y*4+x))~=0 then
      local gx,gy=x0+x,y0+y
      if gx<0 or gx>=10 or gy>=20 or (gy>=0 and cells[gy][gx]~=0) then return false end
    end
  end end
  return true
end
local function finish()
  state=OVER
  if score>best then best,dirty=score,true end
end
local function start()
  ready(); state=PLAYING
  if not fits(px,py,0) then finish() end
end
local function spawn()
  kind,rotation,px,py=nextKind,0,3,-1; nextKind=draw(); fallAccum=0
  if not fits(px,py,0) then finish() end
end
local function level() return min(20,1+lines//10) end
local points={[0]=0,100,300,500,800}
local function lock()
  if state~=PLAYING then return end
  local m,above=shapes[kind][rotation],false
  for y=0,3 do for x=0,3 do
    if m & (1<<(y*4+x))~=0 then
      local gx,gy=px+x,py+y
      if gy<0 then above=true
      elseif gx>=0 and gx<10 and gy<20 then cells[gy][gx]=kind+1 end
    end
  end end
  if above then finish(); return end
  local removed,y=0,19
  while y>=0 do
    local full=true
    for x=0,9 do if cells[y][x]==0 then full=false; break end end
    if full then
      removed=removed+1
      local row=cells[y]
      for r=y,1,-1 do cells[r]=cells[r-1] end
      cells[0]=row; for x=0,9 do row[x]=0 end
    else y=y-1 end
  end
  if removed>0 then
    score=(score+points[removed]*level())&MASK
    lines=(lines+removed)&MASK; flash=f32(0.18)
  end
  spawn()
end
local function down(soft)
  if state~=PLAYING then return end
  if fits(px,py+1,rotation) then
    py=py+1
    if soft then score=(score+1)&MASK end
  else lock() end
end
local dxs,dys={0,-1,1,-2,2},{0,-1,-2}
local function rotate()
  local r=(rotation+1)&3
  for i=1,5 do for j=1,3 do
    local x,y=px+dxs[i],py+dys[j]
    if fits(x,y,r) then px,py,rotation=x,y,r; return end
  end end
end
local function input(event,_)
  if state~=PLAYING then
    if event==1 or event==2 or event==3 then start() end
    return
  end
  if event==2 and fits(px-1,py,rotation) then px=px-1
  elseif event==3 and fits(px+1,py,rotation) then px=px+1
  elseif event==4 then rotate()
  elseif event==5 then down(true) end
end
local function tick(dt)
  if dt<=0 then return end
  dt=min(dt,f32(0.1)); elapsed=f32(elapsed+dt); flash=max(0,f32(flash-dt))
  if state~=PLAYING then return end
  fallAccum=f32(fallAccum+dt)
  local interval=max(f32(0.105),f32(f32(0.78)*f32(f32(0.81)^(level()-1))))
  if fallAccum>=interval then fallAccum=0; down(false) end
end
local function init(_,variant,seed,previousBest,session)
  assert(variant==0 and (#session==0 or #session==12))
  rng=seed~=0 and seed or DEFAULT; bagPosition=7
  for i=0,6 do bag[i]=i end
  if #session==12 then
    local a,b,c,d=string.byte(session,1,4)
    rng=a|(b<<8)|(c<<16)|(d<<24)
    bagPosition=string.byte(session,5)
    assert(rng~=0 and bagPosition<=7)
    local seen=0
    for i=0,6 do
      local k=string.byte(session,i+6)
      assert(k<=6 and seen & (1<<k)==0)
      seen=seen|(1<<k); bag[i]=k
    end
  end
  best=previousBest; ready()
end
local function exportSession()
  return string.char(rng&255,(rng>>8)&255,(rng>>16)&255,(rng>>24)&255,bagPosition,
    bag[0],bag[1],bag[2],bag[3],bag[4],bag[5],bag[6])
end
local function takeRecord()
  if not dirty then return nil end
  dirty=false; return best
end
local function rgb(c) return (((c>>19)&31)<<11)|(((c>>10)&63)<<5)|((c>>3)&31) end
local function fill(x,y,w,h,c) arcade.fill_rect(x,y,w,h,rgb(c)) end
local function rect(x,y,w,h,c) arcade.draw_rect(x,y,w,h,rgb(c)) end
local function text(x,y,font,align,fg,bg,s) arcade.text(x,y,font,align,rgb(fg),rgb(bg),s) end
local colors={0x30D8F0,0xFFE477,0xBC79F5,0x69EAA9,0xFB7898,0x7799FF,0xFFA85C}
local function chunky(x,y,c,top,shadow)
  fill(x,y,9,9,c); fill(x,y,9,1,top); fill(x,y,1,9,top)
  fill(x,y+8,9,1,shadow); fill(x+8,y,1,9,shadow)
end
local function render()
  local x0,y0=7,22
  local header,side,white=0x19283F,0x1A253A,0xF8F4DF
  arcade.clear(rgb(0x101525)); fill(0,0,135,20,header); fill(0,19,135,2,0x5E9DF9)
  text(4,5,2,0,0xE3F3FF,header,"TETRIS")
  local available,percent=arcade.battery()
  local fg=not available and 0xA7B1BA or (percent<=20 and 0xFF6D67 or (percent<=45 and 0xF5BE62 or 0x8EF0A0))
  rect(78,3,15,9,fg); fill(93,5,2,5,fg)
  if available then
    local n=(percent*11+50)//100
    if n>0 then fill(80,5,n,5,fg) end
  else fill(84,6,2,3,fg) end
  text(97,4,1,0,fg,header,available and (percent.."%") or "--")
  fill(5,20,104,204,0x4F6E9B); fill(7,22,100,200,0x0B1221)
  for r=1,19 do fill(x0,y0+r*10,100,1,0x202C40) end
  for c=1,9 do fill(x0+c*10,y0,1,200,0x202C40) end
  for y=0,19 do for x=0,9 do
    local id=cells[y][x]
    if id~=0 then chunky(x0+x*10+1,y0+y*10+1,colors[id],0xF2F6FF,0x24314A) end
  end end
  if state~=OVER then
    local m,gy=shapes[kind][rotation],py
    while fits(px,gy+1,rotation) do gy=gy+1 end
    for y=0,3 do for x=0,3 do
      if m & (1<<(y*4+x))~=0 then
        local gx,ghostY,actualY=px+x,gy+y,py+y
        if gx>=0 and gx<10 and ghostY>=0 and ghostY<20 then
          rect(x0+gx*10+2,y0+ghostY*10+2,7,7,0x42566F)
        end
        if gx>=0 and gx<10 and actualY>=0 and actualY<20 then
          chunky(x0+gx*10+1,y0+actualY*10+1,colors[kind+1],0xF6F8FF,0x1C2742)
        end
      end
    end end
  end
  fill(110,22,24,200,side); text(110,26,1,0,0xB0D8F6,side,"NEXT")
  local m=shapes[nextKind][0]
  for y=0,3 do for x=0,3 do
    if m & (1<<(y*4+x))~=0 then fill(111+5*x,40+5*y,4,4,colors[nextKind+1]) end
  end end
  text(113,79,1,0,0x90A9C6,side,"LV"); text(114,91,2,0,0xFFFFFF,side,tostring(level()))
  text(113,121,1,0,0x90A9C6,side,"LN"); text(111,135,1,0,0xFFFFFF,side,tostring(lines))
  text(112,183,1,0,0x9BC8F7,side,"A<"); text(112,194,1,0,0x9BC8F7,side,"B>")
  fill(0,224,135,16,header); text(3,229,1,0,0xFFE785,header,"S:"..score)
  text(133,229,1,2,0xA2F7D2,header,"B:"..best)
  if state==READY or state==OVER then
    local overlay=0x17243B
    fill(16,67,103,111,overlay); rect(16,67,103,111,0x74B7FF)
    text(67,77,1,1,white,overlay,state==OVER and "GAME OVER" or "BLOCKY ARCADE")
    text(67,93,2,1,0xFFE085,overlay,"TETRIS")
    if state==OVER then
      text(67,114,1,1,white,overlay,"SCORE "..score)
      text(67,141,1,1,0x8AE4C6,overlay,"TAP A/B: RETRY")
    else
      text(67,118,1,1,white,overlay,"A: LEFT  B: RIGHT")
      text(67,132,1,1,white,overlay,"BOTH TAP: ROTATE")
      text(67,141,1,1,white,overlay,"BOTH HOLD: DROP")
      text(67,151,1,1,0x8AE4C6,overlay,"TAP A/B: START")
    end
  elseif flash>0 then rect(5,20,104,204,0xFFE28A) end
end
return {api_version=1,init=init,input=input,tick=tick,render=render,
  snapshot=function() return state,score,best end,take_record=takeRecord,export_session=exportSession}
