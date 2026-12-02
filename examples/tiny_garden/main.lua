-- Tiny Garden: slide hedges to irrigate every flower. No external assets.
local A=arcade
local S={}
local N={0,1,0,-1}; local M={-1,0,1,0}
local soil,rock,flower,wet,occupied,queue,h={},{},{},{},{},{},{}
for i=1,25 do soil[i]=false; rock[i]=false; flower[i]=false; wet[i]=false; occupied[i]=0 end
for i=1,6 do h[i]={pos=0,start=0,axis=0} end
local function rand(k) S.rng=(S.rng*48271)%2147483647; return S.rng%k end
local function idx(x,y) return y*S.n+x+1 end
local function neighbor(i,d)
 local x,y=(i-1)%S.n+N[d],(i-1)//S.n+M[d]
 if x<0 or y<0 or x>=S.n or y>=S.n then return 0 end
 return idx(x,y)
end
local function evaluate()
 for i=1,S.n*S.n do wet[i]=false; occupied[i]=0 end
 for j=1,S.count do occupied[h[j].pos]=j end
 local head,tail=1,1; queue[1]=S.source; wet[S.source]=true
 while head<=tail do
  local i=queue[head]; head=head+1
  for d=1,4 do local p=neighbor(i,d)
   if p~=0 and soil[p] and not rock[p] and occupied[p]==0 and not wet[p] then
    tail=tail+1; queue[tail]=p; wet[p]=true
   end
  end
 end
 S.bloom=0
 for i=1,S.n*S.n do if flower[i] and wet[i] then S.bloom=S.bloom+1 end end
 return S.bloom==S.total
end
-- Build a connected irrigation network, then place movable blockers on it.
-- Each blocker has a reserved one-step parking cell; late guards occupy one
-- until moved. Reflections,
-- rotations and randomized lanes vary boards without search or unbounded retries.
local function generate()
 S.n=S.level<=4 and 3 or S.level<=10 and 4 or 5
 S.count,S.total,S.moves,S.sel,S.reverse,S.won=0,0,0,1,false,false
 local n=S.n; local mirror,turn=rand(2),rand(4)
 local function pos(x,y)
  if mirror==1 then x=n-1-x end
  for j=1,turn do x,y=n-1-y,x end
  return idx(x,y)
 end
 for i=1,25 do soil[i]=false; rock[i]=false; flower[i]=false; wet[i]=false; occupied[i]=0 end
 S.source=pos(0,0)
 local function row(y)
  for x=0,n-1 do soil[pos(x,y)]=true end
  local p=pos(n-1,y); flower[p]=true; S.total=S.total+1
 end
 local function trunk(y) for t=0,y do soil[pos(0,t)]=true end end
 local function hedge(x,y,px,py)
  local a,b=pos(x,y),pos(px,py); S.count=S.count+1
  local v=h[S.count]; v.pos=a; v.start=a
  -- axis 1 is horizontal, 2 vertical; sign is selected independently.
  v.axis=(a-1)//n==(b-1)//n and 1 or 2
  v.park=b; occupied[a]=1; occupied[b]=1
 end
 if n==3 then
  row(0); hedge(1,0,1,1)
  if S.level>=3 then trunk(2); row(2) end
 elseif n==4 then
  row(0); row(3); trunk(3)
  local x=S.level>=8 and 2 or 1+rand(2); hedge(x,0,x,1); hedge(3-x,3,3-x,2)
  if S.level>=8 then hedge(0,1,1,1) end
  if S.level>=10 then hedge(x,1,3,1) end
 else
  row(0); row(2); row(4); trunk(4)
  local x=2+rand(2); local y=2+rand(2); local z=5-y
  hedge(x,0,x,1); hedge(y,2,y,3); hedge(z,4,z,3)
  if S.level>=15 then hedge(0,1,1,1) end
  if S.level>=20 then hedge(0,3,1,3) end
  if S.level>=12 then hedge(x,1,5-x,1) end
 end
 -- A late parking guard must move before the hedge above it.
 -- Decorative rocks are restricted to unused grass, so solutions stay valid.
 for i=1,n*n do if not soil[i] and occupied[i]==0 and rand(4)==0 then rock[i]=true end end
 evaluate()
end
local function restart()
 for j=1,S.count do h[j].pos=h[j].start end
 S.moves,S.sel,S.reverse,S.won=0,1,false,false; evaluate()
end
local function direction(v,reverse)
 if v.axis==1 then return reverse and 4 or 2 end
 return reverse and 1 or 3
end
local function slide()
 if S.won then S.level=math.min(S.level+1,1000000); generate(); return end
 local v=h[S.sel]; local p=neighbor(v.pos,direction(v,S.reverse))
 if p==0 or rock[p] or occupied[p]~=0 or p==S.source or flower[p] then return end
 v.pos=p; S.moves=S.moves+1
 if evaluate() then
  S.won=true; S.stars=S.moves<=S.count and 3 or S.moves<=S.count+3 and 2 or 1
  S.score=math.min(4294967295,S.score+100*S.stars)
  if S.score>S.best then S.best=S.score; S.dirty=true end
 end
end
local function input(event,mask)
 if event==1 then S.state=1; return end
 if event~=6 then return end
 if S.state==0 then if mask~=0 then S.state=1; S.block=true end end
 if mask==3 then S.chord=true; S.age=0
 elseif mask==0 then
  if not S.block and not S.chord then
   if S.held==1 and not S.won then
    if S.age>=30 then S.reverse=not S.reverse else S.sel=S.sel%S.count+1; S.reverse=false end
   elseif S.held==2 then slide() end
  end
  S.block=false; S.chord=false; S.age=0
 elseif S.held==0 then S.age=0
 else S.chord=true end
 S.held=mask
end
local function tick(dt)
 S.clock=(S.clock+1)%60
 if S.held~=0 then S.age=math.min(120,S.age+1) end
 if S.held==3 and S.age==60 and not S.won then restart() end
end
local BG,GRASS,DIRT,INK,WATER,LIGHT,LEAF,HEDGE,GOLD=0x12C5,0x34A7,0xA365,0xFFFF,0x047F,0x67FF,0x5647,0x2443,0xFEC0
local function render()
 A.clear(BG)
 A.text(67,8,2,1,GOLD,BG,'TINY GARDEN')
 A.text(6,30,1,0,INK,BG,'L'..S.level..'  MOVES '..S.moves)
 A.text(129,30,1,2,INK,BG,S.bloom..'/'..S.total)
 local n=S.n; local size=120//n; local left=(135-size*n)//2; local top=52
 for i=1,n*n do
  local x=left+((i-1)%n)*size; local y=top+((i-1)//n)*size; local c=size//2; local cx,cy=x+c,y+c
  A.fill_rect(x,y,size-1,size-1,soil[i] and DIRT or GRASS)
  if soil[i] then
   local col=wet[i] and WATER or 0x7243; local w=math.max(5,size//3); local half=w//2
   A.fill_rect(cx-half,cy-half,w,w,col)
   for d=1,4 do local j=neighbor(i,d)
    if j~=0 and soil[j] then
     local ex,ey=cx+N[d]*(c-1),cy+M[d]*(c-1)
     A.fill_rect(math.min(cx,ex)-((d%2==1) and half or 0),math.min(cy,ey)-((d%2==0) and half or 0),math.abs(cx-ex)+((d%2==1) and w or 1),math.abs(cy-ey)+((d%2==0) and w or 1),col)
    end
   end
   if wet[i] then A.pixel(cx+(S.clock%5)-2,cy,LIGHT) end
  end
  if rock[i] then A.circle(cx,cy,c-4,0x8410,true); A.line(cx-3,cy-3,cx+3,cy-3,0xCE59) end
  if i==S.source then A.fill_rect(cx-6,cy-6,12,10,0xBDF7); A.fill_rect(cx-2,cy+3,8,5,LIGHT); A.line(cx-7,cy-8,cx+7,cy-8,WATER) end
  if flower[i] then
   A.line(cx,cy,cx,cy+7,LEAF)
   local petal=wet[i] and 0xFAF3 or 0x9A6A
   A.circle(cx-4,cy,4,petal,true); A.circle(cx+4,cy,4,petal,true); A.circle(cx,cy-4,4,petal,true); A.circle(cx,cy+4,4,petal,true); A.circle(cx,cy,3,wet[i] and GOLD or 0xB4A4,true)
  end
  local j=occupied[i]
  if j~=0 then
   A.fill_rect(x+3,y+3,size-7,size-7,HEDGE); A.fill_rect(x+5,y+5,size-11,size-11,LEAF)
   if j==S.sel and not S.won then
    A.draw_rect(x,y,size-1,size-1,GOLD); A.draw_rect(x+1,y+1,size-3,size-3,GOLD)
    local d=direction(h[j],S.reverse); local ex,ey=cx+N[d]*6,cy+M[d]*6
    A.line(cx-N[d]*5,cy-M[d]*5,ex,ey,INK)
    A.line(ex,ey,ex-N[d]*4+M[d]*4,ey-M[d]*4-N[d]*4,INK)
    A.line(ex,ey,ex-N[d]*4-M[d]*4,ey-M[d]*4+N[d]*4,INK)
   end
  end
 end
 if S.won then
  A.text(67,180,2,1,GOLD,BG,'ALL BLOOM!'); A.text(67,200,1,1,INK,BG,'STARS '..S.stars..'/3  BTM NEXT')
 elseif S.state==0 then A.text(67,180,1,1,INK,BG,'WATER EVERY FLOWER'); A.text(67,194,1,1,INK,BG,'PRESS TO START')
 else
  A.text(67,180,1,1,INK,BG,'TOP SELECT / HOLD REV'); A.text(67,194,1,1,INK,BG,'BTM SLIDE / BOTH RESET')
 end
 A.text(67,222,1,1,INK,BG,'SCORE '..S.score..'  BEST '..S.best)
end
return {api_version=1,
 init=function(_,variant,seed,best,session)
  S.rng=seed%2147483646+1; S.level=1; S.score=0; S.best=best; S.dirty=false; S.state=0
  S.clock,S.held,S.age,S.block,S.chord=0,0,0,false,false
  generate()
 end,
 input=input,tick=tick,render=render,
 snapshot=function() return S.state,S.score,S.best end,
 take_record=function() if S.dirty then S.dirty=false; return S.best end end,
 export_session=function() return '' end}
