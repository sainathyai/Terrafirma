# Windows Setup Guide

## Option 1: WSL (Recommended - Easiest)

Windows Subsystem for Linux allows you to run the Linux emulator directly:

1. **Install WSL**:
   ```powershell
   wsl --install
   ```
   Restart your computer when prompted.

2. **In WSL terminal**, navigate to your project:
   ```bash
   cd /mnt/c/Users/YourName/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge
   ```

3. **Build and run emulator** (same as Linux):
   ```bash
   make extract
   make
   make run
   ```

4. **Your visualization app** can also run in WSL, or connect from Windows if you port the networking code.

## Option 2: Windows Native Port

I've created `rover_emulator_windows.cpp` which uses Winsock instead of POSIX sockets.

### Requirements:
- MinGW-w64 or MSYS2
- Or Visual Studio with Windows SDK

### Build with MinGW/MSYS2:
```bash
# Use the Windows Makefile
make -f Makefile.windows

# Or manually:
g++ -std=c++17 emulator/rover_emulator_windows.cpp -o rover_emulator.exe -lws2_32
```

### Build with Visual Studio:
Create a new C++ project and:
1. Add `rover_emulator_windows.cpp` and `rover_profiles.h`
2. Link against `ws2_32.lib`
3. Set C++ standard to C++17

### Extract data files:
You'll need a tool that can extract `.tar.xz` files on Windows:
- 7-Zip
- WinRAR
- Or use WSL: `tar -xJf data/rover1.dat.tar.xz -C data/`

## Option 3: Docker

Run everything in a Linux container:

```bash
# Create Dockerfile (Linux-based)
docker build -t rover-emulator .
docker run -it rover-emulator
```

## Recommendation

**Use WSL** - it's the easiest and requires no code changes. The emulator and your visualization app can both run in WSL, and you can even use X11 forwarding or WSLg to display the GUI on Windows.

## Testing Your Visualization App on Windows

Your visualization app also uses POSIX sockets. You have two options:

1. **Port to Windows**: Update `src/network/udp_socket.cpp` to use Winsock
2. **Use WSL**: Run both emulator and visualizer in WSL

Would you like me to create a Windows-compatible version of the UDP socket code for your visualization app?

