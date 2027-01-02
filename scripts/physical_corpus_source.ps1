# SPDX-License-Identifier: LGPL-2.1-or-later
# Shared source-scope predicate. Consensus and native-stage proof gates are
# independent consumers: admitting a source does not establish exact output.
function Test-PhysicalCorpusSource([object]$r) {
    if ($r.license -ne 'CC0 1.0') { return $false }
    if ($r.source_url -like 'https://rawdb.dnglab.org/*') { return $true }
    # Six previously approved Canon CR3 fixtures. Preserve their exact scope.
    if ($r.fetch_kind -ceq 'direct' -and $r.format -ceq 'cr3' -and $r.make -ceq 'Canon' -and
        $r.source_url -cmatch '^https://raw\.githubusercontent\.com/WeTransfer/format_parser/c8c8661041c9e0698d0d2acc6516d87707844fa7/spec/fixtures/CR3/Canon%20EOS%20R(10|5|7)%20%28(CRAW|RAW)%29\.CR3$') { return $true }
    # One separately checked CC0 original RAW mirror, with immutable Git blob
    # provenance, exact input SHA-256, byte count and identity. No generic
    # GitHub mirror or external source wildcard is admitted.
    return ($r.fetch_kind -ceq 'direct' -and $r.format -ceq 'cr2' -and $r.make -ceq 'Canon' -and
        $r.model -ceq 'PowerShot G10' -and $r.size_bytes -ceq '20092969' -and
        $r.sha256 -ceq '207717b321988279062a6623c8f6de53645130755eb3ee77ccb241f06f82138c' -and
        $r.source_url -ceq 'https://raw.githubusercontent.com/YeomanYe/pixwarp/b32a8c5f0aaeecea023ecd9358f93f285abb0212/public/samples/raw/canon-powershot-g10-4416x3312.cr2')
}
function Test-PhysicalCorpusSourcePolicy {
    # These are metadata-only controls; no external file is fetched.
    $g10 = [pscustomobject]@{
        license='CC0 1.0'; fetch_kind='direct'; format='cr2'; make='Canon'; model='PowerShot G10'; size_bytes='20092969';
        sha256='207717b321988279062a6623c8f6de53645130755eb3ee77ccb241f06f82138c';
        source_url='https://raw.githubusercontent.com/YeomanYe/pixwarp/b32a8c5f0aaeecea023ecd9358f93f285abb0212/public/samples/raw/canon-powershot-g10-4416x3312.cr2'
    }
    if (!(Test-PhysicalCorpusSource $g10)) { throw 'Approved G10 physical-source pin rejected' }
    $badValues = [ordered]@{
        license='CC BY-NC-SA 4.0'; fetch_kind='archive'; format='dng'; make='Other'; model='PowerShot G11'; size_bytes='20092968';
        sha256=('0' * 64); source_url='https://raw.githubusercontent.com/YeomanYe/pixwarp/main/public/samples/raw/canon-powershot-g10-4416x3312.cr2'
    }
    foreach ($name in $badValues.Keys) {
        $bad = $g10 | Select-Object -Property *
        $bad.$name = $badValues[$name]
        if (Test-PhysicalCorpusSource $bad) { throw "Physical-source policy accepted modified G10 $name" }
    }
    $rawdb = $g10 | Select-Object -Property *
    $rawdb.source_url = 'https://rawdb.dnglab.org/api/download/Canon/PowerShot%20G10/sample.cr2'
    if (!(Test-PhysicalCorpusSource $rawdb)) { throw 'Existing RawDB source scope changed' }
    $rawdb.license='CC BY-NC-SA 4.0'
    if (Test-PhysicalCorpusSource $rawdb) { throw 'Unapproved RawDB license accepted' }
    $cr3 = $g10 | Select-Object -Property *
    $cr3.format='cr3';$cr3.model='EOS R10'
    $cr3.source_url='https://raw.githubusercontent.com/WeTransfer/format_parser/c8c8661041c9e0698d0d2acc6516d87707844fa7/spec/fixtures/CR3/Canon%20EOS%20R10%20%28RAW%29.CR3'
    if (!(Test-PhysicalCorpusSource $cr3)) { throw 'Existing CR3 supplemental source scope changed' }
    $cr3.source_url=$cr3.source_url.Replace('c8c8661041c9e0698d0d2acc6516d87707844fa7','main')
    if (Test-PhysicalCorpusSource $cr3) { throw 'Unpinned supplemental source accepted' }
    Write-Host 'Physical corpus source policy: three positive and ten negative controls passed.'
}
