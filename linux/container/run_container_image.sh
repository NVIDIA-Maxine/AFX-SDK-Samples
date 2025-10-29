#!/bin/bash

_HOST_DIR=`pwd`
usage() { echo "Usage: $0
    -m <host_dir>    directory to be mapped to /host in container for file sharing [default=current directory]" 1>&2;exit 1; }
while [[ $# -gt 0 ]]; do
  case $1 in
    -m|--map)
      _HOST_DIR="$(realpath $2)"
      shift # past argument
      shift # past value
      ;;
    -h|--help)
      usage
      exit 1
      ;;
    -*|--*)
      echo "Unknown option $1"
      usage
      exit 1
      ;;
  esac
done

source config.sh

docker run --rm --gpus=all -v${_HOST_DIR}:/host -it ${CONTAINER_NAME}:${CONTAINER_TAG} /bin/bash
