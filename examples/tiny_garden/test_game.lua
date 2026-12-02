-- Host Lua 5.4 regression; debug is used only by this test, never the game.
local checks,draws=0,0
local function check(ok) checks=checks+1; assert(ok) end
local function point(x,y) check(x>=0 and x<135 and y>=0 and y<240 and x%1==0 and y%1==0) end
arcade={clear=function() end,text=function(x,y,...) point(x,y) end,
 fill_rect=function(x,y,w,h,...) point(x,y); point(x+w-1,y+h-1); check(w>0 and h>0); draws=draws+1 end,
 draw_rect=function(x,y,w,h,...) point(x,y); point(x+w-1,y+h-1) end,
 line=function(x,y,u,v,...) point(x,y); point(u,v) end,
 circle=function(x,y,r,...) point(x-r,y-r); point(x+r,y+r) end,pixel=point}
local g=dofile(arg and arg[1] or 'main.lua')
local function up(fn,name) for i=1,100 do local k,v=debug.getupvalue(fn,i); if k==name then return v end; if not k then break end end; error(name) end
local S=up(g.input,'S'); local slide=up(g.input,'slide'); local h=up(slide,'h')
local function press(mask,t) g.input(6,mask); for i=1,t or 1 do g.tick(1/60) end; g.input(6,0) end
local function select(j) while S.sel~=j do press(1) end end
local function move(j)
 select(j); local v=h[j]; local positive=v.park>v.pos
 if S.reverse==positive then press(1,30) end
 local before=S.moves; press(2); check(v.pos==v.park and S.moves==before+1)
end
for seed=1,64 do
 g.init('tiny_garden',0,seed,77,''); check(S.state==0 and S.best==77); g.render(); g.input(1,0)
 for level=1,32 do
  check(S.level==level and S.bloom<S.total and S.n<=5); g.render()
  local before=S.moves; g.input(6,1); g.input(6,3); g.input(6,2); g.input(6,0); check(S.moves==before and S.sel==1)
  -- Reverse generation order moves parking guards out first.
  for j=S.count,1,-1 do move(j) end
  check(S.won and S.bloom==S.total and S.stars==3); check(g.take_record()==S.best and g.take_record()==nil)
  local a,b,c=g.snapshot(); g.render(); g.render(); local d,e,f=g.snapshot(); check(a==d and b==e and c==f and g.export_session()=='')
  press(2)
 end
end
-- Holding both resets, and release of a chord cannot slide.
g.init('tiny_garden',0,9,5000,''); g.input(1,0); select(1); press(1,30); local rev=S.reverse; check(rev); press(3,60); check(S.moves==0 and not S.reverse and S.best==5000 and g.take_record()==nil)
for i=1,120000 do g.tick(1/60); if i%120==0 then g.render() end end
print('2048 generated puzzles; '..checks..' checks; '..draws..' filled rectangles; 120000 stress ticks')
