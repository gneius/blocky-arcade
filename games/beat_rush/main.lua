-- Beat Rush: silent, original two-lane rhythm game, SDK v1 + Rhythm profile.
local min,max,abs=math.min,math.max,math.abs
local READY,PLAY,OVER=0,1,3
local BG,HUD,INK,DIM,LEFT,RIGHT,BOTH,GREEN,RED=0x0843,0x1908,0xFFFF,0x8411,0x5E7F,0xFB6D,0xFDE6,0x5FEC,0xF906
local HIT,TOP,LOOK,GOOD,PERFECT,CHORD,RELEASE=194,40,120,9,4,4,3
local masks={1,2,1,2,1,2,3,3,2,1,3,1,2,3,1,2}
local lengths={0,0,0,0,1,1,0,2,0,0,0,1,0,1,0,0}
local notes={}
for i=1,8 do notes[i]={live=false,at=0,dur=0,mask=0,stage=1,beat=45} end
local state,score,best,dirty,clock,held,pending,pAt,pMask,holding,grade
local nextAt,index,combo,energy,perfect,good,miss,total,stage,beat,flash,flashMask,judgment
local function schedule()
 while nextAt<=clock+LOOK do
  local slot=0
  for i=1,#notes do if not notes[i].live then slot=i; break end end
  if slot==0 then return end
  local n=notes[slot]
  local s=min(6,1+(index-1)//16)
  local b=max(25,45-(s-1)*4)
  local j=(index-1)%16+1
  local m=masks[j]
  if (index-1)//16%2==1 and m~=3 then m=3-m end
  n.live,n.at,n.mask,n.dur,n.stage,n.beat=true,nextAt,m,lengths[j]*b,s,b
  nextAt=nextAt+n.dur+b; index=index+1
 end
end
local function reset()
 state=READY; score,clock,held,combo,perfect,good,miss,total=0,0,0,0,0,0,0,0
 energy,stage,beat=8,1,45; pending=false; pAt,pMask,holding,grade=0,0,0,0
 nextAt,index=150,1; flash,flashMask,judgment=0,0,""
 for i=1,#notes do notes[i].live=false end
 schedule()
end
local function finish(i,r)
 local n=notes[i]
 if not n.live then return end
 n.live=false; total=total+1; flash=12; flashMask=n.mask; stage,beat=n.stage,n.beat
 if r==0 then
  miss=miss+1; combo=0; energy=max(0,energy-1); judgment="MISS"
  if energy==0 then state=OVER; pending=false; holding=0 end
 else
  combo=min(999,combo+1)
  if r==2 then perfect=perfect+1; judgment="PERFECT" else good=good+1; judgment="GOOD" end
  local points=(r==2 and 100 or 60)+(n.dur>0 and 50 or 0)
  score=min(9999999,score+points*(1+min(4,combo//10)))
  if combo%8==0 then energy=min(8,energy+1) end
  if score>best then best=score; dirty=true end
 end
 if holding==i then holding=0 end
end
local function resolve(mask,when)
 pending=false
 if state~=PLAY or holding~=0 then return end
 local i,err=0,GOOD+1
 for k=1,#notes do
  local n=notes[k]
  local d=abs(n.at-when)
  if n.live and d<err then i,err=k,d end
 end
 if i==0 then return end
 local n=notes[i]
 if n.mask~=mask then finish(i,0); return end
 local r=err<=PERFECT and 2 or 1
 if n.dur==0 then finish(i,r); return end
 holding,grade=i,r; judgment="HOLD"; flashMask=mask
 if held~=mask then finish(i,0) end
end
local function input(event,mask)
 if state~=PLAY then
  if event==1 or (event==6 and mask~=0) then reset(); state=PLAY; held=event==6 and mask or 0 end
  return
 end
 if event~=6 then return end
 local old=held; held=mask
 if holding~=0 then
  local n=notes[holding]
  if held~=n.mask then
   finish(holding,clock>=n.at+n.dur-RELEASE and grade or 0)
  end
  return
 end
 if pending then
  -- The first debounced edge is the hit timestamp. A second edge within
  -- four fixed ticks makes a chord, never a second independent hit.
  if mask==3 and clock-pAt<=CHORD then resolve(3,pAt); return end
  if mask~=pMask then resolve(pMask,pAt); return end
 end
 if old==0 and mask~=0 then
  if mask==3 then resolve(3,clock)
  else pending=true; pAt,pMask=clock,mask end
 end
end
local function tick(_dt)
 if state~=PLAY then return end
 clock=clock+1; flash=max(0,flash-1)
 if pending and clock-pAt>=CHORD then resolve(pMask,pAt) end
 if holding~=0 then
  local n=notes[holding]
  if clock>=n.at+n.dur then finish(holding,held==n.mask and grade or 0) end
 end
 if state~=PLAY then return end
 for i=1,#notes do
  if state~=PLAY then break end
  local n=notes[i]
  if n.live and holding~=i and clock>n.at+GOOD+CHORD then finish(i,0) end
 end
 if state==PLAY then schedule() end
end
local fill,rect,text=arcade.fill_rect,arcade.draw_rect,arcade.text
local function txt(x,y,s,c,bg,a)
 text(x,y,1,a or 1,c,bg,s)
end
local function laneX(m) return m==1 and 15 or 76 end
local function noteColor(m) return m==1 and LEFT or m==2 and RIGHT or BOTH end
local function pos(t) return HIT-((t-clock)*(HIT-TOP))//LOOK end
local function drawLane(n,m,active)
 local x=laneX(m); local c=noteColor(n.mask)
 local y=active and HIT or min(HIT+7,pos(n.at))
 local tail=pos(n.at+n.dur)
 if n.dur>0 and y>=TOP then
  local t=max(TOP,min(y,tail)); local b=min(HIT+7,y)
  if b>t then fill(x+18,t,10,b-t,c) end
 end
 if y>=TOP and y<=HIT+7 then
  fill(x,y-3,44,7,c)
  if n.dur>0 then rect(x,y-3,44,7,INK) end
 end
end
local function render()
 arcade.clear(BG); fill(0,0,135,34,HUD)
 txt(3,3,"S:"..score,INK,HUD,0); txt(132,3,"X"..combo,BOTH,HUD,2)
 txt(3,15,"B:"..best,DIM,HUD,0); txt(132,15,(3600//beat).." BPM",INK,HUD,2)
 for i=1,8 do fill(3+(i-1)*16,27,13,4,i<=energy and GREEN or DIM) end
 fill(10,TOP-4,55,HIT-TOP+13,0x10A7); fill(70,TOP-4,55,HIT-TOP+13,0x10A7)
 local pulseBeat,anchor=beat,150
 local nearest=clock+LOOK+1
 for i=1,#notes do
  local n=notes[i]
  if n.live and n.at<nearest then nearest=n.at; anchor=n.at; pulseBeat=n.beat end
 end
 local pulse=(clock-anchor)%pulseBeat
 for j=0,3 do
  local y=TOP+(j*41+(pulse*41)//pulseBeat)%(HIT-TOP)
  fill(11,y,53,1,0x294B); fill(71,y,53,1,0x294B)
 end
 for i=1,#notes do
  local n=notes[i]
  if n.live then
   if n.mask&1~=0 then drawLane(n,1,i==holding) end
   if n.mask&2~=0 then drawLane(n,2,i==holding) end
   if n.mask==3 then local y=i==holding and HIT or pos(n.at)
    if y>=TOP and y<=HIT+7 then fill(59,y-1,17,3,BOTH) end
   end
  end
 end
 for m=1,2 do
  local x=laneX(m); local lit=flash>0 and flashMask&m~=0
  local active=holding~=0 and notes[holding].mask&m~=0
  local c=lit and (judgment=="MISS" and RED or GREEN) or active and GREEN or noteColor(m)
  rect(x-3,HIT-6,50,13,c)
  if held&m~=0 then fill(x,HIT+9,44,4,c) end
 end
 txt(37,211,"LEFT",LEFT,BG); txt(98,211,"RIGHT",RIGHT,BG)
 local label=holding~=0 and "HOLD" or flash>0 and judgment or (clock<150 and "GET READY" or "KEEP THE BEAT")
 txt(67,225,label,flash>0 and judgment=="MISS" and RED or BOTH,BG)
 if state~=PLAY then
  fill(6,66,123,101,HUD); rect(6,66,123,101,BOTH)
  txt(67,77,state==READY and "BEAT RUSH" or "GAME OVER",BOTH,HUD)
  if state==READY then
   txt(67,96,"TAP / HOLD",INK,HUD); txt(67,110,"MATCH BOTH LANES",INK,HUD)
  else
   txt(67,96,"SCORE "..score,INK,HUD); txt(67,110,"ACC "..(total>0 and ((perfect*100+good*60)//total) or 0).."%",INK,HUD)
  end
  txt(67,130,"PRESS TO START",GREEN,HUD); txt(67,145,"RESET: MENU",DIM,HUD)
 end
end
return {api_version=1,
 init=function(world,variant,_seed,saved,_session) assert(world=="classic" and variant==0); best,dirty=saved,false; reset() end,
 input=input,tick=tick,render=render,
 snapshot=function() return state,score,best end,
 take_record=function() if not dirty then return nil end; dirty=false; return best end,
 export_session=function() return "" end}
