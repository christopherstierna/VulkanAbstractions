@echo off
setlocal EnableExtensions DisableDelayedExpansion

set "FAILED=0"
for /r "%~dp0." %%F in (*.slang) do (
    if "%%~xF"==".slang" (
        set "SHADER_FILE=%%~fF"
        set "SHADER_DIR=%%~dpF"
        set "SHADER_NAME=%%~nxF"
        set "OUTPUT=%~dp0%%~nF.spv"
        call :CompileShader
    )
)
exit /b %FAILED%

:CompileShader
for %%D in ("%SHADER_DIR:\=" "%") do if "%%~D"=="Include" goto :SkipShader

echo Compiling "%SHADER_FILE%"...
slangc "%SHADER_FILE%" -target spirv -profile spirv_1_6 -fvk-use-entrypoint-name -O3 -o "%OUTPUT%" && goto :CompileSucceeded

echo     FAILED: "%SHADER_NAME%"
set "FAILED=1"
exit /b 0

:CompileSucceeded
echo     OK: "%OUTPUT%"
exit /b 0

:SkipShader
echo Skipping "%SHADER_FILE%"
exit /b 0