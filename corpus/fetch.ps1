# Download and verify the LamaRaw public test corpus. See docs/TEST_DATA.md.
# Requires Windows PowerShell 5.1 or PowerShell 7+, and curl.exe (included with Windows 10 and later).
[CmdletBinding()]
param(
 [Parameter(Position=0)][string]$Destination = '',
 [Alias('o')][string]$Output = '',
 [Alias('j')][ValidateRange(1,64)][int]$Jobs = 4,
 [ValidateSet('ci','standard','full')][string]$Tier = 'standard',
 [string[]]$Format = @(),
 [string[]]$Make = @(),
 [ValidateRange(1,100)][int]$Retries = 5,
 [Alias('n')][switch]$DryRun,
 [Alias('h')][switch]$Help
)
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'

if ($Help) {
 Write-Output 'Usage: .\corpus\fetch.ps1 [options] [destination]'
 Write-Output 'Download LamaRaw test images into the given folder or $env:LAMARAW_SAMPLES.'
 Write-Output '  -o, -Output DIR   Destination folder'
 Write-Output '  -j, -Jobs N       Parallel downloads (default: 4)'
 Write-Output '      -Tier T       ci, standard (default), or full'
 Write-Output '      -Format LIST  Comma-separated formats, e.g. arw,nef'
 Write-Output '      -Make LIST    Comma-separated makes, e.g. Sony,Nikon'
 Write-Output '      -Retries N    Download attempts per file (default: 5)'
 Write-Output '  -n, -DryRun       Show the selection without downloading'
 exit 0
}

$Here = Split-Path -Parent $MyInvocation.MyCommand.Path

function Read-Lines([string]$Path) {
 return [IO.File]::ReadAllLines($Path, [Text.Encoding]::UTF8)
}
function Split-Filter([string[]]$Values) {
 $result = @()
 foreach ($value in $Values) {
  foreach ($part in $value.Split(',')) {
   $v = $part.Trim().TrimStart('.').ToLowerInvariant()
   if ($v -eq '') { throw 'Empty filter value' }
   $result += $v
  }
 }
 return ,$result
}
function Get-Hash([string]$Path) {
 $stream = [IO.File]::OpenRead($Path)
 $sha = [Security.Cryptography.SHA256]::Create()
 try { return ([BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-','').ToLowerInvariant() }
 finally { $stream.Dispose(); $sha.Dispose() }
}
function Test-Link([string]$Path) {
 try { return (([IO.File]::GetAttributes($Path) -band [IO.FileAttributes]::ReparsePoint) -ne 0) }
 catch [IO.FileNotFoundException] { return $false }
 catch [IO.DirectoryNotFoundException] { return $false }
}
function Get-LocalPath([string]$Root,[string]$Relative) {
 if ([string]::IsNullOrEmpty($Relative) -or $Relative.StartsWith('/') -or $Relative.Contains('\') -or $Relative.Contains(':')) {
  throw "Unsafe path: $Relative"
 }
 $current = $Root
 foreach ($part in $Relative.Split('/')) {
  if ($part -eq '' -or $part -eq '.' -or $part -eq '..') { throw "Unsafe path: $Relative" }
  $current = Join-Path $current $part
  if (Test-Link $current) { throw "Symbolic link in destination: $Relative" }
 }
 if (Test-Link ($current + '.part')) { throw "Symbolic link in destination: $Relative.part" }
 return $current
}
function Test-Valid([string]$Path,[long]$Size,[string]$Sha) {
 if (-not [IO.File]::Exists($Path)) { return $false }
 if (Test-Link $Path) { return $false }
 if ($Size -ge 0 -and ([IO.FileInfo]$Path).Length -ne $Size) { return $false }
 return ((Get-Hash $Path) -eq $Sha)
}
function ConvertTo-NativeArgument([string]$Argument) {
 if ($Argument.Length -gt 0 -and $Argument -notmatch '[\s"]') { return $Argument }
 $sb = New-Object Text.StringBuilder
 [void]$sb.Append('"')
 $slashes = 0
 foreach ($ch in $Argument.ToCharArray()) {
  if ($ch -eq '\') { $slashes++; continue }
  if ($ch -eq '"') { [void]$sb.Append(('\' * (2 * $slashes + 1))) }
  else { [void]$sb.Append(('\' * $slashes)) }
  [void]$sb.Append($ch)
  $slashes = 0
 }
 [void]$sb.Append(('\' * (2 * $slashes)))
 [void]$sb.Append('"')
 return $sb.ToString()
}
function Invoke-Native([string]$Program,[string[]]$Arguments,[string]$OutputFile='') {
 $info = New-Object Diagnostics.ProcessStartInfo
 $info.FileName = $Program
 $quoted = @()
 foreach ($a in $Arguments) { $quoted += (ConvertTo-NativeArgument $a) }
 $info.Arguments = $quoted -join ' '
 $info.UseShellExecute = $false
 $info.CreateNoWindow = $true
 $info.RedirectStandardOutput = $true
 $info.RedirectStandardError = $true
 $process = New-Object Diagnostics.Process
 $process.StartInfo = $info
 try {
  [void]$process.Start()
  $errTask = $process.StandardError.ReadToEndAsync()
  $outText = ''
  if ($OutputFile -ne '') {
   $file = [IO.File]::Create($OutputFile)
   try { $process.StandardOutput.BaseStream.CopyTo($file) }
   finally { $file.Dispose() }
  } else { $outText = $process.StandardOutput.ReadToEnd() }
  $process.WaitForExit()
  return @{ Code=$process.ExitCode; Out=$outText; Err=$errTask.Result }
 } finally { $process.Dispose() }
}
function Remove-File([string]$Path) {
 if ([IO.File]::Exists($Path)) { [IO.File]::Delete($Path) }
}
function Move-Replace([string]$Source,[string]$Target) {
 Remove-File $Target
 [IO.File]::Move($Source,$Target)
}

function Invoke-Download($Context,[string]$Url,[long]$Size,[string]$Sha,[string]$Part) {
 $headers = Join-Path $Context.Temp ([Guid]::NewGuid().ToString('N') + '.headers')
 try {
  for ($attempt=1; $attempt -le $Context.Retries; $attempt++) {
   if ([IO.File]::Exists($Part) -and $Size -ge 0 -and ([IO.FileInfo]$Part).Length -ge $Size) {
    if (Test-Valid $Part $Size $Sha) { return $true }
    Remove-File $Part
   }
   $a = @('-q','--silent','--show-error','--location','--fail','--globoff',
          '--proto','=https','--proto-redir','=https','--max-redirs','10',
          '--user-agent','LamaRawCorpus/1.0 (decoder test corpus)',
          '--connect-timeout','30','--speed-limit','1024','--speed-time','120')
   if ([IO.File]::Exists($Part) -and ([IO.FileInfo]$Part).Length -gt 0) { $a += @('-C','-') }
   $a += @('--dump-header',$headers,'--output',$Part,'--write-out','%{http_code}',$Url)
   Remove-File $headers
   $r = Invoke-Native $Context.Curl ([string[]]$a)
   $code = $r.Out.Trim()
   if ($r.Code -eq 0) {
    if (Test-Valid $Part $Size $Sha) { return $true }
    Write-Host "Checksum or size mismatch for $Url (attempt $attempt of $($Context.Retries))"
    Remove-File $Part
   } else {
    if ($code -eq '404' -or $code -eq '410') {
     Write-Host "HTTP $code at $Url"
     return $false
    }
    if ($r.Code -eq 33 -or $r.Code -eq 36 -or $code -eq '416') {
     if (Test-Valid $Part $Size $Sha) { return $true }
     Remove-File $Part
    }
    Write-Host "Download failed (curl $($r.Code), HTTP $code) at $Url (attempt $attempt of $($Context.Retries))"
    if ($r.Err.Trim() -ne '') { Write-Host $r.Err.Trim() }
   }
   if ($attempt -lt $Context.Retries) {
    $exponent = [Math]::Min($attempt-1,4)
    $delay = [int](2 * [Math]::Pow(2,$exponent))
    if ([IO.File]::Exists($headers)) {
     foreach ($line in [IO.File]::ReadAllLines($headers)) {
      if ($line -match '^Retry-After:\s*(\d+)\s*$') {
       $after = [int][Math]::Min([double]$Matches[1],120)
       if ($after -gt $delay) { $delay=$after }
      }
     }
    }
    Start-Sleep -Seconds $delay
   }
  }
  return $false
 } finally { Remove-File $headers }
}

function Invoke-Job($Context,$Job) {
 $results = @()
 $archive = ''
 try {
  if ($Job.Archive) {
   $archive = Join-Path $Context.Cache ($Job.ArchiveId + '.tar.gz')
   if ((Test-Link $archive) -or (Test-Link ($archive + '.part'))) { throw 'Symbolic link in archive cache' }
  }
  $archiveReady=$false
  $archiveFailed=$false
  foreach ($row in $Job.Rows) {
   $status='failed'
   try {
    $file=Get-LocalPath $Context.Root $row['path']
    if (Test-Valid $file ([long]$row['size_bytes']) $row['sha256']) {
     Remove-File ($file+'.part')
     $status='skipped'
    } elseif ($row['fetch_kind'] -eq 'optional') {
     Write-Host "OPTIONAL unavailable: $($row['path']) (no reproducible generation recipe is known)"
     $status='optional'
    } else {
     if ([IO.File]::Exists($file)) { Write-Host "Existing file is invalid; replacing after verification: $($row['path'])" }
     [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file))
     $part=$file+'.part'
     $ok=$false
     if (-not $Job.Archive) {
      $ok=Invoke-Download $Context $row['source_url'] ([long]$row['size_bytes']) $row['sha256'] $part
     } else {
      if (-not $archiveReady -and -not $archiveFailed) {
       if (Test-Valid $archive -1 $Job.ArchiveSha) { $archiveReady=$true }
       elseif (Invoke-Download $Context $row['source_url'] -1 $Job.ArchiveSha ($archive+'.part')) {
        Move-Replace ($archive+'.part') $archive
        $archiveReady=$true
       } else { $archiveFailed=$true }
      }
      if ($archiveReady) {
       $r=Invoke-Native $Context.Tar @('-xOzf',$archive,$row['archive_member']) $part
       $ok=($r.Code -eq 0 -and (Test-Valid $part ([long]$row['size_bytes']) $row['sha256']))
       if (-not $ok) { Remove-File $part }
      }
     }
     if ($ok) {
      Move-Replace $part $file
      Write-Host "OK       $($row['path'])"
      $status='downloaded'
     } else { Write-Host "FAILED   $($row['path'])" }
    }
   } catch { Write-Host "FAILED   $($row['path']): $($_.Exception.Message)" }
   $results += [pscustomobject]@{ Path=$row['path']; Status=$status }
  }
 } finally {
  if ($archive -ne '') { Remove-File $archive }
 }
 return $results
}

function Find-Program([string[]]$Names,[switch]$Required) {
 foreach ($name in $Names) {
  $cmd=Get-Command $name -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($cmd) { return $cmd.Source }
 }
 if ($Required) { throw "Required command not found: $($Names -join ' or ')" }
 return ''
}

$temp=''
$lock=''
$cache=''
$pool=$null
$handles=New-Object System.Collections.ArrayList
$exitCode=0
try {
 $lines=Read-Lines (Join-Path $Here 'manifest.tsv')
 $columns=$lines[0].Split([char]9)
 foreach ($required in @('path','format','make','model','size_bytes','sha256','license','source_url','fetch_kind','archive_member','derived_from')) {
  if ($columns -cnotcontains $required) { throw "Manifest is missing column $required" }
 }
 $rows=New-Object System.Collections.ArrayList
 $byPath=@{}
 for ($i=1;$i -lt $lines.Length;$i++) {
  if ($lines[$i] -eq '') { continue }
  $values=$lines[$i].Split([char]9)
  if ($values.Length -ne $columns.Length) { throw "Invalid manifest line $($i+1)" }
  $row=@{}
  for ($c=0;$c -lt $columns.Length;$c++) { $row[$columns[$c]]=$values[$c] }
  $p=$row['path']
  if ($p -eq '' -or $p.StartsWith('/') -or $p.Contains('\') -or $p.Contains(':') -or
      @($p.Split('/') | Where-Object { $_ -eq '' -or $_ -eq '.' -or $_ -eq '..' }).Count -gt 0) {
   throw "Unsafe path in manifest: $p"
  }
  if ($byPath.ContainsKey($p)) { throw "Duplicate path in manifest: $p" }
  if ($row['size_bytes'] -notmatch '^[0-9]+$' -or $row['sha256'] -cnotmatch '^[0-9a-f]{64}$') { throw "Invalid size or hash: $p" }
  $canonSupplement = $row['license'] -ceq 'CC0 1.0' -and $row['fetch_kind'] -ceq 'direct' -and $row['source_url'] -cmatch '^https://raw\.githubusercontent\.com/WeTransfer/format_parser/c8c8661041c9e0698d0d2acc6516d87707844fa7/spec/fixtures/CR3/Canon%20EOS%20R(10|5|7)%20%28(CRAW|RAW)%29\.CR3$'
  $canonG10 = $row['license'] -ceq 'CC0 1.0' -and $row['fetch_kind'] -ceq 'direct' -and $row['make'] -ceq 'Canon' -and $row['format'] -ceq 'cr2' -and $row['model'] -ceq 'PowerShot G10' -and $row['size_bytes'] -ceq '20092969' -and $row['sha256'] -ceq '207717b321988279062a6623c8f6de53645130755eb3ee77ccb241f06f82138c' -and $row['source_url'] -ceq 'https://raw.githubusercontent.com/YeomanYe/pixwarp/b32a8c5f0aaeecea023ecd9358f93f285abb0212/public/samples/raw/canon-powershot-g10-4416x3312.cr2'
  if (($row['source_url'] -cnotmatch '^https://(rawdb\.dnglab\.org|download\.osgeo\.org/libtiff|www\.ijg\.org|gitlab\.com/libtiff/libtiff|raw\.githubusercontent\.com/libjpeg-turbo/libjpeg-turbo|upload\.wikimedia\.org/wikipedia/commons)/') -and -not $canonSupplement -and -not $canonG10) {
   throw "Source is not an approved public source: $p"
  }
  if (@('direct','archive','generated','optional') -cnotcontains $row['fetch_kind']) { throw "Invalid fetch kind: $p" }
  $member=$row['archive_member']
  if ($row['fetch_kind'] -eq 'archive' -and ($member -eq '' -or $member.StartsWith('/') -or @($member.Split('/')) -contains '..')) {
   throw "Unsafe archive member: $p"
  }
  $byPath[$p]=$row
  [void]$rows.Add($row)
 }
 $want=@{}
 foreach ($line in (Read-Lines (Join-Path (Join-Path $Here 'tiers') "$Tier.txt"))) {
  if ($line -eq '' -or $line.StartsWith('#')) { continue }
  if (-not $byPath.ContainsKey($line)) { throw "Tier refers to an unknown path: $line" }
  $want[$line]=$true
 }
 $formats=@()
 $makes=@()
 if ($Format.Count -gt 0) { $formats=[string[]](Split-Filter $Format) }
 if ($Make.Count -gt 0) { $makes=[string[]](Split-Filter $Make) }

 $included=@{}
 foreach ($row in $rows) {
  if (-not $want.ContainsKey($row['path'])) { continue }
  if ($formats.Count -gt 0 -and $formats -notcontains $row['format'].ToLowerInvariant()) { continue }
  if ($makes.Count -gt 0 -and $makes -notcontains $row['make'].ToLowerInvariant()) { continue }
  $included[$row['path']]=$true
  if ($row['fetch_kind'] -eq 'generated') {
   foreach ($dep in $row['derived_from'].Split(';')) {
    if (-not $byPath.ContainsKey($dep)) { throw "Missing dependency for $($row['path'])" }
    $included[$dep]=$true
   }
  }
 }
 $selected=@($rows | Where-Object { $included.ContainsKey($_['path']) })
 if ($selected.Count -eq 0) { throw 'No files match the selection' }
 [long]$total=0
 foreach ($row in $selected) { $total += [long]$row['size_bytes'] }
 $optionalCount=@($selected | Where-Object { $_['fetch_kind'] -eq 'optional' }).Count
 Write-Host ('Selected {0} files, {1} bytes ({2:N1} MB); {3} optional unavailable files.' -f $selected.Count,$total,($total/1000000),$optionalCount)

 if ($DryRun) {
  foreach ($row in $selected) { Write-Output ($row['path']+[char]9+$row['size_bytes']+[char]9+$row['fetch_kind']) }
 } else {
  if ($Destination -ne '' -and $Output -ne '') { throw 'More than one destination' }
  if ($Output -ne '') { $Destination=$Output }
  if ($Destination -eq '' -and $env:LAMARAW_SAMPLES) { $Destination=$env:LAMARAW_SAMPLES }
  if ($Destination -eq '') { throw 'Set LAMARAW_SAMPLES or pass a destination folder' }

  $root=[IO.Path]::GetFullPath($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination))
  [void][IO.Directory]::CreateDirectory($root)
  $root=(Resolve-Path -LiteralPath $root).ProviderPath
  if ($PSVersionTable.PSVersion.Major -ge 6) {
   $item=Get-Item -LiteralPath $root
   if ($item.LinkTarget) {
    $target=$item.ResolveLinkTarget($true)
    if ($target) { $root=$target.FullName }
   }
  }
  $repo=[IO.Path]::GetFullPath((Split-Path -Parent $Here)).TrimEnd([IO.Path]::DirectorySeparatorChar)
  $comparison=[StringComparison]::Ordinal
  if ([IO.Path]::DirectorySeparatorChar -eq '\') { $comparison=[StringComparison]::OrdinalIgnoreCase }
  if (Test-Path -LiteralPath (Join-Path $repo '.git')) {
   if ($root.Equals($repo,$comparison) -or $root.StartsWith($repo+[IO.Path]::DirectorySeparatorChar,$comparison)) {
    throw 'Destination is inside the repository; choose a folder outside it'
   }
  }
  $ancestor=$root
  while ($ancestor) {
   if (Test-Path -LiteralPath (Join-Path $ancestor '.git')) { throw 'Destination is inside a Git working tree; choose a folder outside it' }
   $ancestor=[IO.Path]::GetDirectoryName($ancestor)
  }

  $curl=Find-Program @('curl.exe','curl') -Required
  $tar=Find-Program @('tar.exe','tar') -Required
  $cache=Join-Path $root '.lamaraw-downloads'
  if (Test-Link $cache) { throw 'Download cache is a symbolic link' }
  [void][IO.Directory]::CreateDirectory($cache)
  $candidateLock=Join-Path $cache 'lock'
  try {
   $lockStream=[IO.File]::Open($candidateLock,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
   $lockStream.Dispose()
  } catch { throw 'Another fetch is using this destination (if none is running, remove .lamaraw-downloads/lock)' }
  $lock=$candidateLock
  $temp=Join-Path ([IO.Path]::GetTempPath()) ('lamaraw-fetch-'+[Guid]::NewGuid().ToString('N'))
  [void][IO.Directory]::CreateDirectory($temp)

  $context=@{Root=$root;Cache=$cache;Temp=$temp;Curl=$curl;Tar=$tar;Retries=$Retries}
  $work=New-Object System.Collections.ArrayList
  $archives=@{}
  foreach ($row in $selected) {
   switch -CaseSensitive ($row['fetch_kind']) {
    'generated' { }
    'archive' {
     $url=$row['source_url']
     if (-not $archives.ContainsKey($url)) {
      if ($url -eq 'https://download.osgeo.org/libtiff/pics-3.8.0.tar.gz') {
       $aid='libtiff-pics'; $asha='e0e34732b61e1ce49eff2c7a079994c856d2a5f772f5228c84678272bc6829a9'
      } elseif ($url -eq 'https://www.ijg.org/files/jpegsrc.v9f.tar.gz') {
       $aid='ijg'; $asha='04705c110cb2469caa79fb71fba3d7bf834914706e9641a4589485c1f832565b'
      } else { throw "Unknown archive: $url" }
      $job=@{Archive=$true;ArchiveId=$aid;ArchiveSha=$asha;Rows=(New-Object System.Collections.ArrayList)}
      $archives[$url]=$job
      [void]$work.Add($job)
     }
     [void]$archives[$url].Rows.Add($row)
    }
    default { [void]$work.Add(@{Archive=$false;Rows=@($row)}) }
   }
  }

  $functionText=New-Object Text.StringBuilder
  foreach ($name in @('Get-Hash','Test-Link','Get-LocalPath','Test-Valid','ConvertTo-NativeArgument','Invoke-Native','Remove-File','Move-Replace','Invoke-Download','Invoke-Job')) {
   $definition=(Get-Item -LiteralPath "function:$name").Definition
   [void]$functionText.AppendLine("function $name {")
   [void]$functionText.AppendLine($definition)
   [void]$functionText.AppendLine('}')
  }
  $worker=$functionText.ToString()+@'
$Context=$args[0]
$Job=$args[1]
Set-StrictMode -Version 2.0
$ErrorActionPreference='Stop'
Invoke-Job $Context $Job
'@
  $counts=@{downloaded=0;generated=0;skipped=0;optional=0;failed=0}
  $pool=[runspacefactory]::CreateRunspacePool(1,$Jobs)
  $pool.Open()
  $next=0
  while ($next -lt $work.Count -or $handles.Count -gt 0) {
   while ($next -lt $work.Count -and $handles.Count -lt $Jobs) {
    $runner=[PowerShell]::Create()
    $runner.RunspacePool=$pool
    [void]$runner.AddScript($worker).AddArgument($context).AddArgument($work[$next])
    $async=$runner.BeginInvoke()
    [void]$handles.Add(@{Runner=$runner;Async=$async;Job=$work[$next]})
    $next++
   }
   for ($k=$handles.Count-1;$k -ge 0;$k--) {
    $h=$handles[$k]
    if ($h.Async.IsCompleted) {
     $seen=@{}
     try {
      foreach ($item in $h.Runner.EndInvoke($h.Async)) {
       $counts[[string]$item.Status]++
       $seen[[string]$item.Path]=$true
      }
     } catch { Write-Host "FAILED worker: $($_.Exception.Message)" }
     foreach ($row in $h.Job.Rows) {
      if (-not $seen.ContainsKey($row['path'])) { $counts['failed']++ }
     }
     $h.Runner.Dispose()
     $handles.RemoveAt($k)
    }
   }
   if ($handles.Count -gt 0) { Start-Sleep -Milliseconds 100 }
  }

  $generated=@($selected | Where-Object { $_['fetch_kind'] -eq 'generated' })
  if ($generated.Count -gt 0) {
   $recipes=@{}
   $recipeLines=Read-Lines (Join-Path $Here 'generate.tsv')
   for ($i=1;$i -lt $recipeLines.Length;$i++) {
    if ($recipeLines[$i] -eq '') { continue }
    $v=$recipeLines[$i].Split([char]9)
    $recipes[$v[0]]=@{Kind=$v[1];Args=$v[2];Inputs=$v[3].Split(';')}
   }
   $tiffcp=Find-Program @('tiffcp.exe','tiffcp')
   $ffmpeg=Find-Program @('ffmpeg.exe','ffmpeg')
   $cjpeg=Find-Program @('cjpeg.exe','cjpeg')
   $ppmReady=$false
   foreach ($row in $generated) {
    try {
     $file=Get-LocalPath $root $row['path']
     if (Test-Valid $file ([long]$row['size_bytes']) $row['sha256']) {
      $counts['skipped']++
      continue
     }
     if (-not $recipes.ContainsKey($row['path'])) { throw 'Missing generation recipe' }
     $recipe=$recipes[$row['path']]
     $inputs=@()
     foreach ($dep in $recipe.Inputs) {
      $depFile=Get-LocalPath $root $dep
      if (-not (Test-Valid $depFile ([long]$byPath[$dep]['size_bytes']) $byPath[$dep]['sha256'])) {
       throw "Missing or invalid source: $dep"
      }
      $inputs+= $depFile
     }
     if ($recipe.Args -cnotmatch '^[A-Za-z0-9 :.-]*$') { throw 'Invalid generation arguments' }
     $opts=@($recipe.Args.Split(' ') | Where-Object { $_ -ne '' })
     if ($tiffcp -eq '') { throw 'tiffcp (libtiff) is required' }
     $out=Join-Path $temp 'output.tif'
     Remove-File $out
     if ($recipe.Kind -eq 'tiff') {
      [void](Invoke-Native $tiffcp ([string[]](@($opts)+@($inputs)+@($out))))
     } elseif ($recipe.Kind -eq 'jpeg') {
      if ($ffmpeg -eq '' -or $cjpeg -eq '') { throw 'ffmpeg and cjpeg are required to generate JPEG variants' }
      $ppm=Join-Path $temp 'source.ppm'
      if (-not $ppmReady) {
       $uncompressed=Join-Path $temp 'source.tif'
       $r=Invoke-Native $tiffcp @('-c','none',$inputs[0],$uncompressed)
       if ($r.Code -ne 0) { throw "Could not convert TIFF: $($r.Err)" }
       $r=Invoke-Native $ffmpeg @('-hide_banner','-loglevel','error','-y','-i',$uncompressed,'-frames:v','1','-pix_fmt','rgb24','-f','image2',$ppm)
       if ($r.Code -ne 0) { throw "Could not convert TIFF to PPM: $($r.Err)" }
       $ppmReady=$true
      }
      $r=Invoke-Native $cjpeg ([string[]](@($opts)+@('-outfile',$out,$ppm)))
      if ($r.Code -ne 0) { throw "cjpeg failed: $($r.Err)" }
     } else { throw 'Unknown generation kind' }
     if (-not (Test-Valid $out ([long]$row['size_bytes']) $row['sha256'])) {
      throw 'Generated file differs from the manifest; use libtiff 4.7.0 and libjpeg-turbo 2.1.5'
     }
     [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file))
     [IO.File]::Copy($out,($file+'.part'),$true)
     Move-Replace ($file+'.part') $file
     Write-Host "GEN      $($row['path'])"
     $counts['generated']++
    } catch {
     Write-Host "FAILED   $($row['path']): $($_.Exception.Message)"
     $counts['failed']++
    }
   }
  }
  Write-Host ("Done: {0} downloaded, {1} generated, {2} already verified, {3} optional unavailable, {4} failed." -f $counts['downloaded'],$counts['generated'],$counts['skipped'],$counts['optional'],$counts['failed'])
  if ($counts['failed'] -gt 0) { $exitCode=1 }
 }
} catch {
 Write-Host "error: $($_.Exception.Message)"
 if ($exitCode -eq 0) { $exitCode=2 }
} finally {
 foreach ($h in $handles) {
  try { [void]$h.Runner.Stop() } catch {}
  try { $h.Runner.Dispose() } catch {}
 }
 if ($null -ne $pool) { $pool.Close(); $pool.Dispose() }
 if ($temp -ne '' -and [IO.Directory]::Exists($temp)) { [IO.Directory]::Delete($temp,$true) }
 if ($lock -ne '') { [IO.File]::Delete($lock) }
 if ($cache -ne '' -and [IO.Directory]::Exists($cache)) {
  if ([IO.Directory]::GetFileSystemEntries($cache).Length -eq 0) { [IO.Directory]::Delete($cache) }
 }
}
exit $exitCode
