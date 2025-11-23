# Docker Troubleshooting

## Issue: Docker Engine Not Responding

If you see "cannot find the file specified" errors:

### Quick Fixes:

1. **Restart Docker Desktop:**
   - Right-click Docker icon in system tray
   - Click "Restart"
   - Wait 30-60 seconds for full startup

2. **Check Docker Desktop Status:**
   - Open Docker Desktop application
   - Look for "Docker Desktop is running" message
   - Check if there are any error messages

3. **Verify in Docker Desktop:**
   - Settings → General → Ensure "Use the WSL 2 based engine" is checked
   - Settings → Resources → Ensure enough resources allocated

4. **Test Docker:**
   ```powershell
   # Wait a moment, then test
   Start-Sleep -Seconds 10
   docker ps
   ```

### Alternative: Manual Build

If Docker continues to have issues, you can build directly once Docker is working:

```powershell
# Once Docker is ready:
cd "C:\Users\Sainatha Yatham\Documents\GauntletAI\Week5\TerraFirma\lidar_challenge"
docker build -t rover-visualizer .
```

### Or Use WSL Directly (if Ubuntu installs)

If you can get Ubuntu WSL working:
```bash
wsl -d Ubuntu-22.04
cd "/mnt/c/Users/Sainatha Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge"
./scripts/quick_test.sh
```

