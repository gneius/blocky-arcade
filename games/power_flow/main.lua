-- Power & Flow: bounded, solution-first procedural utility puzzles.
local A=arcade
local min,max,floor=math.min,math.max,math.floor
local BG,PANEL,EMPTY,INK,DIM,MINT,YELLOW,BLUE=0x08A4,0x1967,0x1105,0xE75D,0x8D36,0x9FBA,0xFE69,0x4E7F
local dx,dy={0,1,0,-1},{-1,0,1,0}
local tiles,editable={},{}
for i=1,25 do tiles[i]={e=0,w=0,k=0,source=0,sink=0,pump=false,seenE=false,seenW=false} end
local queue={}
local n,mode,level,seed,rng,score,best,dirty,state,sel,count,moves,par,connected,total,leaks,powered,won,clock,held,holdTicks,blocked,stars
local function rand(k) rng=(rng*48271)%2147483647; return rng%k end
local function rot(m,k) return ((m<<k)|(m>>(4-k)))&15 end
local function idx(x,y) return y*n+x+1 end
local function neighbor(i,d)
 local x,y=(i-1)%n+dx[d],(i-1)//n+dy[d]
 if x<0 or y<0 or x>=n or y>=n then return nil end
 return idx(x,y)
end
local function edge(i,j,kind)
 for d=1,4 do if neighbor(i,d)==j then
  tiles[i][kind]=tiles[i][kind]|(1<<(d-1)); tiles[j][kind]=tiles[j][kind]|(1<<((d+1)%4)); return
 end end
 error('nonadjacent edge')
end
local function flood(kind,tag,allow)
 local flag=kind=='e' and 'seenE' or 'seenW'
 local head,tail,bad=1,0,0
 for i=1,n*n do local t=tiles[i]; t[flag]=false; if t.source==tag then tail=tail+1; queue[tail]=i; t[flag]=true end end
 while head<=tail do
  local i=queue[head]; head=head+1; local t=tiles[i]; local m=rot(t[kind],t.k)
  for d=1,4 do if m&(1<<(d-1))~=0 then
   local j=neighbor(i,d); local b=j and tiles[j]
   if not b or rot(b[kind],b.k)&(1<<((d+1)%4))==0 then bad=bad+1
   elseif not b[flag] and (kind~='w' or not b.pump or allow) then b[flag]=true; tail=tail+1; queue[tail]=j end
  end end
 end
 return bad
end
local function evaluate()
 leaks=flood('e',1,true); powered=false
 for i=1,n*n do local t=tiles[i]; if t.pump then powered=t.seenE end end
 leaks=leaks+flood('w',2,powered); connected,total=0,0
 for i=1,n*n do local t=tiles[i]; if t.sink~=0 or t.pump then
  total=total+1
  if (t.pump and powered) or (t.sink==1 and t.seenE) or (t.sink==2 and t.seenW) then connected=connected+1 end
 end end
 return connected==total and leaks==0
end
-- Each template is transformed, then extended into free adjacent cells.
-- No disconnected or overlapping networks except the fixed pump.
local function generate()
 n=level<=4 and 3 or level<=10 and 4 or 5
 mode=(level>=11 and level%3==0) and 3 or (level%2==1 and 1 or 2)
 for i=1,25 do local t=tiles[i]; t.e,t.w,t.k,t.source,t.sink,t.pump=0,0,0,0,0,false; t.seenE,t.seenW=false,false end
 local mirror,turn=rand(2),rand(4)
 local function pos(x,y)
  if mirror==1 then x=n-1-x end
  for j=1,turn do x,y=n-1-y,x end
  return idx(x,y)
 end
 local function path(kind,coords)
  for j=3,#coords,2 do edge(pos(coords[j-2],coords[j-1]),pos(coords[j],coords[j+1]),kind) end
 end
 local function mark(x,y,field,value) tiles[pos(x,y)][field]=value end
 if mode==3 then
  path('e',{0,0,1,0,1,1,2,1,2,2}); path('e',{1,1,0,1,0,2})
  path('w',{4,0,4,1,3,1,3,2,2,2,2,3,2,4,1,4,0,4}); path('w',{2,3,3,3,4,3,4,4})
  mark(0,0,'source',1); mark(4,0,'source',2); mark(0,2,'sink',1); mark(0,4,'sink',2); mark(4,4,'sink',2); mark(2,2,'pump',true)
 else
  local kind=mode==1 and 'e' or 'w'
  -- Randomized self-avoiding route across the board; a monotone backbone guarantees a destination.
  local x,y=0,0; local i=pos(x,y); tiles[i].source=mode
  while x<n-1 or y<n-1 do
   local j
   if y==n-1 or (x<n-1 and rand(2)==0) then x=x+1 else y=y+1 end
   j=pos(x,y); edge(i,j,kind); i=j
  end
  tiles[i].sink=mode
 end
 -- Add extra branches to internal tiles, never to source, sink, or pump.
 local branches=mode==3 and min(3,(level-9)//6) or (level<=4 and 0 or min(n-2,1+(level-5)//8))
 for b=1,branches do
  local start=rand(n*n)+1; local first=rand(4)+1; local added=false
  for z=0,n*n-1 do
   local i=(start+z-1)%(n*n)+1; local t=tiles[i]; local kind=t.e~=0 and 'e' or 'w'
   if t[kind]~=0 and t.source==0 and t.sink==0 and not t.pump then
    for q=0,3 do local j=neighbor(i,(first+q-1)%4+1); local u=j and tiles[j]
     if u and u.e==0 and u.w==0 then edge(i,j,kind); u.sink=kind=='e' and 1 or 2; added=true; break end
    end
   end
   if added then break end
  end
 end
 assert(evaluate(),'generator produced invalid solution')
 count,par,moves,sel,won=0,0,0,1,false
 for i=1,n*n do local t=tiles[i]; local mask=t.e|t.w
  if mask~=0 and mask~=15 and t.source==0 and t.sink==0 and not t.pump then
   count=count+1; editable[count]=i
   t.k=rand(4)
   if level<=2 and count>2 then t.k=0 end
   local cost=0; while rot(mask,(t.k+cost)%4)~=mask do cost=cost+1 end
   par=par+cost
  end
 end
 if evaluate() then
  local t=tiles[editable[1]]; t.k=(t.k+1)%4; par=1
  local mask=t.e|t.w; while rot(mask,(t.k+par)%4)~=mask do par=par+1 end
  assert(not evaluate(),'scramble failed')
 end
end
local function start()
 state=1; level=1; score=0; stars=0; rng=seed; generate(); held,holdTicks,blocked=0,0,false
end
local function nav(d) if not won then sel=(sel-1+d)%count+1 end end
local function rotate()
 if won then level=min(9999,level+1); generate(); return end
 local t=tiles[editable[sel]]; t.k=(t.k+1)%4; moves=min(999999,moves+1)
 if evaluate() then
  won=true; local s=moves<=par and 3 or moves<=par+count and 2 or 1; stars=s
  score=min(9999999,score+100+s*25+min(100,level*5)); if score>best then best=score; dirty=true end
 end
end
local function input(event,mask)
 if event==1 and state==0 then start(); return end
 if event~=6 then return end
 if state==0 then if mask~=0 then start(); blocked=true; held=mask end; return end
 local old=held; held=mask
 if blocked then if mask==0 then blocked=false; holdTicks=0 end; return end
 if mask==3 or (old~=0 and mask~=0 and old~=mask) then blocked=true; holdTicks=0; return end
 if old==0 and mask==1 then holdTicks=0
 elseif old==1 and mask==0 then if holdTicks<24 then nav(1) end; holdTicks=0
 elseif old==0 and mask==2 then rotate() end
end
local function tick(_dt)
 clock=(clock+1)%3600
 if state==1 and held==1 and not blocked then
  holdTicks=holdTicks+1
  if holdTicks==24 or (holdTicks>24 and (holdTicks-24)%11==0) then nav(-1) end
 end
end
local fill,rect,line,text=A.fill_rect,A.draw_rect,A.line,A.text
local function txt(x,y,s,c,align,bg,font) text(x,y,font or 1,align or 0,c or INK,bg or BG,s) end
local function render()
 A.clear(BG); txt(67,6,'POWER & FLOW',INK,1,BG,2); txt(6,25,'D:'..level,DIM); txt(129,25,'B:'..best,DIM,2)
 for i=1,10 do fill(6+(i-1)*12,36,10,3,i<=((level-1)%10+(won and 1 or 0)) and MINT or PANEL) end; txt(6,42,mode==1 and 'POWER' or mode==2 and 'WATER' or 'POWER + WATER',mode==2 and BLUE or YELLOW); txt(129,42,connected..'/'..total,MINT,2)
 local step=120//n; local left=(135-step*n)//2; local top=53
 for i=1,n*n do local t=tiles[i]; local x=left+(i-1)%n*step; local y=top+(i-1)//n*step; local cx,cy=x+step//2,y+step//2
  fill(x+1,y+1,step-2,step-2,(t.e|t.w)~=0 and PANEL or EMPTY)
  if (t.e|t.w)==0 then fill(cx,cy,2,2,PANEL) end
  for k=1,2 do local m=rot(k==1 and t.e or t.w,t.k); local on=k==1 and t.seenE or k==2 and t.seenW; local c=k==1 and (on and YELLOW or 0x8B85) or (on and BLUE or 0x4350); local thick=k==1 and 3 or 5
   for d=1,4 do if m&(1<<(d-1))~=0 then
    local ex,ey=cx+dx[d]*(step//2-1),cy+dy[d]*(step//2-1)
    if d%2==0 then fill(min(cx,ex),cy-thick//2,math.abs(ex-cx)+1,thick,c) else fill(cx-thick//2,min(cy,ey),thick,math.abs(ey-cy)+1,c) end
    if on then local f=((clock+i*7)%30); local px=cx+(ex-cx)*f//30; local py=cy+(ey-cy)*f//30; fill(px,py,2,2,INK) end
   end end
  end
  if t.source~=0 or t.sink~=0 or t.pump then
   local k=t.source~=0 and t.source or t.sink; local lit=t.pump and powered or k==1 and t.seenE or k==2 and t.seenW
   local c=lit and (t.pump and MINT or k==1 and YELLOW or BLUE) or DIM
   fill(cx-7,cy-7,15,15,BG); rect(cx-7,cy-7,15,15,c)
   if t.pump then txt(cx,cy-4,'P',c,1)
   elseif t.source~=0 then txt(cx,cy-4,k==1 and 'E' or 'W',c,1)
   else line(cx-5,cy-1,cx,cy-5,c); line(cx,cy-5,cx+5,cy-1,c); fill(cx-4,cy-1,9,6,c); fill(cx-1,cy+2,3,3,BG) end
  end
  if not won and editable[sel]==i then rect(x+1,y+1,step-2,step-2,MINT); rect(x+2,y+2,step-4,step-4,MINT) end
 end
 fill(6,179,123,1,PANEL)
 txt(67,186,won and 'DISTRICT RESTORED' or mode==3 and (powered and 'PUMP ONLINE' or 'POWER THE PUMP') or 'CONNECT ALL HOMES',won and MINT or INK,1)
 txt(6,199,'MOVES '..(moves>9999 and '9999+' or moves),DIM); txt(129,199,won and ('STARS '..stars..'/3') or (leaks..' OPEN'),DIM,2)
 fill(6,213,123,22,PANEL); txt(67,216,won and 'BOTTOM: NEXT' or 'TOP: PICK BTM: TURN',MINT,1,PANEL); txt(67,226,won and ('SCORE '..score) or 'HOLD TOP: BACK',INK,1,PANEL)
 if state==0 then fill(4,65,127,105,BG); rect(4,65,127,105,MINT); txt(67,76,'POWER & FLOW',MINT,1); txt(67,94,'ROTATE THE TILES',INK,1); txt(67,108,'TOP PICK / HOLD BACK',INK,1); txt(67,122,'BOTTOM TURN',INK,1); txt(67,145,'PRESS TO START',MINT,1) end
end
return {api_version=1,init=function(world,variant,savedSeed,saved,_session)
 assert(world=='classic' and variant==0); seed=(savedSeed%2147483646)+1; best,dirty,clock=saved,false,0; start(); state=0
 end,input=input,tick=tick,render=render,snapshot=function() return state,score,best end,take_record=function() if not dirty then return nil end; dirty=false; return best end,export_session=function() return '' end}
