<p align="center"><img src="assets/icon.png" width="120" alt="UTM Camera app icon"></p>

# UTM Camera — MacBook webcam for Windows 11 ARM64

Use your MacBook camera in the Windows Camera app inside a UTM virtual machine on Apple silicon. A native SwiftUI app sends 720p video to a Windows Media Foundation virtual camera named **MacBook Camera**.

Independent project, unaffiliated with UTM. Video only. The current build targets a macOS host and a Windows 11 ARM64 guest. It does not include an iPhone app or an x64 Windows build.

## Downloads

[Download for Mac (Apple silicon)](https://github.com/thesinghsaurav/utm-camera/releases/download/v1.1/UTM-Camera-macOS-arm64.zip) · [Download for Windows 11 ARM64](https://github.com/thesinghsaurav/utm-camera/releases/download/v1.1/UTM-Camera-Windows-arm64.zip)

Download both archives. Extract the Mac app into Applications and unpack the Windows ZIP inside your VM. Skip the build instructions and start at [Windows setup](#set-up-windows-once) step 1, then proceed to step 3 using the extracted files. See the [release notes and checksums](https://github.com/thesinghsaurav/utm-camera/releases/tag/v1.1) for signing and testing limitations.

## Build on your Mac

Install Xcode Command Line Tools and extract the macOS distribution of [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases). Run from the repository root.

```sh
scripts/build-mac.sh
LLVM_MINGW="/path/to/llvm-mingw" scripts/build-windows.sh
```

The Mac app is signed locally. To use your own square PNG, run `ICON_PATH=/path/to/icon.png scripts/build-mac.sh`.

## Set up Windows once

1. Install UTM at `/Applications/UTM.app`. Start Windows 11 ARM64 using Shared Network and install UTM Guest Tools with the QEMU Guest Agent.
2. Copy `build/MacCamera.dll`, `build/Receiver.exe` and [Setup.ps1](windows/Setup.ps1) into one temporary folder inside Windows.
3. Review the script and run `./Setup.ps1` from that folder in an elevated native ARM64 PowerShell. It installs the two binaries under `C:\Program Files\UTMCamera` and registers the camera source for all users.

## Share the camera

Open **build/UTM Camera.app** on your Mac. Enter the exact UTM VM name or UUID. Leave **Windows** unchanged if that is your VM name. Click **Start Sharing** and allow camera access.

Open **Camera** inside Windows and switch cameras until you see **MacBook Camera**. Check for live motion. Click **Stop Sharing** or close the Mac window to end the stream.

## Privacy and network limits

Use only with a trusted VM and private virtual network. The app uses utmctl to discover the guest, deliver a random per-session token and launch the receiver with guest agent privileges. The host checks the guest address and token. Raw NV12 video travels **unencrypted** over TCP to the guest. Other users inside the VM may access the virtual camera during sharing. The bridge does not save recordings or use a cloud service.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| VM unavailable | Confirm the VM name, Guest Agent and a guest address in 192.168.64.x. |
| Receiver unavailable | Verify the install folder and connectivity to the Mac at 192.168.64.1 on TCP port 45765. |
| No picture | Check macOS camera permission, start sharing first and reopen Windows Camera. Check Windows camera privacy settings. |

## Remove

Stop sharing and close Windows camera apps. Run `./Setup.ps1 -Uninstall` in elevated ARM64 PowerShell to remove the COM server registration, installed binaries and session file. Move UTM Camera.app to Trash.
