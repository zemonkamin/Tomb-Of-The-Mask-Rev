# Tomb of the Mask — Windows Port

An independent, reverse-engineered C++ reconstruction and Windows port of **Tomb of the Mask 1.6**, based on the original iOS release (build 35). This repository contains the Windows implementation and the prepared resources needed to build it; it is not the original Unity/C# source tree.

## Supported targets

| Target | Architectures | Toolset |
| --- | --- | --- |
| Windows Phone 8.1 | ARM, x86 emulator | v120_wp81 |
| Windows 8.1 | x86, x64, ARM | v120 |
| UWP | x86, x64, ARM | v140, Windows SDK 10.0.10240.0 |

## Building

Use Visual Studio 2015 with the C++ tools and the corresponding Windows/Phone 8.1 SDKs and VS2013 toolsets. Open `Tomb of the Mask.sln`, or one of the three platform-specific solutions.

Alternatively, run PowerShell from the repository root:

```powershell
.\Build.ps1
.\Build.ps1 -Target WindowsPhone81 -Architecture ARM
.\Build.ps1 -Target Windows81 -Architecture x64
.\Build.ps1 -Target UWP
```

Fresh build output, intermediate files and newly generated packages go into `Build/`. New installable packages are written to `Build/Packages/`. The preserved release snapshot in `Packages/` is not overwritten by these commands.

The runtime assets and generated C++ data tables are already included. Building does not require the original IPA, Python, Unity, IL2CPP tools or a decompiler.

## Prebuilt packages and signing

`Packages/` contains the preserved WP8.1 ARM, Windows 8.1 x86/x64/ARM and UWP packages, with their original identities and certificates.

Fresh source builds use a generic development publisher. `Signing/SignPackages.ps1` generates a local development certificate when needed and signs new Windows 8.1/UWP packages. Generated private keys are ignored by Git. Certificate trust is not installed automatically. WP8.1 packages use unsigned developer deployment.

## Port settings and status

- Purchases are handled locally and are free in this Windows adaptation.
- Tutorials are disabled in Windows builds. Their implementation, animations and resources are retained. Set `TutorialsEnabled` to `true` in `Game/Source/Core/PortOptions.h` to enable them again.
- New sessions start with the normal default progress and inventory. Existing installed application saves are separate from repository configuration.
- Original Apple Game Center services are not implemented. The port provides a local best-score display and Windows sharing instead.

The Windows targets have been built and the reconstruction has undergone native logic, resource and offscreen rendering checks. Full behavioral equivalence with the running iOS game, exact Unity event ordering and operation on every target device have not been verified. This is a buildable Windows port, not a claim of a complete, bit-for-bit restoration of the original source code.

## Repository layout

- `Game/Source/` — shared gameplay, rendering, UI and Windows application code.
- `Game/Assets/Runtime/` — prepared maps, sections, sprites and audio.
- `Game/Assets/Package*/` — Windows package artwork.
- `Platforms/` — platform projects and manifests.
- `Signing/` — local development signing script.
- `Packages/` — preserved release packages.

## Credits and trademarks

Tomb of the Mask and all associated trademarks, names, logos, characters, artwork, music and other original game content belong to their respective rights holders. All rights to the original game remain with those rights holders.

This is an independent reverse-engineering and porting project. It is not affiliated with, sponsored by or endorsed by the original game's developers, publishers or rights holders. No rights or license to the original game's assets or trademarks are granted by this repository.
