# Phonon2D project helper.
#
#   phonon build             dev build: unoptimised + debug info, writes compile_commands.json
#   phonon build -Fast       optimised debug build (still loads in the editor). Use this for benchmarks.
#   phonon build -Release    template_release build (only used by exported release games)
#   phonon build <args>      anything else is passed straight to SCons (e.g. phonon build -c to clean)
#   phonon test              dev build with tests=yes, then run the C++ unit tests (tests/*.cpp) in headless Godot
#   phonon test <args>       extra arguments go to doctest, e.g. phonon test --test-case=*pool*
#   phonon test -Coverage    same, run under OpenCppCoverage; writes coverage\index.html (needs OpenCppCoverage installed)
#   phonon help              show this
#
# phonon test uses Godot from $env:GODOT if set, otherwise C:\MyStuff\Games\Godot_v4.7.2-stable_win64.exe.
#
# phonon.cmd runs this script (named differently so PowerShell picks the .cmd), so it works even where PowerShell blocks .ps1 files.

param(
	[Parameter(Position = 0)]
	[string]$Command = "help",
	[switch]$Fast,
	[switch]$Release,
	[switch]$Coverage,
	[Parameter(ValueFromRemainingArguments = $true)]
	[string[]]$Extra
)

$root = Split-Path $PSScriptRoot -Parent

function Show-Help {
	Get-Content $PSCommandPath | Where-Object { $_ -match '^#' } | ForEach-Object { $_ -replace '^# ?', '' }
}

function Get-Python {
	# Run SCons through the venv's python rather than .venv\Scripts\scons.exe: pip's scons.exe launcher is
	# unsigned, so Windows Smart App Control intermittently blocks it ("An Application Control policy has
	# blocked this file"). python.exe is signed and isn't affected.
	$python = Join-Path $root ".venv\Scripts\python.exe"
	if (-not (Test-Path $python) -or -not (Test-Path (Join-Path $root ".venv\Lib\site-packages\SCons"))) {
		Write-Host "SCons not found in $root\.venv" -ForegroundColor Red
		Write-Host "Create the venv first:  py -m venv .venv  then  .venv\Scripts\pip install scons"
		exit 1
	}
	return $python
}

# Runs SCons and returns its exit code. The build flavour follows -Fast / -Release (dev build otherwise);
# $ExtraArgs are appended to the SCons command line.
function Invoke-SCons([string[]]$ExtraArgs) {
	$python = Get-Python
	$sconsArgs = @("platform=windows", "compiledb=yes", "-j$env:NUMBER_OF_PROCESSORS")
	if ($Release) {
		$sconsArgs += "target=template_release"
	} elseif ($Fast) {
		$sconsArgs += "target=template_debug"
	} else {
		$sconsArgs += @("target=template_debug", "dev_build=yes")
	}
	if ($ExtraArgs) {
		$sconsArgs += $ExtraArgs
	}

	Write-Host "scons $($sconsArgs -join ' ')" -ForegroundColor Cyan
	Push-Location $root
	try {
		& $python -m SCons @sconsArgs | Out-Host
		return $LASTEXITCODE
	} finally {
		Pop-Location
	}
}

function Invoke-Build {
	exit (Invoke-SCons $Extra)
}

# Runs Godot headless in this console with the given arguments, waits for it, and returns its exit code.
# Start-Process -Wait is needed because PowerShell doesn't wait for the (GUI) Godot .exe on its own.
function Invoke-GodotHeadless([string]$Godot, [string[]]$GodotArgs) {
	$allArgs = @("--headless", "--path", "`"$(Join-Path $root 'project')`"") + $GodotArgs
	$process = Start-Process -FilePath $Godot -ArgumentList $allArgs -Wait -PassThru -NoNewWindow
	return $process.ExitCode
}

function Invoke-Test {
	$godot = if ($env:GODOT) { $env:GODOT } else { "C:\MyStuff\Games\Godot_v4.7.2-stable_win64.exe" }
	if (-not (Test-Path $godot)) {
		Write-Host "Godot not found at $godot. Set `$env:GODOT to the Godot .exe." -ForegroundColor Red
		exit 1
	}

	$openCppCoverage = $null
	if ($Coverage) {
		$found = Get-Command OpenCppCoverage -ErrorAction SilentlyContinue
		$openCppCoverage = if ($found) { $found.Source } else { "C:\Program Files\OpenCppCoverage\OpenCppCoverage.exe" }
		if (-not (Test-Path $openCppCoverage)) {
			Write-Host "OpenCppCoverage not found. Install it with:  winget install OpenCppCoverage.OpenCppCoverage" -ForegroundColor Red
			exit 1
		}
	}

	# Same as `phonon build` (dev build, so it has the .pdb that coverage needs), plus the tests.
	# The DLL name doesn't change, so the editor will load this build too (harmless).
	$buildCode = Invoke-SCons @("tests=yes")
	if ($buildCode -ne 0) {
		Write-Host "Build failed, tests not run." -ForegroundColor Red
		exit $buildCode
	}

	# Godot only loads the extension once the project has been imported (.godot/extension_list.cfg)
	if (-not (Test-Path (Join-Path $root "project\.godot\extension_list.cfg"))) {
		Write-Host "Importing project (first run only)..." -ForegroundColor Cyan
		Invoke-GodotHeadless $godot @("--import") | Out-Null
	}

	Write-Host "Running unit tests..." -ForegroundColor Cyan
	$userArgs = @()
	if ($Extra) {
		$userArgs = @("--") + $Extra
	}
	$testArgs = @("--script", "res://tests/run.gd") + $userArgs
	if ($Coverage) {
		# OpenCppCoverage starts Godot itself and records which lines of src/ ran (read from the .pdb, no special build needed)
		$out = Join-Path $root "coverage"
		Remove-Item $out -Recurse -ErrorAction SilentlyContinue
		$coverageArgs = @(
			"--quiet",
			"--modules", "Phonon2D.windows",
			"--sources", (Join-Path $root "src"),
			"--excluded_sources", (Join-Path $root "src\gen"),
			"--export_type", "html:$out",
			"--export_type", "cobertura:$(Join-Path $out 'coverage.xml')",
			"--", $godot, "--headless", "--path", (Join-Path $root "project")
		) + $testArgs
		& $openCppCoverage @coverageArgs | Out-Host
		$exitCode = $LASTEXITCODE
		Write-Host "Coverage report: $(Join-Path $out 'index.html')" -ForegroundColor Cyan
	} else {
		$exitCode = Invoke-GodotHeadless $godot $testArgs
	}
	if ($exitCode -eq 0) {
		Write-Host "All tests passed." -ForegroundColor Green
	} else {
		Write-Host "Tests FAILED (exit code $exitCode)." -ForegroundColor Red
	}
	exit $exitCode
}

switch ($Command) {
	"build" { Invoke-Build }
	"test" { Invoke-Test }
	"help" { Show-Help }
	default {
		Write-Host "Unknown command '$Command'." -ForegroundColor Red
		Show-Help
		exit 1
	}
}
