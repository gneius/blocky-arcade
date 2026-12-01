-- Minimal independently installable Lua game. Tap lower to move the target.
local x,score,best,state,dirty=20,0,0,0,false
return {
    api_version=1,
    init=function(_,variant,seed,saved_best,session)
        x,score,best,state,dirty=20,0,saved_best,0,false
    end,
    input=function(event,_)
        if event~=1 then return end
        state=1
        x=20+(x-20+19)%200
        score=score+1
        if score>best then best,dirty=score,true end
    end,
    tick=function(dt) end,
    render=function()
        arcade.clear(0x08C4)
        arcade.text(120,18,2,1,0xffff,0x08C4,"TAP TARGET")
        arcade.fill_rect(x,60,16,16,0x07ff)
        arcade.text(120,102,1,1,0xffff,0x08C4,"Score "..score.."  Best "..best)
    end,
    snapshot=function() return state,score,best end,
    take_record=function() if not dirty then return nil end; dirty=false; return best end,
    export_session=function() return "" end
}
