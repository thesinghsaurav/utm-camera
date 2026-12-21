<p align="center"><img src="assets/icon.png" width="120" alt="UTM Camera app icon"></p>

# UTM Camera — MacBook Webcam for Windows Virtual Machines on UTM

Share your MacBook’s built-in webcam with **Windows 11 ARM64** running in UTM on an Apple silicon Mac. UTM Camera streams 720p video from macOS to a virtual webcam called **MacBook Camera** in the Windows Camera app.

This independent project is unaffiliated with UTM. It supports video only. Use a trusted private VM because [video traffic is unencrypted](#privacy-and-network-limits).

## Download UTM Camera for macOS and Windows 11 ARM64

Install both parts of [UTM Camera 1.1](https://github.com/thesinghsaurav/utm-camera/releases/tag/v1.1).

| System | Download | Installation |
| --- | --- | --- |
| Mac host | [macOS app for Apple silicon](https://github.com/thesinghsaurav/utm-camera/releases/download/v1.1/UTM-Camera-macOS-arm64.zip) | Extract the ZIP and move UTM Camera.app to Applications. |
| Windows guest | [Windows 11 ARM64 virtual camera and receiver](https://github.com/thesinghsaurav/utm-camera/releases/download/v1.1/UTM-Camera-Windows-arm64.zip) | Extract all files together inside the VM. |

The Mac app is ad hoc signed and has not been notarized. The Windows binaries are unsigned. The packaged setup script still needs a clean VM installation test.

## Set up Windows once

1. Install UTM at `/Applications/UTM.app`. Start Windows 11 ARM64 using Shared Network and install UTM Guest Tools with the QEMU Guest Agent.
2. Open the extracted Windows folder and confirm that `MacCamera.dll`, `Receiver.exe` and [Setup.ps1](windows/Setup.ps1) are together.
3. Review the script and run `./Setup.ps1` from that folder in an elevated native ARM64 PowerShell. It installs the two binaries under `C:\Program Files\UTMCamera` and registers the camera source for all users.

## How to use your MacBook webcam in a UTM Windows VM

Open **UTM Camera.app** on your Mac. Enter the exact UTM VM name or UUID. Leave **Windows** unchanged if that is your VM name. Click **Start Sharing** and allow camera access.

Open **Camera** inside Windows and switch cameras until you see **MacBook Camera**. Check for live motion. Click **Stop Sharing** or close the Mac window to end the stream.

## Privacy and network limits

Use only with a trusted VM and private virtual network. The app uses utmctl to discover the guest, deliver a random per-session token and launch the receiver with guest agent privileges. The host checks the guest address and token. Raw NV12 video travels **unencrypted** over TCP to the guest. Other users inside the VM may access the virtual camera during sharing. The bridge does not save recordings or use a cloud service.

## Troubleshooting webcam access in Windows Camera

| Symptom | Check |
| --- | --- |
| VM unavailable | Confirm the VM name, Guest Agent and a guest address in 192.168.64.x. |
| Receiver unavailable | Verify the install folder and connectivity to the Mac at 192.168.64.1 on TCP port 45765. |
| No picture | Check macOS camera permission, start sharing first and reopen Windows Camera. Check Windows camera privacy settings. |

## Frequently asked questions

### Does UTM Camera use USB webcam passthrough?

The Mac app sends video over UTM Shared Network. The receiver exposes it through Windows Media Foundation, so you can leave the built-in camera attached to macOS.

### Why is MacBook Camera missing from Windows 11?

The virtual camera appears during an active sharing session. Start sharing on the Mac before opening Windows Camera. If the device is still missing, check that you installed the Windows receiver and that the QEMU Guest Agent is running.

### Does this work with Windows on Arm, Intel Macs or iPhones?

The downloads pair an Apple silicon Mac with a Windows 11 on Arm guest. Version 1.1 has no Intel Mac, Windows x64 or iOS build.

## Build the SwiftUI app and Windows ARM64 receiver from source

Install Xcode Command Line Tools and extract the macOS distribution of [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases). Run from the repository root.

```sh
scripts/build-mac.sh
LLVM_MINGW="/path/to/llvm-mingw" scripts/build-windows.sh
```

The Mac app is signed locally. To use your own square PNG, run `ICON_PATH=/path/to/icon.png scripts/build-mac.sh`.

Use `build/UTM Camera.app` on the Mac. Copy `build/MacCamera.dll`, `build/Receiver.exe` and `windows/Setup.ps1` into one folder in the guest and follow [Windows setup](#set-up-windows-once).

## Uninstall UTM Camera

Stop sharing and close Windows camera apps. Run `./Setup.ps1 -Uninstall` in elevated ARM64 PowerShell to remove the COM server registration, installed binaries and session file. Move UTM Camera.app to Trash.
