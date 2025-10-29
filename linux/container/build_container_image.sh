#!/bin/bash

# Change container name/tag if needed in config.sh
source config.sh

# Do a basic check for model/library files
MODEL_DIR=../../features/
if [ -z "$(find ${MODEL_DIR}/*  -type d)" ]; then
    echo "ERROR: No features found in features directory (searching inside ${MODEL_DIR}"
    echo "Use features/download_features.sh to download features before building container"
    exit 1
fi

cd ../..;docker build -t${CONTAINER_NAME}:${CONTAINER_TAG} -f samples/container/Dockerfile .
