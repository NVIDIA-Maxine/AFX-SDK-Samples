@echo off
setlocal EnableExtensions EnableDelayedExpansion
set "exit_code=0"
pushd "%~dp0"
if errorlevel 1 (
	endlocal
	exit /b 1
)

:: -------------------------------------------------------------------
:: Detect platform (ARM64 vs x86/x64)
:: -------------------------------------------------------------------
set "is_arm64=false"
if /i "%PROCESSOR_ARCHITECTURE%"=="ARM64" set "is_arm64=true"

:: -------------------------------------------------------------------
:: Parse command line arguments
:: -------------------------------------------------------------------
set "architecture="

:parse_args
if "%~1"=="" goto args_done

if /i "%~1"=="-g" (
    if "%~2"=="" (
        echo [ERROR] Missing value for -g
        echo Usage: %~nx0 -g [turing^|ampere^|ada^|blackwell]
        set "exit_code=1"
        goto done
    )
    set "architecture=%~2"
    shift & shift
    goto parse_args
)

if /i "%~1"=="--gpu_architecture" (
    if "%~2"=="" (
        echo [ERROR] Missing value for --gpu_architecture
        echo Usage: %~nx0 -g [turing^|ampere^|ada^|blackwell]
        set "exit_code=1"
        goto done
    )
    set "architecture=%~2"
    shift & shift
    goto parse_args
)

echo [ERROR] Unknown argument: %~1
set "exit_code=1"
goto done

:args_done

:: -------------------------------------------------------------------
:: Check if AFX_SDK_ROOT is defined
:: -------------------------------------------------------------------
if not defined AFX_SDK_ROOT (
    echo [WARN] AFX_SDK_ROOT is not set. Trying to find AFX SDK...
    for %%R in ("%~dp0..\..\..\..") do if exist "%%~fR\include\nvAudioEffects.h" set "AFX_SDK_ROOT=%%~fR"
    if not defined AFX_SDK_ROOT if exist "%~dp0set_afx_sdk_root.bat" (
        call "%~dp0set_afx_sdk_root.bat"
    )
)

if "%AFX_SDK_ROOT%"=="" (
    echo [ERROR] Environment variable AFX_SDK_ROOT is not set!
    set "exit_code=1"
    goto done
)

echo [INFO] Using AFX_SDK_ROOT = %AFX_SDK_ROOT%

set "sm_arch_map=75:turing 80:ampere 86:ampere 89:ada 100:blackwell 120:blackwell 121:blackwell"
set "supported_architectures="

for %%P in (%sm_arch_map%) do (
    for /f "tokens=1,2 delims=:" %%a in ("%%P") do (
        set "arch=%%b"
        echo !supported_architectures! | findstr /i "\<!arch!\>" >nul
        if errorlevel 1 set "supported_architectures=!supported_architectures! !arch!"
    )
)
for /f "tokens=* delims= " %%B in ("!supported_architectures!") do set "supported_architectures=%%B"
if "%is_arm64%"=="true" set "supported_architectures=blackwell"

:: -------------------------------------------------------------------
:: Auto-detect GPU architecture if not provided
:: -------------------------------------------------------------------
if not defined architecture (
    set "CC_EXE=%AFX_SDK_ROOT%\samples\utils\compute_capability\compute_capability.exe"

    if not exist "!CC_EXE!" (
        echo [ERROR] compute_capability.exe not found: !CC_EXE!
        echo Please specify manually using -g or --gpu_architecture
        set "exit_code=1"
        goto done
    )

    for /f "usebackq delims=" %%A in (`"!CC_EXE!"`) do set "sm=%%A"

    if not defined sm (
        echo [ERROR] Unable to auto-detect GPU architecture.
        set "exit_code=1"
        goto done
    )

    for %%P in (!sm_arch_map!) do (
        for /f "tokens=1,2 delims=:" %%a in ("%%P") do (
            if "%%a"=="!sm!" set "architecture=%%b"
        )
    )

    if not defined architecture (
        echo [ERROR] No mapping found for compute capability !sm!
        set "exit_code=1"
        goto done
    )

    echo [INFO] Auto-detected GPU architecture: !architecture!
)

:: -------------------------------------------------------------------
:: Validate architecture
:: -------------------------------------------------------------------
set "found=false"
for %%A in (!supported_architectures!) do if /i "%%A"=="!architecture!" set "found=true"

if "%found%"=="false" (
    echo [ERROR] Invalid GPU Architecture: %architecture%
    echo Supported: !supported_architectures!
    set "exit_code=1"
    goto done
)

echo [INFO] Selected GPU architecture: %architecture%

set "OPENSSL_BIN=%AFX_SDK_ROOT%\bin\external\openssl\bin"
set "CUDA_BIN=%AFX_SDK_ROOT%\bin\external\cuda\bin"
set "NVTRT_BIN=%AFX_SDK_ROOT%\bin\external\nvtrt\bin"
set "EFFECT_BIN=%AFX_SDK_ROOT%\features\nvafxdenoiser\bin"
set "AFX_BIN=%AFX_SDK_ROOT%\bin"

set "PATH=%OPENSSL_BIN%;%CUDA_BIN%;%NVTRT_BIN%;%EFFECT_BIN%;%AFX_BIN%;%PATH%"

:: -------------------------------------------------------------------
:: Build model path based on platform
:: -------------------------------------------------------------------
set "model_path=%AFX_SDK_ROOT%\features\nvafxdenoiser\models\%architecture%\denoiser_48k.trtpkg"
set "CFG_FILE=denoiser48k_cfg_%architecture%.txt"
if not exist "%model_path%" (
    echo [ERROR] Model file not found: %model_path%
    set "exit_code=1"
    goto done
)
if not exist "..\input_files\denoiser\48k\Air_Conditioning_48k.wav" (
    echo [ERROR] Input WAV file not found: ..\input_files\denoiser\48k\Air_Conditioning_48k.wav
    set "exit_code=1"
    goto done
)
type nul > "%CFG_FILE%"

:: -------------------------------------------------------------------
:: Write configuration with full original comments
:: -------------------------------------------------------------------
>>"%CFG_FILE%" echo # Effect.
>>"%CFG_FILE%" echo # Supported values are mentioned in helper script
>>"%CFG_FILE%" echo effect denoiser

>>"%CFG_FILE%" echo # Effect Version.
>>"%CFG_FILE%" echo # Supported values are: 1/2. Only for denoiser effect.
>>"%CFG_FILE%" echo effect_version 1

>>"%CFG_FILE%" echo # Input Sample Rate
>>"%CFG_FILE%" echo input_sample_rate 48000

>>"%CFG_FILE%" echo # Output Sample Rate
>>"%CFG_FILE%" echo output_sample_rate 48000

>>"%CFG_FILE%" echo # Point this to the model file.
>>"%CFG_FILE%" echo # Similarly, this path can be modified as per user's choice
>>"%CFG_FILE%" echo model %model_path%

>>"%CFG_FILE%" echo # Noisy input file
>>"%CFG_FILE%" echo input_wav ..\input_files\denoiser\48k\Air_Conditioning_48k.wav

>>"%CFG_FILE%" echo # Denoised output
>>"%CFG_FILE%" echo output_wav ..\Air_Conditioning_48k_OUT.wav

>>"%CFG_FILE%" echo # Real-time mode
>>"%CFG_FILE%" echo real_time 0

>>"%CFG_FILE%" echo # Intensity Ratio
>>"%CFG_FILE%" echo intensity_ratio 1.0

>>"%CFG_FILE%" echo # Enable VAD
>>"%CFG_FILE%" echo enable_vad 0

:: -------------------------------------------------------------------
:: Run the effects demo app with generated configuration
:: -------------------------------------------------------------------
echo [INFO] Running effects_demo.exe with configuration: %CFG_FILE%
..\effects_demo.exe -c "%CFG_FILE%"
set "child_exit=%errorlevel%"
if not "%child_exit%"=="0" (
    echo [ERROR] effects_demo.exe failed with exit code %child_exit%.
    echo [ERROR] Verify required Audio Effects runtime DLLs are available under "%AFX_SDK_ROOT%\bin" or on PATH.
    set "exit_code=1"
)

:done
if defined CFG_FILE del "%CFG_FILE%" >nul 2>nul
popd
endlocal & exit /b %exit_code%
