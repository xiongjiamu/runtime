# PowerShell script to update GitCode PR #1777 description
# Usage: Execute this script in an environment with network access to api.gitcode.com

$TOKEN = "camsKb84DBx-e8QW32kFZqmF"
$PR_NUMBER = 1777
$OWNER = "cann"
$REPO = "runtime"

# Read PR description from file
$DescriptionPath = "pr_1777_description.md"
if (Test-Path $DescriptionPath) {
    $Body = Get-Content $DescriptionPath -Raw
} else {
    Write-Error "Description file not found: $DescriptionPath"
    exit 1
}

# Prepare JSON payload (escape special characters for JSON)
$BodyJson = @{body = $Body} | ConvertTo-Json -Depth 10

# Try multiple methods to update PR
Write-Host "Attempting to update PR #$PR_NUMBER description..."
Write-Host ""

# Method 1: Invoke-RestMethod (native PowerShell)
try {
    Write-Host "Method 1: Using Invoke-RestMethod..."
    $Headers = @{
        "Authorization" = "Bearer $TOKEN"
        "Content-Type" = "application/json"
        "Accept" = "application/vnd.github+json"
    }
    
    $Uri = "https://api.gitcode.com/api/v5/repos/$OWNER/$REPO/pulls/$PR_NUMBER"
    
    $Response = Invoke-RestMethod -Uri $Uri -Method Patch -Headers $Headers -Body $BodyJson -ErrorAction Stop
    
    Write-Host "✓ Success! PR description updated via Invoke-RestMethod"
    Write-Host "PR URL: https://gitcode.com/$OWNER/$REPO/pull/$PR_NUMBER"
    exit 0
    
} catch {
    Write-Host "✗ Method 1 failed: $($_.Exception.Message)"
    Write-Host ""
}

# Method 2: curl.exe (with retry and different timeout)
try {
    Write-Host "Method 2: Using curl.exe..."
    
    # Save JSON to temp file
    $TempJson = "temp_pr_body.json"
    $BodyJson | Out-File -FilePath $TempJson -Encoding utf8
    
    # Execute curl with extended timeout
    $Result = curl.exe -X PATCH `
        -H "Authorization: Bearer $TOKEN" `
        -H "Content-Type: application/json" `
        -H "Accept: application/vnd.github+json" `
        --connect-timeout 30 `
        --max-time 60 `
        --retry 3 `
        --retry-delay 5 `
        "https://api.gitcode.com/api/v5/repos/$OWNER/$REPO/pulls/$PR_NUMBER" `
        -d "@$TempJson" `
        2>&1
    
    Remove-Item $TempJson -ErrorAction SilentlyContinue
    
    if ($Result -match "HTTP Status: 200" -or $Result -match 'number') {
        Write-Host "✓ Success! PR description updated via curl.exe"
        Write-Host "PR URL: https://gitcode.com/$OWNER/$REPO/pull/$PR_NUMBER"
        exit 0
    } else {
        Write-Host "✗ Method 2 failed: $Result"
    }
    
} catch {
    Write-Host "✗ Method 2 failed: $($_.Exception.Message)"
    Write-Host ""
}

# Method 3: Try using HTTP instead of HTTPS (less secure, but might work)
try {
    Write-Host "Method 3: Trying alternative endpoint..."
    
    $Uri = "http://api.gitcode.com/api/v5/repos/$OWNER/$REPO/pulls/$PR_NUMBER"
    $Headers = @{
        "Authorization" = "Bearer $TOKEN"
        "Content-Type" = "application/json"
    }
    
    $Response = Invoke-RestMethod -Uri $Uri -Method Patch -Headers $Headers -Body $BodyJson -ErrorAction Stop
    
    Write-Host "✓ Success! PR description updated via HTTP"
    Write-Host "PR URL: https://gitcode.com/$OWNER/$REPO/pull/$PR_NUMBER"
    exit 0
    
} catch {
    Write-Host "✗ Method 3 failed: $($_.Exception.Message)"
}

# All methods failed - provide instructions
Write-Host ""
Write-Host "========================================="
Write-Host "All automatic methods failed due to network restrictions"
Write-Host "========================================="
Write-Host ""
Write-Host "Manual update instructions:"
Write-Host "1. Visit: https://gitcode.com/$OWNER/$REPO/pull/$PR_NUMBER"
Write-Host "2. Click 'Edit' button"
Write-Host "3. Copy content from: $DescriptionPath"
Write-Host "4. Paste and save"
Write-Host ""
Write-Host "Or execute this script in an environment with network access to api.gitcode.com"

exit 1