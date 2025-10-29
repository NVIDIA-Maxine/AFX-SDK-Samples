#!/bin/bash

# Config file location
cfg_file=/tmp/tmp_cfg.txt

effect="denoiser"
effect_version=1
gpu=
ulimit_val=0
sample_rate=16
output_sample_rate=48
batch_size=10
reset=
multi_input=""
frame_size=10;
enable_vad=
build_sample=1
ALL_STREAMS_ACTIVE="one_step_delay_streams none
two_step_delay_streams none"
SOME_STREAMS_ACTIVE="one_step_delay_streams 0 2 6 8
two_step_delay_streams 3 5 9"
VOICE_FONT_ALL_STREAMS_ACTIVE="one_step_delay_streams none
two_step_delay_streams none"
VOICE_FONT_SOME_STREAMS_ACTIVE="one_step_delay_streams 0 2
two_step_delay_streams 3"

all_streams_active=0
active_streams=

declare -A gpu_map=( ["a100"]="sm_80"
                     ["a30"]="sm_80"
                     ["a2"]="sm_86"
                     ["a10"]="sm_86"
                     ["a16"]="sm_86"
                     ["a40"]="sm_86"
                     ["t4"]="sm_75"
                     ["v100"]="sm_70"
                     ["l4"]="sm_89"
                     ["l40"]="sm_89"
                     ["h100"]="sm_90"
                     ["b100"]="sm_100"
                     ["b200"]="sm_100"
                     ["rtx_pro_6000"]="sm_120"
                    )

gpu_list=$(IFS=/; printf "%s" "${!gpu_map[*]}")

declare -A supported_effects=( ["denoiser"]="16 48"
                               ["dereverb"]="16 48"
                               ["dereverb_denoiser"]="16 48"
                               ["aec"]="16 48"
                               ["superres"]="8_to_16 16_to_48"
                               ["speaker_focus"]="16 48"
                               ["voice_font_high_quality"]="16 48"
                               ["voice_font_low_latency"]="16 48"
                             )

supported_effects_list=$(IFS=/; printf "%s" "${!supported_effects[*]}")

while [[ "$#" -gt 0 ]]; do
    case $1 in
        -e|--effect) effect="$2"; shift ;;
        -m|--effect_version) effect_version="$2"; args+=($2); shift ;;
        -g|--gpu) gpu="$2"; shift ;;
        -u|--ulimit) ulimit_val="$2"; shift ;;
        -s|--sample_rate) sample_rate="$2"; shift ;;
        -o|--output_sample_rate) output_sample_rate="$2"; shift ;;
        -c|--cfg-file) cfg_file="$2"; shift;;
        -r|--reset) multi_input="0,1,2,3,4" reset="reset 2 3 5";;
        -f|--frame_size) frame_size="$2"; shift;;
        -v|--enable_vad) enable_vad=1;;
        -t|--all_streams_active) all_streams_active=1;;
        -n|--no-build) build_sample=0;;
        -h|--help) echo -e "-g, --gpu : $gpu_list [default=t4]"
                   echo -e "-e, --effect : effect to use: $supported_effects_list [default=denoiser]"
                   echo -e "-m, --effect_version : Specify Effect Version. Supported 1/2 (Denoiser only). [default=1]"
                   echo -e "-u, --ulimit : raise files open ulimit, this is used when running larger batch sizes that exceed the kernel maximum open files limit. Warning: Use this option with caution. [default=0(unusued)]"
                   echo -e "-s, --sample_rate : sample rate to use 8/16/48 (in kHz). [default=16]"
                   echo -e "-o, --output_sample_rate : output sample rate to use 16/48 (in kHz). [default=48]"
                   echo -e "-c, --cfg-file: configuration file to write to"
                   echo -e "-f, --frame_size: frame size to be used 10/20ms. [default=10]"
                   echo -e "-v, --enable_vad: Enable VAD. Refer to the Programming Guide for supported effects. [default=disabled]"
                   echo -e "-t, --all_streams_active: Make all streams active (streams are delayed by default)"
                   echo -e "-n, --no-build: Do not build sample app (use existing sample app inside build/effects_demo. If not selected, sample app is built by default)"
                   echo -e "-h, --help: print this help menu";exit;;
        *) echo "Unknown parameter passed: $1"; exit 1 ;;
    esac
    shift
done

if [ "$build_sample" -eq 1 ]; then
    ./build.sh
    if [ $? -ne 0 ]; then
        echo "ERROR: Build failed, exiting"
        exit 1
    fi
fi

if [[ ! -f build/effects_delayed_streams_demo ]]; then
    echo "ERROR: Could not find effects_demo binary. Please build it (run this script without '-n')"
    exit 1
fi

if [[ ! -z "$reset" && "$effect" =~ "voice_font" ]]; then
    # Change reset/multi-input sizes, as Voice font supports a smaller batch size
    multi_input="0,1,2"
    reset="reset 1 3"
fi

# Verify if effect is supported
if [ "$effect" == "superres" ]; then
  rate_check="${sample_rate}_to_${output_sample_rate}"
else
  rate_check="$sample_rate"
fi

if [ -z "${supported_effects[$effect]:-}" ]; then
  echo "Invalid effect (got $effect, supported $supported_effects_list)"
  exit 1
fi

rate_supported="${supported_effects[$effect]}"
check_val="\b$rate_check\b"
if ! [[ "$rate_supported" =~ $check_val ]]; then
  if [ "$effect" == "superres" ]; then
    cv=${rate_supported// /, }
    echo "Sample rate combination '$sample_rate -> $output_sample_rate' is not supported for Superres (supported combinations: ${cv//_to_/ -> })"
  else
    echo "Sample rate '$rate_check' is not supported for this effect (supported: ${rate_supported// /, })"
  fi
  exit 1
fi

# Auto-detect/validate GPU
if [ -z "${gpu}" ]; then
  echo "GPU is not set, trying to auto-detect GPU 0"
  echo "Note: If using a multi-GPU device, use CUDA_VISIBLE_DEVICES to expose the device on which effect is to be run"
  echo "      For more details, please refer to https://docs.nvidia.com/cuda/cuda-c-programming-guide/index.html#cuda-environment-variables"

  CC=$(../utils/compute_capability/compute_capability)
  if [ -z "${CC}" ]; then
    echo "ERROR: Could not auto-detect GPU architecture. Please specify the GPU model using -g/--gpu"
    echo "       For more details, please refer to the programming guide"
    exit 1
  else
    echo "Auto-detected GPU Compute capability = ${CC}, using models for this architecture"
    arch="sm_${CC}"
  fi
else
  if [ -z "${gpu_map[$gpu]:-}" ]; then
    echo "ERROR: Invalid GPU (got $gpu, supported $gpu_list)"
    exit 1
  fi
  arch="${gpu_map[$gpu]}"
fi

# Validate effect version
if ! [[ "$effect_version" =~ ^[12]$ ]]; then
  echo "Invalid value for effect version (got $effect_version, supported 1/2)"
  exit 1
fi

# Active streams
if [[ "$effect" =~ "voice_font" ]]; then
  if [ "$all_streams_active" == "0" ]; then
    active_streams=$VOICE_FONT_SOME_STREAMS_ACTIVE;
  else
    active_streams=$VOICE_FONT_ALL_STREAMS_ACTIVE;
  fi
  # Voice Font currently supports a smaller batch size
  VOICE_FONT_MAX_BATCH_SIZE=4
  batch_size=$VOICE_FONT_MAX_BATCH_SIZE
else
  if [ "$all_streams_active" == "0" ]; then
    active_streams=$SOME_STREAMS_ACTIVE;
  else
    active_streams=$ALL_STREAMS_ACTIVE;
  fi
fi

model="../../features/"
if [[ "$effect" == "superres" ]]; then
  model="${model}/${effect}/models/${arch}/${effect}_${sample_rate}k_to_${output_sample_rate}k.trtpkg"
elif [ "$effect" == "denoiser" ] && [ "$effect_version" == 2 ]; then
  model="${model}/${effect}/models/${arch}/${effect}_v${effect_version}_${sample_rate}k.trtpkg"
elif [[ "$effect" =~ "voice_font" ]]; then
  input_model="${model}/voice_font/models/${arch}/${effect}_input.trtpkg"
  if [ ! -f "$input_model" ]; then
    echo "ERROR: Model file not found (using '$input_model')"
    echo "Please download models using the download script (refer to features/README.md in the SDK folder)."
    echo "For further details, please refer to the programming guide."
    exit 1
  fi
  reference_model="${model}/voice_font/models/${arch}/voice_font_reference.trtpkg"
  if [ ! -f "$reference_model" ]; then
    echo "ERROR: Model file not found (using '$reference_model')"
    echo "Please download models using the download script (refer to features/README.md in the SDK folder)."
    echo "For further details, please refer to the programming guide."
    exit 1
  fi
  model="${reference_model} ${input_model}"
else
  model="${model}/${effect}/models/${arch}/${effect}_${sample_rate}k.trtpkg"
fi

if [[ ! "$effect" =~ "voice_font" ]] && [ ! -f "$model" ]; then
  echo "Model file not found (using '$model')"
  exit 1
fi
input_list=""
if [ "$effect" == "aec" ]; then
    farend_wav=$(./list.sh ../input_files/aec/${sample_rate}k/farend ${batch_size} ${multi_input})
    if [ $? -ne 0 ]; then
        echo "Error generating input files list"
        echo "Command returned: $farend_wav"
        exit 1
    fi
    nearend_wav=${farend_wav//farend/nearend}
    input_list="input_wav_list $nearend_wav
input_farend_wav_list $farend_wav"
    elif [[ "$effect" =~ "voice_font" ]]; then
        input_wav=$(./list.sh ../input_files/voice_font/${sample_rate}k/input ${batch_size} ${multi_input})
        if [ $? -ne 0 ]; then
            echo "Error generating input files list"
            echo "Command returned: $input_wav"
            exit 1
        fi
        reference_wav=${input_wav//\/input\//\/reference\/}
        reference_wav=${reference_wav//_short/}
        input_list="input_wav_list $input_wav
reference_wav_list $reference_wav"
    else
        wav=$(./list.sh ../input_files/${effect}/${sample_rate}k/ ${batch_size} ${multi_input})
        if [ $? -ne 0 ]; then
            echo "Error generating input files list"
            echo "Command returned: $wav"
            exit 1
        fi
        input_list="input_wav_list $wav"
    fi

out_file=""
for i in $(seq 1 $batch_size); do
    out_file="$out_file ${effect}_${sample_rate}k_$i.wav"
done

if [[ "$effect" =~ "voice_font" ]]; then
    # Voice Font has a larger inpuit frame size
    if  [ "$effect" == "voice_font_high_quality" ]; then
      VOICE_FONT_FRAME_SIZE=800
    else
      VOICE_FONT_FRAME_SIZE=160
    fi

    if [ ${frame_size} -ne ${VOICE_FONT_FRAME_SIZE} ]; then
        echo "Overriding frame size for Voice Font (was ${frame_size}, supported: ${VOICE_FONT_FRAME_SIZE})"
        frame_size=${VOICE_FONT_FRAME_SIZE};
    fi
fi
echo "effect ${effect}
sample_rate ${sample_rate}000
model ${model}
real_time 0
intensity_ratio 1.0
effect_version ${effect_version}
$active_streams
$input_list
output_wav_list $out_file
frame_size ${frame_size}" > $cfg_file

if [ ! -z "$reset" ]; then
  echo "$reset" >> $cfg_file
fi

if [ ! -z "$enable_vad" ]; then
  echo "enable_vad 1" >> $cfg_file
fi

echo "Using the config file $cfg_file"

if [ "$ulimit_val" -ne "0" ]; then
   if [ "$ulimit_val" -le "1024" ]; then
      echo "You probably dont want to do this. ulimit is too low.";
      exit;
   fi
   echo "ulimit set to ${ulimit_val}"
   ulimit -n $ulimit_val
   exit;
fi

build/effects_delayed_streams_demo -c $cfg_file
