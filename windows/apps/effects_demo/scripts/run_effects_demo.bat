@echo off
setlocal EnableExtensions EnableDelayedExpansion
set "exit_code=0"
set "overall_exit=0"
set "svll_embedded_base_model="

REM Help must be side-effect-free: do not inspect the SDK, GPU, models, or files.
if /i "%~1"=="-h" goto show_help
if /i "%~1"=="--help" goto show_help

pushd "%~dp0"
if errorlevel 1 (
	endlocal
	exit /b 1
)

REM ============================================================
REM === Detect platform (ARM64 vs x86/x64)
REM ============================================================
set "is_arm64=false"
if /i "%PROCESSOR_ARCHITECTURE%"=="ARM64" set "is_arm64=true"

REM ============================================================
REM === Validate AFX_SDK_ROOT
REM ============================================================
if not defined AFX_SDK_ROOT (
    echo [INFO] AFX_SDK_ROOT not set. Searching...
    for %%R in ("%~dp0..\..\..\..") do if exist "%%~fR\include\nvAudioEffects.h" set "AFX_SDK_ROOT=%%~fR"
    if not defined AFX_SDK_ROOT if exist "%~dp0set_afx_sdk_root.bat" (
        call "%~dp0set_afx_sdk_root.bat"
    )
)

if "%AFX_SDK_ROOT%"=="" (
    echo [ERROR] Environment variable AFX_SDK_ROOT is not set!
    goto run_failed
)

echo [INFO] Using AFX_SDK_ROOT = %AFX_SDK_ROOT%

set "PATH=%AFX_SDK_ROOT%\bin\external\openssl\bin;%AFX_SDK_ROOT%\bin;%AFX_SDK_ROOT%\bin\external\cuda\bin;%AFX_SDK_ROOT%\bin\external\nvtrt\bin;%PATH%"

REM ============================================================
REM === Parse command-line arguments
REM ============================================================
set "architecture="
set "effect="
set "input_sample_rate="
set "output_sample_rate="
set "intensity_ratio=1.0"
set "effect_version=1"
set "enable_vad=0"
set "vad_was_set=0"
set "candidate="
set "mic_profile_id=-1"
set "effect_2="
set "input_sample_rate_2="
set "output_sample_rate_2="
set "intensity_ratio_2=1.0"
set "effect_version_2=1"
set "enable_vad_2=0"

REM ============================================================
REM === Defaults
REM ============================================================

set real_time=0

:parseArgs
if "%~1"=="" goto afterParse

if "%~1"=="-g"               if not "%~2"=="" (set "architecture=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--gpu_architecture" if not "%~2"=="" (set "architecture=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-e"               if not "%~2"=="" (set "effect=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--effect"         if not "%~2"=="" (set "effect=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-isr"             if not "%~2"=="" (set "input_sample_rate=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--input_sample_rate" if not "%~2"=="" (set "input_sample_rate=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-osr"             if not "%~2"=="" (set "output_sample_rate=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--output_sample_rate" if not "%~2"=="" (set "output_sample_rate=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-ir"                 if not "%~2"=="" (set "intensity_ratio=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--intensity_ratio"   if not "%~2"=="" (set "intensity_ratio=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-ev"                 if not "%~2"=="" (set "effect_version=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--effect_version"    if not "%~2"=="" (set "effect_version=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-vad"                if not "%~2"=="" (set "candidate=%~2" & set "vad_was_set=1" & shift & shift & goto parseArgs)
if "%~1"=="--enable_vad"        if not "%~2"=="" (set "candidate=%~2" & set "vad_was_set=1" & shift & shift & goto parseArgs)

if "%~1"=="-mp"                 if not "%~2"=="" (set "mic_profile_id=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--mic_profile_id"    if not "%~2"=="" (set "mic_profile_id=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-e2"              if not "%~2"=="" (set "effect_2=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--effect_2"       if not "%~2"=="" (set "effect_2=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-isr2"            if not "%~2"=="" (set "input_sample_rate_2=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--input_sample_rate_2" if not "%~2"=="" (set "input_sample_rate_2=%~2" & shift & shift & goto parseArgs)

if "%~1"=="-osr2"            if not "%~2"=="" (set "output_sample_rate_2=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--output_sample_rate_2" if not "%~2"=="" (set "output_sample_rate_2=%~2" & shift & shift & goto parseArgs)


if "%~1"=="-ir2" (
    echo [INFO] Argument -ir2/--intensity_ratio_2 is not supported. Default value will be used: %intensity_ratio_2%
    shift & shift & goto parseArgs
)
if "%~1"=="--intensity_ratio_2" (
    echo [INFO] Argument -ir2/--intensity_ratio_2 is not supported. Default value will be used: %intensity_ratio_2%
    shift & shift & goto parseArgs
)

if "%~1"=="-ev2" (
    echo [INFO] Argument -ev2/--effect_version_2 is not supported. Default value will be used: %effect_version_2%
    shift & shift & goto parseArgs
)
if "%~1"=="--effect_version_2" (
    echo [INFO] Argument -ev2/--effect_version_2 is not supported. Default value will be used: %effect_version_2%
    shift & shift & goto parseArgs
)

if "%~1"=="-vad2" (
    echo [INFO] Argument -vad2/--enable_vad_2 is not supported. Default value will be used: %enable_vad_2%
    shift & shift & goto parseArgs
)
if "%~1"=="--enable_vad_2" (
    echo [INFO] Argument -vad2/--enable_vad_2 is not supported. Default value will be used: %enable_vad_2%
    shift & shift & goto parseArgs
)

echo [ERROR] Unknown or incomplete argument: %~1
goto single_effect_exit

:afterParse

set "NVAFX_INTENSITY_TO_VALIDATE=%intensity_ratio%"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$raw = $env:NVAFX_INTENSITY_TO_VALIDATE; $value = 0.0; if (-not [double]::TryParse($raw, [Globalization.NumberStyles]::Float, [Globalization.CultureInfo]::InvariantCulture, [ref]$value)) { exit 1 }; if ([double]::IsNaN($value) -or [double]::IsInfinity($value) -or $value -lt 0.0 -or $value -gt 1.0) { exit 1 }; exit 0"
if errorlevel 1 (
    echo [ERROR] Invalid intensity ratio "%intensity_ratio%". Expected a numeric value from 0.0 to 1.0.
    set "NVAFX_INTENSITY_TO_VALIDATE="
    goto single_effect_exit
)
set "NVAFX_INTENSITY_TO_VALIDATE="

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

REM ============================================================
REM === Auto-detect GPU architecture if not provided
REM ============================================================
if "%architecture%"=="" (
    set "CC_EXE=%AFX_SDK_ROOT%/samples/utils/compute_capability/compute_capability.exe"

    if not exist "!CC_EXE!" (
        echo [ERROR] compute_capability.exe not found: !CC_EXE!
        echo Please specify manually using -g or --gpu_architecture
        goto single_effect_exit
    )

    for /f "usebackq delims=" %%A in (`"!CC_EXE!"`) do set "sm=%%A"

    if not defined sm (
        echo [ERROR] Unable to auto-detect GPU architecture.
        goto single_effect_exit
    )

    for %%P in (!sm_arch_map!) do (
        for /f "tokens=1,2 delims=:" %%a in ("%%P") do (
            if "%%a"=="!sm!" set "architecture=%%b"
        )
    )

    if not defined architecture (
        echo [ERROR] No mapping found for compute capability !sm!
        goto single_effect_exit
    )

    echo [INFO] Auto-selected GPU architecture: !architecture!
)

REM ============================================================
REM === Validate architecture
REM ============================================================
set "found=false"
for %%A in (!supported_architectures!) do if /i "%%A"=="!architecture!" set "found=true"

if "%found%"=="false" (
    echo [ERROR] Invalid GPU Architecture: %architecture%
    echo Supported: !supported_architectures!
    goto single_effect_exit
)

echo Selected GPU architecture: %architecture%

if "%architecture%"=="" (
    echo [ERROR] Missing -g architecture
    goto single_effect_exit
)

:after_pkg_arch_detect
if "%effect%"=="" (
    echo [ERROR] Missing -e effect
    goto single_effect_exit
)
if "%input_sample_rate%"=="" (
    echo [ERROR] Missing -isr input_sample_rate
    goto single_effect_exit
)
if "%output_sample_rate%"=="" (
    echo [ERROR] Missing -osr output_sample_rate
    goto single_effect_exit
)

if defined effect_version (
    if /i not "%effect%"=="denoiser" (
		if /i not "%effect_version%"=="1" (
			echo [ERROR] Invalid effect_version "!effect_version!" for effect "!effect!". Only denoiser supports version 2; use version 1 for this effect.
			goto single_effect_exit
		)
    ) else (
        if "%effect_version%" NEQ "1" if "%effect_version%" NEQ "2" (
			echo [ERROR] Invalid effect_version "!effect_version!". Supported values for denoiser are 1 and 2.
			goto single_effect_exit
        )
    )
)


if defined intensity_ratio (
    if /i "%effect%"=="denoiser" (
        if not "%effect_version%"=="1" if not "%effect_version%"=="2" (
            if not "%intensity_ratio%"=="1.0" (
                echo [INFO] intensity_ratio is only supported for effect=denoiser with effect_version=1 or 2.
                echo [INFO] Resetting intensity_ratio to default: 1.0
                set "intensity_ratio=1.0"
            )
        )
    ) else if /i "%effect%"=="dereverb" (
        if not "%effect_version%"=="1" (
            if not "%intensity_ratio%"=="1.0" (
                echo [INFO] intensity_ratio is only supported for effect=dereverb with effect_version=1.
                echo [INFO] Resetting intensity_ratio to default: 1.0
                set "intensity_ratio=1.0"
            )
        )
    ) else if /i "%effect%"=="dereverb_denoiser" (
        if not "%effect_version%"=="1" (
            if not "%intensity_ratio%"=="1.0" (
                echo [INFO] intensity_ratio is only supported for effect=dereverb_denoiser with effect_version=1.
                echo [INFO] Resetting intensity_ratio to default: 1.0
                set "intensity_ratio=1.0"
            )
        )
    ) else (
        if not "%intensity_ratio%"=="1.0" (
            echo [INFO] intensity_ratio is not supported for effect=%effect%.
            echo [INFO] Resetting intensity_ratio to default: 1.0
            set "intensity_ratio=1.0"
        )
    )
)




if "%vad_was_set%"=="1" (
    if "!candidate!"=="0" (
        set "enable_vad=0"
    ) else if "!candidate!"=="1" (
        set "enable_vad=1"
    ) else (
        echo [ERROR] Invalid VAD value "!candidate!". Supported values are 0 and 1.
        goto single_effect_exit
    )
)

:afterArgs
:: Special rule: if effect=denoiser and version=2 and user did not override
if "%vad_was_set%"=="0" if "%enable_vad%"=="0" (
    if /i "%effect%"=="denoiser" (
        if "!effect_version!"=="2" (
			if "%input_sample_rate%"=="16k" if "%output_sample_rate%"=="16k" (
				set "enable_vad=1"
			)
        )
    )
)

if "%enable_vad%"=="1" (
	if not "%effect%"=="denoiser" (
		if not "%effect%"=="dereverb_denoiser" (
			if not "%effect%"=="studio_voice_low_latency" (
				set "enable_vad=0"
				echo [INFO] VAD is only supported for denoiser, dereverb_denoiser, and studio_voice_low_latency effects. Default value will be used: !enable_vad!
			)
		)
	)
)

:: ============================================================
:: Mic profile validation (studio_voice_low_latency only)
:: ============================================================
if not "%effect%"=="studio_voice_low_latency" (
	if not "%mic_profile_id%"=="-1" (
		set "mic_profile_id=-1"
		echo [INFO] -mp/--mic_profile_id is only supported for studio_voice_low_latency. Default value will be used: !mic_profile_id!
	)
) else (
	if !mic_profile_id! GTR 5 (
		echo [ERROR] mic_profile_id must be -1..5 ^(see -h for the profile table^)
		goto single_effect_exit
	)
	if !mic_profile_id! LSS -1 (
		echo [ERROR] mic_profile_id must be -1..5 ^(see -h for the profile table^)
		goto single_effect_exit
	)
)

:: Mic-profile label/character lookup (studio_voice_low_latency only)
set "mic_profile_label_-1=passthrough"
set "mic_profile_label_0=bright"
set "mic_profile_label_1=vibrant"
set "mic_profile_label_2=flat"
set "mic_profile_label_3=full"
set "mic_profile_label_4=thin"
set "mic_profile_label_5=warm"
set "mic_profile_char_-1=mic profile disabled"
set "mic_profile_char_0=Crisp, articulate details."
set "mic_profile_char_1=Energetic, stylized character."
set "mic_profile_char_2=Transparent, natural sound."
set "mic_profile_char_3=Rich, balanced presence."
set "mic_profile_char_4=Lean, bass-reduced clarity."
set "mic_profile_char_5=Smooth, low-end depth."
call set "mic_profile_label=%%mic_profile_label_!mic_profile_id!%%"
call set "mic_profile_char=%%mic_profile_char_!mic_profile_id!%%"
if "!mic_profile_label!"=="" set "mic_profile_label=unknown"
if "!mic_profile_char!"=="" set "mic_profile_char="

:: extra chain validation
if not "%effect_2%"=="" (
	if not "%intensity_ratio%"=="1.0" (
		set "intensity_ratio=1.0"
		echo [INFO] Argument -ir/--intensity_ratio is not supported with chained effects. Default value will be used: !intensity_ratio!
	)
	if not "%enable_vad%"=="0" (
		set "enable_vad=0"
		echo [INFO] Argument -vad/--enable_vad is not supported with chained effects. Default value will be used: !enable_vad!
	)
	if not "%effect_version%"=="1" (
		set "effect_version=1"
		echo [INFO] Argument -ev/--effect_version is not supported with chained effects. Default value will be used: !effect_version!
	)
	if not "%mic_profile_id%"=="-1" (
		set "mic_profile_id=-1"
		echo [INFO] Argument -mp/--mic_profile_id is not supported with chained effects. Default value will be used: !mic_profile_id!
	)



    if "%input_sample_rate_2%"=="" (
        echo [ERROR] Missing -isr2 when -e2 is used
        set "exit_code=1"
        goto done
    )
    if "%output_sample_rate_2%"=="" (
        echo [ERROR] Missing -osr2 when -e2 is used
        set "exit_code=1"
        goto done
    )
)

@rem Supported effects with sample rates
if %effect%==denoiser           				goto validate_sample_rates
if %effect%==dereverb           				goto validate_sample_rates
if %effect%==dereverb_denoiser  				goto validate_sample_rates
if %effect%==superres           				goto validate_superres_sample_rates
if %effect%==studio_voice_high_quality       	goto validate_sample_rates
if %effect%==studio_voice_low_latency       	goto validate_studio_voice_low_latency_sample_rate
if %effect%==speaker_focus      				goto validate_sample_rates
goto invalid_effect

:validate_sample_rates
@rem Validate Input and Output Sample Rates
if %input_sample_rate%==16k if %output_sample_rate%==16k goto valid_single_effect
if %input_sample_rate%==48k if %output_sample_rate%==48k goto valid_single_effect
goto invalid_effect

:validate_superres_sample_rates
if %input_sample_rate%==8k if %output_sample_rate%==16k goto valid_single_effect
if %input_sample_rate%==16k if %output_sample_rate%==48k goto valid_single_effect
goto invalid_effect

:validate_studio_voice_low_latency_sample_rate
@rem Validate Input and Output Sample Rates
if %input_sample_rate%==48k if %output_sample_rate%==48k goto valid_single_effect
goto invalid_effect

:invalid_effect
if [%effect_2%]==[] (goto single_effect_not_supported) else (goto chain_effect_not_supported)

:valid_single_effect

SET "cleanEffect=%effect:_=%"
SET "modifiedEffect=nvafx%cleanEffect%"
SET "PATH=%AFX_SDK_ROOT%\features\%modifiedEffect%\bin;%PATH%"

set "base_model_path=%AFX_SDK_ROOT%\features\%modifiedEffect%\models"

set "model_prefix=%base_model_path%\%architecture%"

@rem Generate model file name
if %effect%==superres (
	set model_file=%model_prefix%\%effect%_%input_sample_rate%to%output_sample_rate%.trtpkg
) else if %effect%==studio_voice_low_latency (
	if "%is_arm64%"=="true" set "svll_embedded_base_model=1"
	set model_file=%model_prefix%\%effect%_%input_sample_rate%.trtpkg
	if "%enable_vad%"=="1" set ena_vad_model_file=%model_prefix%\studio_voice_ena_vad_48k.trtpkg
	if !mic_profile_id! GEQ 0 set mic_profile_model_file=%model_prefix%\studio_voice_mic_profiles_48k.trtpkg
) else if %effect%==denoiser (
	if %effect_version%==2 (
		set model_file=%model_prefix%\%effect%_v2_%input_sample_rate%.trtpkg
	) else (
		set model_file=%model_prefix%\%effect%_%input_sample_rate%.trtpkg
	)
) else (
	set model_file=%model_prefix%\%effect%_%input_sample_rate%.trtpkg
)

if %input_sample_rate%==16k (
	set input_sample_rate_extended=16000
) else if %input_sample_rate%==48k (
	set input_sample_rate_extended=48000
) else (
	set input_sample_rate_extended=8000
)

if %output_sample_rate%==16k (
	set output_sample_rate_extended=16000
) else (
	set output_sample_rate_extended=48000
)

@rem If 2nd effect is passed as 5th argument then chaining block will execute
if not [%effect_2%]==[] goto chaining

@rem Set input folder
set input_folder=..\input_files\%effect%\%input_sample_rate%
if /i "%effect%"=="studio_voice_low_latency" if "%enable_vad%"=="0" set input_folder=%input_folder%\default

@rem Generate output folder
if /i "%effect%"=="superres" (
    set "output_folder=..\output_files\%effect%\%input_sample_rate%to%output_sample_rate%"
) else if /i "%effect%"=="denoiser" (
    set "output_folder=..\output_files\%effect%_v%effect_version%\%output_sample_rate%"
) else if /i "%effect%"=="studio_voice_low_latency" (
    set "output_folder=..\output_files\%effect%\%output_sample_rate%\vad%enable_vad%"
) else (
    set "output_folder=..\output_files\%effect%\%output_sample_rate%"
)


@rem Create output folder if it does not exist
if not exist "%output_folder%" mkdir "%output_folder%"
if errorlevel 1 (
	echo [ERROR] Failed to create output folder: %output_folder%
	goto run_failed
)

@rem Print configuration
echo.
echo ================== Configuration ==================
echo   GPU Architecture    : %architecture%
echo   Effect              : %effect%
echo   Input Sample Rate   : %input_sample_rate_extended%
echo   Output Sample Rate  : %output_sample_rate_extended%
if not defined svll_embedded_base_model echo   Model File          : %model_file%
echo   Intensity Ratio     : %intensity_ratio%
echo   Effect Version      : %effect_version%
echo   Real Time           : %real_time%
echo   Enable VAD          : %enable_vad%
if /i "%effect%"=="studio_voice_low_latency" if "%enable_vad%"=="1" echo   ENA VAD Model      : %ena_vad_model_file%
if defined svll_embedded_base_model echo   Base SVLL model     : Embedded in the N1X feature DLL
if /i "%effect%"=="studio_voice_low_latency" if !mic_profile_id! GEQ 0 (
	echo   Mic Profile Model   : !mic_profile_model_file!
	echo   Mic Profile ID      : !mic_profile_id!  ^(!mic_profile_label! - !mic_profile_char!^)
)
echo ---------------------------------------------------
echo   Input Folder        : %input_folder%
echo   Output Folder       : %output_folder%
echo ===================================================
echo.

:: ============================================================
:: Start Effect Handling
:: ============================================================
@rem Handle multi-input effects.
set "run_paired_input=0"
if %effect%==studio_voice_low_latency if "%enable_vad%"=="1" set "run_paired_input=1"
if "%run_paired_input%"=="1" (
	set nearend_count=0
	for %%C in ("%input_folder%\nearend\*.wav") do if exist "%%~fC" (
		set /A nearend_count+=1
		set "C[!nearend_count!]=%%~fC"
	)
	if !nearend_count! EQU 0 (
		echo [ERROR] No nearend WAV files found in "%input_folder%\nearend"
		goto run_failed
	)
	set "i=!nearend_count!"

	for /l %%a in (1,1,!i!) do (
		for %%N in ("!C[%%a]!") do set "reference_file=%input_folder%\farend\%%~nxN"
		if not exist "!reference_file!" (
			echo [INFO] No matching far-end reference for "!C[%%a]!"; using silence.
		)
		for /F "delims=" %%i in ("!C[%%a]!") do (
			echo effect %effect%
			echo input_sample_rate %input_sample_rate_extended%
			echo output_sample_rate %output_sample_rate_extended%
			if not defined svll_embedded_base_model echo model %model_file%
			echo input_wav !C[%%a]!
			if exist "!reference_file!" echo input_farend_wav !reference_file!
			echo output_wav %output_folder%\%%~ni_%intensity_ratio%_%enable_vad%_OUT.wav
			echo real_time %real_time%
			echo intensity_ratio %intensity_ratio%
			echo enable_vad %enable_vad%
			if /i "%effect%"=="studio_voice_low_latency" echo ena_vad_model %ena_vad_model_file%
			if /i "%effect%"=="studio_voice_low_latency" echo mic_profile_id %mic_profile_id%
		) > _tmp_config.txt
		if /i "%effect%"=="studio_voice_low_latency" if !mic_profile_id! GEQ 0 echo mic_profile_model !mic_profile_model_file!>>_tmp_config.txt
		call :run_demo "_tmp_config.txt"
		if errorlevel 1 goto run_failed
	)
	goto done
)

:after_multi_input_effects
if /i "%effect%"=="studio_voice_low_latency" (
	call :ensure_wav_files "%input_folder%" || goto run_failed
	echo [INFO] Batch scope: every WAV file in "%input_folder%" will be processed.
	echo [INFO] Wrapper wall time covers the full batch; effects_demo.exe reports NvAFX_Run latency per frame.
	for %%v in (%input_folder%\*.wav) do (
		for /F "delims=" %%i in ("%%v") do (
			echo effect %effect%
			echo input_sample_rate %input_sample_rate_extended%
			echo output_sample_rate %output_sample_rate_extended%
			if not defined svll_embedded_base_model echo model %model_file%
			echo input_wav %%v
			echo output_wav %output_folder%\%%~ni_mp!mic_profile_id!-!mic_profile_label!_OUT.wav
			echo real_time %real_time%
			echo intensity_ratio %intensity_ratio%
			echo effect_version %effect_version%
			echo enable_vad %enable_vad%
			echo mic_profile_id %mic_profile_id%
		) > _tmp_config.txt
		if !mic_profile_id! GEQ 0 echo mic_profile_model !mic_profile_model_file!>>_tmp_config.txt
		call :run_demo "_tmp_config.txt"
		if errorlevel 1 goto run_failed
	)

	goto done
)

@rem Run the effect on every input wav in the input folder
call :ensure_wav_files "%input_folder%" || goto run_failed
echo [INFO] Batch scope: every WAV file in "%input_folder%" will be processed.
echo [INFO] Wrapper wall time covers the full batch; effects_demo.exe reports NvAFX_Run latency per frame.
for %%v in (%input_folder%\*.wav) do (
	for /F "delims=" %%i in ("%%v") do (
		echo effect %effect%
		echo input_sample_rate %input_sample_rate_extended%
		echo output_sample_rate %output_sample_rate_extended%
		if not defined svll_embedded_base_model echo model %model_file%
		echo input_wav %%v
		echo output_wav %output_folder%\%%~ni_%intensity_ratio%_%enable_vad%_OUT.wav
		echo real_time %real_time%
		echo intensity_ratio %intensity_ratio%
		echo effect_version %effect_version%
		echo enable_vad %enable_vad%
	) > _tmp_config.txt

	call :run_demo "_tmp_config.txt"
	if errorlevel 1 goto run_failed
)

goto done
@rem Chaining block
:chaining

@rem Check for empty arguments.
if "%effect_2%"=="" (
    echo [ERROR] Missing -e2 effect_2
    set "exit_code=1"
    goto done
)
if "%input_sample_rate_2%"=="" (
    echo [ERROR] Missing -isr2 input_sample_rate_2
    set "exit_code=1"
    goto done
)
if "%output_sample_rate_2%"=="" (
    echo [ERROR] Missing -osr2 output_sample_rate_2
    set "exit_code=1"
    goto done
)

if /I not "%output_sample_rate%"=="%input_sample_rate_2%" (
	echo [ERROR] Incompatible chain sample rates: first effect "%effect%" outputs %output_sample_rate%, but second effect "%effect_2%" expects %input_sample_rate_2%.
	echo [ERROR] Set -osr %input_sample_rate_2% or change -isr2 to %output_sample_rate%.
	set "exit_code=1"
	goto done
)

@rem Set variables
set intensity_ratio_2=%intensity_ratio_2%
set effect_version_2=%effect_version_2%
set enable_vad_2=%enable_vad_2%

SET "cleanEffect_2=%effect_2:_=%"
SET "modifiedEffect_2=nvafx%cleanEffect_2%"
SET "PATH=%AFX_SDK_ROOT%\features\%modifiedEffect_2%\bin;%PATH%"

set "base_model_path_2=%AFX_SDK_ROOT%\features\%modifiedEffect_2%\models"

if %input_sample_rate_2%==16k (
	set input_sample_rate_2_extended=16000
) else if %input_sample_rate_2%==48k (
	set input_sample_rate_2_extended=48000
) else (
	set input_sample_rate_2_extended=8000
)

if %output_sample_rate_2%==16k (
	set output_sample_rate_2_extended=16000
) else (
	set output_sample_rate_2_extended=48000
)


@rem Supported chains

if %effect_2%==denoiser if %input_sample_rate_2%==48k if %output_sample_rate_2%==48k (
	if %input_sample_rate%==48k if %output_sample_rate%==48k (
		if %effect%==speaker_focus goto valid_chain_effect
		goto chain_effect_not_supported
	)
)
if %effect_2%==denoiser if %input_sample_rate_2%==16k if %output_sample_rate_2%==16k (
	if %input_sample_rate%==16k if %output_sample_rate%==16k (
		if %effect%==speaker_focus goto valid_chain_effect
		goto chain_effect_not_supported
	)
)
if %effect_2%==superres if %input_sample_rate_2%==16k if %output_sample_rate_2%==48k (
	if %input_sample_rate%==16k if %output_sample_rate%==16k (
		if %effect%==denoiser goto valid_chain_effect
		if %effect%==dereverb  goto valid_chain_effect
		if %effect%==dereverb_denoiser  goto valid_chain_effect
		goto chain_effect_not_supported
	)
)

if %effect%==superres if %input_sample_rate%==8k if %output_sample_rate%==16k (
	if %input_sample_rate_2%==16k if %output_sample_rate_2%==16k (
		if %effect_2%==denoiser goto valid_chain_effect
		if %effect_2%==dereverb  goto valid_chain_effect
		if %effect_2%==dereverb_denoiser  goto valid_chain_effect
		goto chain_effect_not_supported
	)
)
goto chain_effect_not_supported

:valid_chain_effect
set "model_prefix_2=%base_model_path_2%\%architecture%"

@rem Generate model file name for 2nd effect
@rem create combined effect name as supported by API

if %effect%==speaker_focus (
	set model_file_2=%model_prefix_2%\%effect_2%_%input_sample_rate_2%.trtpkg
	set combined_effect_name=%effect%%input_sample_rate%_%effect_2%%input_sample_rate_2%
) else if %effect_2%==superres (
	set model_file_2=%model_prefix_2%\%effect_2%_%input_sample_rate_2%to%output_sample_rate_2%.trtpkg
	set combined_effect_name=%effect%%input_sample_rate%_%effect_2%%input_sample_rate_2%to%output_sample_rate_2%
) else (
	set model_file_2=%model_prefix_2%\%effect_2%_%input_sample_rate_2%.trtpkg
	set combined_effect_name=%effect%%input_sample_rate%to%output_sample_rate%_%effect_2%%input_sample_rate_2%
)

@rem Set input folder
set input_folder=..\input_files\chaining\%combined_effect_name%

@rem Create output folder if it does not exist
set "output_folder=..\output_files\chaining\%combined_effect_name%"
if not exist "%output_folder%" mkdir "%output_folder%"
if errorlevel 1 (
	echo [ERROR] Failed to create output folder: %output_folder%
	goto run_failed
)

@rem Print all config file parameters
echo.
echo ================== Chained Configuration ==================
echo   Effect 1              : %effect%
echo     Input Sample Rate   : %input_sample_rate_extended%
echo     Output Sample Rate  : %output_sample_rate_extended%
echo     Model File          : %model_file%
echo     Intensity Ratio     : %intensity_ratio%
echo.
echo   Effect 2              : %effect_2%
echo     Input Sample Rate   : %input_sample_rate_2_extended%
echo     Output Sample Rate  : %output_sample_rate_2_extended%
echo     Model File          : %model_file_2%
echo     Intensity Ratio     : %intensity_ratio_2%
echo.
echo   Real Time             : %real_time%
echo -----------------------------------------------------------
echo   Input Folder          : %input_folder%
echo   Output Folder         : %output_folder%
echo ===========================================================
echo.

call :ensure_wav_files "%input_folder%" || goto run_failed
echo [INFO] Batch scope: every WAV file in "%input_folder%" will be processed.
echo [INFO] Wrapper wall time covers the full batch; effects_demo.exe reports NvAFX_Run latency per frame.
for %%v in (%input_folder%\*.wav) do (
	for /F "delims=" %%i in ("%%v") do (
		echo effect %combined_effect_name%
		echo input_sample_rate %input_sample_rate_extended%,%input_sample_rate_2_extended%
		echo output_sample_rate %output_sample_rate_extended%,%output_sample_rate_2_extended%
		echo model %model_file%,%model_file_2%
		echo input_wav %%v
		echo output_wav %output_folder%\%%~ni_%intensity_ratio_2%_%enable_vad%_OUT.wav
		echo real_time %real_time%
		echo intensity_ratio %intensity_ratio%,%intensity_ratio_2%
		) > _tmp_config.txt

		call :run_demo "_tmp_config.txt"
		if errorlevel 1 goto run_failed
)

goto done

:single_effect_not_supported
echo ===============================================================
echo Supported Single Effects:
echo ---------------------------------------------------------------
echo   denoiser                - Input SR: 16k/48k   - Output SR: 16k/48k
echo   dereverb                - Input SR: 16k/48k   - Output SR: 16k/48k
echo   dereverb_denoiser       - Input SR: 16k/48k   - Output SR: 16k/48k
echo   superres                - Input SR: 8k/16k    - Output SR: 16k/48k
echo   studio_voice_high_quality - Input SR: 16k/48k - Output SR: 16k/48k
echo   studio_voice_low_latency  - Input SR: 48k      - Output SR: 48k
echo   speaker_focus           - Input SR: 16k/48k   - Output SR: 16k/48k
echo ===============================================================
goto single_effect_exit

:chain_effect_not_supported
echo ===============================================================
echo Supported Chain Effects:
echo ---------------------------------------------------------------
echo   denoiser (16k->16k)          + superres (16k->48k)
echo   dereverb (16k->16k)          + superres (16k->48k)
echo   dereverb_denoiser (16k->16k) + superres (16k->48k)
echo   superres (8k->16k)           + denoiser (16k->16k)
echo   superres (8k->16k)           + dereverb (16k->16k)
echo   superres (8k->16k)           + dereverb_denoiser (16k->16k)
echo   speaker_focus (16k->16k)     + denoiser (16k->16k)
echo   speaker_focus (48k->48k)     + denoiser (48k->48k)
echo ===============================================================
goto chain_effect_exit

:chain_effect_exit
set "exit_code=1"
echo ===============================================================
echo Usage:
echo   run_effects_demo.bat -g ^<architecture^> -e ^<effect_1^> -isr ^<in_sr_1^> -osr ^<out_sr_1^> ^
     -e2 ^<effect_2^> -isr2 ^<in_sr_2^> -osr2 ^<out_sr_2^>
echo.
echo Parameters:
echo   architecture  : turing / ampere / ada / blackwell
echo   effect_1      : denoiser / dereverb / dereverb_denoiser / superres / speaker_focus
echo   in_sr_1/out_sr_1 : 8k/16k/48k  -> 16k/48k (depending on effect)
echo   effect_2      : denoiser / dereverb / dereverb_denoiser / superres
echo   in_sr_2/out_sr_2 : 8k/16k/48k  -> 16k/48k (depending on effect)
echo.
echo ---------------------------------------------------------------
echo Examples (x86/x64 - pass -g for the GPU architecture):
echo   run_effects_demo.bat -g blackwell -e denoiser          -isr 16k -osr 16k -e2 superres          -isr2 16k -osr2 48k
echo   run_effects_demo.bat -g blackwell -e dereverb          -isr 16k -osr 16k -e2 superres          -isr2 16k -osr2 48k
echo   run_effects_demo.bat -g blackwell -e dereverb_denoiser -isr 16k -osr 16k -e2 superres          -isr2 16k -osr2 48k
echo   run_effects_demo.bat -g blackwell -e superres          -isr 8k  -osr 16k -e2 denoiser          -isr2 16k -osr2 16k
echo   run_effects_demo.bat -g blackwell -e superres          -isr 8k  -osr 16k -e2 dereverb          -isr2 16k -osr2 16k
echo   run_effects_demo.bat -g blackwell -e superres          -isr 8k  -osr 16k -e2 dereverb_denoiser -isr2 16k -osr2 16k
echo   run_effects_demo.bat -g blackwell -e speaker_focus     -isr 16k -osr 16k -e2 denoiser          -isr2 16k -osr2 16k
echo   run_effects_demo.bat -g blackwell -e speaker_focus     -isr 48k -osr 48k -e2 denoiser          -isr2 48k -osr2 48k
echo.
echo Examples:
echo   run_effects_demo.bat -g blackwell -e denoiser          -isr 16k -osr 16k -e2 superres          -isr2 16k -osr2 48k
echo   run_effects_demo.bat -g blackwell -e speaker_focus     -isr 48k -osr 48k -e2 denoiser          -isr2 48k -osr2 48k
echo ===============================================================
goto done


:single_effect_exit
set "exit_code=1"
echo ===============================================================
echo Usage:
echo   run_effects_demo.bat -g ^<architecture^> -e ^<effect^> -isr ^<input_sr^> -osr ^<output_sr^> -ir ^<intensity_ratio^> -ev ^<effect_version^> -vad ^<enable_vad^>
echo.
echo Parameters:
echo   architecture : GPU Supported Architecture (turing / ampere / ada / blackwell)
echo   effect       : Effects (denoiser / dereverb / dereverb_denoiser / superres / studio_voice_high_quality / studio_voice_low_latency / speaker_focus)
echo   input_sr     : Input sample rate (8k / 16k / 48k)
echo   output_sr    : Output sample rate (16k / 48k)
echo   intensity_ratio : Intensity ratio (0.0 to 1.0)
echo   effect_version : Effect version (1 / 2 . Only valid for denoiser effect)
echo   enable_vad : Enable VAD (0 / 1). SVLL value 1 enables Echo Noise Aware VAD and uses paired nearend/farend WAVs.
echo   mic_profile_id : SVLL only - mic profile selector (-mp). See table below.
echo.
echo ---------------------------------------------------------------
echo Mic Profile Table (used with -mp / --mic_profile_id, studio_voice_low_latency only):
echo.
echo   ^| -mp ^| Category    ^| Character                            ^|
echo   ^|-----^|-------------^|--------------------------------------^|
echo   ^|  -1 ^| passthrough ^| mic profile disabled                 ^|
echo   ^|   0 ^| bright      ^| Crisp, articulate details.           ^|
echo   ^|   1 ^| vibrant     ^| Energetic, stylized character.       ^|
echo   ^|   2 ^| flat        ^| Transparent, natural sound.          ^|
echo   ^|   3 ^| full        ^| Rich, balanced presence.             ^|
echo   ^|   4 ^| thin        ^| Lean, bass-reduced clarity.          ^|
echo   ^|   5 ^| warm        ^| Smooth, low-end depth.               ^|
echo.
echo ---------------------------------------------------------------
echo Examples (x86/x64 - pass -g for the GPU architecture):
echo   run_effects_demo.bat -g blackwell -e denoiser                  -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e dereverb                  -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e dereverb_denoiser         -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e superres                  -isr 16k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e studio_voice_high_quality -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e studio_voice_high_quality -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e studio_voice_low_latency  -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e studio_voice_low_latency  -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 1
echo   run_effects_demo.bat -g blackwell -e studio_voice_low_latency  -isr 48k -osr 48k -ir 1.0 -mp 0
echo   run_effects_demo.bat -g blackwell -e studio_voice_low_latency  -isr 48k -osr 48k -ir 1.0 -mp 3
echo   run_effects_demo.bat -g blackwell -e speaker_focus             -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e speaker_focus             -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo.
echo Examples:
echo   run_effects_demo.bat -g blackwell -e denoiser                  -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g blackwell -e studio_voice_low_latency  -isr 48k -osr 48k
echo ===============================================================
goto done

:done
del "_tmp_config.txt" >nul 2>nul
popd
endlocal & exit /b %exit_code%

:run_failed
if "%overall_exit%"=="0" (
	set "exit_code=1"
) else (
	set "exit_code=%overall_exit%"
)
goto done

:ensure_wav_files
dir /b "%~1\*.wav" >nul 2>nul
if errorlevel 1 (
	echo [ERROR] No WAV files found in "%~1"
	exit /b 1
)
exit /b 0

:run_demo
..\effects_demo.exe -c "%~1"
set "child_exit=%errorlevel%"
if not "%child_exit%"=="0" (
	echo [ERROR] effects_demo.exe failed for "%~1" with exit code %child_exit%.
	echo [ERROR] Verify required Audio Effects runtime DLLs are available under "%AFX_SDK_ROOT%\bin" or on PATH.
	exit /b 1
)
del "%~1" >nul 2>nul
exit /b 0

:show_help
call :print_help_text
endlocal & exit /b 0

:print_help_text
echo ===============================================================
echo Usage:
echo   run_effects_demo.bat [-g ^<architecture^>] -e ^<effect^> -isr ^<input_sr^> -osr ^<output_sr^> [-ir ^<intensity_ratio^>] [-ev ^<effect_version^>] [-vad ^<enable_vad^>] [-mp ^<mic_profile_id^>]
echo   run_effects_demo.bat [-g ^<architecture^>] -e ^<effect_1^> -isr ^<in_sr_1^> -osr ^<out_sr_1^> -e2 ^<effect_2^> -isr2 ^<in_sr_2^> -osr2 ^<out_sr_2^>
echo   run_effects_demo.bat -h ^| --help
echo.
echo Effects:
echo   denoiser, dereverb, dereverb_denoiser, superres, speaker_focus,
echo   studio_voice_high_quality, studio_voice_low_latency,
echo.
echo Rates:
echo   Input: 8k, 16k, or 48k; output: 16k or 48k as supported by the effect.
echo.
echo Studio Voice Low Latency input layout:
echo   -vad 0 reads input_files\studio_voice_low_latency\48k\default\*.wav.
echo   -vad 1 uses nearend WAVs with optional same-named farend references; missing reference uses silence.
echo.
echo GPU architecture:
echo   x64: turing, ampere, ada, or blackwell. NVIDIA N1X/ARM64 auto-selects blackwell.
echo.
echo Mic profiles for studio_voice_low_latency (-mp / --mic_profile_id):
echo   -1 passthrough; 0 bright; 1 vibrant; 2 flat; 3 full; 4 thin; 5 warm
echo.
echo Use an x64 helper with -g for the target GPU. On NVIDIA N1X/ARM64, omit -g.
echo ===============================================================
exit /b 0
