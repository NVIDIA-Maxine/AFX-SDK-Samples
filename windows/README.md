# Readme

NVIDIA Audio Effects (AFX) SDK: API Source Code and Sample Applications

NVIDIA AFX SDK provides various audio effects for broadcast use cases with real-time audio processing. Recordings of speech made outside of a recording studio can contain a lot of background noise, which causes the speech to be garbled and difficult to understand. This SDK comes with following audio effects to help clean the audio stream in real time and non real time use cases:
1. Background Noise Removal (BNR). Version 1 and 2
2. Room Echo Cancellation  (REC)
3. Room Echo Cancellation + Background Noise Removal (BNR+REC)
4. Audio Super Resolution (SR)
5. Speaker Focus (SF)
6. Studio Voice (SV). High Quality (HQ) and Low Latency (LL) + Mic Profiles

Following are the different Mic Profiles supported with Studio Voice Low latency feature: 
1. Full: Rich, balanced presence.
2. Bright: Crisp, articulate details.
3. Warm: Smooth, low-end depth.
4. Flat: Transparent, natural sound.
5. Thin: Lean, bass-reduced clarity.
6. Vibrant: Energetic, stylized character.

The SDK is powered by NVIDIA RTX graphics processor units (GPUs) with Tensor Cores, thus the algorithm throughput is greatly accelerated, and the latency is reduced.

Please refer to the SDK programming guide documentation for configuring and integrating the SDK, compiling and running the sample applications.

## System requirements
The SDK is supported on NVIDIA GPUs with Tensor Cores.
* Windows OS supported: 64-bit Windows 10 or Windows 11
* Microsoft Visual Studio: 2015 (MSVC14.0) or later
* CMake: v3.10 or later
* NVIDIA Graphics Driver for Windows:
  * x86/x64: 520.46 or later
  * ARM64 (N1X): 616.41 or later

##  NVIDIA Branding Guidelines

If you integrate an NVIDIA SDK within your product, please follow the required branding guidelines that are available here:
https://www.nvidia.com/maxine-sdk-guidelines

## Compiling the sample app

### Steps
1. Goto the root folder of the cloned repository and create a directory called "build".
2. Open command prompt window and navigate to the "build" directory.
3. Run the command "cmake-gui .." (Ensure cmake installation directory is in the path)
4. In the opened CMake GUI, select the Visual Studio generator for the target architecture (x64 or ARM64) and complete the _Configuration_ and _Generate_ process.
5. Build the solution.
6. The output folder (Release/Debug) has the generated effects_demo binary and associated batch file to run against the installed redistributable.
