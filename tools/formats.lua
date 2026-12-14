-- Isolated REAPER project. One track, 36 channels, no hardware monitoring.
local r=reaper
local root=r.GetResourcePath()
if not root:match("spatverb_lab$") or r.CountTracks(0)>0 then return end
local f=assert(io.open(root.."/formats.log","w"))
local function log(...) f:write(table.concat({...}," ").."\n") f:flush() end
local function run()
  r.InsertTrackAtIndex(0,false)
  local t=r.GetTrack(0,0)
  r.SetOnlyTrackSelected(t)
  for _,track in ipairs({t,r.GetMasterTrack(0)}) do r.SetMediaTrackInfo_Value(track,"I_NCHAN",36) end
  local function setting(k,v) r.GetSetProjectInfo(0,k,v,true) end
  for key,v in pairs({PROJECT_SRATE=48000,PROJECT_SRATE_USE=1,RENDER_SRATE=48000,RENDER_SETTINGS=0,
      RENDER_CHANNELS=36,RENDER_BOUNDSFLAG=0,RENDER_STARTPOS=0,RENDER_ENDPOS=1,RENDER_TAILFLAG=0}) do setting(key,v) end
  r.GetSetProjectInfo_String(0,"RENDER_FILE",root,true)
  r.GetSetProjectInfo_String(0,"RENDER_FORMAT","ZXZhdx8AAA==",true)
  local function save(name)
    r.GetSetProjectInfo_String(0,"RENDER_PATTERN",name,true)
    r.Main_SaveProjectEx(0,root.."/"..name..".rpp",8)
    log("project",name)
  end
  local function audio(name)
    if r.CountTrackMediaItems(t)>0 then r.DeleteTrackMediaItem(t,r.GetTrackMediaItem(t,0)) end
    r.SetEditCurPos(0,false,false)
    assert(r.InsertMedia(root.."/"..name..".wav",0)>0)
  end
  audio("matrix")
  local fx=r.TrackFX_AddByName(t,"VST3: SpatVerb",false,-1)
  assert(fx>=0,"SpatVerb missing")
  local _,ins,outs=r.TrackFX_GetIOSize(t,fx)
  log("width",ins,outs)
  assert(ins==36 and outs==36,"Expected 36 pins")
  local function map(id,side)
    for i=0,35 do
      local lo,hi=0,0
      if i<32 then lo=1<<i else hi=1<<(i-32) end
      local a,b=r.TrackFX_GetPinMappings(t,id,side,i)
      if (a & 0xffffffff)~=lo or b~=hi then
        assert(r.TrackFX_SetPinMappings(t,id,side,i,lo,hi),"Cannot map pin "..i)
        a,b=r.TrackFX_GetPinMappings(t,id,side,i)
      end
      assert((a & 0xffffffff)==lo and b==hi,"Pin "..i)
    end
  end
  map(fx,0) map(fx,1)
  local function set(i,v) r.TrackFX_SetParamNormalized(t,fx,i,v) end
  local function order(n) set(5,(n-1)/4) end
  local function selectValue(id,i,v)
    local lo,hi=0,1
    for j=1,25 do
      local mid=(lo+hi)/2
      r.TrackFX_SetParamNormalized(t,id,i,mid)
      local _,s=r.TrackFX_GetFormattedParamValue(t,id,i)
      local value=tonumber(s:match("^%-?%d+"))
      if value==v then return true end
      if not value then return false end
      if value>v then hi=mid else lo=mid end
    end
    return false
  end
  set(9,1)
  for n=1,5 do order(n) save("hoa"..n) end
  local ear=r.TrackFX_AddByName(t,"VST3: EAR HOA",false,-1)
  if ear>=0 then
    assert(selectValue(ear,0,0))
    for n=1,5 do
      order(n)
      if selectValue(ear,1,n) then save("ear"..n) else log("unsupported EAR",n) end
    end
    r.TrackFX_Delete(t,ear)
  end
  set(9,0) order(3)
  audio("opposed")
  set(7,.5) save("sumNull")
  set(7,1) save("pairNull")
  set(7,0)
  audio("orbit")
  local iem=r.TrackFX_AddByName(t,"VST: BinauralDecoder",false,-1)
  local _,pins=r.TrackFX_GetIOSize(t,iem)
  if iem<0 or pins<36 then
    if iem>=0 then r.TrackFX_Delete(t,iem) end
    iem=r.TrackFX_AddByName(t,"VST3: BinauralDecoder",false,-1)
    _,pins=r.TrackFX_GetIOSize(t,iem)
  end
  local _,label=r.TrackFX_GetFXName(t,iem)
  log("decoder",label,pins)
  assert(iem>=0 and pins>=36,"IEM needs 36 input pins")
  assert(selectValue(iem,0,5),"IEM order 5")
  map(iem,0)
  setting("RENDER_CHANNELS",2)
  setting("RENDER_ENDPOS",49)
  local function listen(n,name)
    order(n)
    assert(selectValue(iem,0,n),"IEM order "..n)
    save(name)
  end
  -- Constant 64-line bank for order comparisons.
  set(16,1)
  audio("mono")
  set(30,1) set(33,0) set(43,.77) set(44,.62) set(65,1)
  for _,n in ipairs({1,3,5}) do listen(n,"room"..n) end
  set(30,0) set(65,0)
  audio("orbit")
  set(9,1) set(10,.9)
  for _,n in ipairs({2,3,4}) do listen(n,"orbit"..n) end
  set(9,0)
  audio("stereo")
  for i,name in ipairs({"left","fold","pair"}) do set(7,(i-1)/2) listen(3,name) end
  log("done")
end
local ok,err=pcall(run)
if not ok then
  log("error",tostring(err))
  r.Main_SaveProjectEx(0,root.."/failed.rpp",8)
end
f:close()
r.Main_OnCommand(40004,0)
