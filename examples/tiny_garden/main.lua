-- Tiny Garden: slide hedges to irrigate every flower.
local G={api_version=1}
local A=arcade
local min,max=math.min,math.max
local BG,INK,MINT,GOLD,SOIL,DRY,WET,ROCK,HEDGE=0x10E5,0xF7BE,0xA7B3,0xFE67,0x9B86,0x7250,0x04BA,0x8410,0x3488
-- Each entry is a verified shortest-move layout. H/h are hedges on channel/soil.
local bank={
 {{'FHc.Sch.#',1},{'.F.Hc#SH.',1},{'cH..HF#S.',1},{'Fc.HchS#.',1},{'.c#FHS..H',1},{'c.Fh.H#cS',1},{'#.hF.SccH',2},{'.S.HH.F#c',2},{'h.#HcSF.c',2},{'.#cSHh.cF',2}},
 {{'.ccHFchSc##FH..c',3},{'Hc.c#.Fc.SH#.HcF',3},{'c#HcF.#.H..ScFcH',3},{'#Sc..H..FH#cFHcc',3},{'.hc#cSc.hc#FFHcc',3},{'Fc.c#HccFH.Sc#h.',3},{'HccSF.c##FHc.h.c',3},{'#HHF.S..cccc#Fhc',4},{'HF.cc#..cHSFcch#',4},{'FFHHc#hS.cc#.cc.',6}},
 {{'SccHFc.c.Hc.#ccF.chH#ccFc',5},{'..cFHcS.hcccccH#cc.FccH#F',5},{'cFcchcchSH#cc.Fcccc..#cFH',5},{'c.cFcF..#HHcS.c#FccHcH.cc',5},{'FcHHF.cc#ccc#cHFS.cHc..c.',5},{'cHF.cc..cFHF..c#HHScccc#c',6},{'c.H.#c.FFcHS.#HccccHccc.F',6},{'F.FcccHFH.c.H.Sc#c#H.cccc',6},{'.cc.cF#.c#HHcccH.FHcS.Fcc',6},{'Fcc.#.cccFchccFcc.#c.SHHH',8}}
}
local dx,dy={0,1,0,-1},{-1,0,1,0}
local terrain,hedge,initial,wet,queue,from,to,dirs={},{},{},{},{},{},{},{}
local n,source,total,watered,count,pick,par,level,moves,stars,won,state,score,best,record,rng,mask,gesture,ticks,clock
local function rand(k) rng=rng*48271%2147483647;return rng%k end
local function neighbor(i,d)
 local x,y=(i-1)%n+dx[d],(i-1)//n+dy[d]
 if x>=0 and x<n and y>=0 and y<n then return y*n+x+1 end
end
local function evaluate()
 for i=1,n*n do wet[i]=false end
 local head,tail=1,1;queue[1]=source;wet[source]=true;watered=0
 while head<=tail do
  local i=queue[head];head=head+1
  if terrain[i]=='F' then watered=watered+1 end
  for d=1,4 do
   local j=neighbor(i,d)
   if j and not wet[j] and not hedge[j] and terrain[j]~='#' and terrain[j]~='.' then
    tail=tail+1;queue[tail]=j;wet[j]=true
   end
  end
 end
end
local function actions(preferred)
 count,pick=0,1
 for i=1,n*n do if hedge[i] then
  for d=1,4 do
   local j=neighbor(i,d)
   if j and not hedge[j] and (terrain[j]=='c' or terrain[j]=='.') then
    count=count+1;from[count],to[count],dirs[count]=i,j,d
    if i==preferred and from[pick]~=preferred then pick=count end
   end
  end
 end end
end
local function restart()
 for i=1,n*n do hedge[i]=initial[i] end
 moves,stars,won=0,0,false;evaluate();actions(nil)
end
local function generate()
 local tier=level<=5 and 1 or level<=12 and 2 or 3
 n=tier+2
 local pool=bank[tier]
 local progress=tier==1 and level or tier==2 and level-5 or level-12
 local ceiling=min(10,progress+4);local low=max(1,ceiling-5)
 local entry=pool[low+rand(ceiling-low+1)];par=entry[2]
 local turn,mirror=rand(4),rand(2)
 total=0
 for i=1,n*n do
  local x,y=(i-1)%n,(i-1)//n
  if mirror==1 then x=n-1-x end
  for j=1,turn do x,y=n-1-y,x end
  local p=y*n+x+1;local c=string.sub(entry[1],i,i)
  initial[p]=c=='H' or c=='h'
  terrain[p]=c=='H' and 'c' or c=='h' and '.' or c
  if c=='S' then source=p elseif c=='F' then total=total+1 end
 end
 restart()
end
local function select_move(delta)
 if not won and count>0 then pick=(pick-1+delta)%count+1 end
end
local function slide()
 if won then level=min(9999,level+1);generate();return end
 if count==0 then return end
 local i,j=from[pick],to[pick]
 hedge[i],hedge[j]=false,true;moves=min(99999,moves+1)
 evaluate();actions(j)
 if watered==total then
  won=true;stars=moves<=par and 3 or moves<=par+3 and 2 or 1
  score=min(9999999,score+100+25*stars)
  if score>best then best=score;record=best end
 end
end
function G.init(world,variant,seed,saved,_session)
 assert(world=='classic' and variant==0)
 rng=seed%2147483646+1;level,score,best,record,state=1,0,saved,nil,0
 mask,gesture,ticks,clock=0,0,0,0;generate()
end
function G.input(event,held)
 if event==1 and state==0 then state=1;return end
 if event~=6 or held==mask then return end
 local old=mask;mask=held
 if state==0 then
  if held~=0 then state=1;gesture=-1 end
  return
 end
 if held==0 then
  if gesture==1 and ticks<24 then select_move(1)
  elseif gesture==2 then slide() end
  gesture,ticks=0,0
 elseif held==3 and gesture~=-1 then gesture,ticks=3,0
 elseif old==0 then gesture,ticks=held,0
 else gesture=-1 end
end
function G.tick(_dt)
 clock=(clock+1)%120
 if gesture==1 and mask==1 then
  ticks=ticks+1
  if ticks==24 or (ticks>24 and (ticks-24)%12==0) then select_move(-1) end
 elseif gesture==3 and mask==3 then
  ticks=ticks+1
  if ticks>=60 then if not won then restart() end;gesture=-1 end
 end
end
local function text(x,y,s,c,font,align)
 A.text(x,y,font or 1,align or 1,c or INK,BG,s)
end
local function flower(x,y,on)
 A.fill_rect(x-1,y,3,8,0x4DC8)
 A.fill_rect(x-5,y+4,4,3,0x4DC8)
 A.fill_rect(x+2,y+2,4,3,0x4DC8)
 if on then
  for d=1,4 do A.circle(x+dx[d]*4,y-3+dy[d]*4,3,0xFBAE,true) end
  A.circle(x,y-3,3,GOLD,true)
 else A.circle(x,y-3,4,0x9B09,true) end
end
function G.render()
 A.clear(BG);text(67,7,'TINY GARDEN',MINT,2)
 text(67,27,'LEVEL '..level..'  BLOOM '..watered..'/'..total)
 text(67,42,'BEST '..best,GOLD)
 local s=120//n;local left=(135-s*n)//2;local top=58
 for i=1,n*n do
  local x,y=left+(i-1)%n*s,top+(i-1)//n*s
  local cx,cy=x+s//2,y+s//2;local t=terrain[i]
  A.fill_rect(x+1,y+1,s-2,s-2,t=='.' and SOIL or t=='#' and ROCK or wet[i] and WET or DRY)
  if t=='#' then
   A.fill_rect(cx-7,cy-6,14,12,0xBDF7);A.fill_rect(cx-5,cy-8,10,3,0xD69A)
  elseif hedge[i] then
   A.fill_rect(x+3,y+3,s-6,s-6,HEDGE)
   for k=0,2 do A.circle(cx-5+k*5,cy-4+(k%2)*3,4,0x65AE,true) end
   A.fill_rect(cx-6,cy+5,13,3,0x2265)
  elseif t=='S' then
   A.fill_rect(cx-7,cy-6,13,4,INK);A.fill_rect(cx+2,cy-6,4,9,INK)
   A.fill_rect(cx-3,cy-10,3,5,GOLD);A.circle(cx+4,cy+7,2,0x6FFF,true)
  elseif t=='F' then flower(cx,cy,wet[i])
  elseif wet[i] then A.fill_rect(cx-6,cy-3+(clock//12+i)%6,12,2,0x6FFF)
  elseif t=='.' then A.fill_rect(cx-3,cy-1,6,2,0xC50C)
  else A.fill_rect(cx-4,cy-1,8,2,0xA417) end
  if not won and count>0 and i==from[pick] then A.draw_rect(x+1,y+1,s-2,s-2,GOLD);A.draw_rect(x+2,y+2,s-4,s-4,GOLD) end
  if not won and count>0 and i==to[pick] then
   A.draw_rect(x+2,y+2,s-4,s-4,MINT)
   local d=dirs[pick];local vx,vy=dx[d],dy[d]
   A.line(cx-vx*6,cy-vy*6,cx+vx*5,cy+vy*5,INK)
   A.line(cx+vx*5,cy+vy*5,cx-vy*4,cy+vx*4,INK)
   A.line(cx+vx*5,cy+vy*5,cx+vy*4,cy-vx*4,INK)
  end
 end
 text(67,185,'MOVES '..moves..'  PAR '..par)
 text(67,200,won and ('BLOOM! '..stars..'/3 STARS') or 'WATER EVERY FLOWER',won and GOLD or MINT)
 text(67,216,won and 'BOTTOM: NEXT' or 'TOP: PICK  BTM: SLIDE')
 text(67,228,won and ('SCORE '..score) or 'HOLD BOTH: RESET')
 if state==0 then
  A.fill_rect(4,75,127,91,BG);A.draw_rect(4,75,127,91,MINT)
  text(67,84,'MAKE FLOWERS BLOOM',MINT);text(67,100,'TOP PICKS A SLIDE')
  text(67,112,'BOTTOM MOVES HEDGE');text(67,124,'HOLD TOP: BACK')
  text(67,148,'PRESS TO START',GOLD)
 end
end
function G.snapshot() return state,score,best end
function G.take_record() local r=record;record=nil;return r end
function G.export_session() return '' end
return G
