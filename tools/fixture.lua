-- Only run in an isolated, empty REAPER instance.
local r=reaper
local root=r.GetResourcePath()
if not root:match("spatverb_lab$") or r.CountTracks(0)>0 or not r.file_exists(root.."/pulse.wav") then return end
local file=assert(io.open(root.."/fixture.log","w"))
local function log(...) file:write(table.concat({...}," ").."\n") file:flush() end
log(root,r.GetAppVersion())
r.InsertTrackAtIndex(0,false)
local t=r.GetTrack(0,0)
r.SetOnlyTrackSelected(t)
r.SetMediaTrackInfo_Value(t,"I_NCHAN",16)
r.SetMediaTrackInfo_Value(r.GetMasterTrack(0),"I_NCHAN",16)
r.InsertMedia(root.."/pulse.wav",0)
local fx=r.TrackFX_AddByName(t,"VST3: SpatVerb",false,-1)
log("fx",fx)
if fx<0 then file:close() r.Main_OnCommand(40004,0) return end
local _,ins,outs=r.TrackFX_GetIOSize(t,fx)
log("width",ins,outs)
for i=0,15 do
  local a=r.TrackFX_GetPinMappings(t,fx,0,i)
  local b=r.TrackFX_GetPinMappings(t,fx,1,i)
  log(i,a,b)
end
for i=0,r.TrackFX_GetNumParams(t,fx)-1 do
  local _,name=r.TrackFX_GetParamName(t,fx,i)
  log(i,name,r.TrackFX_GetParamNormalized(t,fx,i))
end
local function setting(key,value) r.GetSetProjectInfo(0,key,value,true) end
setting("PROJECT_SRATE",48000)
setting("PROJECT_SRATE_USE",1)
setting("RENDER_SRATE",48000)
setting("RENDER_SETTINGS",0)
setting("RENDER_CHANNELS",16)
setting("RENDER_BOUNDSFLAG",0)
setting("RENDER_STARTPOS",0)
setting("RENDER_ENDPOS",3.5)
setting("RENDER_TAILFLAG",0)
r.GetSetProjectInfo_String(0,"RENDER_FILE",root,true)
r.GetSetProjectInfo_String(0,"RENDER_FORMAT","ZXZhdx8AAA==",true)
local function save(name)
  r.GetSetProjectInfo_String(0,"RENDER_PATTERN",name,true)
  r.Main_SaveProjectEx(0,root.."/"..name..".rpp",8)
end
local _,mode=r.TrackFX_GetParamName(t,fx,31)
if not mode:find("Reverb model") then
  log("Unexpected plugin revision",mode)
  save("wrongVersion")
  file:close()
  r.Main_OnCommand(40004,0)
  return
end
local defaults={}
for i=31,54 do defaults[i]=r.TrackFX_GetParamNormalized(t,fx,i) end
local function room(name,values)
  r.TrackFX_SetParamNormalized(t,fx,73,values[73] or 1)
  for i=31,54 do r.TrackFX_SetParamNormalized(t,fx,i,values[i] or defaults[i]) end
  if name then save(name) end
end
local function space(values)
  local limits={{0,100},{0,100},{-180,180},{-90,90},{-100,100},{-100,100},{0,1},{-12,6},{-12,6},{-180,180},{-180,180},{-180,180}}
  for i,bounds in ipairs(limits) do
    local val=values[i] or (i==1 and 100 or 0)
    r.TrackFX_SetParamNormalized(t,fx,18+i,(val-bounds[1])/(bounds[2]-bounds[1]))
  end
end
save("third")
-- Midpoint maps to 130 ms for buildup. Keep normalised percentages exact.
for i=55,57 do r.TrackFX_SetParamNormalized(t,fx,i,.5) end
save("onset")
for i=55,57 do r.TrackFX_SetParamNormalized(t,fx,i,0) end
local evolution={1,0,.5,.75,.5,0,.5,.5}
local original={}
for j,v in ipairs(evolution) do
  original[j]=r.TrackFX_GetParamNormalized(t,fx,57+j)
  r.TrackFX_SetParamNormalized(t,fx,57+j,v)
end
save("evolution")
for j,v in ipairs(original) do r.TrackFX_SetParamNormalized(t,fx,57+j,v) end
room("roomSend",{[31]=1})
r.TrackFX_SetParamNormalized(t,fx,66,1)
for i,m in ipairs({4,2,6,6,3,4}) do r.TrackFX_SetParamNormalized(t,fx,66+i,m/7) end
save("acoustics")
for i=66,72 do r.TrackFX_SetParamNormalized(t,fx,i,0) end
room("earlyOnly",{[31]=1,[36]=1})
-- Direct gain spans -60 to +6 dB with the centre at -12 dB.
local unity=(60/66)^(math.log(.5)/math.log(48/66))
room("roomInsert",{[31]=1,[73]=0,[32]=unity})
room("wetInsert",{[31]=1})
room("roomFull",{[31]=1,[37]=.8,[38]=1,[44]=.75,[53]=.8})
room(nil,{})
space({80,80,90,30,25,-20,1,3,-9,45,30,-60})
save("spatial")
space({})
r.TrackFX_SetParamNormalized(t,fx,5,0)
r.TrackFX_SetParamNormalized(t,fx,1,0.5)
save("first")
local function add(name)
  local ix=r.TrackFX_AddByName(t,"VST3: "..name,false,-1)
  log(name,ix)
  if ix<0 then return ix end
  for i=0,math.min(r.TrackFX_GetNumParams(t,ix)-1,18) do
    local _,n=r.TrackFX_GetParamName(t,ix,i)
    local _,v=r.TrackFX_GetFormattedParamValue(t,ix,i)
    log(i,n,v,r.TrackFX_GetParamNormalized(t,ix,i))
  end
  return ix
end
local ear=add("EAR HOA")
if ear>=0 then
  local function setInt(i,val)
    local lo,hi=0,1
    for k=1,25 do
      local mid=(lo+hi)/2
      r.TrackFX_SetParamNormalized(t,ear,i,mid)
      local _,s=r.TrackFX_GetFormattedParamValue(t,ear,i)
      local v=tonumber(s)
      if v==val then log("EAR set",i,s,mid) return end
      if not v then break end
      if v>val then hi=mid else lo=mid end
    end
    log("EAR failed",i,val)
  end
  setInt(0,0)
  setInt(1,1)
  save("earfirst")
  r.TrackFX_SetParamNormalized(t,fx,5,.5)
  r.TrackFX_SetParamNormalized(t,fx,1,0)
  setInt(1,3)
  save("earthird")
  -- Isolate EAR channel identity from the mono return.
  r.TrackFX_SetEnabled(t,fx,false)
  setting("RENDER_ENDPOS",4)
  for _,width in ipairs({4,16}) do
    r.DeleteTrackMediaItem(t,r.GetTrackMediaItem(t,0))
    r.SetEditCurPos(0,false,false)
    r.InsertMedia(root.."/ids"..width..".wav",0)
    setInt(1,width==4 and 1 or 3)
    save("sweep"..width)
  end
  r.TrackFX_SetEnabled(t,fx,true)
  r.TrackFX_Delete(t,ear)
end
r.TrackFX_SetParamNormalized(t,fx,5,.5)
r.TrackFX_SetParamNormalized(t,fx,1,0)
-- Recall the full matrix, including ACN channels that a mono item leaves disconnected.
for i=0,15 do r.TrackFX_SetPinMappings(t,fx,0,i,1<<i,0) end
r.TrackFX_SetParamNormalized(t,fx,9,1)
setting("RENDER_ENDPOS",4)
for _,width in ipairs({4,16}) do
  r.DeleteTrackMediaItem(t,r.GetTrackMediaItem(t,0))
  r.SetEditCurPos(0,false,false)
  r.InsertMedia(root.."/ids"..width..".wav",0)
  r.TrackFX_SetParamNormalized(t,fx,5,width==4 and 0 or .5)
  save("hoa"..width)
end
r.TrackFX_SetParamNormalized(t,fx,9,0)
setting("RENDER_CHANNELS",2)
r.DeleteTrackMediaItem(t,r.GetTrackMediaItem(t,0))
r.SetEditCurPos(0,false,false)
r.InsertMedia(root.."/dry.wav",0)
setting("RENDER_ENDPOS",9)
for _,name in ipairs({"BinauralDecoder","sparta_ambiBIN"}) do
  local ix=add(name)
  if ix>=0 then
    for k=0,100 do
      r.TrackFX_SetParamNormalized(t,ix,0,k/100)
      local _,s=r.TrackFX_GetFormattedParamValue(t,ix,0)
      if s:find("3rd") then break end
    end
    local _,v=r.TrackFX_GetFormattedParamValue(t,ix,0)
    log("decoder order",name,v)
    if name=="sparta_ambiBIN" then
      r.SetMediaItemInfo_Value(r.GetTrackMediaItem(t,0),"D_POSITION",2)
      setting("RENDER_ENDPOS",11)
      setting("RENDER_SPEED",2)
    end
    save(name)
    if name=="BinauralDecoder" then
      room("iemRoom",{[31]=1})
      room("iemEarly",{[31]=1,[36]=1})
      room("iemFirst",{[31]=1,[36]=1,[38]=0})
      room("iemThird",{[31]=1,[36]=1,[38]=1})
      room("iemSourceLeft",{[31]=1,[73]=0,[32]=.5,[44]=.75})
      room("iemSourceRight",{[31]=1,[73]=0,[32]=.5,[44]=.25})
      room("iemMemory",{[31]=1,[36]=1,[37]=1})
      room("iemHard",{[31]=1,[36]=1,[38]=1,[39]=.08,[49]=.08,[50]=.08,[51]=.08,[52]=.08,[53]=.08,[54]=.08})
      room("iemSoft",{[31]=1,[36]=1,[38]=1,[39]=.8,[49]=.8,[50]=.8,[51]=.8,[52]=.8,[53]=.8,[54]=.8})
      room("iemSmall",{[31]=1,[36]=1,[40]=.22,[41]=.2,[42]=.14})
      room("iemLarge",{[31]=1,[36]=1,[40]=.72,[41]=.64,[42]=.54})
      room(nil,{})
      for _,example in ipairs({
        {"frontal",{0}},{"left",{100,100,90}},{"right",{100,100,-90}},
        {"upper",{100,0,0,0,100}},{"lower",{100,0,0,0,-100}},
        {"horizon",{100,0,0,0,0,-100}},{"poles",{100,0,0,0,0,100}},
        {"brightTop",{100,0,0,0,0,0,1,6,-12}},{"brightBase",{100,0,0,0,0,0,1,-12,6}},
        {"rotate",{100,100,90,0,0,0,0,0,0,180}}
      }) do
        space(example[2])
        save(example[1])
      end
      space({})
      for _,n in ipairs({16,64}) do
        r.TrackFX_SetParamNormalized(t,fx,16,n==16 and 0 or 1)
        save("iem"..n)
      end
      r.TrackFX_SetParamNormalized(t,fx,16,0.5)
      r.DeleteTrackMediaItem(t,r.GetTrackMediaItem(t,0))
      r.SetEditCurPos(0,false,false)
      r.InsertMedia(root.."/Orbit-in-RAW-HOA16-DO-NOT-PLAY.wav",0)
      r.TrackFX_SetParamNormalized(t,fx,9,1)
      save("iemOrbit")
      space({100,0,0,0,0,0,0,0,0,90})
      save("orbitYaw")
      space({})
      r.TrackFX_SetParamNormalized(t,fx,10,0)
      save("iemDiffuse")
      r.TrackFX_SetParamNormalized(t,fx,9,0)
      r.TrackFX_SetParamNormalized(t,fx,10,.35)
      r.DeleteTrackMediaItem(t,r.GetTrackMediaItem(t,0))
      r.SetEditCurPos(0,false,false)
      r.InsertMedia(root.."/dry.wav",0)
    end
    r.TrackFX_Delete(t,ix)
  end
end
save("scratch")
log("done")
file:close()
r.Main_OnCommand(40004,0)
