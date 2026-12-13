-- Isolated SpatVerb recall/automation fixture. No hardware output.
local r=reaper
local root=r.GetResourcePath()
if not root:match("spatverb_lab$") or r.CountTracks(0)>0 then return end
local log=assert(io.open(root.."/workspace.log","w"))
local function run()
  r.InsertTrackAtIndex(0,false)
  local track=r.GetTrack(0,0)
  r.SetOnlyTrackSelected(track)
  for _,t in ipairs({track,r.GetMasterTrack(0)}) do r.SetMediaTrackInfo_Value(t,"I_NCHAN",16) end
  for key,value in pairs({PROJECT_SRATE=48000,PROJECT_SRATE_USE=1,RENDER_SRATE=48000,RENDER_SETTINGS=0,
      RENDER_CHANNELS=16,RENDER_BOUNDSFLAG=0,RENDER_STARTPOS=0,RENDER_ENDPOS=2,RENDER_TAILFLAG=0}) do
    r.GetSetProjectInfo(0,key,value,true)
  end
  r.GetSetProjectInfo_String(0,"RENDER_FILE",root,true)
  r.GetSetProjectInfo_String(0,"RENDER_FORMAT","ZXZhdx8AAA==",true)
  r.GetSetProjectInfo_String(0,"RENDER_PATTERN","automation",true)
  assert(r.InsertMedia(root.."/tone.wav",0)>0)
  local fx=r.TrackFX_AddByName(track,"VST3: SpatVerb",false,-1)
  assert(fx>=0,"Missing VST3")
  local _,name=r.TrackFX_GetParamName(track,fx,32)
  assert(name:find("Direct sound gain"),"Expected direct gain parameter, got "..name)
  local function set(i,v) assert(r.TrackFX_SetParamNormalized(track,fx,i,v)) end
  assert(r.TrackFX_GetParamNormalized(track,fx,32)==0 and r.TrackFX_GetParamNormalized(track,fx,73)==0,
      "Direct fader should start at silence with mute off")
  set(34,1) set(36,1) -- Mute both reverb components
  local function automate(i,points)
    local env=assert(r.GetFXEnvelope(track,fx,i,true))
    for _,point in ipairs(points) do
      assert(r.InsertEnvelopePoint(env,point[1],point[2],1,0,false,true))
    end
    r.Envelope_SortPoints(env)
  end
  local unity=(60/66)^(math.log(.5)/math.log(48/66))
  automate(32,{{0,unity},{0.5,0.5},{1,unity}})
  automate(73,{{0,0},{1.5,1}})
  r.Main_SaveProjectEx(0,root.."/automation.rpp",8)
  set(31,1)
  r.GetSetProjectInfo_String(0,"RENDER_PATTERN","roomAutomation",true)
  r.Main_SaveProjectEx(0,root.."/roomAutomation.rpp",8)
  log:write("done\n")
end
local ok,err=pcall(run)
if not ok then log:write(tostring(err)) end
log:close()
r.Main_OnCommand(40004,0)
