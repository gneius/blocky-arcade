-- Direct port of RacingGame.cpp and Renderer::racing at native baseline 3bc87217.
local f32, min, max = arcade.f32, math.min, math.max
local READY, PLAYING, OVER = 0, 1, 3
local DEFAULT_SEED, MASK = 0xDA175EED, 0xffffffff
local state, lane, score, best, passed, elapsed, travel, flash, countdown, dirty, rng
local cars = {}
for i=1,6 do cars[i]={} end
local function ready()
  state,lane,score,passed,elapsed,travel,flash=READY,1,0,0,0,0,0
  countdown,dirty=1,false
  for i=1,6 do
    local car=cars[i]; car.y,car.lane,car.paint,car.active=-30,0,0,false
  end
end
local function random()
  local x=rng
  x=(x ~ (x << 13)) & MASK
  x=(x ~ (x >> 17)) & MASK
  x=(x ~ (x << 5)) & MASK
  rng=x~=0 and x or DEFAULT_SEED
  return rng
end
local function init(_,variant,seed,previousBest,session)
  assert(variant==0 and (#session==0 or #session==4))
  rng=seed~=0 and seed or DEFAULT_SEED
  if #session==4 then
    local a,b,c,d=string.byte(session,1,4)
    rng=a | (b<<8) | (c<<16) | (d<<24)
    assert(rng~=0)
  end
  best=previousBest
  ready()
end
local function input(event,_)
  if state~=PLAYING then
    if event==1 or event==2 or event==3 then ready(); state=PLAYING end
    return
  end
  if event==2 and lane>0 then lane=lane-1
  elseif event==3 and lane<2 then lane=lane+1 end
end
local function speed()
  return f32(60+min(85,f32(f32(score)*f32(0.070))))
end
local function spawn()
  for i=1,6 do
    local car=cars[i]
    if not car.active then
      local occupied=0
      for j=1,6 do
        local other=cars[j]
        if other.active and other.y<47 and other.y>-30 then
          occupied=occupied | (1<<other.lane)
        end
      end
      local first=random()%3
      for offset=0,2 do
        local newLane=(first+offset)%3
        if occupied & (1<<newLane)==0 then
          car.y,car.lane,car.paint,car.active=-22,newLane,random()%5,true
          return
        end
      end
      return
    end
  end
end
local function tick(dt)
  if dt<=0 then return end
  dt=min(dt,f32(0.10))
  elapsed=f32(elapsed+dt); flash=max(0,f32(flash-dt))
  if state~=PLAYING then return end
  local v=speed()
  travel=f32(travel+f32(f32(v*f32(0.55))*dt))
  score=(math.floor(travel)+passed*25)&MASK
  countdown=f32(countdown-dt)
  if countdown<=0 then
    spawn()
    countdown=f32(countdown+max(f32(0.67),f32(f32(1.37)-f32(f32(score)*f32(0.00036)))))
  end
  for i=1,6 do
    local car=cars[i]
    if car.active then
      local prev=car.y
      car.y=f32(car.y+f32(v*dt))
      if car.lane==lane and prev<217 and f32(car.y+21)>=196 then
        state=OVER; flash=f32(0.4)
        if score>best then best,dirty=score,true end
        return
      end
      if car.y>240 then
        car.active=false; passed=(passed+1)&MASK
        score=(math.floor(travel)+passed*25)&MASK
      end
    end
  end
end
local function rgb(c)
  return (((c>>19)&31)<<11) | (((c>>10)&63)<<5) | ((c>>3)&31)
end
local function fill(x,y,w,h,c) arcade.fill_rect(x,y,w,h,rgb(c)) end
local function rect(x,y,w,h,c) arcade.draw_rect(x,y,w,h,rgb(c)) end
local function line(x1,y1,x2,y2,c) arcade.line(x1,y1,x2,y2,rgb(c)) end
local function text(x,y,font,align,fg,bg,s) arcade.text(x,y,font,align,rgb(fg),rgb(bg),s) end
local trafficColors={0xF07B77,0xF3B95C,0x9A85F2,0xDAB2D6,0x79B9EB}
local function render()
  local grass,road,border=0x0A423E,0x253547,0xF2DCA1
  local stripe,dark,accent=0x94D9CB,0x10252E,0xFFD45B
  arcade.clear(rgb(grass))
  local scroll=math.floor(f32(travel*2))%48
  for i=-1,6 do
    local y=20+i*48+scroll
    fill(2,y,7,17,0x0C6560); fill(126,y+12,7,17,0x0C6560)
    fill(8,y+7,5,5,0x96E6C1); fill(122,y+18,5,5,0x96E6C1)
  end
  fill(17,20,102,205,road); fill(18,20,3,205,border); fill(115,20,3,205,border)
  line(23,20,23,224,0x667B80); line(112,20,112,224,0x667B80)
  for y=20+(scroll%30)-30,223,30 do
    if y+14>=21 then
      local sy=max(y,21); local len=min(14-(sy-y),224-sy)
      if len>0 then fill(52,sy,2,len,stripe); fill(84,sy,2,len,stripe) end
    end
  end
  for i=1,6 do
    local car=cars[i]
    if car.active then
      local x,y=26+32*car.lane,math.modf(car.y)
      if y<=226 and y+21>=20 then
        fill(x+2,y,16,21,0x122532); fill(x+3,y+2,14,17,trafficColors[car.paint+1])
        fill(x+5,y+5,10,5,0x28435F); fill(x+5,y+12,10,4,0xF7E5CD)
        fill(x+1,y+3,2,5,0x152639); fill(x+17,y+3,2,5,0x152639)
        fill(x+4,y+18,4,2,0xFEE7A4); fill(x+12,y+18,4,2,0xFEE7A4)
      end
    end
  end
  local x,y=26+32*lane,196
  fill(x+1,y+1,18,22,0x101B2E); fill(x+3,y,14,22,0x42E0C6)
  fill(x+5,y+3,10,6,0x1C5B78); fill(x+5,y+12,10,5,0xE8FFFF)
  fill(x+2,y+3,3,6,0x092C40); fill(x+15,y+3,3,6,0x092C40)
  fill(x+4,y+19,4,3,0xFF776F); fill(x+12,y+19,4,3,0xFF776F)
  fill(x+8,y-1,4,3,accent)
  fill(0,0,135,20,dark); fill(0,19,135,2,accent)
  text(4,4,2,0,0xFFF3D1,dark,'RACER')
  local available,percent=arcade.battery()
  local fg=not available and 0xA7B1BA or percent<=20 and 0xFF6D67 or percent<=45 and 0xF5BE62 or 0x8EF0A0
  rect(78,3,15,9,fg); fill(93,5,2,5,fg)
  if available then
    local filled=(percent*11+50)//100
    if filled>0 then fill(80,5,filled,5,fg) end
  else fill(84,6,2,3,fg) end
  text(97,4,1,0,fg,dark,available and tostring(percent).."%" or "--")
  fill(0,225,135,15,dark)
  text(4,228,1,0,accent,dark,'DIST '..score)
  text(132,228,1,2,0xAFEEDB,dark,'BEST '..best)
  if state==READY or state==OVER then
    local pane=0x14253A
    fill(6,77,123,99,pane); rect(6,77,123,99,accent); fill(8,79,119,3,0x3AC8BA)
    text(67,87,2,1,accent,pane,state==READY and 'TRAFFIC RACER' or 'CRASH!')
    if state==READY then
      text(67,111,1,1,0xEDF9EF,pane,'AUTO DRIVING')
      text(67,125,1,1,0xEDF9EF,pane,'TOP LEFT / LOW RIGHT')
      text(67,146,1,1,0x8DE9D6,pane,'A/B: START')
    else
      text(67,114,1,1,0xEDF9EF,pane,'SCORE '..score..' BEST '..best)
      text(67,146,1,1,0x8DE9D6,pane,'A/B: RETRY')
    end
    text(67,164,1,1,0xC6D9E6,pane,'HOLD BOTH: MENU')
  end
end
local function takeRecord()
  if not dirty then return nil end
  dirty=false; return best
end
local function exportSession()
  return string.char(rng&255,(rng>>8)&255,(rng>>16)&255,(rng>>24)&255)
end
return {
  api_version=1,init=init,input=input,tick=tick,render=render,
  snapshot=function() return state,score,best end,
  take_record=takeRecord,export_session=exportSession
}
