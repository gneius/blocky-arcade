-- Stock Lua 5.4 SDK-shaped host regression (not an ESP32 test).
local calls,checks=0,0
local function check(v,m) assert(v,m);checks=checks+1 end
local function int(v,lo,hi) assert(math.type(v)=='integer' and v>=lo and v<=hi) end
local function color(c) int(c,0,65535) end
local gfx={clear=function(c) color(c);calls=calls+1 end,
 fill_rect=function(x,y,w,h,c) int(x,-1024,1024);int(y,-1024,1024);int(w,0,512);int(h,0,512);color(c);calls=calls+1 end,
 text=function(x,y,f,a,fg,bg,s) int(x,-1024,1024);int(y,-1024,1024);assert(f==1 or f==2 or f==4);int(a,0,2);color(fg);color(bg);assert(type(s)=='string' and #s<=64 and not s:find('\0'));calls=calls+1 end}
local env={arcade=gfx,math={floor=math.floor,min=math.min,max=math.max,sin=math.sin,abs=math.abs,pi=math.pi}}
local g=assert(loadfile('main.lua','t',env))()
local function up(fn,name) for i=1,100 do local n,v=debug.getupvalue(fn,i);if n==name then return v end;if not n then break end end;error('missing '..name) end
local predict=up(g.render,'predict')
local function val(name) return up(g.tick,name) end
local function render() local a,b,c=g.snapshot();calls=0;g.render();check(calls>0 and calls<4096);local d,e,f=g.snapshot();check(a==d and b==e and c==f and g.export_session()=='','render changed state') end
local function init(seed,best) g.init('classic',0,seed,best,'');check(g.snapshot()==0);render();g.input(1,0);check(g.snapshot()==1) end
init(42,700);check(g.take_record()==nil);local _,_,b=g.snapshot();check(b==700)
-- An unattended run must not score; a deliberately bad landing must lose a life.
for i=1,100 do g.tick(1/60) end;local _,s=g.snapshot();check(s==0)
local function safe_step() if val('mode')==0 then local r=val('row');if predict(r<4 and r+1 or 5,r<4 and 0.32 or 0.38) then g.input(r<4 and 2 or 3,r<4 and 1 or 2) end end;g.tick(1/60) end
local peak,high,deaths=0,0,0
for seed=1,5 do
 init(seed,0)
 for i=1,24000 do
  safe_step();if i%120==0 then render() end
  local state,score,best=g.snapshot();check((state==1 or state==3) and score<=best and score%100==0,'invalid state or score');local r=g.take_record();if r then check(r==score and g.take_record()==nil) end;peak=math.max(peak,score);high=math.max(high,val('level'));if state==3 then deaths=deaths+1;g.input(3,2) end
 end
 local _,score=g.snapshot();peak=math.max(peak,score);high=math.max(high,val('level'))
end
check(high==12 and peak>=2200,'difficulty cap not reached')
-- Three mistimed hops, with a new bad window each time, reach game over.
init(17,9000)
for life=3,1,-1 do
 local found=false
 for i=1,1200 do
  local t=val('t');local c=up(predict,'center');local w=up(predict,'width');local px=up(predict,'px')
  if math.abs(px()-c(2,t+0.32))>w(2)/2-3 then found=true;break end
  g.tick(1/60)
 end
 check(found,'no bad window');g.input(2,1);for i=1,20 do g.tick(1/60) end;check(up(g.render,'lives')==life-1,'miss did not deduct life')
end
check(g.snapshot()==3);render();g.input(3,2);local st,sc,bs=g.snapshot();check(st==1 and sc==0 and bs==9000 and up(g.render,'lives')==3)
print('PASS '..checks..' checks; 120000 autoplay ticks; max level '..high..'; max score '..peak..'; autoplay game overs '..deaths)
