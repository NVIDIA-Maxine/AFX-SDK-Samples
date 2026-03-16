@echo off
setlocal EnableExtensions EnableDelayedExpansion

REM ============================================================
REM === Validate AFX_SDK_ROOT
REM ============================================================
if not defined AFX_SDK_ROOT (
    echo [INFO] AFX_SDK_ROOT not set. Searching...
    if exist "%~dp0set_afx_sdk_root.bat" (
        call "%~dp0set_afx_sdk_root.bat"
    )
)

if "%AFX_SDK_ROOT%"=="" (
    echo [ERROR] Environment variable AFX_SDK_ROOT is not set!
    exit /b 1
)

echo [INFO] Using AFX_SDK_ROOT = %AFX_SDK_ROOT%

set PATH=%AFX_SDK_ROOT%\bin\external\openssl\bin;%AFX_SDK_ROOT%\bin;%AFX_SDK_ROOT%\bin\external\cuda\bin;%AFX_SDK_ROOT%\bin\external\nvtrt\bin;%PATH%;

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

if "%~1"=="-vad"                if not "%~2"=="" (set "candidate=%~2" & shift & shift & goto parseArgs)
if "%~1"=="--enable_vad"        if not "%~2"=="" (set "candidate=%~2" & shift & shift & goto parseArgs)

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

REM ============================================================
REM === GPU Architecture Lookup Table
REM ============================================================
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
			set "effect_version=1"
        	echo [INFO] effect_version is only supported for effect=denoiser. Default will be used: !effect_version!
		)
    ) else (
        if "%effect_version%" NEQ "1" if "%effect_version%" NEQ "2" (
            echo [WARN] Invalid effect_version "%effect_version%". Supported values: 1 or 2
            echo [INFO] Defaulting to 1
            set "effect_version=1"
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




if "%candidate%"=="0" (
    set "enable_vad=0"
    goto afterArgs
)
if "%candidate%"=="1" (
    set "enable_vad=1"
    goto afterArgs
)

:: Invalid value → keep default (0)
goto afterArgs

:afterArgs
:: Special rule: if effect=denoiser and version=2 and user did not override
if "%enable_vad%"=="0" (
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
			echo [INFO] Argument -vad/--enable_vad is only supported for denoiser and dereverb_denoiser effects. Default value will be used: !enable_vad!
		)
	)
)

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



    if "%input_sample_rate_2%"=="" (
        echo [ERROR] Missing -isr2 when -e2 is used
        goto chain_effect_exit
    )
    if "%output_sample_rate_2%"=="" (
        echo [ERROR] Missing -osr2 when -e2 is used
        goto chain_effect_exit
    )
)

@rem Supported effects with sample rates
if %effect%==denoiser           				goto validate_sample_rates
if %effect%==dereverb           				goto validate_sample_rates
if %effect%==dereverb_denoiser  				goto validate_sample_rates
if %effect%==aec                				goto validate_sample_rates
if %effect%==superres           				goto validate_superres_sample_rates
if %effect%==studio_voice_high_quality       	goto validate_sample_rates
if %effect%==studio_voice_low_latency       	goto validate_studio_voice_low_latency_sample_rate
if %effect%==speaker_focus      				goto validate_sample_rates
if %effect%==voice_font_high_quality         	goto validate_sample_rates
if %effect%==voice_font_low_latency         	goto validate_sample_rates
goto invalid_effect

:validate_sample_rates
@rem Validate Input and Output Sample Rates
if %input_sample_rate%==16k if %output_sample_rate%==16k (
	goto valid_single_effect
) else (
	goto invalid_effect
)
if %input_sample_rate%==48k if %output_sample_rate%==48k (
	goto valid_single_effect
) else (
	goto invalid_effect
)

:validate_superres_sample_rates
if %input_sample_rate%==8k if %output_sample_rate%==16k (
	goto valid_single_effect
) else (
	goto invalid_effect
)
if %input_sample_rate%==16k if %output_sample_rate%==48k (
	goto valid_single_effect
) else (
	goto invalid_effect
)

:validate_studio_voice_low_latency_sample_rate
@rem Validate Input and Output Sample Rates
if %input_sample_rate%==48k if %output_sample_rate%==48k (
	goto valid_single_effect
) else (
	goto invalid_effect
)

:invalid_effect
if [%effect_2%]==[] (goto single_effect_not_supported) else (goto chain_effect_not_supported)

:valid_single_effect

SET "cleanEffect=%effect:_=%"
SET "modifiedEffect=nvafx%cleanEffect%"
SET "PATH=%AFX_SDK_ROOT%\features\%modifiedEffect%\bin;%PATH%"

set base_model_path=%AFX_SDK_ROOT%\features\%modifiedEffect%\models

@rem Generate model file name
if %effect%==superres (
	set model_file=%base_model_path%\%architecture%\%effect%_%input_sample_rate%to%output_sample_rate%.trtpkg
) else if %effect%==voice_font_high_quality (
	set model_file=%base_model_path%\%architecture%\%effect%_inference.trtpkg
	set reference_model_file=%base_model_path%\%architecture%\%effect%_reference.trtpkg
) else if %effect%==voice_font_low_latency (
	set model_file=%base_model_path%\%architecture%\%effect%_inference.trtpkg
	set reference_model_file=%base_model_path%\%architecture%\%effect%_reference.trtpkg
) else if %effect%==denoiser (
	if %effect_version%==2 (
		set model_file=%base_model_path%\%architecture%\%effect%_v2_%input_sample_rate%.trtpkg
	) else (
		set model_file=%base_model_path%\%architecture%\%effect%_%input_sample_rate%.trtpkg
	)
) else (
	set model_file=%base_model_path%\%architecture%\%effect%_%input_sample_rate%.trtpkg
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

@rem Generate output folder
if /i "%effect%"=="superres" (
    set "output_folder=..\output_files\%effect%\%input_sample_rate%to%output_sample_rate%"
) else if /i "%effect%"=="denoiser" (
    set "output_folder=..\output_files\%effect%_v%effect_version%\%output_sample_rate%"
) else (
    set "output_folder=..\output_files\%effect%\%output_sample_rate%"
)


@rem Create output folder if doesnt exists
if not exist %output_folder% mkdir %output_folder%

@rem Print configuration
echo.
echo ================== Configuration ==================
echo   GPU Architecture    : %architecture%
echo   Effect              : %effect%
echo   Input Sample Rate   : %input_sample_rate_extended%
echo   Output Sample Rate  : %output_sample_rate_extended%
echo   Model File          : %model_file%
echo   Intensity Ratio     : %intensity_ratio%
echo   Effect Version      : %effect_version%
echo   Real Time           : %real_time%
echo   Enable VAD          : %enable_vad%
echo ---------------------------------------------------
echo   Input Folder        : %input_folder%
echo   Output Folder       : %output_folder%
echo ===================================================
echo.

:: ============================================================
:: Start Effect Handling
:: ============================================================
@rem If effect is AEC then populate nearend and farend files
if %effect%==aec (
	@rem Convert the lists into arrays
	set i=0
	for %%D in (%input_folder%\farend\*.wav) do (
		set /A i+=1
		set "D[!i!]=%%D"
	)
	set i=0
	for %%C in (%input_folder%\nearend\*.wav) do (
		set /A i+=1
		set "C[!i!]=%%C"
	)

	for /l %%a in (1 , 1, !i!+1) do (
		echo Element %%a in Farend array is: !D[%%a]!
		echo Element %%a in Nearend array is: !C[%%a]!
		echo .
	)

	for /l %%a in (1,1,!i!+1) do (
		for /F "delims=" %%i in ("!D[%%a]!") do (
			echo effect %effect%
			echo input_sample_rate %input_sample_rate_extended%
			echo output_sample_rate %output_sample_rate_extended%
			echo model %model_file%
			echo input_wav !C[%%a]!
			echo input_farend_wav !D[%%a]!
			echo output_wav %output_folder%\%%~ni_%intensity_ratio%_%enable_vad%_OUT.wav
			echo real_time %real_time%
			echo intensity_ratio %intensity_ratio%
			echo enable_vad %enable_vad%
			) > _tmp_config.txt
			
			..\effects_demo.exe -c _tmp_config.txt
	)
			
	::del _tmp_config.txt
	goto done
) else if %effect%==voice_font_high_quality (
	@rem Convert the lists into arrays
	set i=0
	for %%D in (%input_folder%\reference\*.wav) do (
		set /A i+=1
		set "D[!i!]=%%D"
	)
	set i=0
	for %%C in (%input_folder%\input\*.wav) do (
		set /A i+=1
		set "C[!i!]=%%C"
	)

	for /l %%a in (1 , 1, !i!+1) do (
		echo Element %%a in Reference array is: !D[%%a]!
		echo Element %%a in Input array is: !C[%%a]!
		echo .
	)

	for /l %%a in (1,1,!i!+1) do (
		for /F "delims=" %%i in ("!D[%%a]!") do (
			echo effect %effect%
			echo input_sample_rate %input_sample_rate_extended%
			echo output_sample_rate %output_sample_rate_extended%
			echo model %model_file%
			echo reference_model %reference_model_file%
			echo input_wav !C[%%a]!
			echo reference_wav !D[%%a]!
			echo output_wav %output_folder%\%%~ni_%intensity_ratio%_%enable_vad%_OUT.wav
			echo real_time %real_time%
			echo intensity_ratio %intensity_ratio%
			echo enable_vad %enable_vad%
			) > _tmp_config.txt
			
			..\effects_demo.exe -c _tmp_config.txt
	)
			
	::del _tmp_config.txt
	goto done
) else if %effect%==voice_font_low_latency (
	@rem Convert the lists into arrays
	set i=0
	for %%D in (%input_folder%\reference\*.wav) do (
		set /A i+=1
		set "D[!i!]=%%D"
	)
	set i=0
	for %%C in (%input_folder%\input\*.wav) do (
		set /A i+=1
		set "C[!i!]=%%C"
	)

	for /l %%a in (1 , 1, !i!+1) do (
		echo Element %%a in Reference array is: !D[%%a]!
		echo Element %%a in Input array is: !C[%%a]!
		echo .
	)

	for /l %%a in (1,1,!i!+1) do (
		for /F "delims=" %%i in ("!D[%%a]!") do (
			echo effect %effect%
			echo input_sample_rate %input_sample_rate_extended%
			echo output_sample_rate %output_sample_rate_extended%
			echo model %model_file%
			echo reference_model %reference_model_file%
			echo input_wav !C[%%a]!
			echo reference_wav !D[%%a]!
			echo output_wav %output_folder%\%%~ni_%intensity_ratio%_%enable_vad%_OUT.wav
			echo real_time %real_time%
			echo intensity_ratio %intensity_ratio%
			echo enable_vad %enable_vad%
			) > _tmp_config.txt
			
			..\effects_demo.exe -c _tmp_config.txt
	)
			
	::del _tmp_config.txt
	goto done
) else (
	for %%v in (%input_folder%\*.wav) do (
		for /F "delims=" %%i in ("%%v") do (
			echo effect %effect%
			echo input_sample_rate %input_sample_rate_extended%
			echo output_sample_rate %output_sample_rate_extended%
			echo model %model_file%
			echo input_wav %%v
			echo output_wav %output_folder%\%%~ni_%intensity_ratio%_%enable_vad%_OUT.wav
			echo real_time %real_time%
			echo intensity_ratio %intensity_ratio%
			echo effect_version %effect_version%
			echo enable_vad %enable_vad%
			) > _tmp_config.txt
					
			..\effects_demo.exe -c _tmp_config.txt
	)
			
	::del _tmp_config.txt
	goto done
)

@rem Chaining block
:chaining

@rem Check for empty arguments.
if "%effect_2%"=="" (
    echo [ERROR] Missing -e2 effect_2
    goto chain_effect_exit
)
if "%input_sample_rate_2%"=="" (
    echo [ERROR] Missing -isr2 input_sample_rate_2
    goto chain_effect_exit
)
if "%output_sample_rate_2%"=="" (
    echo [ERROR] Missing -osr2 output_sample_rate_2
    goto chain_effect_exit
)

@rem Set variables
set intensity_ratio_2=%intensity_ratio_2%
set effect_version_2=%effect_version_2%
set enable_vad_2=%enable_vad_2%

SET "cleanEffect_2=%effect_2:_=%"
SET "modifiedEffect_2=nvafx%cleanEffect_2%"
SET "PATH=%AFX_SDK_ROOT%\features\%modifiedEffect_2%\bin;%PATH%"

set base_model_path_2=%AFX_SDK_ROOT%\features\%modifiedEffect_2%\models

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
@rem Generate model file name for 2nd effect
@rem create combined effect name as supported by API

if %effect%==speaker_focus (
	set model_file_2=%base_model_path_2%\%architecture%\%effect_2%_%input_sample_rate_2%.trtpkg
	set combined_effect_name=%effect%%input_sample_rate%_%effect_2%%input_sample_rate_2%
) else if %effect_2%==superres (
	set model_file_2=%base_model_path_2%\%architecture%\%effect_2%_%input_sample_rate_2%to%output_sample_rate_2%.trtpkg
	set combined_effect_name=%effect%%input_sample_rate%_%effect_2%%input_sample_rate_2%to%output_sample_rate_2%
) else (
	set model_file_2=%base_model_path_2%\%architecture%\%effect_2%_%input_sample_rate_2%.trtpkg
	set combined_effect_name=%effect%%input_sample_rate%to%output_sample_rate%_%effect_2%%input_sample_rate_2%
)

@rem Set input folder
set input_folder=..\input_files\chaining\%combined_effect_name%

@rem Create output folder if it doesn’t exist
set "output_folder=..\output_files\chaining\%combined_effect_name%"
if not exist "%output_folder%" mkdir "%output_folder%"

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
				
		..\effects_demo.exe -c _tmp_config.txt
)
		
::del _tmp_config.txt
goto done

:single_effect_not_supported
echo ===============================================================
echo Supported Single Effects:
echo ---------------------------------------------------------------
echo   denoiser                - Input SR: 16k/48k   - Output SR: 16k/48k
echo   dereverb                - Input SR: 16k/48k   - Output SR: 16k/48k
echo   dereverb_denoiser       - Input SR: 16k/48k   - Output SR: 16k/48k
echo   aec                     - Input SR: 16k/48k   - Output SR: 16k/48k
echo   superres                - Input SR: 8k/16k    - Output SR: 16k/48k
echo   studio_voice_high_quality - Input SR: 16k/48k - Output SR: 16k/48k
echo   studio_voice_low_latency  - Input SR: 48k      - Output SR: 48k
echo   speaker_focus           - Input SR: 16k/48k   - Output SR: 16k/48k
echo   voice_font_high_quality - Input SR: 16k/48k   - Output SR: 16k/48k
echo   voice_font_low_latency  - Input SR: 16k/48k   - Output SR: 16k/48k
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
echo ---------------------------------------------------------------
echo Examples:
echo   run_effects_demo.bat -g turing -e denoiser          -isr 16k -osr 16k -e2 superres          -isr2 16k -osr2 48k
echo   run_effects_demo.bat -g turing -e dereverb          -isr 16k -osr 16k -e2 superres          -isr2 16k -osr2 48k
echo   run_effects_demo.bat -g turing -e dereverb_denoiser -isr 16k -osr 16k -e2 superres          -isr2 16k -osr2 48k
echo   run_effects_demo.bat -g turing -e superres          -isr 8k  -osr 16k -e2 denoiser          -isr2 16k -osr2 16k
echo   run_effects_demo.bat -g turing -e superres          -isr 8k  -osr 16k -e2 dereverb          -isr2 16k -osr2 16k
echo   run_effects_demo.bat -g turing -e superres          -isr 8k  -osr 16k -e2 dereverb_denoiser -isr2 16k -osr2 16k
echo   run_effects_demo.bat -g turing -e speaker_focus     -isr 16k -osr 16k -e2 denoiser          -isr2 16k -osr2 16k
echo   run_effects_demo.bat -g turing -e speaker_focus     -isr 48k -osr 48k -e2 denoiser          -isr2 48k -osr2 48k
echo ===============================================================
goto done

	
:single_effect_exit
echo ===============================================================
echo Usage:
echo   run_effects_demo.bat -g ^<architecture^> -e ^<effect^> -isr ^<input_sr^> -osr ^<output_sr^> -ir ^<intensity_ratio^> -ev ^<effect_version^> -vad ^<enable_vad^>
echo.
echo Parameters:
echo   architecture : GPU Supported Architecture (turing / ampere / ada / blackwell)
echo   effect       : Effects (denoiser / dereverb / dereverb_denoiser / aec / superres / studio_voice_high_quality / studio_voice_low_latency / speaker_focus / voice_font_high_quality / voice_font_low_latency)
echo   input_sr     : Input sample rate (8k / 16k / 48k)
echo   output_sr    : Output sample rate (16k / 48k)
echo   intensity_ratio : Intensity ratio (0.0 to 1.0)
echo   effect_version : Effect version (1 / 2 . Only valid for denoiser effect)
echo   enable_vad : Enable VAD (0 / 1)
echo ---------------------------------------------------------------
echo Examples:
echo   run_effects_demo.bat -g turing -e denoiser                  -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e dereverb                  -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e dereverb_denoiser         -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e aec                       -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e superres                  -isr 16k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e studio_voice_high_quality -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e studio_voice_high_quality -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e studio_voice_low_latency  -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e speaker_focus             -isr 16k -osr 16k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e speaker_focus             -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e voice_font_high_quality   -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo   run_effects_demo.bat -g turing -e voice_font_low_latency    -isr 48k -osr 48k -ir 1.0 -ev 1 -vad 0
echo ===============================================================
goto done

:done
endlocal