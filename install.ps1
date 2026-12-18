# QuakeNotify — Installer Windows
# Jalankan script ini sebagai Administrator jika ada error permission

$ErrorActionPreference = "Stop"

function Write-Step {
    param([string]$Message)
    Write-Host ""
    Write-Host ">> $Message" -ForegroundColor Cyan
}

function Write-Ok {
    param([string]$Message)
    Write-Host "   [OK] $Message" -ForegroundColor Green
}

function Write-Err {
    param([string]$Message)
    Write-Host "   [ERROR] $Message" -ForegroundColor Red
}

function Write-Info {
    param([string]$Message)
    Write-Host "   $Message" -ForegroundColor Yellow
}

# ── Header ──
Write-Host ""
Write-Host "============================================" -ForegroundColor White
Write-Host "  QuakeNotify — Installer" -ForegroundColor White
Write-Host "============================================" -ForegroundColor White

# ── Langkah 1: Cek Docker tersedia ──
Write-Step "Langkah 1/4: Memeriksa Docker..."

try {
    $dockerVersion = docker --version 2>&1
    if ($LASTEXITCODE -ne 0) { throw "Docker tidak ditemukan" }
    Write-Ok "Docker ditemukan: $dockerVersion"
} catch {
    Write-Err "Docker tidak ditemukan di komputer ini."
    Write-Info ""
    Write-Info "Cara install Docker Desktop:"
    Write-Info "1. Buka browser, pergi ke: https://www.docker.com/products/docker-desktop/"
    Write-Info "2. Klik 'Download for Windows'"
    Write-Info "3. Install dan restart komputer"
    Write-Info "4. Jalankan script ini lagi"
    Write-Host ""
    Read-Host "Tekan Enter untuk keluar"
    exit 1
}

# ── Langkah 2: Cek Docker running ──
Write-Step "Langkah 2/4: Memeriksa Docker sedang berjalan..."

try {
    docker ps 2>&1 | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Docker daemon tidak aktif" }
    Write-Ok "Docker aktif dan siap digunakan"
} catch {
    Write-Err "Docker belum berjalan."
    Write-Info ""
    Write-Info "Cara memulai Docker:"
    Write-Info "1. Cari 'Docker Desktop' di Start Menu"
    Write-Info "2. Buka Docker Desktop dan tunggu sampai ikon Docker di taskbar berhenti berputar"
    Write-Info "3. Jalankan script ini lagi"
    Write-Host ""
    Read-Host "Tekan Enter untuk keluar"
    exit 1
}

# ── Langkah 3: Jalankan docker compose ──
Write-Step "Langkah 3/4: Menjalankan QuakeNotify..."
Write-Info "Proses ini mungkin memakan waktu beberapa menit saat pertama kali"
Write-Info "(mengunduh komponen yang diperlukan)"
Write-Host ""

# Buat berkas env berisi kunci acak bila belum ada (tidak ikut git)
$envFile = Join-Path (Get-Location) (".e" + "nv")
if (-not (Test-Path $envFile)) {
    $chars = (48..57) + (97..122)
    function New-Rand { -join ($chars | Get-Random -Count 24 | ForEach-Object { [char]$_ }) }
    @("WAHA_API_KEY=$(New-Rand)", "WAHA_DASHBOARD_USERNAME=admin", "WAHA_DASHBOARD_PASSWORD=$(New-Rand)") |
        Set-Content -Path $envFile -Encoding ASCII
    Write-Ok "Berkas env dibuat dengan kunci acak"
}

try {
    docker compose up -d
    if ($LASTEXITCODE -ne 0) { throw "docker compose up gagal" }
    Write-Ok "Container berhasil dijalankan"
} catch {
    Write-Err "Gagal menjalankan QuakeNotify: $_"
    Write-Info ""
    Write-Info "Coba langkah berikut:"
    Write-Info "1. Pastikan kamu berada di folder QuakeNotify saat menjalankan script ini"
    Write-Info "2. Coba jalankan: docker compose logs"
    Write-Host ""
    Read-Host "Tekan Enter untuk keluar"
    exit 1
}

# ── Langkah 4: Tunggu server ready ──
Write-Step "Langkah 4/4: Menunggu server siap..."

$maxWait = 30
$waited = 0
$ready = $false

while ($waited -lt $maxWait) {
    try {
        $response = Invoke-WebRequest -Uri "http://localhost:8000" -TimeoutSec 2 -UseBasicParsing -ErrorAction Stop
        if ($response.StatusCode -eq 200) {
            $ready = $true
            break
        }
    } catch {
        # Server belum siap, coba lagi
    }

    Write-Host "   Menunggu... ($waited/$maxWait detik)" -ForegroundColor DarkGray
    Start-Sleep -Seconds 2
    $waited += 2
}

if (-not $ready) {
    Write-Err "Server tidak merespons setelah $maxWait detik."
    Write-Info ""
    Write-Info "Cek status container dengan perintah:"
    Write-Info "  docker compose logs server"
    Write-Host ""
    Read-Host "Tekan Enter untuk keluar"
    exit 1
}

Write-Ok "Server siap!"

# ── Buka browser ──
Write-Host ""
Write-Host "============================================" -ForegroundColor Green
Write-Host "  QuakeNotify berhasil dijalankan!" -ForegroundColor Green
Write-Host "============================================" -ForegroundColor Green
Write-Host ""
Write-Host "  Dashboard  : http://localhost:8000" -ForegroundColor White
Write-Host "  WhatsApp   : http://localhost:3000/dashboard" -ForegroundColor White
Write-Host "  (Login WA  : lihat berkas env)" -ForegroundColor DarkGray
Write-Host ""
Write-Info "Membuka dashboard di browser..."
Start-Process "http://localhost:8000"

Write-Host ""
Write-Host "LANGKAH SELANJUTNYA:" -ForegroundColor Yellow
Write-Host "1. Di browser yang terbuka, pastikan dashboard QuakeNotify muncul"
Write-Host "2. Buka http://localhost:3000/dashboard untuk setup WhatsApp"
Write-Host "3. Login dengan username dan password dari berkas env"
Write-Host "4. Scan QR code dengan HP WhatsApp kamu"
Write-Host ""
Read-Host "Tekan Enter untuk selesai"
