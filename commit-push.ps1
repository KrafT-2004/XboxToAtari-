<#
.SYNOPSIS
    Stage, commit (if there are changes), and push to the personal GitHub repo
    (KrafT-2004/XboxToAtari-) without interfering with corporate Git settings.

.EXAMPLE
    .\commit-push.ps1 "Update Flashback X special button masks"

.EXAMPLE
    .\commit-push.ps1
#>
[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [string]$Message
)

$ErrorActionPreference = "Stop"

$ExpectedUser   = "KrafT-2004"
$ExpectedEmail  = "KrafT-2004@users.noreply.github.com"
$ExpectedRemote = "https://github.com/KrafT-2004/XboxToAtari-.git"

# Ensure we run from the repository root (folder where this script lives)
Push-Location $PSScriptRoot
try {
    if (-not (Test-Path ".git")) {
        Write-Error "No Git repository found in $PSScriptRoot."
    }

    # Ensure local repo uses personal identity & isolated credentials (not corporate)
    git config --local user.name $ExpectedUser
    git config --local user.email $ExpectedEmail
    git config --local credential.useHttpPath true
    git config --local credential.username $ExpectedUser

    $currentRemote = (git remote get-url origin 2>$null)
    if ($currentRemote -ne $ExpectedRemote) {
        if ($currentRemote) {
            git remote set-url origin $ExpectedRemote
        } else {
            git remote add origin $ExpectedRemote
        }
    }

    $branch = (git rev-parse --abbrev-ref HEAD).Trim()
    if (-not $branch) {
        $branch = "main"
    }

    Write-Host "Repository: $ExpectedRemote (branch: $branch)" -ForegroundColor Cyan
    Write-Host "Author:     $ExpectedUser <$ExpectedEmail>" -ForegroundColor DarkCyan

    # Stage all tracked/untracked files (respecting .gitignore)
    git add -A

    # Check whether there are staged changes to commit
    git diff --cached --quiet
    $hasStagedChanges = ($LASTEXITCODE -ne 0)

    if ($hasStagedChanges) {
        if ([string]::IsNullOrWhiteSpace($Message)) {
            $Message = Read-Host "Commit message (English, leave blank for default)"
            if ([string]::IsNullOrWhiteSpace($Message)) {
                $timestamp = Get-Date -Format "yyyy-MM-dd HH:mm"
                $Message = "Update project files ($timestamp)"
            }
        }

        Write-Host "Committing changes: $Message" -ForegroundColor Yellow
        git commit -m $Message
        if ($LASTEXITCODE -ne 0) {
            throw "git commit failed with exit code $LASTEXITCODE."
        }
    } else {
        Write-Host "No local changes to commit. Pushing existing commits..." -ForegroundColor DarkGray
    }

    Write-Host "Pushing to origin/$branch..." -ForegroundColor Green
    git push -u origin $branch
    if ($LASTEXITCODE -ne 0) {
        throw "git push failed with exit code $LASTEXITCODE."
    }

    Write-Host "Done! Repository synced with origin/$branch." -ForegroundColor Green
}
finally {
    Pop-Location
}
