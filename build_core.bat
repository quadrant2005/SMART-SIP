@echo off
rem SMART SIP build - MicroSIP 3.23.7 with VS2017, Release Win32, video (FFmpeg/SDL2), Schannel TLS
setlocal enableextensions
set "ROOT=%~dp0"
set "PJ=%ROOT%pjproject"
set "SQL=%ROOT%SQLiteCpp"
set "LOGS=%ROOT%build_logs"
set "SDKVER=10.0.17763.0"
if not exist "%LOGS%" mkdir "%LOGS%"

rem ---- find VS2017 ----
set "VSDIR="
for %%E in (Enterprise Professional Community BuildTools) do if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2017\%%E\VC\Auxiliary\Build\vcvars32.bat" set "VSDIR=%ProgramFiles(x86)%\Microsoft Visual Studio\2017\%%E"
if "%VSDIR%"=="" goto novs
call "%VSDIR%\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 goto novs
echo [ok] VS2017 at %VSDIR%

rem ---- step 0: place MicroSIP 3.23.7 source inside pjproject\microsip ----
if exist "%PJ%\microsip\microsip.vcxproj" goto srcdone
echo [0/3] Extracting MicroSIP-3.23.7-src.zip ...
if exist "%ROOT%_x" rmdir /s /q "%ROOT%_x"
mkdir "%ROOT%_x"
tar -xf "%ROOT%MicroSIP-3.23.7-src.zip" -C "%ROOT%_x"
if not exist "%ROOT%_x\MicroSIP-3.23.7-src\microsip.vcxproj" goto nosrc
xcopy "%ROOT%_x\MicroSIP-3.23.7-src" "%PJ%\microsip\" /e /i /y /q >nul
rmdir /s /q "%ROOT%_x"
:srcdone
copy /y "%ROOT%patches\microsip.vcxproj" "%PJ%\microsip\microsip.vcxproj" >nul
echo [ok] source in place

rem ---- step 0b: video dependencies (FFmpeg 6.1 headers + SDL2 headers + import libs made from your DLLs) ----
if exist "%PJ%\third_party\ffmpeg\Win32\avcodec.lib" goto viddone
echo [0b] Unpacking video_deps.zip and creating import libraries...
tar -xf "%ROOT%video_deps.zip" -C "%ROOT:~0,-1%"
if errorlevel 1 goto novid
for %%L in (avcodec avformat avutil swscale) do lib /nologo /def:"%PJ%\third_party\ffmpeg\Win32\%%L.def" /machine:x86 /out:"%PJ%\third_party\ffmpeg\Win32\%%L.lib" >> "%LOGS%\0b_implibs.log" 2>&1
lib /nologo /def:"%PJ%\third_party\sdl\Win32\sdl2.def" /machine:x86 /out:"%PJ%\third_party\sdl\Win32\sdl2.lib" >> "%LOGS%\0b_implibs.log" 2>&1
if not exist "%PJ%\third_party\sdl\Win32\sdl2.lib" goto novid
:viddone
set "INCLUDE=%PJ%\third_party\ffmpeg\include;%PJ%\third_party\sdl\include;%INCLUDE%"
set "LIB=%PJ%\third_party\ffmpeg\Win32;%PJ%\third_party\sdl\Win32;%LIB%"
echo [ok] video deps

rem ---- step 0c: Opus codec library (compiled directly from the opus\ folder; float build, no SIMD) ----
set "OPUS=%ROOT%opus"
if exist "%OPUS%\build\opus.lib" goto opusdone
echo [0c] Building opus.lib ...
if exist "%OPUS%\build\obj" rmdir /s /q "%OPUS%\build\obj"
mkdir "%OPUS%\build\obj"
pushd "%OPUS%\build\obj"
cl /nologo /c /O2 /MT /DNDEBUG /DOPUS_BUILD /DUSE_ALLOCA /D_CRT_SECURE_NO_WARNINGS /I"%OPUS%\include" /I"%OPUS%\celt" /I"%OPUS%\silk" /I"%OPUS%\silk\float" /I"%OPUS%\src" "%OPUS%\celt\*.c" "%OPUS%\silk\*.c" "%OPUS%\silk\float\*.c" "%OPUS%\src\*.c" > "%LOGS%\0c_opus.log" 2>&1
if errorlevel 1 popd & goto failopus
lib /nologo /OUT:"%OPUS%\build\opus.lib" *.obj >> "%LOGS%\0c_opus.log" 2>&1
if errorlevel 1 popd & goto failopus
popd
:opusdone
set "INCLUDE=%OPUS%\pjinc;%INCLUDE%"
set "LIB=%OPUS%\build;%LIB%"
echo [ok] opus.lib

rem ---- step 0d: LAME MP3 encoder library (libmp3lame compiled from the lame\ folder; used for .mp3 call recording) ----
set "LAME=%ROOT%lame"
if exist "%LAME%\build\lame.lib" goto lamedone
echo [0d] Building lame.lib ...
if exist "%LAME%\build\obj" rmdir /s /q "%LAME%\build\obj"
mkdir "%LAME%\build\obj"
pushd "%LAME%\build\obj"
cl /nologo /c /O2 /MT /DNDEBUG /DWIN32 /DHAVE_CONFIG_H /D_CRT_SECURE_NO_WARNINGS /I"%LAME%" /I"%LAME%\libmp3lame" /I"%LAME%\include" "%LAME%\libmp3lame\*.c" > "%LOGS%\0d_lame.log" 2>&1
if errorlevel 1 popd & goto faillame
lib /nologo /OUT:"%LAME%\build\lame.lib" *.obj >> "%LOGS%\0d_lame.log" 2>&1
if errorlevel 1 popd & goto faillame
popd
:lamedone
set "INCLUDE=%LAME%\include;%INCLUDE%"
set "LIB=%LAME%\build;%LIB%"
echo [ok] lame.lib

rem ---- step 0e: OpenSSL 3.5 (libcrypto + libssl, static). Used ONLY for DTLS-SRTP media encryption; SIP TLS still uses Windows Schannel ----
set "OSSL=%ROOT%openssl35"
if exist "%OSSL%\build\ossl_ok.flag" goto ossldone
echo [0e] Unpacking openssl35_src.zip ...
tar -xf "%ROOT%openssl35_src.zip" -C "%ROOT:~0,-1%"
if errorlevel 1 goto failossl
echo [0e] Building OpenSSL libcrypto/libssl - this takes a few minutes ...
if exist "%OSSL%\obj" rmdir /s /q "%OSSL%\obj"
if not exist "%OSSL%\build" mkdir "%OSSL%\build"
if exist "%OSSL%\osslfail.flag" del "%OSSL%\osslfail.flag"
pushd "%OSSL%"
echo OpenSSL build log> "%LOGS%\0e_openssl.log"
for /f %%D in (rsp\_dirs.txt) do call :osslcompile %%D
if exist "%OSSL%\osslfail.flag" popd & del "%OSSL%\osslfail.flag" & goto failossl
lib /nologo /OUT:build\libcrypto.lib @rsp\objs_crypto.rsp >> "%LOGS%\0e_openssl.log" 2>&1
if errorlevel 1 popd & goto failossl
lib /nologo /OUT:build\libssl.lib @rsp\objs_ssl.rsp >> "%LOGS%\0e_openssl.log" 2>&1
if errorlevel 1 popd & goto failossl
echo ok> build\ossl_ok.flag
popd
:ossldone
set "INCLUDE=%OSSL%\include;%INCLUDE%"
set "LIB=%OSSL%\build;%LIB%"
echo [ok] openssl35 (libssl.lib, libcrypto.lib)
goto osslend
:osslcompile
if exist "%OSSL%\osslfail.flag" goto :eof
if not exist "obj\%1" mkdir "obj\%1"
cl @rsp\cflags.rsp @rsp\%1.rsp >> "%LOGS%\0e_openssl.log" 2>&1
if errorlevel 1 echo fail> "%OSSL%\osslfail.flag"
goto :eof
:osslend

rem ---- step 1: SQLiteCpp (compiled directly, VS2017's CMake is too old) ----
if exist "%SQL%\build\Release\SQLiteCpp.lib" goto sqldone
echo [1/3] Building SQLiteCpp...
if not exist "%SQL%\build\obj" mkdir "%SQL%\build\obj"
if not exist "%SQL%\build\Release" mkdir "%SQL%\build\Release"
if not exist "%SQL%\build\sqlite3\Release" mkdir "%SQL%\build\sqlite3\Release"
pushd "%SQL%\build\obj"
cl /nologo /c /O2 /MT /DNDEBUG /DSQLITE_ENABLE_COLUMN_METADATA /Fosqlite3.obj "%SQL%\sqlite3\sqlite3.c" > "%LOGS%\1_sqlite3_c.log" 2>&1
if errorlevel 1 popd & goto fail1
lib /nologo /OUT:"%SQL%\build\sqlite3\Release\sqlite3.lib" sqlite3.obj >> "%LOGS%\1_sqlite3_c.log" 2>&1
if errorlevel 1 popd & goto fail1
cl /nologo /c /O2 /MT /EHsc /std:c++17 /DNDEBUG /I"%SQL%\include" /I"%SQL%\sqlite3" "%SQL%\src\Backup.cpp" "%SQL%\src\Column.cpp" "%SQL%\src\Database.cpp" "%SQL%\src\Exception.cpp" "%SQL%\src\Savepoint.cpp" "%SQL%\src\Statement.cpp" "%SQL%\src\Transaction.cpp" > "%LOGS%\1_sqlitecpp.log" 2>&1
if errorlevel 1 popd & goto fail1
lib /nologo /OUT:"%SQL%\build\Release\SQLiteCpp.lib" Backup.obj Column.obj Database.obj Exception.obj Savepoint.obj Statement.obj Transaction.obj >> "%LOGS%\1_sqlitecpp.log" 2>&1
if errorlevel 1 popd & goto fail1
popd
:sqldone
echo [ok] SQLiteCpp.lib

rem ---- step 2: pjproject ----
echo [2/3] Building pjproject (libpjproject, Release-Static, Win32)...
msbuild "%PJ%\pjproject-vs14.sln" /t:libpjproject /p:Configuration=Release-Static /p:Platform=Win32 /p:BuildToolset=v141 /p:PlatformVersion=%SDKVER% /p:WindowsTargetPlatformVersion=%SDKVER% /m /v:m > "%LOGS%\2_pjproject.log" 2>&1
if errorlevel 1 goto fail2
echo [ok] pjproject

rem ---- step 3: MicroSIP ----
echo [3/3] Building MicroSIP...
msbuild "%PJ%\microsip\microsip.vcxproj" /p:Configuration=Release /p:Platform=Win32 /p:BuildToolset=v141 /p:PlatformVersion=%SDKVER% /p:WindowsTargetPlatformVersion=%SDKVER% /v:m > "%LOGS%\3_microsip.log" 2>&1
if errorlevel 1 goto fail3
if exist "C:\MicroSIP-Home-Phone" copy /y "%PJ%\microsip\Release\microsip.exe" "C:\MicroSIP-Home-Phone\MicroSIPQ.exe" >nul
if errorlevel 1 goto nocopy
echo DONE>"%LOGS%\result.txt"
echo [DONE] Build succeeded. Look for microsip.exe under %PJ%\microsip\Release
goto end

:nocopy
echo nocopy>"%LOGS%\result.txt"
echo [FAIL] Built OK but could not copy to MicroSIPQ.exe - is it still running? Close it and rerun.
goto end
:novid
echo novid>"%LOGS%\result.txt"
echo [FAIL] video_deps step. See %LOGS%\0b_implibs.log
goto end
:nosrc
echo nosrc>"%LOGS%\result.txt"
echo [FAIL] Could not extract MicroSIP-3.23.7-src.zip. Extract it by hand so that %PJ%\microsip\microsip.vcxproj exists, then rerun.
goto end
:novs
echo novs>"%LOGS%\result.txt"
echo [FAIL] VS2017 C++ tools (vcvars32.bat) not found. Install the "Desktop development with C++" workload plus "MFC and ATL support".
goto end
:failossl
echo failossl>"%LOGS%\result.txt"
echo [FAIL] OpenSSL step. See %LOGS%\0e_openssl.log
goto end
:faillame
echo faillame>"%LOGS%\result.txt"
echo [FAIL] LAME step. See %LOGS%\0d_lame.log
goto end
:failopus
echo failopus>"%LOGS%\result.txt"
echo [FAIL] Opus step. See %LOGS%\0c_opus.log
goto end
:fail1
echo fail1>"%LOGS%\result.txt"
echo [FAIL] SQLiteCpp step. See %LOGS%\1_*.log
goto end
:fail2
echo fail2>"%LOGS%\result.txt"
echo [FAIL] pjproject step. See %LOGS%\2_pjproject.log
goto end
:fail3
echo fail3>"%LOGS%\result.txt"
echo [FAIL] MicroSIP step. See %LOGS%\3_microsip.log
:end
endlocal
