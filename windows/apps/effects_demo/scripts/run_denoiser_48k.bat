@echo off
setlocal EnableExtensions EnableDelayedExpansion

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
        exit /b 1
    )
    set "architecture=%~2"
    shift & shift
    goto parse_args
)

if /i "%~1"=="--gpu_architecture" (
    if "%~2"=="" (
        echo [ERROR] Missing value for --gpu_architecture
        echo Usage: %~nx0 -g [turing^|ampere^|ada^|blackwell]
        exit /b 1
    )
    set "architecture=%~2"
    shift & shift
    goto parse_args
)

:: Skip unrecognized args
shift
goto parse_args

:args_done

:: -------------------------------------------------------------------
:: Check if AFX_SDK_ROOT is defined
:: -------------------------------------------------------------------
if not defined AFX_SDK_ROOT (
    echo [WARN] AFX_SDK_ROOT is not set. Trying to find AFX SDK...
    if exist "%~dp0set_afx_sdk_root.bat" (
        call "%~dp0set_afx_sdk_root.bat"
    )
)

if "%AFX_SDK_ROOT%"=="" (
    echo [ERROR] Environment variable AFX_SDK_ROOT is not set!
    exit /b 1
)

echo [INFO] Using AFX_SDK_ROOT = %AFX_SDK_ROOT%

:: -------------------------------------------------------------------
:: GPU Architecture Lookup Table
:: -------------------------------------------------------------------
set "sm_arch_map=75:turing 80:ampere 86:ampere 89:ada 100:blackwell 120:blackwell"
set "supported_architectures="

for %%P in (%sm_arch_map%) do (
    for /f "tokens=1,2 delims=:" %%a in ("%%P") do (
        set "arch=%%b"
        echo !supported_architectures! | findstr /i "\<!arch!\>" >nul
        if errorlevel 1 set "supported_architectures=!supported_architectures! !arch!"
    )
)
for /f "tokens=* delims= " %%B in ("!supported_architectures!") do set "supported_architectures=%%B"

:: -------------------------------------------------------------------
:: Auto-detect GPU architecture if not provided
:: -------------------------------------------------------------------
if not defined architecture (
    set "CC_EXE=%AFX_SDK_ROOT%\samples\utils\compute_capability\compute_capability.exe"

    if not exist "!CC_EXE!" (
        echo [ERROR] compute_capability.exe not found: !CC_EXE!
        echo Please specify manually using -g or --gpu_architecture
        exit /b 1
    )

    for /f "usebackq delims=" %%A in (`"!CC_EXE!"`) do set "sm=%%A"

    if not defined sm (
        echo [ERROR] Unable to auto-detect GPU architecture.
        exit /b 1
    )

    for %%P in (!sm_arch_map!) do (
        for /f "tokens=1,2 delims=:" %%a in ("%%P") do (
            if "%%a"=="!sm!" set "architecture=%%b"
        )
    )

    if not defined architecture (
        echo [ERROR] No mapping found for compute capability !sm!
        exit /b 1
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
    exit /b 1
)

echo [INFO] Selected GPU architecture: %architecture%


:: -------------------------------------------------------------------
:: Configure PATH with required binaries
:: -------------------------------------------------------------------
set "OPENSSL_BIN=%AFX_SDK_ROOT%\bin\external\openssl\bin"
set "CUDA_BIN=%AFX_SDK_ROOT%\bin\external\cuda\bin"
set "NVTRT_BIN=%AFX_SDK_ROOT%\bin\external\nvtrt\bin"
set "EFFECT_BIN=%AFX_SDK_ROOT%\features\nvafxdenoiser\bin"
set "AFX_BIN=%AFX_SDK_ROOT%\bin"

set "PATH=%OPENSSL_BIN%;%CUDA_BIN%;%NVTRT_BIN%;%EFFECT_BIN%;%AFX_BIN%;%PATH%"

:: -------------------------------------------------------------------
:: Define configuration file
:: -------------------------------------------------------------------
set "CFG_FILE=denoiser48k_cfg_%architecture%.txt"
break > "%CFG_FILE%"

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
>>"%CFG_FILE%" echo # This indicates 48k model for denoiser effect for ^%architecture^% supported GPU architecture is picked from models folder
>>"%CFG_FILE%" echo # Similarly, this path can be modified as per user's choice
>>"%CFG_FILE%" echo model %AFX_SDK_ROOT%\features\nvafxdenoiser\models\%architecture%\denoiser_48k.trtpkg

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
