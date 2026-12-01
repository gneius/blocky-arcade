-- Host Lua 5.4. Debug is used only by the harness to read the generated solution.
local calls,checks=0,0
local function check(v) checks=checks+1; assert(v) end
local function pt(x,y) check(x==math.floor(x) and y==math.floor(y) and x>=0 and x<135 and y>=0 and y<240) end
local function box(x,y,w,h,c) calls=calls+1; pt(x,y); check(w>0 and h>0 and x+w<=135 and y+h<=240 and c>=0 and c<=65535) end
local a={clear=function(c) calls=calls+1; check(c>=0 and c<=65535) end,fill_rect=box,draw_rect=box,line=function(x,y,X,Y,c) calls=calls+1;pt(x,y);pt(X,Y) end,text=function(x,y,f,al,c,b,s) calls=calls+1;pt(x,y);check(#s<=64 and (f==1 or f==2 or f==4) and al>=0 and al<=2) end}
local env={arcade=a,math={min=math.min,max=math.max,floor=math.floor,abs=math.abs},assert=assert,error=error}
local g=assert(loadfile('main.lua','t',env))()
local function up(f,key)
 for i=1,100 do local name,v=debug.getupvalue(f,i); if name==key then return v end; if not name then break end end
 error('missing '..key)
end
local rotate=up(g.input,'rotate'); local gen=up(rotate,'generate'); local tiles=up(gen,'tiles'); local edits=up(gen,'editable'); local function value(k) return up(gen,k) end
local function press(m) g.input(6,m);g.input(6,0) end
local function draw() calls=0; local s,p,b=g.snapshot(); g.render(); check(calls<500); local S,P,B=g.snapshot();check(s==S and p==P and b==B) end
local boards=0
for seed=1,50 do
 g.init('classic',0,seed,0,''); draw(); check(g.snapshot()==0); g.input(1,0)
 for level=1,40 do
  boards=boards+1; check(value('level')==level); check(not value('won')); draw()
  local count=value('count'); check(count>=1 and count<=25)
  local initial=value('sel'); press(1);check(value('sel')==initial%count+1)
  g.input(6,1);for t=1,24 do g.tick(1/60) end;g.input(6,0);check(value('sel')==initial)
  local moves=value('moves');g.input(6,1);g.input(6,3);g.input(6,0);check(value('moves')==moves and value('sel')==initial)
  -- Follow the retained solution, rotating only through actual button events.
  for i=1,count do
   if value('won') then break end
   while value('sel')~=i do press(1) end
   local t=tiles[edits[i]]
   local m=t.e|t.w
   while not value('won') and (((m<<t.k)|(m>>(4-t.k)))&15)~=m do press(2) end
  end
  check(value('won')); local _,score,best=g.snapshot(); check(score==best);check(g.take_record()==best);check(g.take_record()==nil);draw();press(2)
 end
end
-- Long hold, repeated reverse and release, idle render, saved best.
g.init('classic',0,4294967295,9999999,'junk'); g.input(1,0); local start=value('sel'); local count=value('count'); g.input(6,1);for i=1,120000 do g.tick(1/60); if i%600==0 then draw() end end; g.input(6,0);check(value('sel')==(start-1-(1+(120000-24)//11))%count+1);local _,_,best=g.snapshot();check(best==9999999 and g.take_record()==nil and g.export_session()=='')
print('PASS '..boards..' solved generated boards, '..checks..' checks, 120000 stress ticks')
