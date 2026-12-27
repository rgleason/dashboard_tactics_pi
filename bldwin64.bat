@echo on
setlocal enabledelayedexpansion

echo RUN THIS PLUGIN FROM INSIDE THE PLUGIN DIRECTORY
REM -----------------------------------------------------------
REM Windows x64-only build
REM wxWidgets 3.4.0 x64: WX_ROOT64, default %OCPN_ROOT64%\cache\wxWidgets-3.4.0
REM   (downloaded by opencpn_64\buildwin\win_deps_x64.bat)
REM OpenCPN x64: OCPN_ROOT64, default ..\opencpn_64
REM Creates tarball with metadata.xml injected (DOUBLE‑TAR REPACK)
REM Copies x64 DLL/PDB → opencpn-x64 runtime
REM -----------------------------------------------------------

REM -----------------------------------------------------------
REM Use Git for Windows tar, gzip, bash
REM -----------------------------------------------------------
set PATH=C:\Program Files\Git\usr\bin;%PATH%

REM -----------------------------------------------------------
REM OpenCPN x64 root and wxWidgets - must match the wxWidgets OpenCPN uses
REM -----------------------------------------------------------
if not defined OCPN_ROOT64 for %%I in ("%cd%\..\opencpn_64") do set "OCPN_ROOT64=%%~fI"
if not defined WX_ROOT64 set "WX_ROOT64=%OCPN_ROOT64%\cache\wxWidgets-3.4.0"
set "WX_LIB=%WX_ROOT64%\lib\vc14x_x64_dll"
if not exist "%WX_LIB%\wxmsw34u_core.lib" (
    echo ERROR: wxWidgets 3.4 x64 not found in "%WX_LIB%"
    exit /b 1
)
set "PATH=%WX_LIB%;%PATH%"

REM Package naming: wx34 / msvc-64. Overrides any machine-wide WX_VER.
set WX_VER=34
set OCPN_ARCH=64

REM -----------------------------------------------------------
REM Plugin paths
REM -----------------------------------------------------------
set PLUGIN_ROOT=%cd%
set PLUGIN_NAME=
for %%D in ("%PLUGIN_ROOT%") do set PLUGIN_NAME=%%~nxD

echo Plugin detected: %PLUGIN_NAME%
echo PLUGIN_ROOT: %PLUGIN_ROOT%

REM -----------------------------------------------------------
REM OpenCPN x64 destination
REM -----------------------------------------------------------
set OCPN_BUILD64=%OCPN_ROOT64%\build\RelWithDebInfo\plugins

echo Win64 destination: %OCPN_BUILD64%

REM ============================================================
REM                       X64 BUILD ONLY
REM ============================================================
REM Only build64 is removed; build belongs to the Win32 build
set BUILD64=%PLUGIN_ROOT%\build64
if exist "%BUILD64%" (
    echo Removing existing x64 build directory...
    rmdir /S /Q "%BUILD64%"
)

mkdir "%BUILD64%"
cd "%BUILD64%"

REM ------------------------------------------------------------
REM Configure x64 build
REM ------------------------------------------------------------
echo Configuring x64 build...
cmake -G "Visual Studio 17 2022" -T v143 -A x64 ^
  -DwxWidgets_ROOT_DIR="%WX_ROOT64%" ^
  -DwxWidgets_LIB_DIR="%WX_LIB%" ^
  -DwxWidgets_CONFIGURATION=mswu ^
  -DOCPN_TARGET=MSVC ^
  -DWEATHER_ROUTING_STANDALONE_API=ON ^
  .. >>OUTPUT.TXT 2>&1 || (
    echo ERROR: CMake configure failed, see "%BUILD64%\OUTPUT.TXT"
    exit /b 1
)

echo Building x64 plugin (RelWithDebInfo)...
cmake --build . --config RelWithDebInfo >>OUTPUT.TXT 2>&1 || (
    echo ERROR: x64 build failed, see "%BUILD64%\OUTPUT.TXT"
    exit /b 1
)

call :check "RelWithDebInfo\%PLUGIN_NAME%.dll" || exit /b 1
call :check "RelWithDebInfo\%PLUGIN_NAME%.pdb" || exit /b 1

REM ------------------------------------------------------------
REM Run CPack to generate x64 tarball + XML
REM ------------------------------------------------------------
echo Running CPack for x64 Target Package...
cmake --build . --config RelWithDebInfo --target package >>OUTPUT.TXT 2>&1 || (
    echo ERROR: CPack packaging failed, see "%BUILD64%\OUTPUT.TXT"
    exit /b 1
)

REM ------------------------------------------------------------
REM X64 Tarball + metadata.xml injection
REM ------------------------------------------------------------
echo Creating x64 tarball...

for %%f in (%PLUGIN_NAME%-*.xml) do set XML_FILE=%%f
for %%f in (%PLUGIN_NAME%-*.tar.gz) do set TARBALL=%%f

call :check "%XML_FILE%" || exit /b 1
call :check "%TARBALL%" || exit /b 1
echo Next inject metadata.xml into TARBALL: %TARBALL%

gzip -d -c "%TARBALL%" > inner.tar || (
    echo ERROR: x64 tarball repack failed
    exit /b 1
)

rmdir /s /q repack 2>nul
mkdir repack
tar -xf inner.tar -C repack || (
    echo ERROR: x64 tarball repack failed
    exit /b 1
)

copy /Y "%XML_FILE%" "repack\metadata.xml" || (
    echo ERROR: x64 tarball repack failed
    exit /b 1
)

set PLUGIN_DIR=
for /d %%D in (repack\*) do (
    echo %%~nxD | findstr /i "%PLUGIN_NAME%" >nul
    if !errorlevel! == 0 set PLUGIN_DIR=%%~nxD
)

if "%PLUGIN_DIR%"=="" (
    echo ERROR: x64 plugin directory not found!
    exit /b 1
)

set INNER_NAME=%TARBALL:.gz=%

tar -cf "%INNER_NAME%" -C repack metadata.xml "%PLUGIN_DIR%" || (
    echo ERROR: x64 tarball repack failed
    exit /b 1
)
gzip -c "%INNER_NAME%" > "%TARBALL%" || (
    echo ERROR: x64 tarball repack failed
    exit /b 1
)

del "%INNER_NAME%"
rmdir /s /q repack
del inner.tar

echo X64 tarball repack complete.
call :check "%XML_FILE%" || exit /b 1
call :check "%TARBALL%" || exit /b 1

REM ------------------------------------------------------------
REM Copy x64 DLL + PDB to x64 OpenCPN runtime
REM ------------------------------------------------------------
echo Copying x64 DLL + PDB to OpenCPN-x64 runtime...



copy /Y ".\RelWithDebInfo\%PLUGIN_NAME%.dll" "%OCPN_BUILD64%\" || (
    echo ERROR: could not copy the DLL to "%OCPN_BUILD64%" - is OpenCPN running?
    exit /b 1
)
copy /Y ".\RelWithDebInfo\%PLUGIN_NAME%.pdb" "%OCPN_BUILD64%\" || (
    echo ERROR: could not copy the PDB to "%OCPN_BUILD64%" - is OpenCPN running?
    exit /b 1
)

call :check "%OCPN_BUILD64%\%PLUGIN_NAME%.dll" || exit /b 1
call :check "%OCPN_BUILD64%\%PLUGIN_NAME%.pdb" || exit /b 1

echo X64 plugin deployed.

cd "%PLUGIN_ROOT%"

echo.
echo X64 BUILD COMPLETE

endlocal
exit /b 0

REM --- file check helper ---
:check
if exist %1 (
    echo FILE EXISTS: %1
) else (
    echo FILE MISSING: %1
    exit /b 1
)
exit /b 0


