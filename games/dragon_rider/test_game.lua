-- Host-only regression; run from this directory with Lua 5.4.
local checks,draws=0,0
local function check(v,msg) assert(v,msg); checks=checks+1 end
local function int(v) assert(math.type(v)=='integer','not integer') end
local function rgb(c) int(c); assert(c>=0 and c<=65535) end
local function xy(x,y) int(x);int(y);assert(x>=0 and x<135 and y>=0 and y<240,'off screen') end
local function shape(x,y,w,h,c) xy(x,y);int(w);int(h);assert(w>=0 and h>=0 and x+w<=135 and y+h<=240,'rect off screen');rgb(c);draws=draws+1 end
local gfx={clear=function(c)rgb(c);draws=draws+1 end,fill_rect=shape,draw_rect=shape,line=function(x,y,a,b,c)xy(x,y);xy(a,b);rgb(c);draws=draws+1 end,circle=function(x,y,r,c,f)xy(x,y);int(r);rgb(c);assert(type(f)=='boolean');assert(x-r>=0 and x+r<135 and y-r>=0 and y+r<240);draws=draws+1 end,pixel=function(x,y,c)xy(x,y);rgb(c);draws=draws+1 end,text=function(x,y,f,a,fg,bg,t)xy(x,y);assert(f==1 or f==2 or f==4);assert(a>=0 and a<=2);rgb(fg);rgb(bg);assert(type(t)=='string' and #t<=64 and not t:find('\0'));local w=#t*(f==1 and 6 or 8);local l=a==0 and x or (a==1 and x-w/2 or x-w);assert(l>=0 and l+w<=135,'text clipped: '..t);draws=draws+1 end,battery=function()return false,0 end,f32=function(v)return v end}
local env={arcade=gfx,assert=assert,error=error,ipairs=ipairs,next=next,pairs=pairs,select=select,tonumber=tonumber,type=type,tostring=tostring,math={},string={}}
for _,k in ipairs({'abs','ceil','floor','fmod','max','min','modf','sin','cos','sqrt','atan','pi'}) do env.math[k]=math[k] end
for _,k in ipairs({'byte','char','len','sub'}) do env.string[k]=string[k] end
local game=assert(loadfile('main.lua','t',env))()
local function up(fn,name) for i=1,100 do local n,v=debug.getupvalue(fn,i);if n==name then return v end;if not n then break end end;error('missing '..name) end
local S=up(game.input,'S');local execute=up(game.input,'execute');local board=up(execute,'board');local actions=up(game.input,'actions');local hit=up(execute,'hit');local foes=up(hit,'foes');local rebuild=up(execute,'rebuild');local floorSetup=up(game.input,'floorSetup')
local function event(e)game.input(e,e==2 and 1 or e==3 and 2 or 0) end
local function render()local a,b,c=game.snapshot();local ss=game.export_session();draws=0;game.render();assert(draws<4096);local d,e,f=game.snapshot();check(a==d and b==e and c==f and ss==game.export_session(),'render mutated state') end
local function choose(k,p,e)
  for i=1,S.count do local a=actions[i];if a.kind==k and (not p or a.p==p) and (not e or a.enemy==e) then
    for _=1,(i-S.sel)%S.count do event(2) end
    event(3);return true
  end end
  return false
end
local function init(seed,best)game.init('hidden_world',0,seed,best or 0,'');render();check(S.state==0);event(1);check(S.state==1) end
local function dist(a,b)return math.abs((a-1)%5-(b-1)%5)+math.abs((a-1)//5-(b-1)//5)end
local function path(goal)
  local q={S.p};local seen={[S.p]=true};local first={};local head=1
  while q[head] do local p=q[head];head=head+1
    for n=1,30 do if not seen[n] and dist(n,p)==1 and board[n]~=1 and (board[n]~=3 and board[n]~=4 or n==goal) then
      seen[n]=true;first[n]=first[p] or n;if n==goal then return first[n] end;q[#q+1]=n
    end end
  end
end
local function step()
  if S.pick then event(3);return end
  if S.hp<=3 and S.fish>0 and choose(6) then return end
  for i=1,3 do local e=foes[i];if e.hp>0 and (dist(S.p,e.p)<=2 or e.kind==3 and S.rescued) and choose(3,nil,i) then return end end
  for i=1,3 do local e=foes[i];if e.hp>0 and dist(S.p,e.p)==1 then if S.dragon==2 and S.cool==0 and e.hp>S.weapon and choose(3) then return end;if choose(2,e.p) then return end end end
  local goal=3
  if not S.rescued then if S.key then goal=13 else for n=1,30 do if board[n]==2 then goal=n end end end
  elseif foes[3].hp>0 then goal=foes[3].p end
  local p=path(goal);if p then if choose(4,p) or choose(5,p) or choose(1,p) or choose(2,p) then return end end
  assert(choose(7))
end
init(42,500);check(S.best==500);check(game.take_record()==nil)
local turn=S.turn;event(2);game.input(4,3);game.input(5,3);check(S.turn==turn,'selection/chord advanced turn');render()
S.hp=2;S.fish=1;rebuild();check(choose(6));check(S.hp>=4 and S.fish==0,'heal')
init(9);S.p=12;foes[1].p=13;foes[1].hp=2;foes[1].maxhp=2;rebuild();check(choose(3,nil,1));check(foes[1].hp==0 and S.cool==2,'plasma');check(game.take_record()==25);check(game.take_record()==nil)
init(9);S.dragon=2;S.p=12;foes[1].p=11;foes[1].hp=4;foes[1].maxhp=4;rebuild();check(choose(3));check(S.hp==6 and S.guard==1,'shield');check(choose(7));check(S.hp==6 and S.guard==0,'second guard');check(choose(7));check(S.hp==5,'guard expiry')
init(9);S.dragon=3;S.p=27;foes[1].p=12;foes[1].hp=2;foes[1].maxhp=2;rebuild();check(choose(3,nil,1));check(foes[1].hp==0,'nadder range')
init(9);S.p=12;foes[1].p=11;foes[1].hp=4;foes[1].maxhp=4;S.hp=1;rebuild();check(choose(7));check(S.state==3);local b=S.best;render();event(3);check(S.state==1 and S.score==0 and S.best==b)
local victories,high,total=0,0,0
for seed=1,40 do
 init(seed);for n=1,600 do
  if S.state==3 then break end
  step();total=total+1
  for _=1,6 do game.tick(1/60) end
  check(S.p>=1 and S.p<=30 and board[S.p]==0,'invalid player tile')
  for i=1,3 do local e=foes[i];if e.hp>0 then check(e.p~=S.p and e.p>=1 and e.p<=30 and board[e.p]==0,'invalid enemy tile');for j=i+1,3 do check(foes[j].hp==0 or foes[j].p~=e.p,'enemy overlap')end end end
  if n%10==0 then render() end
 end
 high=math.max(high,S.floor);if S.win then victories=victories+1 end
end
check(victories==40,'expected all 40 runs to win');check(high==12,'floor cap');print('PASS: '..checks..' assertions, '..total..' input-driven turns, '..victories..'/40 victories, highest floor '..high)
for i=1,120000 do game.tick(1/60);if i%120==0 then render() end end
print('PASS: 120000 simulation ticks; render invariance and graphics bounds')
