# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
<#
Adds or removes ONE folder in the PATH of the current user (HKCU\Environment), for the optional "command-line tools" choice of Setup.

  cli-path.ps1 -Mode Add    -Folder <dir>   adds <dir> if it is not there yet (once, at the end)
  cli-path.ps1 -Mode Remove -Folder <dir>   removes exactly <dir> (every copy of it) and nothing else
  cli-path.ps1 -Mode Probe  -Folder <dir>   exit code 0 if <dir> is in the user PATH, 1 if not

What it never does: touch the PATH of the machine, write a PATH it has not read whole, expand the %VARIABLES% of a PATH that has some (the value is
read unexpanded and written back as an expandable string when it was one), or add a folder that is not an absolute path of this installation.
The decisions on the text of the PATH (the functions below) are pure and are tested without Windows (tools/test_cli_path.py).
Exit codes: 0 done (or nothing to do), 1 for the probe's "no", 2 for a refused argument, 3 for a registry error.
#>
param(
    [Parameter(Mandatory = $true)][ValidateSet('Add', 'Remove', 'Probe')][string]$Mode,
    [Parameter(Mandatory = $true)][string]$Folder
)
$ErrorActionPreference = 'Stop'

# One entry the way it is compared: no quotes round it, no trailing backslash, without regard to case (Windows paths are not case-sensitive).
function ConvertTo-PathKey([string]$Entry) {
    $key = $Entry.Trim().Trim('"').TrimEnd('\', '/')
    return $key.ToLowerInvariant()
}
# The entries of a PATH text, in order, without the empty ones.
function Split-PathText([string]$Text) {
    return @($Text.Split(';') | Where-Object { $_.Trim() -ne '' })
}
function Test-PathHasFolder([string]$Text, [string]$Folder) {
    $wanted = ConvertTo-PathKey $Folder
    foreach ($entry in (Split-PathText $Text)) { if ((ConvertTo-PathKey $entry) -eq $wanted) { return $true } }
    return $false
}
# The PATH text with the folder added once at the end. A text that has it already comes back unchanged, byte for byte.
function Add-PathFolder([string]$Text, [string]$Folder) {
    if (Test-PathHasFolder $Text $Folder) { return $Text }
    $entries = @(Split-PathText $Text) + $Folder.TrimEnd('\', '/')
    return ($entries -join ';')
}
# The PATH text without any copy of the folder. The other entries keep their text (a %VARIABLE% stays one), and a text without the folder comes back unchanged.
function Remove-PathFolder([string]$Text, [string]$Folder) {
    if (-not (Test-PathHasFolder $Text $Folder)) { return $Text }
    $wanted = ConvertTo-PathKey $Folder
    $kept = @(Split-PathText $Text | Where-Object { (ConvertTo-PathKey $_) -ne $wanted })
    return ($kept -join ';')
}
# The folder must be a full Windows path (drive letter, no "..", no ";" that would add a second entry, no control character, no variable).
function Test-FolderArgument([string]$Folder) {
    return ($Folder -match '^[A-Za-z]:\\[^;"<>|*?%\x00-\x1f]+$') -and ($Folder -notmatch '(^|\\)\.\.(\\|$)')
}

if ($MyInvocation.InvocationName -eq '.') { return } # dot-sourced by the tests: only the functions above are wanted

if (-not (Test-FolderArgument $Folder)) { Write-Error "Refused folder: $Folder"; exit 2 }
try {
    $environment = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey('Environment', $true)
    if ($null -eq $environment) { $environment = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey('Environment') }
    $current = [string]$environment.GetValue('Path', '', [Microsoft.Win32.RegistryValueOptions]::DoNotExpandEnvironmentNames)
    $hadValue = $null -ne $environment.GetValue('Path', $null)
    $kind = if ($hadValue) { $environment.GetValueKind('Path') } else { [Microsoft.Win32.RegistryValueKind]::ExpandString }
    if ($Mode -eq 'Probe') { if (Test-PathHasFolder $current $Folder) { exit 0 } else { exit 1 } }
    $new = if ($Mode -eq 'Add') { Add-PathFolder $current $Folder } else { Remove-PathFolder $current $Folder }
    if ($new -ne $current) {
        # A PATH that had percent signs stays an expandable string, and a PATH that was already plain text stays plain text.
        if ($kind -ne [Microsoft.Win32.RegistryValueKind]::String) { $kind = [Microsoft.Win32.RegistryValueKind]::ExpandString }
        $environment.SetValue('Path', $new, $kind)
        # The programs started afterwards (a new terminal) see the change: the same message as the Environment Variables dialog sends.
        Add-Type -Namespace GalleonCore -Name Broadcast -MemberDefinition @'
[System.Runtime.InteropServices.DllImport("user32.dll", SetLastError = true, CharSet = System.Runtime.InteropServices.CharSet.Unicode)]
public static extern System.IntPtr SendMessageTimeout(System.IntPtr hWnd, uint Msg, System.UIntPtr wParam, string lParam, uint flags, uint timeout, out System.UIntPtr result);
'@
        $ignored = [System.UIntPtr]::Zero
        $null = [GalleonCore.Broadcast]::SendMessageTimeout([System.IntPtr]0xffff, 0x1A, [System.UIntPtr]::Zero, 'Environment', 2, 5000, [ref]$ignored)
    }
    $environment.Close()
    exit 0
} catch {
    Write-Error "The user PATH could not be changed: $_"
    exit 3
}
