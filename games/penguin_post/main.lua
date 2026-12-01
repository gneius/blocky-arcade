local G={api_version=1}
local floor,min,max,sin,abs=math.floor,math.min,math.max,math.sin,math.abs
local A=arcade
local W,H=135,240
local BG,SEA,ICE,EDGE,WHITE,DARK,GREEN,YELLOW,RED=0x08E5,0x12CB,0xCFFF,0x649B,0xFFFF,0x0841,0x47EA,0xFDE9,0xF986
local state,score,best,record,lives,level,t,row,offset,seed,lastL,lastR,brace,mode,elapsed,fromX,fromY,toX,toY,flash,flashColor,msg,deliveries
local ys={202,160,118,76,34}
local function width(r) if r==1 then return 65 elseif r==5 then return max(24,39-(level-1)*1.3) else return max(40,62-(level-1)*2.1) end end
local function center(r,time)
 if r==1 then return 67 end
 local d=level-1
 local speed=(0.62+d*0.085)*(1+(r%3)*0.15)
 return 67+(45-width(r)*0.22)*sin(time*speed+r*1.83+seed)
end
local function px() return center(row,t)+offset end
local function predict(r,duration)
 return abs(px()-center(r,t+duration)) <= width(r)/2-(r==5 and 4 or 8)
end
local function reset_run()
 state=1; score=0; lives=3; level=1; deliveries=0; row=1; offset=0; mode=0; elapsed=0; t=0; flash=0; msg=''; lastL=-10; lastR=-10; brace=0
end
function G.init(world,variant,s,b,session)
 seed=(s%1000)/159; best=b; record=nil; reset_run(); state=0
end
local function notify(m,c) msg=m; flash=0.65; flashColor=c end
local function fail()
 lives=lives-1; row=1; offset=0; mode=0; elapsed=0; brace=0
 notify('SPLASH!',RED); if lives==0 then state=3 end
end
local function deliver()
 deliveries=deliveries+1; score=score+100; level=min(12,1+floor(deliveries/2)); if score>best then best=score; record=best end
 row=1; offset=0; mode=0; notify('DELIVERED!',GREEN)
end
function G.input(event,held)
 if state==0 or state==3 then if event==1 or event==2 or event==3 then reset_run() end; return end
 if event~=2 and event~=3 then return end
 local last=event==2 and lastL or lastR
 if event==2 then lastL=t else lastR=t end
 if t-last<0.14 then brace=t+0.16; return end
 if mode~=0 then return end
 if event==2 and row<4 then
  mode=1; elapsed=0; fromX=px(); fromY=ys[row]-9; toX=fromX; toY=ys[row+1]-9
 elseif event==3 and row==4 then
  mode=2; elapsed=0; fromX=px(); fromY=ys[row]-15; toX=fromX; toY=ys[5]-8
 else notify(row<4 and 'HOP FIRST' or 'THROW MAIL',YELLOW) end
end
function G.tick(dt)
 if state~=1 then return end
 t=t+dt; flash=max(0,flash-dt)
 if mode==0 then
  if row>1 and t>brace then offset=offset+sin(t*1.8+row)*(0.7+(level-1)*0.24)*dt end
  if abs(offset)>width(row)/2-6 then fail() end
 else
  elapsed=elapsed+dt
  local dur=mode==1 and 0.32 or 0.38
  if elapsed+0.000001>=dur then
   local target=mode==1 and row+1 or 5
   local delta=toX-center(target,t)
   if abs(delta)<=width(target)/2-(mode==1 and 6 or 2) then
    if mode==1 then row=target; offset=delta; mode=0; notify('NICE HOP',GREEN) else deliver() end
   else fail() end
  end
 end
end
local function rect(x,y,w,h,c) A.fill_rect(floor(x),floor(y),floor(w),floor(h),c) end
local function text(x,y,s,c,font) A.text(floor(x),floor(y),font or 1,1,c,BG,s) end
local function penguin(x,y)
 rect(x-5,y-10,11,14,DARK); rect(x-3,y-5,7,9,WHITE); rect(x+2,y-8,2,2,WHITE); rect(x+5,y-5,4,3,YELLOW); rect(x-6,y+4,5,2,YELLOW); rect(x+2,y+4,5,2,YELLOW)
end
function G.render()
 A.clear(BG); rect(0,28,W,194,SEA)
 text(67,4,'MAIL '..floor(score/100)..'  L'..level,WHITE); text(67,15,'BEST '..best..'  HP '..lives,YELLOW)
 for i=0,11 do local x=(i*43+12)%116; rect(x,33+i*15,8,1,EDGE) end
 for r=1,5 do
  local c=center(r,t); local w=width(r); local y=ys[r]
  rect(c-w/2,y,w,6,ICE); rect(c-w/2+2,y+6,w-4,3,EDGE)
  if r==5 then rect(c-8,y-11,16,11,RED); rect(c-5,y-8,10,2,DARK); rect(c+5,y-16,2,5,YELLOW) end
 end
 local x,y=px(),ys[row]-7
 if mode==1 then local p=min(1,elapsed/0.32); x=fromX; y=fromY+(toY-fromY)*p-12*sin(p*math.pi) end
 penguin(x,y)
 if mode==2 then local p=min(1,elapsed/0.38); rect(fromX-3,fromY+(toY-fromY)*p-9*sin(p*math.pi),7,5,YELLOW) end
 if state==1 and mode==0 then
  local target=row<4 and row+1 or 5; local safe=predict(target,row<4 and 0.32 or 0.38)
  rect(px()-3,ys[target]-3,7,3,safe and GREEN or RED)
  text(67,226,row<4 and 'TOP: HOP' or 'BOTTOM: THROW',safe and GREEN or WHITE)
  if t<brace then text(67,213,'BRACED',ICE) elseif flash>0 then text(67,213,msg,flashColor) end
 end
 if state==0 or state==3 then
  rect(9,87,117,65,BG); text(67,94,state==0 and 'PENGUIN POST' or 'GAME OVER',YELLOW,2)
  text(67,118,state==0 and 'HOP AND DELIVER' or 'SCORE '..score,WHITE); text(67,136,'PRESS TO START',GREEN)
 end
end
function G.snapshot() return state,score,best end
function G.take_record() local r=record; record=nil; return r end
function G.export_session() return '' end
return G
