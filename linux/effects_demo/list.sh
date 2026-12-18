#!/bin/bash

set -eo pipefail

paired=0
if [ "$1" == "--echo-vad" ]; then
    paired=1
    shift
fi

if [ "$#" -lt 2 ]; then
    echo "Format: $0 [--echo-vad] <input_folder> <size> [reset_indices]"
    exit 1
fi

unset reset_list reset_files_list reset_files_num
declare -a reset_list
declare -a reset_files_list
reset_files_num=0
if [ "$#" -eq 3 ]; then
  IFS="," read -r -a reset_list <<< $3

  while IFS= read -d $'\0' -r f; do
      reset_files_list[reset_files_num++]="$f"
  done < <(find $1 -maxdepth 1 -type f -iname "*short*.wav" -print0 | sort -V -z)
  
  if [ $reset_files_num -eq 0 ]; then
    echo "No reset files found in directory $1"
    exit 1
  fi
fi

if [ ! -d "$1" ]; then
    echo "First argument should be a directory (got $1)"
    exit 1
fi

unset list i
i=0
declare -a list
while IFS= read -d $'\0' -r f; do
    list[i++]="$f"
done < <(find $1 -maxdepth 1 -type f -iname "*.wav" ! -iname "*short*" -print0 | sort -V -z)

if [ $i -le 0 ]; then
    echo "No files found in directory $1"
    exit 1
fi

LIMIT=$2
case $LIMIT in
    *[!0-9]*) echo "Second argument should be a positive number (was $2)"; exit 1;
esac
LIMIT=$((LIMIT-1))

OUT=""
for index in $(seq 0 $LIMIT)
do
    val=$((index%i))
    if [[ " ${reset_list[@]} " =~ " $index " ]]; then
      rval=$((index%reset_files_num))
      OUT="$OUT ${reset_files_list[$rval]};${list[$val]}"
    else
      OUT="$OUT ${list[$val]}"
    fi
done

if [ "$paired" -eq 1 ]; then
    farend_wav=$OUT
    nearend_wav=${farend_wav//farend/nearend}
    for wav in $farend_wav $nearend_wav; do
        IFS=";" read -r -a files <<< "$wav"
        for f in "${files[@]}"; do
            if [ ! -f "$f" ]; then
                echo "File '$f' does not exist"
                exit 1
            fi
        done
    done
    echo "input_wav_list $nearend_wav
input_farend_wav_list $farend_wav"
else
    echo $OUT
fi
