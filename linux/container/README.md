# Sample Container for AudioEffects SDK

This folder contains scripts which can be used to demonstrate how to create a container for the AudioEffects SDK. This container can be used as a starting point for building containerized applications with the AudioEffects SDK

## Prereqisites
- Minimum required driver version for the SDK installed on the host system (see Programming Guide for details)
- Docker (with NVIDIA GPU support) >= 20.10.21

## Using the sample container
To build the container,
- Download models to the SDK using the `download_models.sh` script (inside the `models/` folder)
- In a shell, change directory to `samples/container/`
- (Optional) Change the container name/tag if required in `config.sh`
- Run `build_container_image.sh` to build the container

Once the container is build, to run the container, use the following command: `run_container_image.sh`
This command will run an interactive shell inside the container. The SDK is located at `/opt/nvidia/maxine/Audio_Effects_SDK`.

This script maps the current working directory (here `samples/container`) to `/host` inside the container. Inside the container, `/host` can be used to copy files to/from the container. To specify a different folder for the container mapping, use the `-m <<dir>>` parameter(for example, `./run_container_image.sh -m out` will map `out` to `/host` inside the container - output files can be copied to `/host` from inside the container, will be accessible in the `out` folder on the host)

The container will use the driver installed on the host system (via Nvidia Container Toolkit), and does not require separate installation of the Nvidia driver or the CUDA toolkit. For further details, please refer to the [Nvidia Container Toolkit documentation](https://docs.nvidia.com/datacenter/cloud-native/container-toolkit/latest/index.html)

## Extending the sample container
The sample container can be used directly for the targeted use case by modifying the `Dockerfile` in this folder as required. The base distro can be changed by changing the container name in this line inside the `Dockerfile`:
```FROM ubuntu:20.04```

