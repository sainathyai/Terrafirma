# WSL Setup Fix

## Issue: Docker Desktop WSL Instead of Ubuntu

When you open "WSL" from Start Menu, it may open Docker Desktop's WSL distribution instead of Ubuntu.

## Solution 1: Install Ubuntu WSL Distribution

```powershell
# List available distributions
wsl --list --online

# Install Ubuntu (usually Ubuntu-22.04 or Ubuntu)
wsl --install -d Ubuntu-22.04

# Or if Ubuntu is already installed:
wsl -d Ubuntu-22.04
```

## Solution 2: Use Specific Distribution

If Ubuntu is already installed:

```powershell
# List installed distributions
wsl --list --verbose

# Launch Ubuntu specifically
wsl -d Ubuntu
# or
wsl -d Ubuntu-22.04
```

## Solution 3: Set Default Distribution

```powershell
# Set Ubuntu as default
wsl --set-default Ubuntu-22.04

# Now "wsl" command will open Ubuntu
wsl
```

## Once in Ubuntu WSL:

```bash
# Navigate to project (use quotes for space in path)
cd "/mnt/c/Users/Sainatha Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge"

# Verify you're in the right place
pwd
ls -la

# Run setup
chmod +x scripts/quick_test.sh
./scripts/quick_test.sh
```

## Quick Check

In your current terminal, try:
```bash
# Check which distribution you're in
cat /etc/os-release

# If it says "docker-desktop", you need to switch to Ubuntu
```

