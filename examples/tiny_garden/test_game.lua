-- Host Lua 5.4 regression; debug access is confined to this test.
local checks,calls,work=0,0,0
local function check(ok,msg) checks=checks+1;assert(ok,msg) end
local function point(x,y) check(math.type(x)=='integer' and math.type(y)=='integer' and x>=0 and x<135 and y>=0 and y<240) end
local function color(c) check(math.type(c)=='integer' and c>=0 and c<=65535) end
local function draw(cost) calls=calls+1;work=work+cost end
local function rect(x,y,w,h,c) point(x,y);point(x+w-1,y+h-1);check(w>0 and h>0);color(c);draw(w*h) end
local graphics={clear=function(c) color(c);draw(32400) end,fill_rect=rect,draw_rect=rect,
 line=function(x,y,u,v,c) point(x,y);point(u,v);color(c);draw(2049) end,
 circle=function(x,y,r,c,f) point(x-r,y-r);point(x+r,y+r);color(c);check(type(f)=='boolean');draw((2*r+1)^2) end,
 text=function(x,y,f,a,c,b,s) point(x,y);color(c);color(b);check(f==1 or f==2);check(a==1);check(type(s)=='string' and #s*(f==1 and 6 or 8)<=134);draw(#s*512) end}
local env={arcade=graphics,math={min=math.min,max=math.max},string={sub=string.sub},assert=assert}
local g=assert(loadfile('main.lua','t',env))()
local function up(f,key)
 for i=1,100 do local k,v=debug.getupvalue(f,i);if k==key then return v end;if not k then break end end
 error('missing '..key)
end
local gen=up(g.init,'generate');local slide=up(g.input,'slide');local restart=up(gen,'restart');local actions=up(restart,'actions')
local eval=up(restart,'evaluate');local terrain=up(gen,'terrain');local hedge=up(restart,'hedge')
local function press(m) g.input(6,m);g.input(6,0) end
local function tick(n) for i=1,n do g.tick(1/60) end end
local function render()
 local a,b,c=g.snapshot();calls,work=0,0;g.render();check(calls>0 and calls<4096 and work<1000000)
 local x,y,z=g.snapshot();check(a==x and b==y and c==z and g.export_session()=='')
end
-- Independent shortest path search, using bitsets instead of game flood or move code.
local function solve(n)
 local N=n*n;local adj={};local start,src,goals,channels,movable=0,0,0,0,0
 for i=1,N do
  local bit=1<<(i-1);local t=terrain[i];if hedge[i] then start=start|bit end
  if t=='S' then src=bit end;if t=='F' then goals=goals|bit end
  if t~='#' and t~='.' then channels=channels|bit end
  if t=='c' or t=='.' then movable=movable|bit end
  adj[i]={};for j=1,N do if math.abs((i-1)%n-(j-1)%n)+math.abs((i-1)//n-(j-1)//n)==1 then adj[i][#adj[i]+1]=j end end
 end
 local function winning(h)
  local seen=src
  for _=1,N do
   local next=seen
   for i=1,N do if seen&(1<<(i-1))~=0 then for _,j in ipairs(adj[i]) do local b=1<<(j-1);if channels&b~=0 and h&b==0 then next=next|b end end end end
   if next==seen then break end;seen=next
  end
  return seen&goals==goals
 end
 check(not winning(start));local q={start};local prev={[start]=false};local step={};local head=1
 while head<=#q do
  local h=q[head];head=head+1
  if winning(h) then
   local path={};while prev[h] do path[#path+1]=step[h];h=prev[h] end;return path
  end
  for i=1,N do local a=1<<(i-1);if h&a~=0 then for _,j in ipairs(adj[i]) do local b=1<<(j-1)
   if movable&b~=0 and h&b==0 then local v=(h~a)|b
    if prev[v]==nil then prev[v]=h;step[v]={i,j};q[#q+1]=v end
   end
  end end end
 end
 error('unsolvable')
end
local function play(path)
 for k=#path,1,-1 do
  local p=path[k];local count=up(actions,'count');local from,to=up(actions,'from'),up(actions,'to')
  local found=false
  for _=1,count do local i=up(actions,'pick');if from[i]==p[1] and to[i]==p[2] then found=true;break end;press(1) end
  check(found,'missing legal slide');press(2);render()
 end
 check(up(slide,'won'));check(up(eval,'watered')==up(gen,'total'))
end
local cache={};local boards=0
for seed=1,30 do
 g.init('classic',0,seed,0,'');check(g.snapshot()==0);render();g.input(1,0)
 for level=1,40 do
  check(up(gen,'level')==level);local n=up(gen,'n');check(n==(level<=5 and 3 or level<=12 and 4 or 5));render()
  local key='';for i=1,n*n do key=key..terrain[i]..(hedge[i] and '1' or '0') end
  local path=cache[key];if not path then path=solve(n);cache[key]=path end
  check(#path==up(gen,'par'),'incorrect par')
  local p=up(actions,'pick');local count=up(actions,'count');press(1);check(up(actions,'pick')==p%count+1)
  g.input(6,1);tick(24);g.input(6,0);check(up(actions,'pick')==p)
  g.input(6,2);g.input(6,3);g.input(6,1);g.input(6,0);check(up(slide,'moves')==0)
  press(2);if not up(slide,'won') then g.input(6,3);tick(60);g.input(6,0);check(up(slide,'moves')==0);play(path) end
  -- A one-move puzzle may already have been solved by the first slide.
  check(up(slide,'won'));local _,score,best=g.snapshot();check(score==best and score>0);check(g.take_record()==best and g.take_record()==nil)
  render();press(2);boards=boards+1
 end
end
-- Explicitly verify wake suppression, saved score, restart and long idle.
g.init('classic',0,4294967295,4294967295,'ignored');g.input(6,2);g.input(6,0);check(g.snapshot()==1 and up(slide,'moves')==0)
for i=1,120000 do g.tick(1/60);if i%600==0 then render() end end
local _,s,b=g.snapshot();check(s==0 and b==4294967295 and g.take_record()==nil)
local distinct=0;for _ in pairs(cache) do distinct=distinct+1 end
print('PASS '..boards..' levels, '..distinct..' distinct transformed layouts, '..checks..' checks, 120000 idle ticks')
