#!/bin/bash
export LANG="${LANG:-en_US.UTF-8}"

# Config file location
cfg_file=

effect="denoiser"
effect_version=1
gpu=
ulimit_val=0
sample_rate=16
output_sample_rate=48
batch_size=1
reset=
multi_input=""
frame_size=10;
enable_vad=
input_file=
mic_profile=
build_sample=1

args=()

declare -A mic_profile_map=( ["passthrough"]="-1"
                             ["bright"]="0"
                             ["vibrant"]="1"
                             ["flat"]="2"
                             ["full"]="3"
                             ["thin"]="4"
                             ["warm"]="5"
                           )

mic_profile_list=$(IFS=/; printf "%s" "${!mic_profile_map[*]}")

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
                               ["superres"]="8_to_16 16_to_48"
                               ["speaker_focus"]="16 48"
                               ["studio_voice_low_latency"]="48"
                               ["studio_voice_high_quality"]="16 48"
                             )

supported_effects_list=$(IFS=/; printf "%s" "${!supported_effects[*]}")

while [[ "$#" -gt 0 ]]; do
    args+=("$1")
    case $1 in
        -e|--effect) effect="$2"; args+=("$2"); shift ;;
        -m|--effect_version) effect_version="$2"; args+=("$2"); shift ;;
        -g|--gpu) gpu="$2"; args+=("$2"); shift ;;
        -u|--ulimit) ulimit_val="$2"; args+=("$2"); shift ;;
        -s|--sample_rate) sample_rate="$2"; args+=("$2"); shift ;;
        -o|--output_sample_rate) output_sample_rate="$2"; args+=("$2"); shift ;;
        -b|--batch_size) batch_size="$2"; args+=("$2"); shift ;;
        -c|--cfg-file) cfg_file="$2"; args+=("$2"); shift;;
        -r|--reset) multi_input="0,1,2,3,4" reset="reset 2 3 5";;
        -f|--frame_size) frame_size="$2"; args+=("$2"); shift;;
        -v|--enable_vad) enable_vad=1;;
        -i|--input_file) input_file="$2"; unset 'args[${#args[@]}-1]'; shift;;
        -p|--mic_profile) mic_profile="$2"; args+=("$2"); shift ;;
        -n|--no-build) build_sample=0;;
        -h|--help) echo -e "-g, --gpu : $gpu_list [default=t4]"
                   echo -e "-e, --effect : effect to use: $supported_effects_list [default=denoiser]"
                   echo -e "-m, --effect_version : Specify Effect Version. Supported 1/2 (Denoiser only). [default=1]"
                   echo -e "-u, --ulimit : raise files open ulimit, this is used when running larger batch sizes that exceed the kernel maximum open files limit. Warning: Use this option with caution. [default=0(unusued)]"
                   echo -e "-s, --sample_rate : sample rate to use 8/16/48 (in kHz). [default=16]"
                   echo -e "-o, --output_sample_rate : output sample rate to use 16/48 (in kHz). [default=48]"
                   echo -e "-b, --batch_size : batch size to use. [default=1, max=1024]"
                   echo -e "-c, --cfg-file: configuration file to write to"
                   echo -e "-f, --frame_size: frame size to be used 10/20ms. [default=10]"
                   echo -e "-v, --enable_vad: Enable VAD. Refer to the Programming Guide for supported effects. [default=disabled]"
                   echo -e "-i, --input_file: file/folder to be used as input, instead of using sample input files (file must be in correct format)"
                   echo -e "-p, --mic_profile: Mic profile to use (studio_voice_low_latency only): $mic_profile_list [default=disabled]"
                   echo -e "-n, --no-build: Do not build sample app (use existing sample app inside build/effects_demo. If not selected, sample app is built by default)"
                   echo -e "-h, --help: print this help menu";exit;;
        *) echo "Unknown parameter passed: $1"; exit 1 ;;
    esac
    shift
done

if [[ "$effect" == "studio_voice_low_latency" && "$enable_vad" == 1 ]]; then
  if [[ "$sample_rate" != 48 || "$batch_size" != 1 ]]; then
    echo "Error: ENA VAD requires Studio Voice Low Latency, -v, sample rate 48 and batch size 1"
    exit 1
  fi
fi

if [ "$build_sample" -eq 1 ]; then
    ./build.sh
    if [ $? -ne 0 ]; then
        echo "ERROR: Build failed, exiting"
        exit 1
    fi
fi

if [[ ! -f build/effects_demo ]]; then
    echo "ERROR: Could not find effects_demo binary. Please build it (run this script without '-n')"
    exit 1
fi

if [[ ! -z "$reset" && "$effect" =~ "studio_voice" ]]; then
    # Change reset/multi-input sizes, as studio_voice low_latency and high latency supports only 1 batch size
    multi_input="0"
    reset="reset 1"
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
    echo "Sample rate combination '$sample_rate -> $output_sample_rate' is not supported for Superres (supported combinations: ${cv//_to_/ -> }"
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
  echo "Invalid value for effect_version (got $effect_version, supported 1/2)"
  exit 1
fi

if [ ! -z "$mic_profile" ]; then
  if [ -z "${mic_profile_map[$mic_profile]:-}" ]; then
    echo "Invalid mic profile (got $mic_profile, supported $mic_profile_list)"
    exit 1
  fi
  mic_profile="${mic_profile_map[$mic_profile]}"
fi

model="../../features/"
if [[ "$effect" == "superres" ]]; then
  model="${model}/${effect}/models/${arch}/${effect}_${sample_rate}k_to_${output_sample_rate}k.trtpkg"
elif [ "$effect" == "denoiser" ] && [ "$effect_version" == 2 ]; then
  model="${model}/${effect}/models/${arch}/${effect}_v${effect_version}_${sample_rate}k.trtpkg"
elif [[ "$effect" =~ "studio_voice" ]]; then
  model="${model}/studio_voice/models/${arch}/${effect}_${sample_rate}k.trtpkg"
else
  model="${model}/${effect}/models/${arch}/${effect}_${sample_rate}k.trtpkg"
fi

if [ ! -f "$model" ]; then
  echo "ERROR: Model file not found (using '$model')."
  echo "Please download models using the download script (refer to features/README.md in the SDK folder)."
  echo "For further details, please refer to the programming guide."
  exit 1
fi

if [ "$effect" == "studio_voice_low_latency" ] && [ "$enable_vad" == 1 ]; then
  ena_vad_model="../../features/studio_voice/models/${arch}/studio_voice_echo_vad_48k.trtpkg"
  if [ ! -f "$ena_vad_model" ]; then
    echo "ERROR: ENA VAD model file not found (using '$ena_vad_model')."
    exit 1
  fi
fi

mic_profile_model=
if [ "$effect" == "studio_voice_low_latency" ] && [ ! -z "$mic_profile" ] && [ "$mic_profile" -ge 0 ]; then
  mic_profile_model="../../features/studio_voice/models/${arch}/studio_voice_mic_profile_48k.trtpkg"
  if [ ! -f "$mic_profile_model" ]; then
    echo "ERROR: Mic profile model file not found (using '$mic_profile_model')."
    echo "Please download models using the download script (refer to features/README.md in the SDK folder)."
    echo "For further details, please refer to the programming guide."
    exit 1
  fi
fi

OUT_DIR="${effect}/${sample_rate}k"
mkdir -p "$OUT_DIR"
input_list=""
out_file=""
if [ ! -z "$input_file" ]; then
  if [[ ! (-f "$input_file" || -d "$input_file") ]]; then
    echo "Error: File/folder '$input_file' does not exist"
    exit 1
  fi
  if [ $(($batch_size)) -ne 1 ]; then
    echo "Error: Batch size must be 1 when input file/folder is specified (got $batch_size)"
    exit 1
  fi
  if [ -d "$input_file" ]; then
    if [ ! -z "$cfg_file" ]; then
      echo "Error: config file cannot be specified if input is a folder"
      exit 1
    fi
    # If folder, process file by file for all files in that folder
    for i in "${input_file}"/*.wav; do
      bash "$0" "${args[@]}" -i "$i"
      if [ $? -ne 0 ]; then
        echo "Error processing file '$i'"
        exit 1
      fi
    done
    exit 0
  else
    input_list="input_wav_list $input_file"
    out_file="$OUT_DIR/$(basename "$input_file")"
    if [ "$effect" == "studio_voice_low_latency" ] && [ "$enable_vad" == 1 ]; then
      if [[ "/$input_file" != */nearend/* ]]; then
        echo "Error: Input file must be in a 'nearend' folder for ENA VAD"
        exit 1
      fi
      farend_file="${input_file//nearend/farend}"
      if [ ! -f "$farend_file" ]; then
        echo "Error: Far-end file '$farend_file' does not exist"
        exit 1
      fi
      input_list="$input_list
input_farend_wav_list $farend_file"
    fi
  fi
else
  if [ "$effect" == "studio_voice_low_latency" ] && [ "$enable_vad" == 1 ]; then
    input_list=$(./list.sh --echo-vad ../input_files/studio_voice_low_latency/48k/farend ${batch_size} ${multi_input})
    if [ $? -ne 0 ]; then
        echo "Error generating paired input files list"
        echo "Command returned: $input_list"
        exit 1
    fi
  else
    wav=$(./list.sh ../input_files/${effect}/${sample_rate}k/ ${batch_size} ${multi_input})
    if [ $? -ne 0 ]; then
        echo "Error generating input files list"
        echo "Command returned: $wav"
        exit 1
    fi
    input_list="input_wav_list $wav"
  fi

    for i in $(seq 1 $batch_size); do
        out_file="$out_file $OUT_DIR/${effect}_${sample_rate}k_$i.wav"
    done
fi

if [ -z "$cfg_file" ]; then
  cfg_file="/tmp/tmp_cfg.txt"
fi

if [ "$effect" == "studio_voice_low_latency" ]; then
    # Studio Voice Low latency is online, supports smaller frame sizes as well
    STUDIO_VOICE_LOW_LATENCY_FRAME_SIZE=10
    if [ ${frame_size} -ne ${STUDIO_VOICE_LOW_LATENCY_FRAME_SIZE} ]; then
        echo "Overriding frame size for Studio Voice Low Latency (was ${frame_size}, supported: ${STUDIO_VOICE_LOW_LATENCY_FRAME_SIZE})"
        frame_size=${STUDIO_VOICE_LOW_LATENCY_FRAME_SIZE};
    fi
elif [ "$effect" == "studio_voice_high_quality" ]; then
    # Studio Voice High Quality is offline, supports only a larger frame size
    STUDIO_VOICE_HIGH_QUALITY_FRAME_SIZE=6000
    if [ ${frame_size} -ne ${STUDIO_VOICE_HIGH_QUALITY_FRAME_SIZE} ]; then
        echo "Overriding frame size for Studio Voice High Quality (was ${frame_size}, supported: ${STUDIO_VOICE_HIGH_QUALITY_FRAME_SIZE})"
        frame_size=${STUDIO_VOICE_HIGH_QUALITY_FRAME_SIZE};
    fi
fi

echo "effect ${effect}
sample_rate ${sample_rate}000
model ${model}
real_time 0
intensity_ratio 1.0
effect_version ${effect_version}
$input_list
output_wav_list $out_file
frame_size ${frame_size}" > $cfg_file

if [ ! -z "$reset" ]; then
  if [[ "$effect" =~ "studio_voice" ]]; then
    if [ $batch_size -ne 1 ]; then
      echo "Batch size must be 1 for Studio Voice + reset configs"
    exit 1
    fi
  elif [[ $batch_size -lt 5 ]]; then
    echo "Batch size must be at least 5 for reset configs"
    exit 1
  fi
  echo "$reset" >> $cfg_file
fi

if [ "$effect" == "studio_voice_low_latency" ]; then
  if [ "$enable_vad" == 1 ]; then
    echo "enable_vad 1" >> $cfg_file
    echo "ena_vad_model ${ena_vad_model}" >> $cfg_file
  fi
elif [ ! -z "$enable_vad" ]; then
  echo "enable_vad 1" >> $cfg_file
fi

if [ "$effect" == "studio_voice_low_latency" ] && [ ! -z "$mic_profile" ]; then
  echo "mic_profile_id ${mic_profile}" >> $cfg_file
  if [ ! -z "$mic_profile_model" ]; then
    echo "mic_profile_model ${mic_profile_model}" >> $cfg_file
  fi
fi

echo "Using the config file $cfg_file"

if [ "$ulimit_val" -ne "0" ]; then
   if [ "$ulimit_val" -le "1024" ]; then
      echo "You probably dont want to do this. ulimit is too low.";
      exit;
   fi
   echo "ulimit set to ${ulimit_val}";
   ulimit -n $ulimit_val
   exit;
fi

build/effects_demo -c $cfg_file
