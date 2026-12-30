# SMART SIP - building MicroSIP 3.23.7 from source with Visual Studio 2017

This folder builds **MicroSIP 3.23.7** (an MFC softphone) on top of **pjproject 2.17-dev** with
**Visual Studio 2017**, including video calling (FFmpeg / SDL2 / DirectShow). It exists because the
upstream MicroSIP source is awkward to compile: it is laid out for a different tree, needs a newer
toolchain than its notes suggest, and depends on several libraries that are not in the archive.

The result is a `microsip.exe` (about 6 MB) that registers an account, makes and answers calls, and
can be run side by side with an official install. In this project it is copied to
`C:\MicroSIP-Home-Phone\MicroSIPQ.exe`.

> Status: the full chain (SQLiteCpp, pjproject, MicroSIP) compiles and links cleanly from scratch.
> Tested at runtime: account registration and an audio call between this build and the official
> MicroSIP. **Not yet tested:** video calls. See "What is not included".

---------------------------------------------------------------------------------------------------

## 1. Quick start

Requirements on the build PC:

| Need | Notes |
|---|---|
| Visual Studio 2017 (Community, Professional or Enterprise) | Workload **Desktop development with C++** plus the **MFC and ATL support** component. Toolset **v141**. |
| Windows 10 SDK **10.0.17763.0** | Installed with the workload. |
| Windows 10 1803 or later | Provides `tar`, used to unpack the two zip archives. No 7-Zip or WinRAR is needed. |

To build, run **`build_smartsip.bat`** (double-click it). It runs `build_core.bat` and writes all
output to `build_logs\run.log`. When it finishes:

- `build_logs\result.txt` contains `DONE` on success, or a short failure code (see section 6).
- The program is `pjproject\microsip\Release\microsip.exe`.
- If `C:\MicroSIP-Home-Phone\` exists, the exe is also copied there as `MicroSIPQ.exe`. Close any
  running `MicroSIPQ.exe` first, or the copy fails (the script then reports `nocopy`).

---------------------------------------------------------------------------------------------------

## 2. Folder layout

```
SMART SIP\
  build_smartsip.bat      wrapper: runs build_core.bat, logs to build_logs\run.log
  build_core.bat          the real build script (all four steps below)
  patches\
    microsip.vcxproj      patched MicroSIP project, copied over the original every build
  pjproject\              pjproject 2.17-dev source (git master) with our edits
    pjlib\include\pj\config_site.h     feature switches (TLS, video, codecs)
    Directory.Build.targets            adds FFmpeg / SDL include and lib paths for MSBuild
    microsip\             the MicroSIP 3.23.7 source, INSIDE pjproject (this matters)
    third_party\ffmpeg\   FFmpeg 6.1 headers + .def files + generated import libs
    third_party\sdl\      SDL2 headers + .def file + generated import lib
  opus\                   Opus codec sources (library files only, from opus-codec.org) + pjinc\opus\opus.h wrapper
  openssl35_src.zip       OpenSSL 3.5.9 sources, trimmed and pre-generated (see section 5); unpacked to openssl35\ by the build
  tools\openssl\          the scripts used to produce that zip (only needed to refresh it)
  SQLiteCpp\              SQLiteCpp library with its bundled sqlite3 amalgamation
  MicroSIP-3.23.7-src.zip original MicroSIP source, used only if pjproject\microsip\ is missing
  video_deps.zip          FFmpeg / SDL2 headers and .def files (unpacked by the script)
  LICENSE                 GNU GPL v2 (see section 9)
  .gitignore              excludes build output, logs and unused folders
  build_logs\             logs from every step
```

---------------------------------------------------------------------------------------------------

## 3. What the build does

`build_core.bat` runs these steps in order. Each one is skipped if its output already exists.

**Step 0 - place the MicroSIP source inside pjproject.**
The MicroSIP project file expects to live at `pjproject\microsip\`. It references
`..\build\vs\pjproject-vs14-common-config.props`, `..\pjlib\include`, and so on. If you build
MicroSIP from wherever the archive unpacked, none of those paths resolve. The script therefore
unpacks `MicroSIP-3.23.7-src.zip` with `tar` into `pjproject\microsip\` (only if `microsip.vcxproj` is not
already there), then always copies `patches\microsip.vcxproj` over the project file.

**Step 0b - video dependencies.**
Unpacks `video_deps.zip` and builds the FFmpeg and SDL2 import libraries (see section 4).

**Step 1 - SQLiteCpp.**
Compiles SQLiteCpp and sqlite3 directly with `cl` and `lib`, producing
`SQLiteCpp\build\Release\SQLiteCpp.lib` and `SQLiteCpp\build\sqlite3\Release\sqlite3.lib`.

**Step 2 - pjproject.**
`msbuild pjproject\pjproject-vs14.sln /t:libpjproject /p:Configuration=Release-Static /p:Platform=Win32`
with the toolset and SDK overridden (section 5). This builds all pjproject libraries and links them
into `libpjproject-i386-Win32-vc14-Release-Static.lib`.

**Step 3 - MicroSIP.**
`msbuild pjproject\microsip\microsip.vcxproj /p:Configuration=Release /p:Platform=Win32` with the
same overrides. MicroSIP picks up the pjproject library through a `#pragma comment(lib, ...)` in
`mainDlg.h`.

---------------------------------------------------------------------------------------------------

## 4. Where each dependency came from

| Dependency | Version | Where it came from |
|---|---|---|
| MicroSIP source | 3.23.7 | The source release archive from microsip.org (`MicroSIP-3.23.7-src`). |
| pjproject | 2.17-dev (git master) | Cloned from https://github.com/pjsip/pjproject, `master` at commit `bd69054a696054db8fb4e62b759a3ecaf26c0189` (origin/master when it was cloned), in `pjproject\`. MicroSIP 3.23.x needs a recent master, not a 2.14/2.15 release. Our edits on top are listed in section 5. |
| SQLiteCpp + sqlite3 | current | Cloned from https://github.com/SRombauts/SQLiteCpp, `master` at commit `d07876c3090fa57f92af9e7fc92bb4b3f3c27390`, in `SQLiteCpp\`; sqlite3 is its bundled amalgamation (`sqlite3.c`). |
| libsrtp, speex, GSM, iLBC, G.722.1, libyuv, WebRTC AEC, resample, etc. | bundled | Already inside `pjproject\third_party\`. Nothing to download. |
| FFmpeg **headers** | 6.1.4 (tag n6.1.4) | FFmpeg source release. `avconfig.h` and `ffversion.h` are generated files that do not exist in a plain source tree, so they were generated to match 6.1.4. |
| FFmpeg **DLLs** | 6.1.4 x86: avcodec-60, avformat-60, avutil-58, swscale-7 | Taken from the official MicroSIP install (they ship with it). Built with libx264 (H.264) but no libvpx. |
| SDL2 headers | SDL2 branch | SDL2 source headers. |
| `SDL2.dll` | x86 | Taken from the official MicroSIP install. |
| DirectShow | n/a | Part of the Windows SDK. pjproject's DirectShow video device uses the `BaseClasses` in `pjproject\third_party\`. |

### Making FFmpeg and SDL2 link without their SDKs

Official FFmpeg and SDL2 development packages were not used. Instead:

1. The export list of each DLL (`avcodec-60.dll`, ...) was dumped to a `.def` file.
2. The script turns each `.def` into an import library:
   `lib /def:avcodec.def /machine:x86 /out:avcodec.lib`
3. pjproject then links against those import libraries and the DLLs are loaded at run time.

The `.def` files and headers are packed in `video_deps.zip`, which unpacks into
`pjproject\third_party\ffmpeg\` and `pjproject\third_party\sdl\`. At run time the exe needs the
matching DLLs beside it: `avcodec-60.dll`, `avformat-60.dll`, `avutil-58.dll`, `swscale-7.dll` and
`SDL2.dll`. The DLL
versions must match the headers.

---------------------------------------------------------------------------------------------------

## 5. Problems we hit and how each was fixed

If you are stuck on MicroSIP, this is probably the useful part. Errors in the order they appeared.

| Problem | Cause | Fix |
|---|---|---|
| Cannot build with Visual Studio 2010 | MicroSIP 3.23 uses C++14 (`make_unique`, `constexpr`) and pjproject needs VS2015 or newer. | Use **VS2017, toolset v141**. |
| Project cannot find `..\build\vs\...props`, `..\pjlib\include` | The MicroSIP project must sit inside pjproject. | Put the source at `pjproject\microsip\` (step 0). |
| pjproject projects fail with **MSB8036: Windows SDK 8.1 not found** | pjproject's build files target older SDKs. | `/p:WindowsTargetPlatformVersion=10.0.17763.0 /p:PlatformVersion=10.0.17763.0`. |
| Wrong toolset is used | pjproject's props files hard-code `BuildToolset=v143`. | Override on the command line: `/p:BuildToolset=v141`. |
| SQLiteCpp: `CMake 3.16 or higher is required` | VS2017 bundles CMake 3.12. | Skip CMake and compile SQLiteCpp and sqlite3 directly with `cl` / `lib` (step 1). |
| `std::filesystem` not found | Needs C++17. | `/std:c++17` and `/Zc:__cplusplus` (set in the patched `microsip.vcxproj`). |
| `std::random_shuffle` is not a member of `std` (RinginDlg.cpp) | Removed in C++17. | Define `_HAS_AUTO_PTR_ETC=1`. |
| Linker: unresolved `_pjsua_vid_*`, `_pjmedia_get_vid_subsys`, `_pjmedia_vid_dev_refresh` | `_GLOBAL_VIDEO` is already defined in MicroSIP's `const.h`, so it always calls the video API, but pjproject was built without video. | Set `PJMEDIA_HAS_VIDEO` and `PJSUA_HAS_VIDEO` to 1 in `config_site.h`, then supply FFmpeg and SDL2. |
| `log.h` error C2059 after adding `config_site.h` options | Defining `PJ_LOG_HAS_CR` clashes with a pjlib enum. | Do not define it. |
| `libavutil/avutil.h` or `SDL.h` not found even though `INCLUDE` was set | MSBuild's compiler task ignores the `INCLUDE` environment variable. | `pjproject\Directory.Build.targets` prepends the FFmpeg and SDL folders to `IncludePath` and `LibraryPath`. |
| `tar: could not chdir to 'C:\...\SMART SIP"'` | A trailing backslash in a batch variable escapes the closing quote. | Use `-C "%ROOT:~0,-1%"`. |
| Double-clicking the bat file seemed to do nothing | Output went to a console that closed instantly. | `build_smartsip.bat` redirects everything to `build_logs\run.log`. |

Warnings that are harmless and were left alone: `_NODISCARD` macro redefinition in
`lib\messageboxx.h`, and C4204 in FFmpeg's `rational.h`.

### The MicroSIP project patch

`patches\microsip.vcxproj` is the original project with these changes, applied to all six
configurations:

- Removed `chkstk_ms.lib;bcg729.lib;opus.lib;` from the link list and added
  `SQLiteCpp.lib;sqlite3.lib;`.
- Include path `..\third_party\SQLiteCpp` replaced with
  `..\..\SQLiteCpp\include;..\..\SQLiteCpp\sqlite3`.
- Library path prefixed with `..\..\SQLiteCpp\build\$(Configuration);..\..\SQLiteCpp\build\sqlite3\$(Configuration);`.
- `<LanguageStandard>stdcpp17</LanguageStandard>` and `/Zc:__cplusplus` added to every compile.
- Preprocessor definitions now start with `_HAS_AUTO_PTR_ETC=1;`.

### The pjproject feature switches (`config_site.h`)

On: IPv6, TLS through **Schannel** (`PJ_SSL_SOCK_IMP_SCHANNEL`), SRTP, WebRTC echo cancellation,
video (FFmpeg H.264/VP8/VP9 codec wrappers, SDL2 and DirectShow video devices, libyuv),
`PJSUA_MAX_ACC` and `PJSUA_MAX_CALLS` 32, log level 5.
Opus: on, built from the `opus\` folder (see below).
DTLS-SRTP: on (`PJMEDIA_SRTP_HAS_DTLS`), using OpenSSL built from `openssl35_src.zip` (see below).
Off: OpenGL, V4L2, libvpx, OpenH264, bcg729 (G.729), SILK, AMR.

### OpenSSL (DTLS-SRTP only)

DTLS-SRTP is the media-encryption mode the official MicroSIP offers in its upper SRTP settings
(`UDP/TLS/RTP/SAVP` with a `fingerprint` line in the SDP). It needs OpenSSL inside pjmedia. SIP TLS
(port 5061) is deliberately left on Windows Schannel, so only `transport_srtp_dtls.c` uses OpenSSL.

OpenSSL's own build needs a Windows-style Perl, which most machines do not have. So the sources are
pre-processed once on another machine (`tools\openssl\`: Configure for `VC-WIN32 no-asm no-shared`,
run the generator rules, list the sources for `libcrypto` and `libssl`) and shipped as
`openssl35_src.zip` (OpenSSL 3.5.9 LTS, Apache 2.0) with one `cl` response file per source folder.
Build step `0e` unpacks it to `openssl35\` and compiles it with `cl` into `openssl35\build\libcrypto.lib`
and `libssl.lib`. No Perl or NASM is needed. `build_core.bat` adds the include and lib paths, and
`patches\microsip.vcxproj` links `libssl.lib;libcrypto.lib;crypt32.lib`.

### Opus

`build_core.bat` step 0c compiles the C files in `opus\celt`, `opus\silk`, `opus\silk\float` and
`opus\src` with `cl /MT /DOPUS_BUILD /DUSE_ALLOCA` (float build, no SIMD) into
`opus\build\opus.lib`. pjmedia includes `<opus/opus.h>`, so `Directory.Build.targets` adds
`opus\pjinc` to the include path; the wrapper header there forwards to `opus\include\opus.h`.
`opus.lib` is linked into MicroSIP through the patched `microsip.vcxproj`. `config_site.h` sets
`PJMEDIA_HAS_OPUS_CODEC 1`. Opus is BSD-licensed (`opus\COPYING`). Result code `failopus` means this
step failed (`build_logs\0c_opus.log`).

---------------------------------------------------------------------------------------------------

## 6. Result codes in `build_logs\result.txt`

| Code | Meaning | Look at |
|---|---|---|
| `DONE` | Everything built and the exe was copied (or no copy was needed). | |
| `novs` | VS2017 C++ tools or `vcvars32.bat` not found. | Install the workload and MFC component. |
| `nosrc` | `pjproject\microsip\` is missing and `MicroSIP-3.23.7-src.zip` could not be unpacked. | Check the zip is in the root, or unpack the source into `pjproject\microsip\` by hand. |
| `novid` | The video dependency step failed. | `build_logs\0b_implibs.log` |
| `failopus` | Opus library failed. | `build_logs\0c_opus.log` |
| `faillame` | LAME MP3 library failed. | `build_logs\0d_lame.log` |
| `failossl` | OpenSSL library failed. | `build_logs\0e_openssl.log` |
| `fail1` | SQLiteCpp failed. | `build_logs\1_*.log` |
| `fail2` | pjproject failed. | `build_logs\2_pjproject.log` |
| `fail3` | MicroSIP failed. | `build_logs\3_microsip.log` |
| `nocopy` | Build succeeded but `MicroSIPQ.exe` is running and could not be replaced. | Close it and rerun (the second run is fast). |

To force a full rebuild, delete `SQLiteCpp\build\`, the `pjproject\lib\` libraries and
`pjproject\microsip\Release\`, or change the msbuild lines in `build_core.bat` to use `/t:Rebuild`
(for pjproject, `/t:libpjproject:Rebuild`).

---------------------------------------------------------------------------------------------------

## 7. Local changes to MicroSIP for the "Q" test build

These are in `pjproject\microsip\` only, not in the original archive:

- **Show password checkbox** in the Account dialog (`AccountDlg.cpp`, `AccountDlg.h`, `resource.h`,
  `res\dialog.rc2`). It replaces the "display password" link.
- **Log file name:** an exe name ending in `Q` writes `<stem>_logQ.txt`, for example
  `MicroSIPQ.exe` writes `MicroSIP_logQ.txt` (`settings.cpp`).
- **Visible name:** the window title, tray tooltip and SIP user-agent say `MicroSIPQ`
  (`_GLOBAL_NAME_VISIBLE` in `define.h`). Settings, registry keys and the window class are
  unchanged, so it reads `<exe name>.ini` (for `MicroSIPQ.exe`, `microsipq.ini`).

If you delete `pjproject\microsip\`, a re-extract restores the unmodified source and these edits are
lost. Keep a copy of the six edited files.

---------------------------------------------------------------------------------------------------

### MP3 call recording (LAME)

Upstream pjsua only writes WAV recordings and returns `PJ_ENOTSUP` for `.mp3`. This build adds an MP3 recorder port to `pjsip\src\pjsua-lib\pjsua_aud.c` (`mp3_writer_create`) that feeds the conference-bridge audio to libmp3lame. The LAME 3.100 encoder sources (from https://github.com/lameproject/lame, LGPL) are in `lame\`; `build_core.bat` step 0d compiles `libmp3lame` into `lame\build\lame.lib`, which is linked statically into the exe, so no `lame_enc.dll` is needed. Recordings are CBR (64 kbit/s mono, 96 kbit/s stereo). Choose MP3 in Settings > Recording.

### Stats tab

A fourth tab after Contacts. The top list shows the ports the app has open: the SIP listeners (UDP/TCP/TLS) and, for each active call, the RTP/RTCP ports, codec, SRTP state and remote address. The bottom pane is a live feed of everything pjsua writes to the log file, and also works when file logging is off. It has Clear and Pause buttons. Source: `pjproject\microsip\StatsDlg.cpp/.h`, hooked in via the pjsua log callback in `mainDlg.cpp`.

## 8. What is not included, compared with the official MicroSIP

- **G.729.** The `bcg729` source is an empty submodule, so G.729 is not built. (Opus is included.)
- **OpenSSL for SIP TLS.** DTLS-SRTP uses OpenSSL (see section 5), but SIP TLS still uses Windows
  Schannel. Some servers handle Schannel handshakes differently, which can show up as registration
  failures on TLS accounts.
- **VP8 / VP9 video.** Only available if the FFmpeg DLL you supply was built with them. The one used
  here has libx264 only.
- **Video calls** have been compiled in but not yet tested in use.

---------------------------------------------------------------------------------------------------

## 9. Licences

This repository is licensed under the **GNU General Public License v2** (see `LICENSE`). That matches
the upstream projects it contains and builds: MicroSIP (GPL v2 or later) and pjproject (GPL v2).
Each upstream project keeps its own licence files and headers, which must not be removed. FFmpeg
builds that include libx264 are GPL as well. If you distribute binaries you must follow those
licences, including making the source available. The scripts, patches and notes in this folder are
covered by the same GPL v2 licence.

OpenSSL 3.x is licensed under the Apache License 2.0, which is compatible with GPL v3 but not with GPL v2 on its own. MicroSIP is "GPL v2 or later", so a binary that includes OpenSSL can be distributed under GPL v3; check this before distributing builds.
