param([string]$GameDir)
$ErrorActionPreference='Stop'
$exe='SAN14CE_KO.exe'
if(!$GameDir -and (Test-Path -LiteralPath (Join-Path $PSScriptRoot '../SAN14CE_KO.exe'))){$GameDir=Join-Path $PSScriptRoot '..'}
if(!$GameDir -and (Test-Path -LiteralPath "$PSScriptRoot/GamePath.txt")){$GameDir=[IO.File]::ReadAllText("$PSScriptRoot/GamePath.txt").Trim().Trim('"')}
if(!$GameDir){
    foreach($r in @('E:\SteamLibrary','D:\SteamLibrary','C:\Program Files (x86)\Steam','G:\SteamLibrary')){
        $x=[IO.Path]::Combine($r,'steamapps\common\Romance_of_the_Three_Kingdoms_14')
        if([IO.File]::Exists([IO.Path]::Combine($x,$exe))){$GameDir=$x;break}
    }
}
if(!$GameDir){throw '게임 폴더를 찾지 못했어. GamePath.txt에 게임 폴더 경로를 적어 줘.'}
$root=(Resolve-Path -LiteralPath $GameDir).Path
if(![IO.File]::Exists((Join-Path $root $exe))){throw 'SAN14CE_KO.exe가 없는 폴더야.'}
Write-Host "게임 폴더  $root" 
$path=Join-Path $root 'SAN14Mods\CourtDiagnostics.txt'
$log=Join-Path $root 'SAN14Mods\CourtView.log'
$game=Get-Process -Name SAN14CE_KO -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq (Join-Path $root $exe)} | Select-Object -First 1
$yoi=@('Batteki','Yuga','Ijok','Chat','Portrait','Daehoe')|Where-Object {[IO.File]::Exists((Join-Path $root "SAN14_$_.dll"))}
$fogDll=Join-Path $root 'SAN14_FogTrial.dll'
if([IO.File]::Exists($fogDll)){
    $fogHash='';$reader=$null;$sha=$null
    try{
        $reader=[IO.File]::OpenRead($fogDll)
        $sha=[Security.Cryptography.SHA256]::Create()
        $fogHash=[BitConverter]::ToString($sha.ComputeHash($reader)).Replace('-','')
    }catch{}finally{if($reader){$reader.Dispose()};if($sha){$sha.Dispose()}}
    $fogVersion=switch($fogHash){
      '878F7783794B0CAF38234A28289E1F947BD4258BCB35F0367936FADC4190EFE6'{'Fog 2.1'}
      'D44061554165F15AEC24FDF905AB9B57069F431DE0B28BB95358203FF78D09B1'{'Minimap only'}
      default {'FogTrial unknown'}
    }
    $yoi=@($yoi)+$fogVersion
}
if($yoi){Write-Output ('요이 모드 파일 확인  '+($yoi -join ', ')+'  (동작 여부는 별도 확인)')}
$events=@()
if([IO.File]::Exists($log)){
    # Scan in reverse, bounded by the newest init. Keep only the evidence
    # used below, even if a game ran for hours and the log has many sessions.
    $stream=$null;$logPid='';$session='';$route=@();$screen=@();$video='';$lastRoute=''
    $buckets=@{}
    $startAt=if($game){$game.StartTime.ToString('yyyy-MM-dd HH:mm:ss')}else{''}
    try{
        $stream=[IO.File]::Open($log,'Open','Read',([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
        $buf=New-Object byte[] 65536
        $pos=$stream.Length;$carry='';$stop=$false
        while($pos -gt 0 -and !$stop){
            $n=[int][Math]::Min([long]$buf.Length,$pos);$pos-=$n
            $stream.Position=$pos
            $got=0
            while($got -lt $n){
                $bytes=$stream.Read($buf,$got,$n-$got)
                if(!$bytes){throw 'log rotated'}
                $got+=$bytes
            }
            # Court event tokens and timestamps are ASCII. Discard all free-form data.
            $block=[Text.Encoding]::UTF8.GetString($buf,0,$n)+$carry
            $rows=$block.Split([char]10)
            $carry=$rows[0];$bottom=if($pos){1}else{0}
            for($j=$rows.Length-1;$j -ge $bottom;$j--){
                $line=$rows[$j].TrimEnd([char]13)
                if($line -notmatch '^(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d) pid=(\d+) (court-init-v\d+|r43-[^ ]*|events-ready|strategy-menu-ready|office-command-routed|menu-owner-unrecognized|menu-route-unavailable|court-(?:screen|display|open|warm|idle|scan|peak|frame-[^ ]*|dx[^ ]*|shot-[^ ]*|input|surface-hidden)|core-abi-error|worker-error)(?: |$)'){continue}
                $ts=$Matches[1];$rowPid=$Matches[2];$tag=$Matches[3]
                if($game -and ($rowPid -ne $game.Id -or [string]::CompareOrdinal($ts,$startAt) -lt 0)){continue}
                if($tag -like 'court-init-*'){
                    $session=$tag;$logPid=$rowPid;$init=$line;$stop=$true;break
                }
                if(!$buckets.ContainsKey($rowPid)){
                    $buckets[$rowPid]=@{screen=@();route=@();events=@();video='';lastRoute='';opening=''}
                }
                $item=$buckets[$rowPid]
                if($tag -eq 'court-open'){if(!$item.opening){$item.opening=$line}}
                elseif($tag -like 'court-*'){
                   if($item.screen.Count -lt 10){$item.screen=@($line)+$item.screen}
                }elseif($tag -eq 'worker-error' -or $tag -eq 'core-abi-error'){$item.events=@($line)}
                elseif($tag -like 'r43-video-*'){if(!$item.video){$item.video=$line}}
                elseif($tag -eq 'office-command-routed'){if(!$item.lastRoute){$item.lastRoute=$line}}
                elseif($item.route.Count -lt 14){$item.route=@($line)+$item.route}
            }
        }
    }catch{$session='';Write-Output '실행 로그를 읽을 수 없습니다. 파일 사용 상태를 확인하세요.'}
    finally{if($stream){$stream.Dispose()}}
    if($session -eq 'court-init-v0988'){
        if($buckets.ContainsKey($logPid)){
            $item=$buckets[$logPid]
            $route=@($item.route+$item.video+$item.lastRoute | Where-Object {$_})
            $screen=@($item.screen+$item.opening | Where-Object {$_});$events=$item.events
        }
        $events=@($init)+$events
        if($route.Count){$route|Write-Output}
        if($route -match 'r43-scenario-editor-chain-ok'){Write-Output 'AI 교정 19.3 시나리오 편집기와 관제 메뉴 연결 확인'}
        if($route -match 'r43-video-gpu-(isolated|direct)'){
           Write-Output '컷인 GPU 재생 장치 연결 분리 확인. 실제 영상 재생과 턴 완료는 별도 확인이 필요합니다.'
        }elseif($route -match 'r43-video-cpu-selected'){
           Write-Output '이번 시작 시 컷인 CPU 디코딩 설정 확인. compose=gpu는 GPU 합성 설정입니다. 실제 재생 여부는 별도 확인하세요.'
        }elseif($route -match 'r43-video-module-absent'){
           Write-Output '시작 대기 중 영상 또는 2D 모듈을 확인하지 못해 연결을 변경하지 않았습니다.'
        }elseif($route -match 'r43-video-(unconfirmed|protection)'){
           Write-Output '컷인 그래픽 연결 미확인. 2D 조형 및 전장의 안개와 함께 사용 시 C26 또는 C27을 확인하세요.'
        }
        if($fogVersion -eq 'Fog 2.1'){
            $since=[datetime]::MinValue
            $valid=[datetime]::TryParseExact($events[0].Substring(0,19),'yyyy-MM-dd HH:mm:ss',[Globalization.CultureInfo]::InvariantCulture,[Globalization.DateTimeStyles]::None,[ref]$since)
            if($game){$since=$game.StartTime;$valid=$true}
            $startup=Get-Item -LiteralPath (Join-Path $root 'SAN14_FogStartup43.log') -ErrorAction SilentlyContinue
            if($valid -and $startup -and $startup.LastWriteTime -ge $since){
                $result=Get-Content -LiteralPath $startup.FullName -Encoding UTF8 -ErrorAction SilentlyContinue | Where-Object {$_ -match '^(?:CORE31: DISABLED|SKIPPED:|(?:ALREADY )?APPLIED: trial 31)'} | Select-Object -Last 1
                if($result -match '^(ALREADY )?APPLIED: trial 31'){Write-Output 'Fog core APPLIED  안개 적용 기록 있음'}
                elseif($result){Write-Output 'Fog core SKIPPED  안개 적용 실패. SAN14_FogStartup43.log의 충돌 항목을 확인하세요.'}
                else{Write-Output 'Fog core UNCONFIRMED  안개 적용 미확인'}
            }else{Write-Output 'Fog core UNCONFIRMED  해당 실행의 시작 기록 없음'}
        }
        if($screen.Count){
            Write-Output '최근 관제창 표시 기록  |  copy-submitted는 복사 요청까지 확인한 상태입니다.'
            $latest=@($screen | Where-Object {$_ -match ' court-(screen |dx |dx-|frame-|surface-hidden)'} | Select-Object -Last 1)
            if($latest.Count){
                $lastEntry=$latest[0]
                if($lastEntry -match 'court-frame-stock| ready=0' -and $lastEntry -notmatch ' mode=0 '){
                    Write-Output '게임 화면 연결을 확인하지 못했습니다. 기존 창 방식으로 동작합니다.'
                }elseif($lastEntry -match 'court-frame-disabled| mode=0 '){
                    Write-Output 'Rules.ini에서 추가 표시 기능을 껐습니다.'
                }elseif($lastEntry -match 'court-dx-(fallback|timeout)|court-surface-hidden'){
                    Write-Output '추가 표시를 확인하지 못했습니다. 보이지 않으면 Esc로 닫고 테두리 없는 창을 이용하세요.'
                }elseif($lastEntry -match 'court-dx result=window '){
                    Write-Output '게임 출력은 창 모드로 감지됐습니다. 관제창이 보이지 않으면 Rules.ini에서 GameFrame=2로 시험하세요.'
                }elseif($lastEntry -match 'court-dx result=copy-submitted '){
                    Write-Output '관제창을 게임 화면에 복사하도록 요청했습니다. 실제 표시와 클릭 위치를 확인하세요.'
                }
            }
            Write-Output 'popup과 child는 관제창 종류입니다. 게임 설정과 DXGI 출력 상태는 다를 수 있습니다.'
            $screen|Write-Output
        }
    }else{$events=@();if($session){Write-Output "마지막 시작 기록은 $session 버전입니다. 현재 버전의 실행 기록이 없습니다."}}
}
$header=''
if([IO.File]::Exists($path)){
    $lines=@(Get-Content -LiteralPath $path -Encoding UTF8 -TotalCount 850)
    if($lines.Count){$header=$lines[0]}
    if($header -match '0\.9\.88 .+ PID (\d+)$'){
        $recorded=$Matches[1]
        if(($game -and ($game.Id -ne $recorded -or (Get-Item -LiteralPath $path).LastWriteTime -lt $game.StartTime)) -or ($logPid -and $recorded -ne $logPid)){
            Write-Output '주의  아래 보고서는 이전 실행에서 작성됐어. 현재 실행 상태는 아직 확인되지 않았어.'
        }
        $lines | Write-Output
        Write-Output "보고서 파일  $path"
        return
    }
}
Write-Output '0.9.88 진단 보고서가 아직 없어. 게임 시작 직후라면 몇 초 뒤 다시 확인해.'
if($events.Count){
        $recent=$events
        if($recent -match 'core-abi-error'){Write-Output 'C01  통합패치 규격 또는 필수 게임 정보가 맞지 않아 관제 시작을 중단했어.'}
        elseif($recent -match 'worker-error'){Write-Output 'C02  Windows에서 관제 실행 스레드를 만들지 못했어.'}
        else {Write-Output '관제 시작 기록은 있어. SAN14Mods 폴더에 보고서를 저장할 수 있는지 확인해.'}
        return
}
Write-Output 'Check.cmd로 현재 버전과 모듈 등록 상태를 확인해. 모드가 로드되기 전의 오류는 통합패치 시작 로그를 확인해야 해.'
