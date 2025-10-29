/*
 * SPDX-FileCopyrightText: Copyright (c) 2022-2025 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include <nvAudioEffects.h>

#include <chrono>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <thread>
#include <unordered_map>
#include <utils/config_reader/ConfigReader.hpp>
#include <utils/wave_reader/waveReadWrite.hpp>

#include "features.gen.h"

#define MAX_PATH 260

namespace {

const char kConfigEffectVariable[] = "effect";
const char kConfigFileInputVariable[] = "input_wav";
const char kConfigFileOutputVariable[] = "output_wav";
const char kConfigFileRTVariable[] = "real_time";
const char kConfigIntensityRatioVariable[] = "intensity_ratio";
const char kConfigFileModelVariable[] = "model";
const char kConfigFileInputSampleRateVariable[] = "input_sample_rate";
const char kConfigFileOutputSampleRateVariable[] = "output_sample_rate";

#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER
const char kConfigVadEnable[] = "enable_vad";
#endif

#if EFFECT_NVAFXAEC
const char kConfigFileInputFarEndVariable[] = "input_farend_wav";
#endif

#if EFFECT_NVAFXDENOISER
const char kConfigEffectVersion[] = "effect_version";
#endif

#if EFFECT_NVAFXVOICEFONTHIGHQUALITY || EFFECT_NVAFXVOICEFONTLOWLATENCY
const char kConfigFileReferenceVariable[] = "reference_wav";
const char kConfigFileReferenceModelVariable[] = "reference_model";  // Only for voice font
#endif

}  // namespace

const std::string GetErrorCodeString(NvAFX_Status status) {
  switch (status) {
    case NVAFX_STATUS_SUCCESS:
      return "NVAFX_STATUS_SUCCESS";
    case NVAFX_STATUS_FAILED:
      return "NVAFX_STATUS_FAILED";
    case NVAFX_STATUS_INVALID_HANDLE:
      return "NVAFX_STATUS_INVALID_HANDLE";
    case NVAFX_STATUS_INVALID_PARAM:
      return "NVAFX_STATUS_INVALID_PARAM";
    case NVAFX_STATUS_IMMUTABLE_PARAM:
      return "NVAFX_STATUS_IMMUTABLE_PARAM";
    case NVAFX_STATUS_INSUFFICIENT_DATA:
      return "NVAFX_STATUS_INSUFFICIENT_DATA";
    case NVAFX_STATUS_EFFECT_NOT_AVAILABLE:
      return "NVAFX_STATUS_EFFECT_NOT_AVAILABLE";
    case NVAFX_STATUS_OUTPUT_BUFFER_TOO_SMALL:
      return "NVAFX_STATUS_OUTPUT_BUFFER_TOO_SMALL";
    case NVAFX_STATUS_MODEL_LOAD_FAILED:
      return "NVAFX_STATUS_MODEL_LOAD_FAILED";
    case NVAFX_STATUS_MODEL_NOT_LOADED:
      return "NVAFX_STATUS_MODEL_NOT_LOADED";
    case NVAFX_STATUS_INCOMPATIBLE_MODEL:
      return "NVAFX_STATUS_INCOMPATIBLE_MODEL";
    case NVAFX_STATUS_GPU_UNSUPPORTED:
      return "NVAFX_STATUS_GPU_UNSUPPORTED";
    case NVAFX_STATUS_NO_SUPPORTED_GPU_FOUND:
      return "NVAFX_STATUS_NO_SUPPORTED_GPU_FOUND";
    case NVAFX_STATUS_WRONG_GPU:
      return "NVAFX_STATUS_WRONG_GPU";
    case NVAFX_STATUS_CUDA_ERROR:
      return "NVAFX_STATUS_CUDA_ERROR";
    case NVAFX_STATUS_INVALID_OPERATION:
      return "NVAFX_STATUS_INVALID_OPERATION";
    case NVAFX_UNSUPPORTED_RUNTIME:
      return "NVAFX_UNSUPPORTED_RUNTIME";
    case NVAFX_STATUS_32_SERVER_NOT_REGISTERED:
      return "NVAFX_STATUS_32_SERVER_NOT_REGISTERED";
    case NVAFX_STATUS_32_COM_ERROR:
      return "NVAFX_STATUS_32_COM_ERROR";
    case NVAFX_STATUS_CUDA_CONTEXT_CREATION_FAILED:
      return "NVAFX_STATUS_CUDA_CONTEXT_CREATION_FAILED";
    case NVAFX_STATUS_LIBRARY_ERROR:
      return "NVAFX_STATUS_LIBRARY_ERROR";
    case NVAFX_STATUS_OUT_OF_MEMORY:
      return "NVAFX_STATUS_OUT_OF_MEMORY";
#if EFFECT_NVAFXVOICEFONTHIGHQUALITY || EFFECT_NVAFXVOICEFONTLOWLATENCY
    case NVAFX_STATUS_REFERENCE_AUDIO_NOT_SET:
      return "NVAFX_STATUS_REFERENCE_AUDIO_NOT_SET";
#endif
    default:
      return "NVAFX_STATUS_SUCCESS";
  }
}

inline void LogError(const std::string& msg, NvAFX_Status status = NVAFX_STATUS_SUCCESS) {
  std::cerr << "[ERROR] " << msg;
  if (status != NVAFX_STATUS_SUCCESS) {
    std::cerr << " (" << status << ": " << GetErrorCodeString(status) << ")";
  }
  std::cerr << std::endl;
}

void LogInfo(const std::string& msg, bool newline = true) {
  if (newline)
    std::cout << "[INFO] " << msg << std::endl;
  else
    std::cout << "[INFO] " << msg << std::flush;
}

// Macro for concise status checking
#define CHECK_STATUS_AND_RETURN(call)                                             \
  do {                                                                            \
    NvAFX_Status s = (call);                                                      \
    if (s != NVAFX_STATUS_SUCCESS) {                                              \
      LogError(std::string(#call " failed with error ") + GetErrorCodeString(s)); \
      return false;                                                               \
    }                                                                             \
  } while (0)

#define CHECK_STATUS(call)                                              \
  do {                                                                  \
    NvAFX_Status s = (call);                                            \
    if (s != NVAFX_STATUS_SUCCESS) {                                    \
      LogInfo(std::string(#call " returned ") + GetErrorCodeString(s)); \
    }                                                                   \
  } while (0)

bool SplitPath(const std::string path, std::string& dirname, std::string& basename) {
#ifdef _WIN32
  char drive_c[MAX_PATH];
  char dirname_c[MAX_PATH];
  char filename_c[MAX_PATH];
  char ext_c[MAX_PATH];
  errno_t result = _splitpath_s(path.c_str(), drive_c, sizeof(drive_c), dirname_c, sizeof(dirname_c), filename_c,
                                sizeof(filename_c), ext_c, sizeof(ext_c));
  if (result != 0) {
    LogError("SplitPath failed with error " + std::to_string(result));
    return false;
  }
  if (strcat_s(drive_c, sizeof(drive_c), dirname_c) != 0) {
    LogError("SplitPath failed with error " + std::to_string(result));
    return false;
  }
  dirname.assign(drive_c);
  if (strcat_s(filename_c, sizeof(filename_c), ext_c) != 0) {
    LogError("SplitPath failed with error " + std::to_string(result));
    return false;
  }
  basename.assign(filename_c);
  return true;
#else
  LogError("SplitPath failed with error " + std::to_string(result));
  return false;
#endif
}

bool SplitFileName(const std::string fileName, std::string& nameWithoutExtension, std::string& extension) {
#ifdef _WIN32
  char filename_c[MAX_PATH];
  char ext_c[MAX_PATH];
  errno_t result =
      _splitpath_s(fileName.c_str(), nullptr, 0, nullptr, 0, filename_c, sizeof(filename_c), ext_c, sizeof(ext_c));
  if (result != 0) {
    LogError("SplitFileName failed with error " + std::to_string(result));
    return false;
  }

  nameWithoutExtension.assign(filename_c);
  extension.assign(ext_c);
  return true;
#else
  LogError("SplitFileName failed with error " + std::to_string(result));
  return false;
#endif
}

std::vector<std::string> GetList(const std::string& effect, const char delimiter = ',') {
  std::vector<std::string> List;
  std::stringstream ss(effect);
  std::string token;

  // Use getline with the specified delimiter to split the string
  while (std::getline(ss, token, delimiter)) {
    List.push_back(token);
  }

  return List;
}

class EffectsDemoApp {
 public:
  bool run(const ConfigReader& config_reader, std::unordered_map<std::string, std::vector<std::string>>& map);

 private:
  // Validate configuration data.
  bool validate_config(const ConfigReader& config_reader,
                       std::unordered_map<std::string, std::vector<std::string>>& map);
  bool chaining_run(const ConfigReader& config_reader, std::unordered_map<std::string, std::vector<std::string>>& map);
  bool generate_output(const ConfigReader& config_reader, NvAFX_Handle& handle_);
  // EffectsDemoApp intensity_ratio config
  float intensity_ratio_ = 1.0f;
  // inited from configuration
  bool real_time_ = false;

#if EFFECT_NVAFXAEC
  // for aec effect only
  bool is_aec_ = false;
#endif

#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER
  // Inited from configuration
  bool vad_supported_ = false;
#endif

#if EFFECT_NVAFXDENOISER
  // Effect Version support (denoiser only)
  bool effect_version_supported_ = false;
  // Effect Version
  unsigned int effect_version_ = 1;
#endif
#if EFFECT_NVAFXVOICEFONTHIGHQUALITY || EFFECT_NVAFXVOICEFONTLOWLATENCY
  // for voice font effect only
  bool is_voice_font_ = false;
#endif

  // Model Params
  uint32_t input_sample_rate_ = 0;
  uint32_t output_sample_rate_ = 0;
  unsigned num_input_channels_ = 0;
  unsigned num_output_channels_ = 0;
  unsigned num_samples_per_input_frame_ = 0;
  unsigned num_samples_per_output_frame_ = 0;
};

bool ReadWavFile(const std::string& filename, uint32_t expected_sample_rate, std::vector<float>* data,
                 int align_samples, int* actual_samples) {
  CWaveFileRead wave_file(filename);
  if (wave_file.isValid() == false) {
    LogError("Unable to read wav file: " + filename);
    return false;
  }
  LogInfo("Total number of samples: " + std::to_string(wave_file.GetNumSamples()));
  LogInfo("Size in bytes: " + std::to_string(wave_file.GetRawPCMDataSizeInBytes()));
  LogInfo("Sample rate: " + std::to_string(wave_file.GetSampleRate()));

  auto bits_per_sample = wave_file.GetBitsPerSample();
  LogInfo("Bits/sample: " + std::to_string(bits_per_sample));

  if (wave_file.GetSampleRate() != expected_sample_rate) {
    LogError("Sample rate mismatch");
    return false;
  }
  if (wave_file.GetWaveFormat().nChannels != 1) {
    LogError("Channel count needs to be 1");
    return false;
  }

  if (align_samples != -1) {
    int num_frames = wave_file.GetNumSamples() / align_samples;
    if (wave_file.GetNumSamples() % align_samples) {
      num_frames++;
    }

    // allocate potentially a bigger sized buffer to align it to requested
    data->resize(num_frames * align_samples);
  } else {
    data->resize(wave_file.GetNumSamples(), 0.f);
  }

  const float* raw_data_array = wave_file.GetFloatPCMData();
  std::copy(raw_data_array, raw_data_array + wave_file.GetNumSamples(), data->data());
  *actual_samples = wave_file.GetNumSamples();
  return true;
}

bool EffectsDemoApp::generate_output(const ConfigReader& config_reader, NvAFX_Handle& handle_) {
  std::string input_wav = config_reader.GetConfigValue(kConfigFileInputVariable);

  std::vector<float> audio_data;
  int audio_samples = 0;
  if (!ReadWavFile(input_wav, input_sample_rate_, &audio_data, num_samples_per_input_frame_, &audio_samples)) {
    LogError("Unable to read wav file: " + input_wav);
    return false;
  }
  LogInfo("Input wav file: " + input_wav + " Total " + std::to_string(audio_data.size()) + " samples read");

#if EFFECT_NVAFXAEC
  std::vector<float> farend_audio_data;
  int farend_audio_samples = 0;
  if (is_aec_) {
    std::string input_farend_wav = config_reader.GetConfigValue(kConfigFileInputFarEndVariable);
    if (!ReadWavFile(input_farend_wav, input_sample_rate_, &farend_audio_data, num_samples_per_input_frame_,
                     &farend_audio_samples)) {
      LogError("Unable to read wav file: " + input_farend_wav);
      return false;
    }
    LogInfo("Input wav file: " + input_farend_wav + " Total " + std::to_string(farend_audio_data.size()) +
            " samples read");
  }
#endif

  std::string output_wav = config_reader.GetConfigValue(kConfigFileOutputVariable);

  CWaveFileWrite wav_write(output_wav, output_sample_rate_, num_output_channels_, 32, true);

  std::string output_wav_base_path, output_wav_name_with_extension, output_wav_name_without_extension, extension;
  SplitPath(output_wav, output_wav_base_path, output_wav_name_with_extension);
  SplitFileName(std::move(output_wav_name_with_extension), output_wav_name_without_extension, extension);
  if (output_wav_base_path.size() == 0) {
    output_wav_base_path.assign(".");
  }

  float frame_in_secs = static_cast<float>(num_samples_per_input_frame_) / static_cast<float>(input_sample_rate_);
  float total_run_time = 0.f;
  float total_audio_duration = 0.f;
  float checkpoint = 0.1f;
  float expected_audio_duration = static_cast<float>(audio_data.size()) / static_cast<float>(input_sample_rate_);
  auto frame = std::make_unique<float[]>(num_samples_per_output_frame_);

  std::string progress_bar = "[          ] ";
  LogInfo("Processed: " + progress_bar + "0%\r", false);
  std::cout.flush();

  size_t final_audio_size = audio_data.size();
  size_t final_audio_samples = audio_samples;
  // Taking the min size of farend and nearend if their sizes mismatch

#if EFFECT_NVAFXAEC
  if (is_aec_) {
    if (audio_data.size() != farend_audio_data.size()) {
      final_audio_size = std::min(audio_data.size(), farend_audio_data.size());
      final_audio_samples = std::min(audio_samples, farend_audio_samples);
    }
  }
#endif

  std::ofstream vad_result_dump_file;
#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER
  if (vad_supported_) {
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);

    std::ostringstream vadOutputFileNameStream;
    vadOutputFileNameStream << output_wav_base_path.c_str() << std::put_time(localTime, "%Y%m%d_%H%M%S")
                            << "_Vad_Results_" << output_wav_name_without_extension.c_str() << ".txt";
    std::string filename = vadOutputFileNameStream.str();
    vad_result_dump_file.open(filename, 'w');
    if (!vad_result_dump_file.is_open()) {
      LogError("Failed to open file for dumping vad result values!");
    }
  }
#endif

  // wav data is already padded to align to num_samples_per_frame by ReadWavFile()
  for (size_t offset = 0; offset < final_audio_size; offset += num_samples_per_input_frame_) {
    auto start_tick = std::chrono::high_resolution_clock::now();
#if EFFECT_NVAFXAEC
    if (is_aec_) {
      const float* input[2];
      float* output[1];
      input[0] = &audio_data.data()[offset];
      input[1] = &farend_audio_data.data()[offset];
      output[0] = frame.get();
      CHECK_STATUS_AND_RETURN(NvAFX_Run(handle_, input, output, num_samples_per_input_frame_, num_input_channels_));
    } else
#endif
    {
      const float* input[1];
      float* output[1];
      input[0] = &audio_data.data()[offset];
      output[0] = frame.get();
      CHECK_STATUS_AND_RETURN(NvAFX_Run(handle_, input, output, num_samples_per_input_frame_, num_input_channels_));
    }

#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER
    if (vad_supported_) {
      NvAFX_Bool vad_result;
      uint32_t vad_results_size = 1;
      CHECK_STATUS(NvAFX_GetBoolList(handle_, NVAFX_PARAM_VAD_RESULT, &vad_result, &vad_results_size));
      if (vad_result_dump_file.is_open()) vad_result_dump_file << static_cast<int>(vad_result) << " ";
    }
#endif

    auto run_end_tick = std::chrono::high_resolution_clock::now();
    total_run_time += (std::chrono::duration<float>(run_end_tick - start_tick)).count();
    total_audio_duration += frame_in_secs;

    if ((total_audio_duration / expected_audio_duration) >= checkpoint) {
      progress_bar[(int)(checkpoint * 10.0f)] = '=';
      std::ostringstream oss;
      oss << "Processed: " << progress_bar << std::fixed << std::setprecision(1) << checkpoint * 100.f << "%"
          << (checkpoint >= 1 ? "\n" : "\r");

      LogInfo(oss.str(), false);
      std::cout.flush();
      checkpoint += 0.1f;
    }

    if ((offset + num_samples_per_input_frame_) > final_audio_samples)
      wav_write.writeChunk(frame.get(), (uint32_t)(final_audio_samples - offset) * sizeof(float));
    else
      wav_write.writeChunk(frame.get(), num_samples_per_output_frame_ * sizeof(float));

    if (real_time_) {
      auto end_tick = std::chrono::high_resolution_clock::now();
      std::chrono::duration<float> elapsed = end_tick - start_tick;
      float sleep_time_secs = frame_in_secs - elapsed.count();
      std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(sleep_time_secs * 1000)));
    }
  }

  std::ostringstream oss;
  oss << "Processing time " << total_run_time << " secs for " << total_audio_duration << " secs audio file (";

  if (total_audio_duration != 0.0)
    oss << (total_run_time / total_audio_duration) << " secs processing time per sec of audio)";
  else
    oss << "N/A secs processing time per sec of audio)";

  LogInfo(oss.str());

  if (real_time_) {
    LogInfo(
        "Note: App ran in real time mode i.e. simulated the input data rate of a mic .Processing time could be less "
        "then actual run time");
  }

#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER
  if (vad_supported_) {
    if (vad_result_dump_file.is_open()) vad_result_dump_file.close();
  }
#endif

  wav_write.commitFile();

  LogInfo("Output wav file written. " + output_wav + " Total " + std::to_string(final_audio_samples) +
          " samples written");

  CHECK_STATUS_AND_RETURN(NvAFX_Reset(handle_));

  CHECK_STATUS_AND_RETURN(NvAFX_DestroyEffect(handle_));

  CHECK_STATUS(NvAFX_UninitializeLogger());

  return true;
}

bool EffectsDemoApp::validate_config(const ConfigReader& config_reader,
                                     std::unordered_map<std::string, std::vector<std::string>>& map) {
  if (config_reader.IsConfigValueAvailable(kConfigEffectVariable) == false) {
    LogError(std::string("No ") + kConfigEffectVariable + " variable found");
    return false;
  }
  std::string effect = config_reader.GetConfigValue(kConfigEffectVariable);

#if EFFECT_NVAFXAEC
  if (effect == "aec") is_aec_ = true;
#endif

#if EFFECT_NVAFXVOICEFONTHIGHQUALITY || EFFECT_NVAFXVOICEFONTLOWLATENCY
  if (effect == "voice_font_high_quality" || effect == "voice_font_low_latency") is_voice_font_ = true;
#endif

  std::vector<std::string> effects = GetList(std::move(effect));
  map[kConfigEffectVariable] = std::move(effects);

  if (config_reader.IsConfigValueAvailable(kConfigFileModelVariable) == false) {
    LogError(std::string("No ") + kConfigFileModelVariable + " variable found");
    return false;
  }
  std::string model = config_reader.GetConfigValue(kConfigFileModelVariable);
  map[kConfigFileModelVariable] = GetList(std::move(model));

  if (config_reader.IsConfigValueAvailable(kConfigFileInputSampleRateVariable)) {
    std::string input_sample_rate = config_reader.GetConfigValue(kConfigFileInputSampleRateVariable);
    LogInfo(kConfigFileInputSampleRateVariable + std::string(std::string(" : ")) + input_sample_rate.c_str() +
            " set by user");
    map[kConfigFileInputSampleRateVariable] = GetList(std::move(input_sample_rate));
  }

  if (config_reader.IsConfigValueAvailable(kConfigFileOutputSampleRateVariable)) {
    std::string output_sample_rate = config_reader.GetConfigValue(kConfigFileOutputSampleRateVariable);
    LogInfo(kConfigFileOutputSampleRateVariable + std::string(" : ") + output_sample_rate.c_str() + " set by user");
    map[kConfigFileOutputSampleRateVariable] = GetList(std::move(output_sample_rate));
  }

#if EFFECT_NVAFXVOICEFONTHIGHQUALITY || EFFECT_NVAFXVOICEFONTLOWLATENCY

  if (is_voice_font_) {
    if (config_reader.IsConfigValueAvailable(kConfigFileReferenceModelVariable) == false) {
      LogError(std::string("No ") + kConfigFileReferenceModelVariable + " variable found");
      return false;
    }
    std::string reference_model = config_reader.GetConfigValue(kConfigFileReferenceModelVariable);
    map[kConfigFileReferenceModelVariable] = GetList(std::move(reference_model));
  }
#endif

  // Common params
  if (config_reader.IsConfigValueAvailable(kConfigFileInputVariable) == false) {
    LogError(std::string("No ") + kConfigFileInputVariable + " variable found");
    return false;
  }
  std::string input = config_reader.GetConfigValue(kConfigFileInputVariable);
  map[kConfigFileInputVariable] = GetList(std::move(input));

  if (config_reader.IsConfigValueAvailable(kConfigFileOutputVariable) == false) {
    LogError(std::string("No ") + kConfigFileOutputVariable + " variable found");
    return false;
  }
  std::string output = config_reader.GetConfigValue(kConfigFileOutputVariable);
  map[kConfigFileOutputVariable] = GetList(std::move(output));

#if EFFECT_NVAFXAEC
  if (is_aec_) {
    if (config_reader.IsConfigValueAvailable(kConfigFileInputFarEndVariable) == false) {
      LogError(std::string("No ") + kConfigFileInputFarEndVariable + " variable found");
      return false;
    }
    std::string input_farend = config_reader.GetConfigValue(kConfigFileInputFarEndVariable);
    map[kConfigFileInputFarEndVariable] = GetList(std::move(input_farend));
  }
#endif

#if EFFECT_NVAFXVOICEFONTHIGHQUALITY || EFFECT_NVAFXVOICEFONTLOWLATENCY
  if (is_voice_font_) {
    if (config_reader.IsConfigValueAvailable(kConfigFileReferenceVariable) == false) {
      LogError(std::string("No ") + kConfigFileReferenceVariable + " variable found");
      return false;
    }
    std::string reference = config_reader.GetConfigValue(kConfigFileReferenceVariable);
    map[kConfigFileReferenceVariable] = GetList(std::move(reference));
  }
#endif

  std::string real_time;
  if (config_reader.GetConfigValue(kConfigFileRTVariable, &real_time) == false) {
    LogError(std::string("No ") + kConfigFileRTVariable + " variable found");
    return false;
  }
  map[kConfigFileRTVariable] = GetList(real_time);
  std::string temp = "1";
  if (map[kConfigFileRTVariable][0] == temp) {
    real_time_ = true;
  }

#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER
  // VAD is not supported for chaining.
  if (map[kConfigFileModelVariable].size() == 1) {
    const std::set<std::string> kVadSupportedEffects = {"denoiser", "dereverb_denoiser"};
    // VAD Checking
    if (kVadSupportedEffects.find(map[kConfigEffectVariable][0]) != kVadSupportedEffects.end()) {
      std::string vad_supported;
      if (config_reader.GetConfigValue(kConfigVadEnable, &vad_supported) == false) {
        LogError(std::string("No ") + kConfigVadEnable + " variable found");
        return false;
      }
      map[kConfigVadEnable] = GetList(vad_supported);
      vad_supported_ = std::strtof(map[kConfigVadEnable][0].c_str(), nullptr);
    }
  }
#endif

#if EFFECT_NVAFXDENOISER
  if (config_reader.IsConfigValueAvailable(kConfigEffectVersion)) {
    std::string effect_version = config_reader.GetConfigValue(kConfigEffectVersion);
    LogInfo(kConfigEffectVersion + std::string(" : ") + effect_version.c_str() + " set by user");
    map[kConfigEffectVersion] = GetList(std::move(effect_version));
  }
#endif

  std::string intensity_ratio;
  if (config_reader.GetConfigValue(kConfigIntensityRatioVariable, &intensity_ratio) == false) {
    LogError(std::string("No ") + kConfigIntensityRatioVariable + " variable found");
    return false;
  }
  map[kConfigIntensityRatioVariable] = GetList(intensity_ratio);

  // Intensity Ratio Checking
  for (int i = 0; i < map[kConfigFileModelVariable].size(); i++) {
    float intensity_ratio_local = std::strtof(map[kConfigIntensityRatioVariable][i].c_str(), nullptr);
    intensity_ratio_ = intensity_ratio_local;
    if (intensity_ratio_local < 0.0f || intensity_ratio_local > 1.0f) {
      LogError(kConfigIntensityRatioVariable + std::string(" not supported"));
      return false;
    }
  }
  return true;
}

bool EffectsDemoApp::chaining_run(const ConfigReader& config_reader,
                                  std::unordered_map<std::string, std::vector<std::string>>& map) {
  NvAFX_Handle chained_handle = nullptr;
  const std::string& effect = map[kConfigEffectVariable][0];

  // Optimized chained effect configuration structure
  struct ChainedEffectConfig {
    NvAFX_EffectSelector selector;  // 4 bytes (enum)
    const char* info_message;       // 8 bytes (pointer)
    bool disable_cuda_graphs;       // 1 byte (bool at end for packing)

    // Constructor for cleaner initialization
    constexpr ChainedEffectConfig(NvAFX_EffectSelector sel, bool disable_cuda = false,
                                  const char* msg = nullptr) noexcept
        : selector(sel), info_message(msg), disable_cuda_graphs(disable_cuda) {}
  };

  // Static chained effect mapping table - initialized once for better performance
  static const std::unordered_map<std::string, ChainedEffectConfig> chained_effect_map = {
#if EFFECT_NVAFXDENOISER && EFFECT_NVAFXSUPERRES
      {"denoiser16k_superres16kto48k", ChainedEffectConfig(NVAFX_CHAINED_EFFECT_DENOISER_16k_SUPERRES_16k_TO_48k)},
      {"superres8kto16k_denoiser16k",
       ChainedEffectConfig(
           NVAFX_CHAINED_EFFECT_SUPERRES_8k_TO_16k_DENOISER_16k, false,
           "Capabilities of Denoiser Version 1 Effect will be applied along with Superres Effect in Chain"
           )},
#endif
#if EFFECT_NVAFXDEREVERB && EFFECT_NVAFXSUPERRES
      {"dereverb16k_superres16kto48k", ChainedEffectConfig(NVAFX_CHAINED_EFFECT_DEREVERB_16k_SUPERRES_16k_TO_48k)},
      {"superres8kto16k_dereverb16k", ChainedEffectConfig(NVAFX_CHAINED_EFFECT_SUPERRES_8k_TO_16k_DEREVERB_16k)},
#endif
#if EFFECT_NVAFXDEREVERBDENOISER && EFFECT_NVAFXSUPERRES
      {"dereverb_denoiser16k_superres16kto48k",
       ChainedEffectConfig(NVAFX_CHAINED_EFFECT_DEREVERB_DENOISER_16k_SUPERRES_16k_TO_48k)},
      {"superres8kto16k_dereverb_denoiser16k",
       ChainedEffectConfig(NVAFX_CHAINED_EFFECT_SUPERRES_8k_TO_16k_DEREVERB_DENOISER_16k, false,
                           "Capabilities of Room Echo Cancellation combined with Denoiser Version 1 Effect will be "
                           "applied along with Superres Effect in Chain"
                           )},
#endif
#if EFFECT_NVAFXDENOISER && EFFECT_NVAFXSPEAKERFOCUS
      {"speaker_focus16k_denoiser16k",
       ChainedEffectConfig(
           NVAFX_CHAINED_EFFECT_SPEAKER_FOCUS_16k_DENOISER_16k, true,
           "Capabilities of Denoiser Version 1 Effect will be applied along with Speaker Focus Effect in Chain")},
      {"speaker_focus48k_denoiser48k",
       ChainedEffectConfig(
           NVAFX_CHAINED_EFFECT_SPEAKER_FOCUS_48k_DENOISER_48k, true,
           "Capabilities of Denoiser Version 1 Effect will be applied along with Speaker Focus Effect in Chain")},
#endif
  };

  // Optimized lookup using find() with immediate dereference
  const auto it = chained_effect_map.find(effect);
  if ((it == chained_effect_map.end())) {
    LogError("NvAFX_CreateChainedEffect() failed. Invalid Effect Value : " + effect);
    return false;
  }

  const ChainedEffectConfig& config = it->second;

  // Create the chained effect
  CHECK_STATUS_AND_RETURN(NvAFX_CreateChainedEffect(config.selector, &chained_handle));

  // Apply special configurations using likely/unlikely hints for better branch prediction
  if ((config.disable_cuda_graphs)) {
    // Speaker Focus models don't work with Cuda Graphs. Hence disabling them.
    unsigned int disable_cuda_graphs[2] = {1, 1};
    CHECK_STATUS_AND_RETURN(NvAFX_SetU32List(chained_handle, NVAFX_PARAM_DISABLE_CUDA_GRAPH, disable_cuda_graphs, 2));
  }

  // Log info message if available (most chained effects don't have messages)
  if ((config.info_message != nullptr)) {
    LogInfo(config.info_message);
  }

  const char* model[] = {map[kConfigFileModelVariable][0].c_str(), map[kConfigFileModelVariable][1].c_str()};
  CHECK_STATUS_AND_RETURN(NvAFX_SetStringList(chained_handle, NVAFX_PARAM_MODEL_PATH, model,
                                              (unsigned int)map[kConfigFileModelVariable].size()));

  uint32_t input_sample_rate[2] = {(uint32_t)std::strtof(map[kConfigFileInputSampleRateVariable][0].c_str(), nullptr),
                                   (uint32_t)std::strtof(map[kConfigFileInputSampleRateVariable][1].c_str(), nullptr)};
  CHECK_STATUS_AND_RETURN(NvAFX_SetU32List(chained_handle, NVAFX_PARAM_INPUT_SAMPLE_RATE, input_sample_rate,
                                           (unsigned int)map[kConfigFileInputSampleRateVariable].size()));

  uint32_t output_sample_rate[2] = {
      (uint32_t)std::strtof(map[kConfigFileOutputSampleRateVariable][0].c_str(), nullptr),
      (uint32_t)std::strtof(map[kConfigFileOutputSampleRateVariable][1].c_str(), nullptr)};
  CHECK_STATUS_AND_RETURN(NvAFX_SetU32List(chained_handle, NVAFX_PARAM_OUTPUT_SAMPLE_RATE, output_sample_rate,
                                           (unsigned int)map[kConfigFileOutputSampleRateVariable].size()));

  float intensity_ratio[2] = {std::strtof(map[kConfigIntensityRatioVariable][0].c_str(), nullptr),
                              std::strtof(map[kConfigIntensityRatioVariable][1].c_str(), nullptr)};
  CHECK_STATUS_AND_RETURN(NvAFX_SetFloatList(chained_handle, NVAFX_PARAM_INTENSITY_RATIO, intensity_ratio,
                                             (unsigned int)map[kConfigIntensityRatioVariable].size()));

  LogInfo("Loading effect : " + effect + " ... ");

  CHECK_STATUS_AND_RETURN(NvAFX_Load(chained_handle));

  LogInfo("Done");

  unsigned int size = 2;

  float intensity_ratio_local[2];
  CHECK_STATUS_AND_RETURN(
      NvAFX_GetFloatList(chained_handle, NVAFX_PARAM_INTENSITY_RATIO, intensity_ratio_local, &size));

  unsigned int input_sample_rate_local[2];
  CHECK_STATUS_AND_RETURN(
      NvAFX_GetU32List(chained_handle, NVAFX_PARAM_INPUT_SAMPLE_RATE, input_sample_rate_local, &size));

  unsigned int output_sample_rate_local[2];
  CHECK_STATUS_AND_RETURN(
      NvAFX_GetU32List(chained_handle, NVAFX_PARAM_OUTPUT_SAMPLE_RATE, output_sample_rate_local, &size));

  unsigned int input_num_channels_local[2];
  CHECK_STATUS_AND_RETURN(
      NvAFX_GetU32List(chained_handle, NVAFX_PARAM_NUM_INPUT_CHANNELS, input_num_channels_local, &size));

  unsigned int output_num_channels_local[2];
  CHECK_STATUS_AND_RETURN(
      NvAFX_GetU32List(chained_handle, NVAFX_PARAM_NUM_OUTPUT_CHANNELS, output_num_channels_local, &size));

  unsigned int num_samples_per_input_frame_local[2];
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32List(chained_handle, NVAFX_PARAM_NUM_SAMPLES_PER_INPUT_FRAME,
                                           num_samples_per_input_frame_local, &size));

  unsigned int num_samples_per_output_frame_local[2];
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32List(chained_handle, NVAFX_PARAM_NUM_SAMPLES_PER_OUTPUT_FRAME,
                                           num_samples_per_output_frame_local, &size));

  input_sample_rate_ = input_sample_rate_local[0];
  output_sample_rate_ = output_sample_rate_local[1];
  num_input_channels_ = input_num_channels_local[0];
  num_output_channels_ = output_num_channels_local[1];
  num_samples_per_input_frame_ = num_samples_per_input_frame_local[0];
  num_samples_per_output_frame_ = num_samples_per_output_frame_local[1];

  LogInfo("Overall chained effect input and output properties are as follows:  ");

  LogInfo("  Effect properties             : ");
  LogInfo("  - Input Sample rate             : " + std::to_string(input_sample_rate_));
  LogInfo("  - Output Sample rate            : " + std::to_string(output_sample_rate_));
  LogInfo("  - Input Channels                : " + std::to_string(num_input_channels_));
  LogInfo("  - Output Channels               : " + std::to_string(num_output_channels_));
  LogInfo("  - Input Samples per frame       : " + std::to_string(num_samples_per_input_frame_));
  LogInfo("  - Output Samples per frame      : " + std::to_string(num_samples_per_output_frame_));
  LogInfo("  - Intensity Ratio for Effect 1  : " + std::to_string(intensity_ratio_local[0]));
  LogInfo("  - Intensity Ratio for Effect 2  : " + std::to_string(intensity_ratio_local[1]));

  return (generate_output(config_reader, chained_handle));
}

bool EffectsDemoApp::run(const ConfigReader& config_reader,
                         std::unordered_map<std::string, std::vector<std::string>>& map) {
  if (validate_config(config_reader, map) == false) return false;

  if (real_time_ == true) {
    LogInfo("App will run in real time mode ...");
  }

  CHECK_STATUS(NvAFX_InitializeLogger(LOG_LEVEL_ERROR, LOG_TARGET_STDERR, "", nullptr, nullptr));
  // Checking for Chaining
  if (map[kConfigFileModelVariable].size() == 2) {
    return chaining_run(config_reader, map);
  }

  NvAFX_Handle handle = nullptr;
  const std::string& effect = config_reader.GetConfigValue(kConfigEffectVariable);

  // Optimized effect configuration structure (memory layout optimized)
  struct EffectConfig {
    NvAFX_EffectSelector selector;  // 4 bytes (enum)
    const char* info_message;       // 8 bytes (pointer)
    bool disable_cuda_graph;        // 1 byte (bool at end for better packing)

    // Constructor for cleaner initialization
    constexpr EffectConfig(NvAFX_EffectSelector sel, bool disable_cuda = false, const char* msg = nullptr) noexcept
        : selector(sel), info_message(msg), disable_cuda_graph(disable_cuda) {}
  };

  // Static effect mapping table - initialized once for better performance
  static const std::unordered_map<std::string, EffectConfig> effect_map = {
#if EFFECT_NVAFXDENOISER
      {"denoiser", EffectConfig(NVAFX_EFFECT_DENOISER)},
#endif
#if EFFECT_NVAFXDEREVERB
      {"dereverb", EffectConfig(NVAFX_EFFECT_DEREVERB)},
#endif
#if EFFECT_NVAFXDEREVERBDENOISER
      {"dereverb_denoiser", EffectConfig(NVAFX_EFFECT_DEREVERB_DENOISER, false,
                                         "Capabilities of Denoiser Version 1 are combined in this model along with "
                                         "capabilities of Room Echo Cancellation Effect"
                                         )},
#endif
#if EFFECT_NVAFXAEC
      {"aec", EffectConfig(NVAFX_EFFECT_AEC)},
#endif
#if EFFECT_NVAFXSUPERRES
      {"superres", EffectConfig(NVAFX_EFFECT_SUPERRES)},
#endif
#if EFFECT_NVAFXSTUDIOVOICEHIGHQUALITY
      {"studio_voice_high_quality", EffectConfig(NVAFX_EFFECT_STUDIO_VOICE_HIGH_QUALITY)},
#endif
#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
      {"studio_voice_low_latency", EffectConfig(NVAFX_EFFECT_STUDIO_VOICE_LOW_LATENCY)},
#endif
#if EFFECT_NVAFXSPEAKERFOCUS
      {"speaker_focus", EffectConfig(NVAFX_EFFECT_SPEAKER_FOCUS, true)},
#endif
#if EFFECT_NVAFXVOICEFONTHIGHQUALITY
      {"voice_font_high_quality", EffectConfig(NVAFX_EFFECT_VOICE_FONT_HIGH_QUALITY, true)},
#endif
#if EFFECT_NVAFXVOICEFONTLOWLATENCY
      {"voice_font_low_latency", EffectConfig(NVAFX_EFFECT_VOICE_FONT_LOW_LATENCY, true)},
#endif
  };

  // Optimized lookup using find() with immediate dereference
  const auto it = effect_map.find(effect);
  if ((it == effect_map.end())) {
    LogError("NvAFX_CreateEffect() failed. Invalid Effect Value : " + effect);
    return false;
  }

  const EffectConfig& config = it->second;

  // Create the effect
  CHECK_STATUS_AND_RETURN(NvAFX_CreateEffect(config.selector, &handle));

  // Apply special configurations using likely/unlikely hints for better branch prediction
  if ((config.disable_cuda_graph)) {
    CHECK_STATUS(NvAFX_SetU32(handle, NVAFX_PARAM_DISABLE_CUDA_GRAPH, 1));
  }

  // Log info message if available (most effects don't have messages)
  if ((config.info_message != nullptr)) {
    LogInfo(config.info_message);
  }

  // If the system has multiple supported GPUs, then the application can either
  // use CUDA driver APIs or CUDA runtime APIs to enumerate the GPUs and select one based on the application's
  // requirements or offload the responsibility to SDK to select the GPU by setting NVAFX_PARAM_USE_DEFAULT_GPU as 1
  /* if (NvAFX_SetU32(handle, NVAFX_PARAM_USE_DEFAULT_GPU, 1) != NVAFX_STATUS_SUCCESS) {
    LogError("NvAFX_SetBool(NVAFX_PARAM_USE_DEFAULT_GPU " + ") failed");
    return false;
  }*/

  std::string model_file = config_reader.GetConfigValue(kConfigFileModelVariable);
  CHECK_STATUS_AND_RETURN(NvAFX_SetString(handle, NVAFX_PARAM_MODEL_PATH, model_file.c_str()));

#if EFFECT_NVAFXVOICEFONTHIGHQUALITY || EFFECT_NVAFXVOICEFONTLOWLATENCY
  if (is_voice_font_) {
    std::string reference_model_file = config_reader.GetConfigValue(kConfigFileReferenceModelVariable);
    CHECK_STATUS_AND_RETURN(NvAFX_SetString(handle, NVAFX_PARAM_REFERENCE_MODEL_PATH, reference_model_file.c_str()));
  }
#endif
  input_sample_rate_ =
      (uint32_t)std::strtof(config_reader.GetConfigValue(kConfigFileInputSampleRateVariable).c_str(), nullptr);
  if (input_sample_rate_) {
    CHECK_STATUS_AND_RETURN(NvAFX_SetU32(handle, NVAFX_PARAM_INPUT_SAMPLE_RATE, input_sample_rate_));
  }

  output_sample_rate_ =
      (uint32_t)std::strtof(config_reader.GetConfigValue(kConfigFileOutputSampleRateVariable).c_str(), nullptr);
  if (output_sample_rate_) {
    CHECK_STATUS_AND_RETURN(NvAFX_SetU32(handle, NVAFX_PARAM_OUTPUT_SAMPLE_RATE, output_sample_rate_));
  }
#if EFFECT_NVAFXDENOISER
  const std::set<std::string> kEffectVersionSupportedEffects = {"denoiser"};
  effect_version_supported_ = (kEffectVersionSupportedEffects.find(effect) != kEffectVersionSupportedEffects.end()) &&
                              config_reader.IsConfigValueAvailable(kConfigEffectVersion);
  if (effect_version_supported_) {
    effect_version_ = (unsigned int)std::strtof(config_reader.GetConfigValue(kConfigEffectVersion).c_str(), nullptr);
    if (effect_version_) {
      CHECK_STATUS_AND_RETURN(NvAFX_SetU32(handle, NVAFX_PARAM_EFFECT_VERSION, effect_version_));
    } else {
      LogError("NvAFX_SetU32(Effect Version: " + std::to_string(effect_version_) + ") failed");
      return false;
    }
  }
#endif

  CHECK_STATUS(NvAFX_SetFloat(handle, NVAFX_PARAM_INTENSITY_RATIO, intensity_ratio_));

#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER
  // VAD is supported only for denoiser and dereverb_denoiser effect
  if (effect == "denoiser" || effect == "dereverb_denoiser") {
    CHECK_STATUS(NvAFX_SetU32(handle, NVAFX_PARAM_ENABLE_VAD, vad_supported_));
    // Enabling VAD based on SDK user input!
#if EFFECT_NVAFXDENOISER
    if (effect_version_ == 2) {  // Recommended enabling VAD if effect version is 2.
      CHECK_STATUS_AND_RETURN(NvAFX_SetU32(handle, NVAFX_PARAM_ENABLE_VAD, 1));
    }
#endif
  }
#endif

  // Another option could be to use cudaGetDeviceCount for num
  int num_supported_devices = 0;
  NvAFX_Status status = NvAFX_GetSupportedDevices(handle, &num_supported_devices, nullptr);
  if (status != NVAFX_STATUS_OUTPUT_BUFFER_TOO_SMALL) {
    LogInfo("Could not get number of supported devices with error: " + GetErrorCodeString(status));
    return false;
  }

  LogInfo("Number of supported devices for this model: " + std::to_string(num_supported_devices));

  std::vector<int> ret(num_supported_devices);
  CHECK_STATUS_AND_RETURN(NvAFX_GetSupportedDevices(handle, &num_supported_devices, ret.data()));

  LogInfo("Devices supported (sorted by preference)");
  for (int device : ret) {
    LogInfo("- " + std::to_string(device));
  }

  unsigned int list_size = 0;
  std::vector<unsigned int> supported_list;
  status = NvAFX_GetU32List(handle, NVAFX_PARAM_SUPPORTED_NUM_SAMPLES_PER_FRAME, supported_list.data(), &list_size);
  if (status != NVAFX_STATUS_OUTPUT_BUFFER_TOO_SMALL) {
    LogInfo("NvAFX_GetU32List(NVAFX_PARAM_SUPPORTED_NUM_SAMPLES_PER_FRAME) failed.: " + GetErrorCodeString(status));
    return false;
  }

  supported_list.resize(list_size);
  CHECK_STATUS_AND_RETURN(
      NvAFX_GetU32List(handle, NVAFX_PARAM_SUPPORTED_NUM_SAMPLES_PER_FRAME, supported_list.data(), &list_size));

  for (size_t i = 0; i < supported_list.size(); ++i) {
    LogInfo("Supported frame rate for the model: " + std::to_string(supported_list[i]));
  }

  LogInfo("Loading effect : " + effect + " ... ");

  CHECK_STATUS_AND_RETURN(NvAFX_Load(handle));
  LogInfo("Done");

#if EFFECT_NVAFXVOICEFONTHIGHQUALITY || EFFECT_NVAFXVOICEFONTLOWLATENCY
  if (is_voice_font_) {
    unsigned int reference_num_samples_per_input_frame = 0;
    CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_REFERENCE_NUM_SAMPLES_PER_INPUT_FRAME,
                                         &reference_num_samples_per_input_frame));

    std::string reference_wav = config_reader.GetConfigValue(kConfigFileReferenceVariable);
    std::vector<float> reference_audio_data;
    int reference_audio_samples = 0;
    if (!ReadWavFile(reference_wav, input_sample_rate_, &reference_audio_data, reference_num_samples_per_input_frame,
                     &reference_audio_samples)) {
      LogError("Unable to read wav file: " + reference_wav);
      return false;
    }
    LogInfo("Reference wav file: " + reference_wav);
    LogInfo("Total " + std::to_string(reference_audio_data.size()) + " samples read");

    CHECK_STATUS(NvAFX_SetFloatList(handle, NVAFX_PARAM_REFERENCE_AUDIO, reference_audio_data.data(),
                                    (unsigned int)reference_audio_data.size()));
  }
#endif

  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_INPUT_SAMPLE_RATE, &input_sample_rate_));
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_OUTPUT_SAMPLE_RATE, &output_sample_rate_));
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_NUM_INPUT_CHANNELS, &num_input_channels_));
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_NUM_OUTPUT_CHANNELS, &num_output_channels_));
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_NUM_SAMPLES_PER_INPUT_FRAME, &num_samples_per_input_frame_));
  CHECK_STATUS_AND_RETURN(
      NvAFX_GetU32(handle, NVAFX_PARAM_NUM_SAMPLES_PER_OUTPUT_FRAME, &num_samples_per_output_frame_));

  // VAD is supported only for denoiser and dereverb_denoiser eeffect
  unsigned vad_enabled_local = 0;
  if (effect == "denoiser" || effect == "dereverb_denoiser") {
    CHECK_STATUS(NvAFX_GetU32(handle, NVAFX_PARAM_ENABLE_VAD, &vad_enabled_local));
  }
  float intensity_ratio_local;
  CHECK_STATUS(NvAFX_GetFloat(handle, NVAFX_PARAM_INTENSITY_RATIO, &intensity_ratio_local));

  LogInfo("  Effect properties          : ");
  LogInfo("  - Input Sample rate          : " + std::to_string(input_sample_rate_));
  LogInfo("  - Output Sample rate         : " + std::to_string(output_sample_rate_));
  LogInfo("  - Input Channels             : " + std::to_string(num_input_channels_));
  LogInfo("  - Output Channels            : " + std::to_string(num_output_channels_));
  LogInfo("  - Input Samples per frame    : " + std::to_string(num_samples_per_input_frame_));
  LogInfo("  - Output Samples per frame   : " + std::to_string(num_samples_per_output_frame_));
  LogInfo("  - Intensity Ratio            : " + std::to_string(intensity_ratio_local));
  LogInfo("  - Enable VAD                 : " + std::to_string(vad_enabled_local));

#if EFFECT_NVAFXDENOISER
  if (effect_version_supported_) LogInfo(" Effect Version : " + std::to_string(effect_version_));
#endif

  return (generate_output(config_reader, handle));
}

void ShowHelpAndExit(const char* bad_option) {
  std::ostringstream oss;
  if (bad_option) {
    oss << "Error parsing \"" << bad_option << "\"" << std::endl;
  }
  LogInfo("Command Line Options: " + std::string("-c Config file"));
}

#ifdef _MSC_VER
#define strncasecmp _strnicmp
#define strcasecmp _stricmp
#endif

void ParseCommandLine(int argc, char* argv[], std::string* config_file) {
  if (argc == 1) {
    ShowHelpAndExit(nullptr);
  }

  for (int i = 1; i < argc; i++) {
    if (!strcasecmp(argv[i], "-h")) {
      ShowHelpAndExit(nullptr);
    }
    if (!strcasecmp(argv[i], "-c")) {
      if (++i == argc || !config_file->empty()) {
        ShowHelpAndExit("-f");
      }
      config_file->assign(argv[i]);
      continue;
    }

    ShowHelpAndExit(argv[i]);
  }
}

int main(int argc, char* argv[]) {
  std::string config_file;
  try {
    ParseCommandLine(argc, argv, &config_file);

    ConfigReader config_reader;
    if (config_reader.Load(config_file) == false) {
      LogError("Config file load failed");
      return -1;
    }
    std::unordered_map<std::string, std::vector<std::string>> effectConfigMap;
    EffectsDemoApp app;
    if (app.run(config_reader, effectConfigMap))
      return 0;
    else
      return -1;
  } catch (const std::exception& e) {
    LogError("Exception Caught : " + std::string(e.what()));
  }
  return 0;
}
