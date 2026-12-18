# Checks the limits and open defects documented in the syntax guide (sections 4, 7, 16).
# Every probe asserts the DOCUMENTED behaviour: "as documented" means the guide is still right,
# "CHANGED" means the behaviour is different (usually fixed) and the guide should be updated.
param([string]$Engine = ".\bin\Release-windows-x86_64\Osengine.exe", [switch]$Aot)
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
function Run($args2) {
    $o = (& $Engine @args2 2>&1 | ForEach-Object { $_.ToString() } | Out-String -Width 4096)
    return @{ Out = $o; Code = $LASTEXITCODE }
}
# name, mode: pass | cfail | exit:N | match:<regex> | multi
$table = @(
  @("p09_opt_null_is_int32","pass"), @("p10_opt_value_empty_zero","pass"), @("p11_pointer_to_local_escapes","pass"),
  @("p12_constant_ub_folds","pass"), @("p13_main_exit_code","exit:7"), @("p14_uncaught_throw","exit:1"),
  @("p15_iface_mismatch_help_text","match:%s"), @("p16_follow_on_errors","multi"), @("p17_error_type_spelling","match:Int64|\* Char"),
  @("p18_template_stored_long","pass"), @("p19_template_inline_cut","pass"), @("p20_text_join_works","pass"),
  @("p21_join_three_strings_works","pass"), @("p22_join_charptr_plus_string_works","pass"),
  @("p23_join_literal_plus_double_fails","cfail"), @("p24_join_literal_plus_bool_fails","cfail"),
  @("p25_join_literal_plus_int_literal_fails","cfail"),
  @("p26_int_literal_to_char_byte","pass"), @("p27_join_literal_plus_int_variable_fails","cfail")
)
$changed = 0
foreach ($row in $table) {
    $n = $row[0]; $mode = $row[1]; $file = Join-Path $here "$n.oms"
    $r = Run @("--execute", $file); $ok = $false; $note = ""
    switch -Regex ($mode) {
        '^pass$'   { $ok = ($r.Code -eq 0 -and $r.Out -match "\d+ passed, 0 failed") }
        '^cfail$'  { $ok = ($r.Code -ne 0 -and $r.Out -notmatch "\d+ passed") }
        '^exit:'   { $want = [int]($mode.Split(':')[1]); $ok = ($r.Code -eq $want); $note = "JIT exit $($r.Code)"
                     if ($Aot) { $exe = Join-Path $env:TEMP "$n.exe"; $null = Run @($file, "--make", "-o", $exe)
                                 if (Test-Path $exe) { & $exe 2>&1 | Out-Null; $note += ", AOT exit $LASTEXITCODE"; if ($LASTEXITCODE -ne $want) { $ok = $false } } else { $ok = $false; $note += ", AOT build failed" } } }
        '^match:'  { $re = $mode.Substring(6); $ok = ($r.Code -ne 0 -and $r.Out -match $re) }
        '^multi$'  { $count = ([regex]::Matches($r.Out, "error:")).Count; $ok = ($count -ge 2); $note = "$count errors" }
    }
    if ($ok) { Write-Host ("{0,-42} as documented {1}" -f $n, $note) }
    else { Write-Host ("{0,-42} CHANGED {1} (exit code $($r.Code))" -f $n, $note); $r.Out.Trim().Split("`n") | Select-Object -First 25 | ForEach-Object { "    $_" }; $changed++ }
}
Write-Host ""; Write-Host "$changed changed (guide may need an update)"