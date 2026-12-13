param([switch]$WorkspaceOnly,[switch]$OnsetOnly,[switch]$FormatsOnly,[string]$Reaper = "C:\Program Files\REAPER (x64)\reaper.exe")
$ErrorActionPreference="Stop"
$root=(Resolve-Path "$PSScriptRoot/..").Path
Set-Location $root
$lab="$root\build\session-$(Get-Date -Format yyyyMMddHHmmss)\spatverb_lab"
New-Item -ItemType Directory -Path $lab | Out-Null
$folder=(Resolve-Path build/win/SpatVerb_artefacts/Release/VST3).Path
$common="$env:CommonProgramFiles\VST3"
New-Item -ItemType Directory -Path "$lab/decoders" -Force | Out-Null
if(Test-Path "$common/sparta_ambiBIN.vst3"){Copy-Item -LiteralPath "$common/sparta_ambiBIN.vst3" -Destination "$lab/decoders" -Recurse -Force}
$paths="$folder;$common\IEM;$common\ear-production-suite;$lab\decoders"

if ($FormatsOnly) {
    $paths+=";$env:ProgramFiles\Steinberg\VSTPlugins\IEM"
}
if ($WorkspaceOnly) {
    $paths=$folder
    python tools/workspace.py $lab --prepare
} else {
    Copy-Item results/pulse.wav,results/dry.wav,results/Orbit-in-RAW-HOA16-DO-NOT-PLAY.wav -Destination $lab
    python -c "import numpy as np;from scipy.io import wavfile as w;import sys;y=w.read('results/IDs-RAW-HOA16-DO-NOT-PLAY.wav')[1];[w.write(sys.argv[1]+'/ids'+str(k)+'.wav',48000,y[:,:k]) for k in (4,16)]" $lab
}
if ($LASTEXITCODE) {throw 'Test audio missing'}
@"
[REAPER]
vstfullstate=49989
vstpath64=$paths
lastproject=
[audioconfig]
mode=4
dummy_srate=48000
dummy_blocksize=128
"@ | Set-Content "$lab/reaper.ini" -Encoding utf8NoBOM
$cache="$env:APPDATA\REAPER\reaper-vstplugins64.ini"
if(Test-Path $cache){Copy-Item $cache -Destination $lab}
function Invoke-LabReaper([string]$command) {
    $argsLine="-newinst -nosplash -ignoreerrors -cfgfile `"$lab\reaper.ini`" $command"
    $process=Start-Process $Reaper -WindowStyle Hidden -ArgumentList $argsLine -PassThru
    if(!$process.WaitForExit(180000)){throw "Lab process $($process.Id) timed out"}
}
Write-Output $lab
if ($WorkspaceOnly) {
    Invoke-LabReaper "-new `"$root\tools\workspace.lua`""
    Get-Content "$lab/workspace.log"
    if (!(Select-String -Quiet '^done' "$lab/workspace.log")) {throw 'Workspace fixture failed'}
    Invoke-LabReaper "-renderproject `"$lab\automation.rpp`""
    Invoke-LabReaper "-renderproject `"$lab\roomAutomation.rpp`""
    python tools/workspace.py $lab
    if ($LASTEXITCODE) {throw 'Automation comparison failed'}
    return
}
if ($FormatsOnly) {
    python tools/formats.py $lab --prepare
    if ($LASTEXITCODE) {throw 'Input generation failed'}
    Invoke-LabReaper "-new `"$root\tools\formats.lua`""
    Get-Content "$lab/formats.log"
    if (!(Select-String -Quiet '^done' "$lab/formats.log")) {throw 'Format fixture failed'}
    foreach($line in (Get-Content "$lab/formats.log")) {
        if ($line -match '^project (\w+)$') {
            $name=$Matches[1]
            Write-Output "Rendering $name"
            Invoke-LabReaper "-renderproject `"$lab\$name.rpp`""
        }
    }
    python tools/formats.py $lab
    if ($LASTEXITCODE) {throw 'Format comparison failed'}
    return
}
Invoke-LabReaper "-new `"$root\tools\fixture.lua`""
if(!(Select-String -Quiet '^done' "$lab/fixture.log")){throw "Fixture failed"}
if($OnsetOnly){
    foreach($name in 'third','onset','evolution','acoustics','BinauralDecoder'){
        Invoke-LabReaper "-renderproject `"$lab\$name.rpp`""
    }
    python tools/compare.py $lab --onset
    if($LASTEXITCODE){throw 'Onset comparison failed'}
    return
}
(Get-Content tests/legacy.rpp -Raw).Replace('OUTPUT_PATH',"$lab\legacy.wav") | Set-Content "$lab/legacy.rpp" -Encoding utf8NoBOM
(Get-Content tests/legacy2.rpp -Raw).Replace('OUTPUT_PATH',"$lab\legacy2.wav") | Set-Content "$lab/legacy2.rpp" -Encoding utf8NoBOM
(Get-Content tests/legacy3.rpp -Raw).Replace('OUTPUT_PATH',"$lab\legacy3.wav") | Set-Content "$lab/legacy3.rpp" -Encoding utf8NoBOM
$fixtures='legacy','legacy2','legacy3','spatial','third','first','hoa4','hoa16','earthird','earfirst','sweep4','sweep16','BinauralDecoder'
$fixtures+='onset','evolution','acoustics','roomSend','earlyOnly','roomInsert','wetInsert','roomFull','iemRoom','iemEarly','iemFirst','iemThird','iemSourceLeft','iemSourceRight','iemMemory','iemHard','iemSoft','iemSmall','iemLarge'
$fixtures+='frontal','left','right','upper','lower','horizon','poles','brightTop','brightBase','rotate','orbitYaw','iem16','iem64','iemOrbit','iemDiffuse','sparta_ambiBIN'
foreach($name in $fixtures){
    $file="$lab\$name.rpp"
    if(!(Test-Path $file)){Write-Warning "$name unavailable";continue}
    if($name -eq 'sparta_ambiBIN'){
        $text=Get-Content $file -Raw
        ($text -replace 'RENDER_1X \d+ ','RENDER_1X 2 ') | Set-Content $file -Encoding utf8NoBOM
    }
    Invoke-LabReaper "-renderproject `"$file`""
}
python tools/compare.py $lab
if($LASTEXITCODE){throw 'Comparison failed'}

