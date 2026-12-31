param([ValidateSet('Install','Remove','Check')][string]$Action='Check',[string]$GameDir)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
function Get-CourtHash([string]$File){
    try {$s=[IO.File]::OpenRead($File)}
    catch [IO.FileNotFoundException] {return '-'}
    catch [IO.DirectoryNotFoundException] {return '-'}
    catch [UnauthorizedAccessException] {throw "읽기 권한이 없습니다. 경로를 확인하세요. $File"}
    catch {throw "파일 열기 실패. $File  $($_.Exception.GetBaseException().Message)"}
    $sha=[Security.Cryptography.SHA256]::Create()
    try {return [BitConverter]::ToString($sha.ComputeHash($s)).Replace('-','')}finally{$sha.Dispose();$s.Dispose()}
}
function Assert-CourtFile([string]$file,[string]$expectedHash,[string]$label){
    $actual=Get-CourtHash $file
    if($actual -eq '-'){throw "$label 누락. $file"}
    if($actual -ne $expectedHash){throw "$label SHA256 불일치. 파일을 보존했습니다. $file  SHA256 $actual"}
}
if($Action -eq 'Install' -and !(Test-Path -LiteralPath "$PSScriptRoot/Runtime") -and
   (Split-Path -Leaf $PSScriptRoot) -eq 'Installer' -and (Test-Path -LiteralPath "$PSScriptRoot/../Source")){
    throw 'GitHub 소스 폴더입니다. Releases에서 일반판 또는 INI판 ZIP을 받아 모두 풀고 Install.cmd를 실행하세요. https://github.com/sternenstaub0079/SAN14-Court/releases/latest'
}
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
$lib='SAN14_CourtView.dll'
$dll=Join-Path $root $lib
$mods=Join-Path $root 'SAN14Mods\modules'
$ini=Join-Path $mods 'CourtView.ini'
$log=Join-Path $root 'SAN14Mods\CourtView.log'
$older='116B96D833EDA6C23EBA351045EA91B094713782B72E54995CDED7CCD01A3DC0'
$prior='AFD54F451398104C344053AC7F9DF95C6CA23BAA117D01FB435BE756E6F9B987'
$old030='C0973DB9306603A95187353E328E8E006A5C834DDD9AC4EC577B8548E76FA514'
$old040='2BD1369D392D7210E4A280C7008F3183ABDDFA301BAC5238C49AF2CACA4D146C'
$old041='CF14EBDBD0681BF245B850A87CCAE2A82A846806230A1020ACFD9BED77C789D2'
$old042='EE4C4B3C5876B296607F1A57D161D4F7BD01C8FCA536E164B6B0C6C6C10A3A94'
$old050='9C517FA002D736CE7A821FD75DEF8525725AED020A94B8244AB39E54B7767B5C'
$old051='B69378E8C072C22ED761F0B04A84AB7F99FDE285ECF09AE0F434D83AAB9D2B15'
$old052='ABDFD23663E4DA25DF23D5473C3232AA833872BF44210B6E8DA8C56BCFA8F94F'
$old053='3360AA07C5EBF129FD164FAA462969A326345DAF0B011CB3C19F1F8EF1285916'
$old054='76F55AC568B89608071C74B64B4C1C9684C50B6EC1CBE2B2A349FB7CB651F7D2'
$old060='4649E4C5C6BDB0CD5199E4886925AA22EFF905D0BE1350F7F717AF645AFD03F4'
$old061='6CD4226B7475BF256DA6147452F1D0C530B4701D1677CC06C29804AF40DEA827'
$old070='940BE7B34D41F0615F5D83D2AE9E30176F1FEC94D87FDDA9502E7FDB2357B176'
$old080='EF17A5A5E8B933D29CD80BF36D15AF12E83DAC1B7D8A4F11C8E5E59D39E67748'
$old081='AE4ACE13DAF1E52DDFD2C74CC5D23551BDABED7CA00AA434EE90B03172C8C29E'
$old082='8A55AF04936A188A909462291BF226703EEB7E3A1BEA6C41A6415C3CA52D8811'
$old083='4B9C8F427BB5EEE19EA892890EB291D363A066AE948706C369FF32C471E4AD39'
$old084='5CC86BCF6B10EBA4CEE93D0AA34E4A90A7783A467A80F7CB0AD7CA8D96B609C1'
$old085='A1E16EBDF99ECF98EC0482856E82AD0984BD62CBDE7F7B51326FCE5577C246FF'
$old086='C4C10C6864F4067A28A68C388B50CAB20BCE5FACDAE2E3C892E7207370172915'
$old087='E31C3D3FCE5AC560D63162B32BA7FB403FA427E1F63EC2E176FABA319DA9B3F1'
$old088='B46876ED2A7C5508A7D6BF9CAC82FF6E015811753565D1830FE349B2D1EADF5B'
$old089='54BEC3C31244D38D3E49E500E552079A7C675DCFFB29902F30D257CAB3456146'
$old090='EE5CBC4C386EA1C32284544F7FF73E33230A8E27798B30879E520D39A8B6F24B'
$old091='31D4212614E0CC1B4969444823D8C03179D35CC581E480E26698E46509C54744'
$old092='80774887E6EE7A455D44E820C15B4AF26F84B096A52714C58DF62793C3409BFC'
$old093='21AA8769B5E6FDBD3A105F9610251B30FAF912BE5D7B94EA06D4E0ED3425154F'
$old094='5E96BF9A9AE3DFCEBA2812B4DFCCCA1DBBD87DE18D880179BF7015829771B07B'
$old095='9621A2054E2BBC2F72414CBEBD32B2D4AB3C211A24DC9C2D042B4F879A5F9C91'
$old096='EC764742720A033121765250660C09D175E896C089C0F75B5415C0784B7015F8'
$old097='FFEE2C2CE0D17A66041D8E8886006AF81053EC6079E0C0B0CDAD5D2D72E36571'
$old098='FBF8544C28033C3633DEAD352EB42787FA720C7DD9A70C0CD0BC51A37258499A'
$old099='A29C445D18F62900149CDA0E3BA33C477619B33F6316C5C850243A681C967BCE'
$old0910='5FDEB510FEEDAC43EDE6846FC99A3531288C2F14089AE219EFD8EA867232995E'
$old0911='6CF3E0C66E62BD14CD7C2DAC4F95174365A9D6D1CD5FFC075BCA473C8CD31602'
$old0912='3AB6A7D41AD889C50B180557AB1E7352A657F403D61FC8C107133E2A679E98FF'
$old0913='DCADE81AAB0F59D8DD5714BE457DE59AD79ED81C0538E52AABDB2EB6B6E132DF'
$old0914='EFE625DF40D3960EC9D89D074B22DB5955EBBBBE9D2AE1E630C9DA238A918D2C'
$old0915='F8A0534E838B562E522157B7282207383919AB8C63A9F26B2D3A326CC9B83B0B'
$hash='54F2D637A9BE87E367F28E6834D0A3B24FFA4A5F855B1736C2CC417233C2FD30'
$old0987='4FF6E6A80A9DA6BAE166637971061A165032608123DF2211C35D90D275F7E17B'
$old0986='737569040E04B6E78A6446071E6AD96226D43474D464EDC840218359B4694585'
$old0985='12B1BED1A084F446766DC7BF7CB0A112B877119A447BF1DD76CC7C0697F6DA81'
$old0984='B03BCD143A9B8FC204E3D984D3C2D39E0B2B4DA7053D9B23D5984003C1485617'
$old0983='465725CED423F1E638DEA507CCF3996546D5C51173F2574B17D4BBCF511BA8B7'
$old0982='EF07DD0E26EF0B90E86061134F13A2908DE0FF258EADDAD13E4E5B54841D49AE'
$old0981='A696FBF172E466A74B6C123DF7DF0C2F12EEBB6CFF6EF38C3113A1328D312850'
$old0980='2A0670F18A284E6F8212C1A13E59A8B3EDF9B1F00A9102237067E569B8F40F04'
$old0979='BB36D44F447243ED687F2219036DBD7F24A47669D7D2365D4E5DB71E9DCC5C0E'
$old0978='1A49EEB0C67B4FDDC626A0335BCCAF1D266BA21C280639A48342D700E0C3DF28'
$old0977='8B63BCC87BDF7B97A0C1906DE9B854A7481232F94903EBF53AE2001C0AF7D636'
$old0976='6F537BB7ADA98E8FF890AFE2EB8CE28094FD7515AE4ABF0ACF62DC572A63417C'
$old0975='FB24A8F3BB490453123A06202B56F055E1B901DF1C993A56D8DF709AD3212879'
$old0974='84DD8F0315E4DB10AA6118534AC9D1558522F3A5D9122E4AC1DFE66475677ECE'
$old0973='28D83F9C4BAA73CC2015FCFAA94373A87E0C7733E8696DEEE4D34F3779663BD9'
$old0971='66BFB73F4400FDF3D564B44F33898D5E0FC1131819CAC2B9291E0D894C58D51F'
$old0970='6C0E520B769C6394736692DD9BF59C2355E82DA0C9976154D7F8176F77427E22'
$old0969='337DBCBB63BF8901723C4F9FDDC1D8EEA546CB403DA2F3D14FB5473485873BB9'
$old0968='3EAF03172998A3E72954F78088D406F61F89138E5D2362FCE794A0C1D95DA8DD'
$old0967='ACD8430129350C801A954EBEF85992C20948025AE28419AAFE5549D41CB87D1C'
$old0966='81F7CF17205E7F46EB89169FDBD1FB1E152E3078EC959BA6EB8CC19F107B6DEE'
$old0965='93EB827A6B896F705CDF0FF18C82E9B5E0D5F21875BDAD0E5AD2F70D27D41A43'
$old0964='AE05649426B8CADC8D13BAD23F5EB5F45B4594EBE86F9BDC140C377A36774D62'
$old0963='07A018CAC8D111D5369F54C726BEAEABA098382C0C97D107A02B197E2DD872B2'
$old0962='C6FD1D1C6D5A35259D65393B354F06EFAE66CABC3C2218E070AB7F22FB09AB1C'
$old0961='F11A67F39A659A4D29EF0EC2AE3AE27360C480A12B793ACCB2C1A3F147BD9091'
$old0960='A398CC73AF6370E4EE4CB3E5CA3DBB7EF8D2E453A30ACAA3A13326B5C693A854'
$old0959='99389C8E79741A74D18DB076A990A23B8C434930D0A09DE32A6BFC03F6B91EA4'
$old0958='3947ED9558FCF7BDF5EF5E55F1BDA974805EC1909757B6C5C2A2458C0076998F'
$old0957='F27EC08FDF4D3C296297D6A366FB86A600E4A3B1BC973641F7942D76F735A471'
$old0956='A9CCF70F4B6DD51E006F7311675F0FBC17FF036D19A867EA6E8CDCA4A272841A'
$old0955='B7E5D028CC4443107C21DB8C45804B18F02D909315890F0AC8FF7FDA5AF6F7D9'
$old0954='D85C33F27B39A9D9E19C3E03FA4460D32AEE1D04FF9E9C599E14054D2C9004DB'
$old0953='179B0A127A14357FE59CE3165527D8F764B912A80A40414DCD6767A810FD5211'
$old0952='B126ABB0D82C435F5E105C3370A7EBA81F907A4E2BC981FA36E567A59C62AE4C'
$old0951='7E4EC6897156A76601D6A6546AE3609323AF61E60EDB8B10815D8B6B4556BA5B'
$old0950='65B3503050D9A1E8AE68780FF5F763811581A11429EE4C0FF88D497324821614'
$old0949='77FA545881194C4AA932159376B37B1A50FDA75644FF475B4EB1CC93C422CC31'
$old0948='C6ED187F1E469601CD0AE4A9AAA16F186E794B24B6FC2C8C9BAB794A3334A71E'
$old0947='A644F421DC523CD80804BF3A232894023EF7FD219B1CF719A0C7F7BCDABE7CFD'
$old0946='7C6806634A52CC8A41F6B73AB9F8A716B55FE16C30EE1200C54068F41250D514'
$old0945='01AAC22940A859F85B9BFBF85316059F07E9E0C34A3FEB2909B914A12C574678'
$old0944='62A3FDAD9C56FA8222CCFA2AAA336CC88F742D6374559181210D871AC843D72E'
$old0943='F641CDE0F309545D5749CB491A8E8E41FE52ABE564D1CAEEB2ACF756BF743247'
$old0942='F3C683FD1E38A6E8EC953B08C34AB4336093A7B01BABE24992667F593933121F'
$old0941='EB65EA72AAEB9C1851A3F82D2C6E975ACEC5F2448A001C39228F12E480DAE1CB'
$old0940='7583DE4A07FB2FFC85125BE3E0B09EDB8E4377D22177E5E972A94D2B64016CCA'
$old0939='58D6A89462373312C63CB67DF6FA44718DF305CE861A2CBE7156328BCEF8DECD'
$old0938='170DAB4E35849A763928CCAE69C55AB5C59604D44A2E71E263C4B12EB9C90BAF'
$old0937='7873B0DA826A0E6E6DF7D20E91D9813DF8368A2B7CCCA64B2419EFA6DCEFEA9B'
$old0936='397DF9CE5AC14CC7D64FE3205E63AF5043C6A3E14EFA61BC19DFE9FA9B47E111'
$old0935='401A2A962CC9BC58FD8185B53B125DCE39DAC67F70E150A18DFA0C93263127D0'
$old0933='73FBC652975D9AA8C3342D0C331B0F49A5224445D0EFCC7AC9A4709B37F77B13'
$old0934='1228A270C8A1C78A426263043A5305DF141944D979DC81DCB49FB2027AE1B9B9'
$old0932='FB348B4C0B9027755DD1E3C318E44EE47E437A73C2D41F4072E03A3B102CDDFD'
$old0931='DC00613241BE89DD6F5C5F0A216A9A64BD4A940AD1D4AD57210DEABE56C03C5B'
$old0930='02AEFD717ACD1E95C9D0A2D334A149978FA69CA1C158D22B61A2E1CA0C139DEC'
$old0929='D6FB137BC9901F4F01BDB11626A693ED0DA0CC8ED4307998B4C79502D581BF32'
$old0928='27C0C7B5AE503EC54E304DDFA3BA2DC45152C518955E4E0E16FE602D8B1FE699'
$old0927='012F87292A56114D17E4767BBB4AA5BDE5EBDFCE0BF061435C8606EE95B6A97A'
$old0926='B242C64059CFE15928498D9385D0E5EC1DEAA6AEDC51FCF818AEA6678F6016F6'
$old0925='5D796F69636800000298CD0C62EAC7782911392A622749EC2B5F2E517E61C4BC'
$old0924='0DDDE90CB380936C368ADE9C5AC4A53FC56B421FE0C98C6D2D088B613B70A3C5'
$old0923='0846CD27FB6AA837504942211872CE0542A293D6B340475CEFD905CD4F111548'
$old0922='F6CA0774D29A3431EEAF75C0C58649D195CFC1A279539E961329EA6C9BB43734'
$old0921='926B8E9AA7CB7E0E7A3CE45952B26B25B314AB458A8F0D3EAD939855B37B2062'
$old0920='076BECCB19BD79F85162EF0770EEEC207E768ED3B0CD53F64DC8AF9204C6A8BD'
$old0919='155E3A8D2A5250F539B22D4D264131CFFDCF77C98DB4E2C4AC56696E23005E05'
$old0918='523657D48EFA38F7F52E785FE9D0C2B187252EF5727FC2AD6C2C01C5445B78E0'
$old0917='EA3EE2205421938E8E6B964423D5B4BF5AEDD3D1079CD80A1453901CEB81E00F'
$old0916='3765609CF1D36B96EF361782400333464DCAE47CC537FF6A7AE6BBFCB5D74181'
$text=@('[Mod]','Id=SAN14CE.CourtView','File=SAN14_CourtView.dll','Enabled=1','CoreABI=65536','') -join [Environment]::NewLine
$bytes=[Text.Encoding]::ASCII.GetBytes($text)
$id=[BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($bytes)).Replace('-','')
$a=Get-CourtHash $dll
$b=Get-CourtHash $ini
$game=Get-Process -Name SAN14CE_KO -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq (Join-Path $root $exe)}|Select-Object -First 1
$standaloneFlag=Join-Path $root 'SAN14Mods/CourtStandalone.flag'
$runtime= [ordered]@{
    'SAN14Mods/Core/SAN14_ModCore.dll'='C01A6419F4CE798917068D84AC614055E2246B0BB5C13C642DA7937321B4E337'
    'SAN14Mods/Core/SAN14_Notice.dll'='ABF342CF29FCF2C3B4DC7F3D2D4B9D46EDA5AB5723AB1E55C57C658C9488CE8F'
    'SAN14Mods/resolvers/SAN14_Resolver_CEKO.dll'='C83CE6FC079D4E7633938059D8054B978C5A25ACE2B2FB7284CB1F1794D9D813'
    'SAN14Mods/resolvers/SAN14_Resolver_IP01.dll'='C83CE6FC079D4E7633938059D8054B978C5A25ACE2B2FB7284CB1F1794D9D813'
    'SAN14_Layout.dll'='791B46A880D829774416A9F469ABAA3CF7607486C2883DCA4DB1175BB7F6C00F'
    'dxgi.dll'='653AAAEA26842224533EC31D590562712EDE9785ED2FE418BE2AE85FB5974C8F'
}
$layout='SAN14_Layout.dll'
$lp=Join-Path $root $layout
$lf=Join-Path $root 'SAN14Mods/CourtLayout.flag'
$lh=$runtime[$layout]
$trialLayout='85EE35E200FDC308A898A3F70B79BFF4D0BAD2C81589F9BEC83BF89ECA924773'
$layout193='7E886A875986CC4D75D66FD8469E5AE44899049071639464CA1ACAD04A94F226'
$supportedLayout=@($lh,$trialLayout,$layout193)
function Show-TrialLayout {
    Write-Host 'Layout 추가 버전 감지. 기존 파일 유지. 실제 호환 여부는 게임에서 임면 → 관직으로 확인해 주세요.'
}
$notice='SAN14Mods/Core/SAN14_Notice.dll'
$noticeR43='D05AC6255663A232C27A59973FBA5337E3208CB5D7D8A3DA03FA864867F6E24D'
$statePath=Join-Path $root '.san14ce_compat_r3/state.xml'
$hasState=Test-Path -LiteralPath $statePath -PathType Leaf
$hasLoader=Test-Path -LiteralPath (Join-Path $root 'SAN14_Loader.dll') -PathType Leaf
$hasFlag=Test-Path -LiteralPath $standaloneFlag -PathType Leaf
$ownedFlag=$false
$flagText=''
if($hasFlag){
    $flagText=[IO.File]::ReadAllText($standaloneFlag)
    $ownedFlag=$flagText -cmatch '\ACourt09(7[4-9]|8[0-8])\z'
}
function Test-OtherRegistration {
    if(!(Test-Path -LiteralPath $mods)){return $false}
    foreach($entry in (Get-ChildItem -LiteralPath $mods -Force)){
        if($entry.PSIsContainer -or ($entry.Extension -eq '.ini' -and $entry.Name -ne 'CourtView.ini')){return $true}
    }
    return $false
}
function Test-R43Record {
    if(!$hasState){return $false}
    try{
        $doc=New-Object System.Xml.XmlDocument
        $doc.XmlResolver=$null
        $settings=New-Object System.Xml.XmlReaderSettings
        $settings.DtdProcessing=[Xml.DtdProcessing]::Prohibit
        $settings.MaxCharactersInDocument=4194304
        $reader=[Xml.XmlReader]::Create($statePath,$settings)
        try{$doc.Load($reader)}finally{$reader.Dispose()}
        $record=$doc.DocumentElement
        if($record.Name -ne 'SAN14Compat' -or $record.GetAttribute('installer') -notmatch '^R43([.]|$)'){return $false}
        foreach($e in $record.SelectNodes('Files/File')){
            if($e.GetAttribute('path').Replace('\','/') -eq $notice -and $e.GetAttribute('after') -in @($noticeR43,$runtime[$notice])){return $true}
        }
    }catch{Write-Warning '통합패치 기록 확인 실패. 기존 공용 파일을 보존합니다.'}
    return $false
}
$migrate=$false
$noticeHash='-'
if($hasFlag){
    $noticeHash=Get-CourtHash (Join-Path $root $notice)
    $sharedEvidence=$hasLoader -or (Test-OtherRegistration)
    $migrate=$ownedFlag -and ((Test-R43Record) -or ($noticeHash -eq $noticeR43 -and $sharedEvidence))
}
$portable=$hasFlag -and !$migrate
function Complete-CourtMigration {
    if(!$migrate){return}
    if([IO.File]::ReadAllText($standaloneFlag) -cne $flagText){throw '독립 설치 표시가 변경되어 보존했습니다. 설치 상태를 다시 확인하세요.'}
    [IO.File]::Delete($standaloneFlag)
    Write-Host '통합패치 구성 확인. 독립 설치 표시를 정리하고 공용 파일을 유지했습니다.'
}
$core=Test-Path -LiteralPath (Join-Path $root 'SAN14Mods/Core/SAN14_ModCore.dll')
$cleanInstall=(!$core -and !$portable -and $Action -eq 'Install')
if($Action -eq 'Check'){
    if($migrate){Write-Host '통합패치와 기존 독립 설치 기록이 함께 있습니다. 게임을 종료하고 Install.cmd를 실행하세요.'}
    if($portable){Write-Host '독립 실행 시험 모드. 관제기록은 수동 복원.'}

    if($a -in @($older,$prior,$old030,$old040,$old041,$old042,$old050,$old051,$old052,$old053,$old054,$old060,$old061,$old070,$old080,$old081,$old082,$old083,$old084,$old085,$old086,$old087,$old088,$old089,$old090,$old091,$old092,$old093,$old094,$old095,$old096,$old097,$old098,$old099,$old0910,$old0911,$old0912,$old0913,$old0914,$old0915,$old0916,$old0917,$old0918,$old0919,$old0920,$old0921,$old0922,$old0923,$old0924,$old0925,$old0926,$old0927,$old0928,$old0929,$old0930,$old0931,$old0932,$old0933,$old0934,$old0935,$old0936,$old0937,$old0938,$old0939,$old0940,$old0941,$old0942,$old0943,$old0944,$old0945,$old0946,$old0947,$old0948,$old0949,$old0950,$old0951,$old0952,$old0953,$old0954,$old0955,$old0956,$old0957,$old0958,$old0959,$old0960,$old0961,$old0962,$old0963,$old0964,$old0965,$old0966,$old0967,$old0968,$old0969,$old0970,$old0971,$old0973,$old0974,$old0975,$old0976,$old0977,$old0978,$old0979,$old0980,$old0981,$old0982,$old0983,$old0984,$old0985,$old0986,$old0987)){Write-Host '이전 버전 설치됨. 게임 종료 후 Install.cmd로 갱신해 줘.';return}
    if($a -ne $hash -or $b -ne $id){Write-Host '한·위·촉·오 모듈 또는 등록 파일 없음 / 다른 버전';return}
    if((Get-CourtHash $lp) -eq '-'){throw 'SAN14_Layout.dll 누락. Install.cmd를 다시 실행하세요.'}
    $checkedLayout=Get-CourtHash $lp
    if($checkedLayout -eq $trialLayout){Show-TrialLayout}
    if($checkedLayout -notin $supportedLayout){throw 'SAN14_Layout.dll 버전 불일치. 기존 파일을 유지했습니다.'}
    Write-Host '0.9.88 설치 확인 | 모듈과 등록 파일 일치'
    Write-Host '관제 진단은 배포 폴더의 Diagnostics.cmd로 확인해.'
    $s=@()

    if($game){
        if(!(@($game.Modules | Where-Object {$_.FileName -eq $dll}).Count)){Write-Host '현재 게임에 모듈이 로드되지 않았어.';return}
        Write-Host '모듈 로드 확인'
    }
    if([IO.File]::Exists($log)){
        $since=if($game){$game.StartTime.ToString('yyyy-MM-dd HH:mm:ss')}else{''}
        $first=New-Object 'System.Collections.Generic.List[string]'
        $tail=New-Object 'System.Collections.Generic.Queue[string]'
        $logPid='';$stream=$null;$reader=$null
        try{
            $stream=[IO.File]::Open($log,'Open','Read',([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
            $reader=[IO.StreamReader]::new($stream,[Text.Encoding]::UTF8)
            while($null -ne ($line=$reader.ReadLine())){
                if($line.Contains(' court-init-v') -and $line -match '^(.{19}) pid=(\d+) court-init-v(\d+)\b'){
                    if($game -and ($Matches[2] -ne $game.Id -or [string]::CompareOrdinal($Matches[1],$since) -lt 0)){continue}
                    $first.Clear();$tail.Clear()
                    $logPid=if($Matches[3] -eq '0988'){$Matches[2]}else{''}
                }
                if(!$logPid -or !$line.Contains("pid=$logPid ")){continue}
                if($first.Count -lt 120){$first.Add($line)}
                else{if($tail.Count -ge 1500){[void]$tail.Dequeue()};$tail.Enqueue($line)}
            }
            $s=$first.ToArray()+$tail.ToArray()
        }catch{Write-Host '실행 로그 확인 불가. 다른 프로그램에서 사용 중인지 확인해.';return}
        finally{if($reader){$reader.Dispose()};if($stream){$stream.Dispose()}}
    }
    if(!$s.Count){Write-Host '실행 확인 대기 | 게임을 실행한 뒤 임면 → 관직에서 확인해.';return}
    if(!$game){Write-Host "게임 종료 상태 | 최근 실행 $($s[0].Substring(0,19))"}
    $s|Select-String 'court-save-'|Select-Object -Last 2|ForEach-Object {Write-Host $_.Line}
    $recentCourt=@($s|Where-Object {$_ -match '(shu|wei|wu|han)-roster '}|Select-Object -Last 1)
    $isHan=($recentCourt.Count -gt 0 -and $recentCourt[0].Contains('han-roster '))
    $isShu=($recentCourt.Count -gt 0 -and $recentCourt[0].Contains('shu-roster '))
    if ($isHan -or $isShu) {
        if ($s -match 'han-absence-ready') { Write-Host '한 삼공·촉한 승상부 부재 완화 | 개발·치안 연결됨' }
        elseif ($s -match 'han-absence-stock') { Write-Host '한 삼공·촉한 승상부 부재 완화 미연결 | 원작 계산 유지' }
        foreach ($part in 'development','order') {
            $row=@($s | Where-Object { $_.Contains("han-absence calc=$part ") } | Select-Object -Last 1)
            if ($row.Count -and $row[0] -match 'person=(\d+) seats=(\d+) relief=(\d+) normal=(\d+) stock=(\d+) adjusted=(\d+)'){
                $label=if($part -eq 'order'){'치안'}else{'개발'}
                Write-Host "$label 계산 | 무장 $($Matches[1]) | 삼공 $($Matches[2])/15 | 감점 $($Matches[3])% 완화 | 능력 반영값 $($Matches[5]) → $($Matches[6])"
            }
        }
    }
    $isWu=($recentCourt.Count -gt 0 -and $recentCourt[0].Contains('wu-roster '))
    foreach($item in @(


        @{key='wu-recovery';tag='wu-recovery';label='승상부 부상 회복 확률'}
    )){
        $name=$item.label
        if($s -match ($item.key+'-ready')){Write-Host "$name 연결 확인"}
        elseif($s -match ($item.key+'-unavailable')){Write-Host "$name 미연결"}
        $events=@($s|Where-Object {$_.Contains($item.tag+' path=')})
        foreach($branch in 'battle','panel','estimate','0','1'){
            $entry=@($events|Where-Object {$_.Contains("path=$branch ")}|Select-Object -Last 1)
            if($entry.Count -and $entry[0] -match 'person=(\d+) pct=(\d+) base=([\d.]+) result=([\d.]+)'){
                $type=@{'panel'='화면';'battle'='전투';'estimate'='추산';'0'='회복 판정 1';'1'='회복 판정 2'}[$branch]
                Write-Host "$name | $type | 무장 $($Matches[1]) | +$($Matches[2])% | $($Matches[3]) → $($Matches[4])"
            }
        }
    }
    foreach($part in @(
        @{k='payroll';title='월 봉록과 개성 보정'},
        @{k='council-orders';title='구경 명령서'},
        @{k='wei-intel';title='조위 첩보·정찰 군정 획득'},
        @{k='shu-march';title='촉한 기동력 (전투·수송 분리)'},
        @{k='command-attack';title='개부 공격'}
    )){
        if($s -match ($part.k+'-ready')){Write-Host ($part.title+' 연결 확인')}
        elseif($s -match ($part.k+'-stock')){Write-Host ($part.title+' 미연결 | 원작 계산 유지')}
    }
    foreach($e in $s){
       if($e -match 'shu-march (AI|player) (transport|troops) bp=(\d+) before-season=([\d.]+) court=([\d.]+)'){
          $camp=if($Matches[1] -eq 'AI'){'AI'}else{'플레이어'}
          $unit=if($Matches[2] -eq 'transport'){'수송대'}else{'전투부대'}
          Write-Host "$camp $unit 첫 관측 | 계절 보정 전 $($Matches[4]) → $($Matches[5]) (+$([int]$Matches[3]/100)%)"
       }
    }
    if($s -match 'wu-defense-ready'){Write-Host '개부 방어 연결 확인'}
    elseif($s -match 'wu-defense-unavailable'){Write-Host '개부 방어 미연결'}
    foreach($e in @($s|Where-Object {$_ -match 'field-command |command-plan |strategy-plan '}|Select-Object -Last 14)){
        if($e -match 'command-plan base=(\d+) radius=(\d+) army=(\d+) admin=(\d+) eff=(\d+)'){
            Write-Host "개부 출진 시 | 지휘 $($Matches[2])칸 · 운영 $($Matches[5])% · 군무 $($Matches[3])% · 행정 $($Matches[4])%"
        }elseif($e -match 'strategy-plan bp=(\d+)'){Write-Host "촉한 승상부 | 전투 기동력 +$([int]$Matches[1]/100)%"}
        elseif($e -match 'field-command (AI|player) (attack|defense) (chief|ally) eff=(\d+) range=(\d+) dist=(\d+) bp=(\d+) base=([\d.]+) result=([\d.]+)'){
            Write-Host "야전 지휘 | $($Matches[1]) $($Matches[2]) · 거리 $($Matches[6])/$($Matches[5])칸 · +$([int]$Matches[7]/100)% · $($Matches[8]) → $($Matches[9])"
        }
    }
    if($s -match 'marquis-column-ready'){Write-Host '세력일람 작위 열 연결 확인'}
    if($s -match 'marquis-(label|column)-original'){Write-Host '일부 작위 표시는 원작 유지. 해당 화면 로그를 확인해 줘.'}
    if($s -match 'marquis-title raw=[4-8]'){Write-Host '주자사~대사마의 후 표시 요청 확인'}
    if($s -match 'rank-access-ready'){Write-Host '모드 작위 명령 판정 연결 확인'}
    if($s -match 'rank-access-original'){Write-Host '작위 판정 연결 실패 | 원작 조건 유지'}
    if($s -match 'rank-hud-ready'){Write-Host '출정 메뉴 갱신 연결 확인'}
    if($s -match 'rank-hud-stock'){Write-Host '출정 메뉴는 원작 갱신 주기 사용'}
    if($s -match 'rank-list-ready'){Write-Host '정보 → 기타 → 작위 연결 확인'}
    if($s -match 'rank-list-original'){Write-Host '원작 작위일람 유지'}
    if($s -match 'rank-list-five-(shu|wei|common)'){Write-Host '작위일람 5단계 표시 요청 확인'}
    $paths=@{'area'='포위점령';'enclose'='포위점령';'attack'='공격요청';'surrender'='항복권고';'expedition'='출정';'command'='지휘무장수';'ai'='AI 작위 조건';'hire'='고용 상한';'research'='방책연구';'research-ui'='방책연구 상한'}
    $tiers=@('없음','후','공','왕','황제')
    if($s -match 'city-ranks date=\d+ mode=opening'){Write-Host '새 시나리오 시작 작위 확인'}
    if($s -match 'city-ranks date=\d+ mode=active'){Write-Host '모든 일반 세력 도시 수 판정 확인'}
    foreach($item in ($s|Where-Object {$_ -match 'city-rank owner='}|Select-Object -Last 12)){
        if($item -match 'city-rank owner=(ai|player) force=(\d+) ruler=(\d+) cities=(\d+) tier=([1-3]) date=(\d+)'){
            Write-Host "도시 승작 판정 | $($Matches[1]) 군주 $($Matches[3]) / 도시 $($Matches[4])곳 / $($tiers[[int]$Matches[5]])"
        }
    }
    foreach($item in ($s|Where-Object {$_ -match 'rank-check path='}|Select-Object -Last 12)){
        if($item -match 'path=([\w-]+) tier=([0-4]) reference=(\d+)'){
            Write-Host "작위 판정 사례 | $($tiers[[int]$Matches[2]]) / $($paths[$Matches[1]])"
        }
    }
    if($s -match 'loyalty-ready'){Write-Host '원작 충성도 계산 연결 확인'}
    if($s -match 'loyalty-unsupported|loyalty-prepare-rejected'){Write-Host '충성도 계산 확인 실패 | 임명 취소 기록을 확인해.'}
    if($s -match 'loyalty-revert-failed'){Write-Host '충성도 복원 오류 | 게임 저장 전 무장 정보를 확인해.'}
    $lastLoyal=@($s|Where-Object {$_ -match 'court-loyalty person='}|Select-Object -Last 1)
    if($lastLoyal.Count -and $lastLoyal[0] -match 'person=(\d+) rank=(\d+)->(\d+) raw=(\d+)->(\d+)'){
        Write-Host "최근 인사 | 무장 $($Matches[1]) | 등급 $($Matches[2]) → $($Matches[3]) | 기본 충성 $($Matches[4]) → $($Matches[5])"
    }
    foreach($kind in 'policy','food'){
        $label=if($kind -eq 'policy'){'시정 코스트 상한'}else{'모든 출진부대 병량 소비'}
        if($s -match "secretariat-$kind-ready"){Write-Host "상서대 $label 연결 확인"}
        if($s -match "secretariat-$kind-stock"){Write-Host "상서대 $label 미연결 | 기존 계산 유지"}
        $calc=@($s|Where-Object {$_ -match "secretariat-$kind level="}|Select-Object -Last 1)
        if($calc.Count -and $calc[0] -match 'level=(\d+) base=(\d+) result=(\d+)'){
            Write-Host "$label 계산 사례 | $($Matches[1])단계 | $($Matches[2]) → $($Matches[3])"
        }
    }
    $start=@($s|Where-Object {$_ -match 'scenario-(auto |save-manual|original-ruler|roster-unavailable|staff-invalid|board-changed)'}|Select-Object -Last 1)
    if($start.Count){
        if($start[0] -match 'scenario-auto ruler=(\d+) tier=(\d+) open=(\d+) people=(\d+) assigned=(\d+)'){
            $ranks=@('작위 없음','후','공','왕','황제')
            Write-Host "시나리오 자동임명 완료 | $($ranks[[int]$Matches[2]]) | 개방 $($Matches[3])석 | 무장 $($Matches[4])명 중 $($Matches[5])명 임명"
        }elseif($start[0] -match 'scenario-save-manual'){Write-Host '기존 세이브를 불러왔어. 이어갈 관제 기록을 직접 선택해 줘.'}
        elseif($start[0] -match 'scenario-original-ruler'){Write-Host '해당 군주는 원작 관제를 사용해.'}
        else{Write-Host "시나리오 자동임명 보류 | $($start[0])"}
        $s=@($s|Where-Object {$_ -notmatch '(shu|wei|wu|han)-roster ' -or [string]::CompareOrdinal($_.Substring(0,19),$start[0].Substring(0,19)) -ge 0})
    }elseif($s -match 'scenario-monitor-ready'){Write-Host 'R43 시나리오 시작 신호 대기 중'}
    else{Write-Host '시나리오 시작 확인 대기 | R43 논공 모듈을 확인해 줘.'}
    if($s -match 'bureau-effects-ready'){
        Write-Host '관부 능력 보정 연결 확인 | 개부는 출진한 장군의 지휘 범위로 계산'
        $names=@('승상부','삼공·구경','상서대','구경','군부','개부')
        if($isHan){ $names[1]='삼공'; $names[5]='개부' }
        $stats=@('지력','정치','정치','정치','','통솔')
        $latest=@{}
        foreach($row in $s){
            if($row -match 'scenario-save-manual|scenario-original-ruler|wei-roster '){$latest=@{}}
            if($row -match 'court-buff tab=([01235]) filled=(\d+) seats=(\d+) chief=(\d+) level=(\d+)'){
                $t=[int]$Matches[1]
                $grade=$Matches[5]
                if(($isHan -and $t -eq 0)){continue}
                if($isShu -and $t -eq 0){
                    $latest[0]="승상부 충원 $($Matches[2])/$($Matches[3]) | 부재 감점 $([int]$grade*2)% 완화"
                    continue
                }
                $suffix=''
                $latest[$t]="$($names[$t]) 충원 $($Matches[2])/$($Matches[3]) | $($stats[$t]) +$grade$suffix"
            }
        }
        foreach($t in 0,5,1,2,3){if($latest.ContainsKey($t)){Write-Host $latest[$t]}}
        $attributes=@{'lead'='통솔';'intelligence'='지력';'politics'='정치'}
        foreach($k in 'lead','intelligence','politics'){
            $lastStat=@($s|Where-Object {$_ -match "bureau-$k "}|Select-Object -Last 1)
            if($lastStat.Count -and $lastStat[0] -match 'bureau-\w+ person=(\d+) bonus=(\d+)'){
               Write-Host "$($attributes[$k]) 계산 확인 | 무장 $($Matches[1]) | 가산 +$($Matches[2])"
            }
        }
        $sortie=@($s|Where-Object {$_ -match 'bureau-morale '}|Select-Object -Last 1)
        if($sortie.Count -and $sortie[0] -match 'bureau-morale person=(\d+) bonus=(\d+) source=(\d+) result=(\d+)'){
           Write-Host "출진 사기 계산 확인 | 무장 $($Matches[1]) | 가산 +$($Matches[2]) | 도시 $($Matches[3]) → 부대 $($Matches[4])"
        }
    }elseif($s -match 'bureau-effects-unavailable'){Write-Host '관부 효과 미연결 | 원작 계산 유지'}
    $lastRoute=@($s|Where-Object {$_ -match 'court-route '}|Select-Object -Last 1)
    if($lastRoute.Count -and $lastRoute[0] -match 'selected=0'){Write-Host "마지막 선택은 원작 화면으로 연결 | $($lastRoute[0])"}
    $book=@($s|Where-Object {$_ -match '(shu|wei|wu|han)-roster '}|Select-Object -Last 1)
    if($book.Count -and $book[0] -match 'ruler=(\d+) native=(\d+) floor=(\d+) cities=(\d+) tier=(\d+) open=(\d+) people=(\d+) filled=(\d+) ready=1'){
        $title=@('작위 없음','후','공','왕','황제')
        $native=@('미정','황제','왕','공','대사마','대장군','중랑장','주목','주자사','작위 없음','천공장군','후작','제독')
        $name=@{'952'='유비';'945'='유선';'943'='유선(劉璿)';'959'='유봉';'924'='유영';'964'='유리';'941'='유심';'499'='조안민';'500'='조우';'502'='조화';'504'='조희';'505'='조휴';'506'='조훈';'509'='조헌';'510'='조앙';'511'='조홍';'514'='조순';'515'='조창';'516'='조식';'517'='조진';'518'='조인';'520'='조절';'522'='조상';'523'='조충';'528'='조표';'531'='조웅';'533'='조림';'521'='조조';'526'='조비';'501'='조예';'529'='조방';'530'='조모';'503'='조환';'344'='사마의';'346'='사마사';'348'='사마소';'540'='손이';'541'='손일';'542'='손화';'543'='손하';'544'='손환';'546'='손환';'548'='손휴';'549'='손광';'550'='손흠';'551'='손견';'553'='손권';'554'='손호';'555'='손교';'557'='손책';'558'='손씨';'560'='손수';'561'='손준';'562'='손소';'564'='손송';'565'='손상향';'566'='손진';'567'='손정';'569'='손침';'570'='손등';'571'='손패';'572'='손분';'573'='손분';'574'='손보';'575'='손유';'576'='손익';'577'='손려';'578'='손량';'580'='손노육';'581'='손랑';'582'='손노반'}[$Matches[1]]
        $old=if([int]$Matches[2] -lt $native.Count){$native[[int]$Matches[2]]}else{'기타'}
        if(!$name){$name="한 관제 군주 #$($Matches[1])"}
        $capacity=100
        Write-Host "$name | 현재 원작 $old | 모드 시작 $($title[[int]$Matches[3]]) | 도시 $($Matches[4])곳 | 현재 $($title[[int]$Matches[5]]) | 개방 $($Matches[6])/$capacity | 무장 $($Matches[7])명 | 재임 $($Matches[8])석"
        if($book[0] -match 'ratings=(\d+) employed=(\d+)'){ Write-Host "자동임명 능력치 확인 $($Matches[1])명 | 재임 무장 $($Matches[2])명" }
    }elseif($book.Count){Write-Host '세력 정보 읽기 실패. 변경 잠금 상태야.'}
    if($s -match '(shu|wei|wu|han)-action .*result=0'){Write-Host '취소되거나 실패한 요청이 있어. 로그를 확인해 줘.'}
    if($s -match 'r43-scenario-editor-chain-ok'){Write-Host 'AI 교정 19.3 시나리오 편집기와 관제 메뉴 연결 확인'}
    elseif($s -match 'r43-domestic-talent-chain-ok'){Write-Host 'R43 22번 내정 인재 배치와 관직 모드 연결 확인'}
    elseif($s -match 'r43-talent-disabled-native-ok'){Write-Host '22번 미등록 또는 꺼짐. 원작 메뉴와 관직 모드 연결 확인'}
    elseif($s -match 'r43-menu-route-not-confirmed|r43-talent-timeout|menu-owner-unrecognized'){Write-Host '기존 임명 메뉴 연결을 확인하지 못해 관제 연결 보류'}
    elseif($s -match 'r43-wait-for-domestic-talent'){Write-Host 'R43 22번 초기화 대기 중'}
    $rankScenes=@($s|Where-Object {$_ -match 'native-rank-scene-skipped '})
    if($s -match 'native-rank-pass-through'){Write-Host '기존 연출 모듈과의 호환 확인 실패. 원작 승작 연출 유지 중.'}
    elseif($s -match 'native-rank-filter-ready' -or $rankScenes.Count){
        Write-Host "원작 승작 연출 필터 작동 | 현재 로그에서 생략 $($rankScenes.Count)회"
        if($rankScenes.Count){Write-Host $rankScenes[-1]}
    }else{Write-Host '원작 승작 연출 필터 등록 미확인'}
    if($s -match 'person-title-(draw|format)-error'){Write-Host '무장 정보 관직명 표시 오류가 기록됐어.'}
    elseif($s -match 'person-title-dual-set'){Write-Host '무장 정보에 겸직명 전달 완료'}
    elseif($s -match 'person-title-set'){Write-Host '무장 정보에 관직명 전달 완료'}
    elseif($s -match 'person-title-r43-ready'){Write-Host '무장 정보 연결 완료 | R43 개성 9개 표시 유지'}
    elseif($s -match 'person-title-native-ready'){Write-Host '무장 정보 연결 완료'}
    elseif($s -match 'person-title-original-retained'){Write-Host '무장 정보 연결 미확인 | 원작 관직명 유지'}
    if($s -match 'directory-open-readonly'){Write-Host '관직일람 조회 화면 연결 확인'}
    elseif($s -match 'directory-stock'){Write-Host '관직일람 연결 불가 | 원작 유지'}
    if($s -match 'office-priority-applied'){Write-Host '후보 위계 정렬값 전달 확인'}
    if($s -match 'office-priority-incomplete'){Write-Host '후보 정렬 연결 일부 미확인'}
    if($s -match 'ai-courts .*mode=season'){Write-Host 'AI 계절 인사 갱신 확인'}
    elseif($s -match 'ai-courts .*mode=initial'){Write-Host 'AI 관제 첫 편성 확인'}
    if($s -match 'crown-refund-failed'){Write-Host '칭제 결제 복구 오류 | 도시별 금 확인 필요'}
    if($s -match 'list-sort-ordinal'){Write-Host '무장일람 관직 위계 정렬값 전달 확인'}
    elseif($s -match 'list-sort-ready'){Write-Host '무장일람 관직 위계 정렬 연결 완료'}
    elseif($s -match 'list-sort-original-retained|list-sort-unavailable'){Write-Host '무장일람 정렬 연결 불가 | 원작 정렬 유지'}
    if($s -match 'list-title-dual-set'){Write-Host '무장일람 관직 열에 겸직명 전달 완료'}
    elseif($s -match 'list-title-set'){Write-Host '무장일람 관직 열에 모드 관직명 전달 완료'}
    elseif($s -match 'list-title-ready'){Write-Host '무장일람 관직 열 연결 완료'}
    elseif($s -match 'list-title-original-retained'){Write-Host '무장일람 관직 열 연결 불가 | 원작 표시 유지'}
    if($s -match 'command-base-original-retained'){
        Write-Host '지휘병력 연결 실패 | 원작 계산 유지'
    }elseif($s -match 'command-base-ready'){
        Write-Host '관직별 지휘병력 연결 완료'
        foreach($kind in 0,1){
            $result=@($s | Where-Object {$_ -match "office-command-base person=.+ dual=$kind "} | Select-Object -Last 1)
            if($result.Count){Write-Host "첫 지휘병력 적용 | $($result[0])"}
        }
    }
    $removed=@($s|Where-Object {$_ -match '(shu|wei|wu|han)-action type=6 .*result=1 '})
    if($removed.Count){Write-Host "모든관부 전체해임 완료 $($removed.Count)회"}
    $dismissedTab=@($s|Where-Object {$_ -match '(shu|wei|wu|han)-action type=8 .*result=1 '})
    if($dismissedTab.Count){Write-Host "선택관부 전체해임 완료 $($dismissedTab.Count)회"}
    $paid=@($s|Where-Object {$_ -match 'crown-paid '}|Select-Object -Last 1)
    if($paid.Count -and $paid[0] -match 'home=(\d+) cities=(\d+) gold=(\d+) cost=(\d+) left=(\d+)'){
        Write-Host ('최근 칭제 | 군주 도시 번호 {0} | 차감 도시 {1} | 세력 금 {2:N0} | 지출 {3:N0} | 잔액 {4:N0}' -f $Matches[1],[int]$Matches[2],[int]$Matches[3],[int]$Matches[4],[int]$Matches[5])
    }
    if($s -match 'crown-refund-failed'){Write-Host '금 복구 실패 기록이 있어. 군주 소속 도시의 잔액을 확인해 줘.'}
    $events=@($s|Where-Object {$_ -match 'court-promotion '})
    $banners=@($s|Where-Object {$_ -match 'promotion-paint-ok'})
    $enthroned=@($events|Where-Object {$_ -match ' to=4 '})
    Write-Host "모드 승작 $($events.Count-$enthroned.Count)회 / 즉위 $($enthroned.Count)회 / 알림 표시 $($banners.Count)회"
    if($s -match 'promotion-paint-failed'){Write-Host '작위 알림 표시 실패 기록이 있어.'}
    if($events.Count){Write-Host $events[-1]}
    $routed=@($s|Where-Object {$_ -match 'office-command-routed'}).Count
    $paint=@($s|Where-Object {$_ -match 'paint-ok replacement'}).Count
    $speed=@($s | Where-Object {$_ -match 'court-open roster_ms='} | Select-Object -Last 1)
    if($speed.Count -and $speed[0] -match 'roster_ms=([\d.]+) display_ms=([\d.]+) total_ms=([\d.]+) people=(\d+)'){
       Write-Host "최근 관직창 열기 $($Matches[3])ms | 무장 $($Matches[4])명 | 명부 $($Matches[1])ms | 표시 $($Matches[2])ms"
    }
    $legacy=@($s|Where-Object {$_ -match 'native-post-layout-detected'}).Count
    $end=@($s|Where-Object {$_ -match 'return-to-strategy'}).Count
    Write-Host "관직 선택 $routed / 새 화면 $paint / 닫기 $end / 원본 감지 $legacy"
    if($legacy){Write-Host '다른 군주에게는 원작 관직창이 열려.'}
    elseif($s -match 'child-create-failed|resize-failed|frame-failed|ui-timeout|no-active-game-window'){Write-Host '화면 전환 오류가 기록됐어.'}
    elseif(!($s -match 'events-ready')){Write-Host '메뉴 연결 미확인. 아래 로그를 확인해 줘.'}
    elseif(!($s -match 'native-audit-ready')){Write-Host '원본 관직창 감지 기능 미확인'}
    elseif($routed -gt 0 -and $paint -eq $routed){Write-Host '새 관직창 그리기 성공. 이번 실행에서 원본 관직창 생성 기록 없음.'}
    elseif($routed){Write-Host '새 관직창 연결 확인. 그리기 결과 대기'}
    elseif($s -match 'strategy-menu-ready'){Write-Host '전략 메뉴 진입 확인. 임면 → 관직 선택 대기'}
    else{Write-Host '새 게임이나 저장 게임에서 전략 화면으로 들어가 줘.'}
    $s|Select-Object -Last 7|ForEach-Object {Write-Host $_}
    return
}
if($game){throw '게임 종료 후 설치 또는 제거해 줘.'}
$back=$false
if($back){
    if($a -ne $hash -or $b -ne $id){throw '설치된 0.9.88만 복원할 수 있어.'}
    $hash=$old0975
}
$upgrade=$back -or ($Action -eq 'Install' -and $a -in @($older,$prior,$old030,$old040,$old041,$old042,$old050,$old051,$old052,$old053,$old054,$old060,$old061,$old070,$old080,$old081,$old082,$old083,$old084,$old085,$old086,$old087,$old088,$old089,$old090,$old091,$old092,$old093,$old094,$old095,$old096,$old097,$old098,$old099,$old0910,$old0911,$old0912,$old0913,$old0914,$old0915,$old0916,$old0917,$old0918,$old0919,$old0920,$old0921,$old0922,$old0923,$old0924,$old0925,$old0926,$old0927,$old0928,$old0929,$old0930,$old0931,$old0932,$old0933,$old0934,$old0935,$old0936,$old0937,$old0938,$old0939,$old0940,$old0941,$old0942,$old0943,$old0944,$old0945,$old0946,$old0947,$old0948,$old0949,$old0950,$old0951,$old0952,$old0953,$old0954,$old0955,$old0956,$old0957,$old0958,$old0959,$old0960,$old0961,$old0962,$old0963,$old0964,$old0965,$old0966,$old0967,$old0968,$old0969,$old0970,$old0971,$old0973,$old0974,$old0975,$old0976,$old0977,$old0978,$old0979,$old0980,$old0981,$old0982,$old0983,$old0984,$old0985,$old0986,$old0987) -and $b -eq $id)
if(!$upgrade -and (($a -ne '-' -and $a -ne $hash) -or ($b -ne '-' -and $b -ne $id))){throw '다른 버전의 모듈·설정 파일이 있어 그대로 뒀어.'}
if($back -and $portable){throw '이전 버전은 R43이 필요해.'}
if($Action -eq 'Remove') {
    if($a -notin @('-',$hash) -or $b -notin @('-',$id)){throw '다른 버전 또는 변경된 등록 파일이 있어 제거를 중단했어.'}
    $removeRuntime=$portable -and $ownedFlag -and !$hasState -and !$hasLoader -and !(Test-OtherRegistration)
    if($removeRuntime){foreach($item in $runtime.Keys){if((Get-CourtHash (Join-Path $root $item)) -ne $runtime[$item]){$removeRuntime=$false}}}
    if($b -eq $id){[IO.File]::Delete($ini)}
    if($a -eq $hash){[IO.File]::Delete($dll)}
    if(!$hasFlag -and [IO.File]::Exists($lf) -and [IO.File]::ReadAllText($lf) -eq $lh){
        if((Get-CourtHash $lp) -eq $lh -and !(Get-ChildItem -LiteralPath $mods -Force -Filter '*.ini' | Select-String -SimpleMatch $layout)){[IO.File]::Delete($lp)}
        [IO.File]::Delete($lf)
    }
    if($removeRuntime){
        foreach($item in $runtime.Keys){[IO.File]::Delete((Join-Path $root $item))}
        [IO.File]::Delete($standaloneFlag)
    }
    Complete-CourtMigration
    Write-Host '관직 화면 한·위·촉·오 모듈 제거 완료. 관제 기록과 설정은 유지했어.';return
}
$expected=@{
    'SAN14CE_KO.exe'='782CF229A56CDDE2B95399E0E7536740B3F5E96BEA702679365E4DAD061ABDCE'
    'SAN14_Layout.dll'='791B46A880D829774416A9F469ABAA3CF7607486C2883DCA4DB1175BB7F6C00F'
    'SAN14Mods\Core\SAN14_ModCore.dll'='C01A6419F4CE798917068D84AC614055E2246B0BB5C13C642DA7937321B4E337'
    # Integrated installations use ModCore and Layout. The optional officer loader is independent.
}
if(!$back){$expected['0004\EventPKCE001.s14']='B38C2F63C59A46D8F10080F0F65A24386B190B42340315A9D84FF5529F06D7A8'}
$repairNotice=$false
if($hasFlag -and !$ownedFlag){throw '알 수 없는 독립 설치 표시입니다. 기존 파일을 보존했습니다. SAN14Mods/CourtStandalone.flag'}
if($migrate -and $noticeHash -notin @($noticeR43,$runtime[$notice])){
    if($noticeHash -eq '-'){throw "통합패치의 $notice 누락. 통합패치에서 공용 구성을 복구하세요."}
    throw "통합패치의 $notice 버전 미확인. 기존 파일 보존. SHA256 $noticeHash"
}
if($cleanInstall -or $portable){
    foreach($item in $runtime.Keys){
       if($cleanInstall){
          if(Test-Path -LiteralPath (Join-Path $root $item)){throw "공용 구성 파일 충돌. 원본 유지 $item"}
           Assert-CourtFile (Join-Path "$PSScriptRoot/Runtime" $item) $runtime[$item] '배포본 공용 파일'
       }elseif($item -eq $notice -and $noticeHash -eq $noticeR43){
           $expected[$item]=$noticeR43
       }elseif($item -eq $notice -and $noticeHash -eq '-' -and !$hasState -and !$sharedEvidence){
           Assert-CourtFile (Join-Path "$PSScriptRoot/Runtime" $notice) $runtime[$notice] '배포본 공용 파일'
           $repairNotice=$true
       }else{$expected[$item]=$runtime[$item]}
    }
    if($cleanInstall){
        if($a -ne '-' -or $b -ne '-' -or ((Test-Path -LiteralPath $mods) -and @(Get-ChildItem -LiteralPath $mods -Force).Count)){throw '기존 모듈 확인 필요'}
        [void]$expected.Remove('SAN14_Layout.dll')
        [void]$expected.Remove('SAN14Mods\Core\SAN14_ModCore.dll')
    }
}
$repair=$false
if(!$cleanInstall -and !$back){
    $currentLayout=Get-CourtHash $lp
    if($currentLayout -eq '-'){
        $lsrc=Join-Path "$PSScriptRoot/Runtime" $layout
        Assert-CourtFile $lsrc $lh '배포본 Layout'
        $repair=$true
        [void]$expected.Remove($layout)
    }elseif($currentLayout -eq $layout193){
        $expected[$layout]=$layout193
    }elseif($currentLayout -eq $trialLayout){
        $expected[$layout]=$trialLayout
        Show-TrialLayout
    }elseif($currentLayout -notin $supportedLayout){throw "SAN14_Layout.dll 버전 불일치. 기존 파일 보존. SHA256 $currentLayout"}
}
foreach($k in $expected.Keys){
    Assert-CourtFile (Join-Path $root $k) $expected[$k] '게임 폴더 파일'
}
foreach($f in $(if(Test-Path -LiteralPath $mods){[IO.Directory]::GetFiles($mods,'*.ini')})){
    if($f -eq $ini){continue}
    $data=[IO.File]::ReadAllText($f)
    if($data -match '(?im)^\s*File\s*=\s*SAN14_(OfficeDuties|CourtView)\.dll\s*$' -and $data -notmatch '(?im)^\s*Enabled\s*=\s*0\s*$'){throw "기존 관직 모듈 등록 감지. 변경하지 않았어 - $f"}
}
$source=Join-Path $PSScriptRoot $lib
if($back){$source=Join-Path $PSScriptRoot 'Rollback\SAN14_CourtView.dll'}
Assert-CourtFile $source $hash '배포본 관제 DLL'
function New-CourtFile([string]$dest,[byte[]]$data,[string]$want){
    $tmp=$dest+'.'+[guid]::NewGuid().ToString('N')+'.tmp'
    try{
        [IO.File]::WriteAllBytes($tmp,$data)
        if((Get-CourtHash $tmp) -ne $want){throw '복사 검증 실패'}
        [IO.File]::Move($tmp,$dest)
    }finally{if([IO.File]::Exists($tmp)){[IO.File]::Delete($tmp)}}
}
$createdLayout=$false
$createdFlag=$false
$createdNotice=$false
try {
if($repairNotice){
    New-CourtFile (Join-Path $root $notice) ([IO.File]::ReadAllBytes((Join-Path "$PSScriptRoot/Runtime" $notice))) $runtime[$notice]
    $createdNotice=$true
    Write-Host '독립 설치에서 누락된 SAN14_Notice.dll을 복원했습니다.'
}
if($repair){
    New-CourtFile $lp ([IO.File]::ReadAllBytes($lsrc)) $lh
    $createdLayout=$true
    if(!$portable -and !(Test-Path -LiteralPath $lf)){
        $tag=[Text.Encoding]::ASCII.GetBytes($lh)
        $tagHash=[BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($tag)).Replace('-','')
        New-CourtFile $lf $tag $tagHash
        $createdFlag=$true
    }
    Write-Host 'SAN14_Layout.dll 자동 설치 완료'
}
$dataPath=Join-Path $root 'SAN14Mods\ShuCourt'
$rules=Join-Path $dataPath 'Rules.ini'
$troops=Join-Path $dataPath 'Troops.ini'
if(!$back -and ![IO.File]::Exists($troops)){
    [void][IO.Directory]::CreateDirectory($dataPath)
    [IO.File]::Copy((Join-Path $PSScriptRoot 'Troops.ini'),$troops,$false)
}
if(!$back){Write-Host "병력상한 설정  $troops"}
[IO.Directory]::CreateDirectory($dataPath)|Out-Null
if(!$back -and ![IO.File]::Exists($rules)){[IO.File]::Copy((Join-Path $PSScriptRoot 'Rules.ini'),$rules,$false)}
if($Action -eq 'Install' -and $a -eq $hash -and $b -eq $id){Complete-CourtMigration;Write-Host '0.9.88 설치 확인 (설치기 R1)';return}
if($upgrade){
    $stage=$dll+'.'+[guid]::NewGuid().ToString('N')+'.tmp'
    $backup=$stage+'.original'
    try{
        [IO.File]::Copy($source,$stage)
        if((Get-CourtHash $stage) -ne $hash -or (Get-CourtHash $dll) -ne $a -or (Get-CourtHash $ini) -ne $id){throw '교체 대상이 변경돼 중단'}
        [IO.File]::Replace($stage,$dll,$backup)
        if((Get-CourtHash $dll) -ne $hash){
            [IO.File]::Replace($backup,$dll,$stage)
            throw '이전 버전으로 복구'
        }
        Complete-CourtMigration
        if((Get-CourtHash $backup) -eq $a){[IO.File]::Delete($backup)}
        if($back){Write-Host '한·위·촉·오 관제 0.9.75 복원 완료. 관제 기록은 유지했어.';return}
        Write-Host '한·위·촉·오 관제를 0.9.88으로 교체했어. 기존 등록과 게임 데이터는 유지했어.'
    }finally{if([IO.File]::Exists($stage)){[IO.File]::Delete($stage)}}
    return
}
$added=$false
$addedRuntime=@()
try {
    [void][IO.Directory]::CreateDirectory($mods)
    if($cleanInstall){
        foreach($item in $runtime.Keys){
            $target=Join-Path $root $item
            [void][IO.Directory]::CreateDirectory((Split-Path $target))
            New-CourtFile $target ([IO.File]::ReadAllBytes((Join-Path "$PSScriptRoot/Runtime" $item))) $runtime[$item]
            $addedRuntime+=$target
        }
        [IO.File]::WriteAllText($standaloneFlag,'Court0988')
        $addedRuntime+=$standaloneFlag
    }
    if($a -eq '-'){New-CourtFile $dll ([IO.File]::ReadAllBytes($source)) $hash;$added=$true}
    if($b -eq '-'){New-CourtFile $ini $bytes $id}
    Complete-CourtMigration
} catch {
    foreach($item in $addedRuntime){[IO.File]::Delete($item)}
    if($added -and (Get-CourtHash $dll) -eq $hash){[IO.File]::Delete($dll)}
    throw
}
if($cleanInstall -or $portable){Write-Host '독립 시험본 설치 완료. 첫 임명과 관제 기록 복원은 수동.';return}
Write-Host '0.9.88 설치 완료. 새 시나리오를 시작하면 첫 전략 화면에서 자동임명해.'

} catch {
 if($createdNotice -and (Get-CourtHash (Join-Path $root $notice)) -eq $runtime[$notice]){[IO.File]::Delete((Join-Path $root $notice))}
 if($createdFlag -and [IO.File]::Exists($lf) -and [IO.File]::ReadAllText($lf) -eq $lh){[IO.File]::Delete($lf)}
 if($createdLayout -and (Get-CourtHash $lp) -eq $lh){[IO.File]::Delete($lp)}
 throw
}
