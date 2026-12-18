/*
 * SPDX-FileCopyrightText: Copyright (c) 2022-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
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

#include <array>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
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

#include <features.gen.h>

#include <windows.h>
#include <shellapi.h>
#pragma comment(lib, "Shell32.lib")

#include "utf8_utils.h"
namespace afx_sample {

// Own one successfully created effect. No retry is safe after a destroy error:
// the SDK can already have consumed the handle before reporting teardown failure.
class EffectHandle {
 public:
  using Destroy = decltype(&NvAFX_DestroyEffect);
  using ReportError = void (*)(NvAFX_Status);

  EffectHandle(Destroy destroy, ReportError report_error)
      : destroy_(destroy), report_error_(report_error) {}
  EffectHandle(const EffectHandle&) = delete;
  EffectHandle& operator=(const EffectHandle&) = delete;
  ~EffectHandle() {
    const auto status = close();
    if (status != NVAFX_STATUS_SUCCESS) report_error_(status);
  }

  NvAFX_Handle& get() { return handle_; }
  NvAFX_Status close() {
    if (handle_ == nullptr) return NVAFX_STATUS_SUCCESS;
    const auto owned = handle_;
    handle_ = nullptr;
    return destroy_(owned);
  }

 private:
  NvAFX_Handle handle_ = nullptr;
  Destroy destroy_;
  ReportError report_error_;
};

}  // namespace afx_sample

#ifndef MAX_PATH
#define MAX_PATH 260
#endif

namespace {

const char kConfigEffectVariable[] = "effect";
const char kConfigFileInputVariable[] = "input_wav";
const char kConfigFileOutputVariable[] = "output_wav";
const char kConfigFileRTVariable[] = "real_time";
const char kConfigIntensityRatioVariable[] = "intensity_ratio";
const char kConfigFileModelVariable[] = "model";
const char kConfigFileInputSampleRateVariable[] = "input_sample_rate";
const char kConfigFileOutputSampleRateVariable[] = "output_sample_rate";

#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER || EFFECT_NVAFXSTUDIOVOICELOWLATENCY
const char kConfigVadEnable[] = "enable_vad";
#endif

#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
const char kConfigFileInputFarEndVariable[] = "input_farend_wav";
#endif

#if EFFECT_NVAFXDENOISER
const char kConfigEffectVersion[] = "effect_version";
#endif


#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
const char kConfigEnaVadModelVariable[] = "ena_vad_model";
const char kConfigMicProfileModelVariable[] = "mic_profile_model";
const char kConfigMicProfileIdVariable[] = "mic_profile_id";

const char* MicProfileLabel(int mic_profile_id) {
  switch (mic_profile_id) {
    case NVAFX_MIC_PROFILE_PASSTHROUGH: return "passthrough";
    case NVAFX_MIC_PROFILE_BRIGHT:      return "bright";
    case NVAFX_MIC_PROFILE_VIBRANT:     return "vibrant";
    case NVAFX_MIC_PROFILE_FLAT:        return "flat";
    case NVAFX_MIC_PROFILE_FULL:        return "full";
    case NVAFX_MIC_PROFILE_THIN:        return "thin";
    case NVAFX_MIC_PROFILE_WARM:        return "warm";
    default: return "unknown";
  }
}

const char* MicProfileCharacter(int mic_profile_id) {
  switch (mic_profile_id) {
    case NVAFX_MIC_PROFILE_PASSTHROUGH: return "mic profile disabled";
    case NVAFX_MIC_PROFILE_BRIGHT:      return "Crisp, articulate details.";
    case NVAFX_MIC_PROFILE_VIBRANT:     return "Energetic, stylized character.";
    case NVAFX_MIC_PROFILE_FLAT:        return "Transparent, natural sound.";
    case NVAFX_MIC_PROFILE_FULL:        return "Rich, balanced presence.";
    case NVAFX_MIC_PROFILE_THIN:        return "Lean, bass-reduced clarity.";
    case NVAFX_MIC_PROFILE_WARM:        return "Smooth, low-end depth.";
    default: return "";
  }
}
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
    default:
      return "NVAFX_STATUS_UNKNOWN";
  }
}

inline void LogError(const std::string& msg, NvAFX_Status status = NVAFX_STATUS_SUCCESS) {
  std::cerr << "[ERROR] " << msg;
  if (status != NVAFX_STATUS_SUCCESS) {
    std::cerr << " (" << status << ": " << GetErrorCodeString(status) << ")";
  }
  std::cerr << std::endl;
}

bool ValidateModelFile(const std::string& path, const char* description) {
  const std::wstring wide_path = afx_sample::Utf8ToWide(path);
  const DWORD attributes = GetFileAttributesW(wide_path.c_str());
  if (path.empty() || attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
    LogError(std::string(description) + " does not exist or is not accessible: \"" + path + "\"");
    return false;
  }
  return true;
}

void LogInfo(const std::string& msg, bool newline = true) {
  if (newline)
    std::cout << "[INFO] " << msg << std::endl;
  else
    std::cout << "[INFO] " << msg << std::flush;
}

// Accumulates timing statistics for every NvAFX_* API call wrapped by
// CHECK_STATUS_AND_RETURN / CHECK_STATUS so a per-API summary (in seconds)
// can be printed at program exit.
namespace ApiTimer {

struct Stats {
  double total_seconds = 0.0;
  uint64_t count = 0;
};

inline std::unordered_map<std::string, Stats>& GetStats() {
  static std::unordered_map<std::string, Stats> stats;
  return stats;
}

inline std::vector<std::string>& GetOrder() {
  static std::vector<std::string> order;
  return order;
}

inline void Record(const char* call_expr, double duration_seconds) {
  // Extract just the function name (text before the first '(') so the same
  // API invoked from different call sites aggregates into a single bucket.
  std::string name(call_expr);
  const auto paren = name.find('(');
  if (paren != std::string::npos) {
    name.resize(paren);
  }
  auto& stats = GetStats();
  auto it = stats.find(name);
  if (it == stats.end()) {
    it = stats.emplace(name, Stats{}).first;
    GetOrder().push_back(std::move(name));
  }
  it->second.total_seconds += duration_seconds;
  it->second.count += 1;
}

inline void PrintSummary() {
  auto& stats = GetStats();
  if (stats.empty()) return;

  LogInfo("===== NvAFX API Call Timing Summary (secs) =====");
  double grand_total = 0.0;
  for (const auto& name : GetOrder()) {
    const auto& s = stats.at(name);
    const double avg = s.count > 0 ? (s.total_seconds / static_cast<double>(s.count)) : 0.0;
    std::ostringstream oss;
    oss << std::left << std::setw(40) << name
        << " count=" << std::right << std::setw(8) << s.count
        << " total=" << std::right << std::setw(12) << std::fixed << std::setprecision(6) << s.total_seconds << " secs"
        << " avg=" << std::right << std::setw(12) << std::fixed << std::setprecision(6) << avg << " secs"
        << " (" << std::right << std::setw(9) << std::fixed << std::setprecision(3) << (avg * 1000.0)
        << " ms/call)";
    LogInfo(oss.str());
    grand_total += s.total_seconds;
  }
  std::ostringstream oss;
  oss << "Total time across all NvAFX API calls: " << std::fixed << std::setprecision(6) << grand_total << " secs"
      << " (" << std::fixed << std::setprecision(3) << (grand_total * 1000.0) << " ms)";
  LogInfo(oss.str());
  LogInfo("================================================");
}

}  // namespace ApiTimer

// Macro for concise status checking
#define CHECK_STATUS_AND_RETURN(call)                                                                       \
  do {                                                                                                      \
    const auto _api_start = std::chrono::high_resolution_clock::now();                                      \
    NvAFX_Status s = (call);                                                                                \
    const auto _api_end = std::chrono::high_resolution_clock::now();                                        \
    ApiTimer::Record(#call, std::chrono::duration<double>(_api_end - _api_start).count());                  \
    if (s != NVAFX_STATUS_SUCCESS) {                                                                        \
      LogError(std::string(#call " failed with error ") + GetErrorCodeString(s));                           \
      return false;                                                                                         \
    }                                                                                                       \
  } while (0)

#define CHECK_STATUS(call)                                                                                  \
  do {                                                                                                      \
    const auto _api_start = std::chrono::high_resolution_clock::now();                                      \
    NvAFX_Status s = (call);                                                                                \
    const auto _api_end = std::chrono::high_resolution_clock::now();                                        \
    ApiTimer::Record(#call, std::chrono::duration<double>(_api_end - _api_start).count());                  \
    if (s != NVAFX_STATUS_SUCCESS) {                                                                        \
      LogInfo(std::string(#call " returned ") + GetErrorCodeString(s));                                     \
    }                                                                                                       \
  } while (0)

NvAFX_Status DestroyEffectTimed(NvAFX_Handle handle) {
  const auto start = std::chrono::high_resolution_clock::now();
  const auto status = NvAFX_DestroyEffect(handle);
  const auto end = std::chrono::high_resolution_clock::now();
  ApiTimer::Record("NvAFX_DestroyEffect(handle)", std::chrono::duration<double>(end - start).count());
  return status;
}

bool SplitPath(const std::string path, std::string& dirname, std::string& basename) {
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
}

bool SplitFileName(const std::string fileName, std::string& nameWithoutExtension, std::string& extension) {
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
  bool use_farend_input_ = false;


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

#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  bool is_studio_voice_low_latency_ = false;
  bool ena_vad_enabled_ = false;
  int mic_profile_id_ = NVAFX_MIC_PROFILE_PASSTHROUGH;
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
                 int align_samples, int* actual_samples, bool allow_empty = false) {
  CWaveFileRead wave_file(filename, allow_empty);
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

  // Only an optional reference may be empty, after full format/rate validation.
  if (allow_empty && wave_file.GetNumSamples() == 0) {
    data->clear();
    *actual_samples = 0;
    return true;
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
  // Validate geometry before input padding, output allocation, or byte-count conversion.
  if (num_samples_per_input_frame_ == 0 || num_samples_per_output_frame_ == 0 ||
      num_samples_per_output_frame_ > UINT32_MAX / sizeof(float)) {
    LogError("Invalid input/output frame geometry");
    return false;
  }
  std::string input_wav = config_reader.GetConfigValue(kConfigFileInputVariable);

  std::vector<float> audio_data;
  int audio_samples = 0;
  if (!ReadWavFile(input_wav, input_sample_rate_, &audio_data, num_samples_per_input_frame_, &audio_samples)) {
    LogError("Unable to read wav file: " + input_wav);
    return false;
  }
  LogInfo("Input wav file: " + input_wav + " Total " + std::to_string(audio_data.size()) + " samples read");

#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  std::vector<float> farend_audio_data;
  int farend_audio_samples = 0;
  if (use_farend_input_ && config_reader.IsConfigValueAvailable(kConfigFileInputFarEndVariable)) {
    std::string input_farend_wav = config_reader.GetConfigValue(kConfigFileInputFarEndVariable);
    if (!ReadWavFile(input_farend_wav, input_sample_rate_, &farend_audio_data, num_samples_per_input_frame_,
                     &farend_audio_samples, true)) {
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
  float total_audio_duration = 0.f;
  float checkpoint = 0.1f;
  float expected_audio_duration = static_cast<float>(audio_data.size()) / static_cast<float>(input_sample_rate_);
  auto frame = std::make_unique<float[]>(num_samples_per_output_frame_);

  // Snapshot the NvAFX_Run accumulator before the loop so we can compute this
  // file's processing time as the delta against ApiTimer (single source of
  // truth for NvAFX_Run timing).
  const double run_total_secs_before = []() {
    const auto& stats = ApiTimer::GetStats();
    auto it = stats.find("NvAFX_Run");
    return it == stats.end() ? 0.0 : it->second.total_seconds;
  }();

  std::string progress_bar = "[          ] ";
  LogInfo("Processed: " + progress_bar + "0%\r", false);
  std::cout.flush();

  size_t final_audio_size = audio_data.size();
  size_t final_audio_samples = audio_samples;
  uint64_t output_samples_written = 0;
#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (use_farend_input_) {
    // The microphone recording determines duration. Missing/exhausted reference
    // samples are silence; excess reference is ignored, without shifting timing.
    if (farend_audio_samples < audio_samples) {
      LogInfo("Far-end reference absent or shorter than near-end; padding reference with silence");
    } else if (farend_audio_samples > audio_samples) {
      LogInfo("Far-end reference longer than near-end; ignoring excess reference samples");
    }
    farend_audio_data.resize(final_audio_size, 0.0f);
  }
#endif

  // ENA results describe returned audio, not the latest input call. Complete the
  // last inference and drain its latency, omitting unavailable startup output.
  // Keep other effects' existing file-output behavior unchanged.
  bool align_ena_output = false;
  size_t processing_samples = final_audio_size;
  size_t ena_output_samples = 0;
  size_t ena_decisions_written = 0;
#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  align_ena_output = is_studio_voice_low_latency_ && ena_vad_enabled_;
  if (align_ena_output) {
    constexpr size_t kEnaInferenceSamples = 3840;
    if (input_sample_rate_ != 48000 || output_sample_rate_ != 48000 ||
        num_samples_per_input_frame_ != num_samples_per_output_frame_ ||
        num_samples_per_output_frame_ == 0 || num_samples_per_output_frame_ % 480u != 0 ||
        kEnaInferenceSamples % num_samples_per_input_frame_ != 0) {
      LogError("Unsupported ENA VAD geometry for offline output alignment");
      return false;
    }
    final_audio_size = ((final_audio_samples + kEnaInferenceSamples - 1) /
                        kEnaInferenceSamples) * kEnaInferenceSamples;
    // A single extra inference bounds draining even if result coverage fails.
    processing_samples = final_audio_size + (final_audio_samples ? kEnaInferenceSamples : 0);
    audio_data.resize(final_audio_samples);
    farend_audio_data.resize(final_audio_samples);
    audio_data.resize(processing_samples, 0.0f);
    farend_audio_data.resize(processing_samples, 0.0f);
  }
#endif

  std::ofstream vad_result_dump_file;
  bool dump_vad_results = false;
#if EFFECT_NVAFXDENOISER || EFFECT_NVAFXDEREVERBDENOISER
  dump_vad_results = vad_supported_;
#endif
#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  dump_vad_results = dump_vad_results ||
                     (is_studio_voice_low_latency_ && ena_vad_enabled_);
#endif
  if (dump_vad_results) {
    std::time_t now = std::time(nullptr);
    std::tm local_time{};
    localtime_s(&local_time, &now);

    std::ostringstream vadOutputFileNameStream;
    vadOutputFileNameStream << output_wav_base_path.c_str() << std::put_time(&local_time, "%Y%m%d_%H%M%S")
                            << "_Vad_Results_" << output_wav_name_without_extension.c_str() << ".txt";
    std::string filename = vadOutputFileNameStream.str();
    vad_result_dump_file.open(afx_sample::Utf8ToWide(filename).c_str(), std::ios::out);
    if (!vad_result_dump_file.is_open()) {
      LogError("Failed to open file for dumping vad result values!");
    }
  }

  // Ordinary effects retain host-frame padding. ENA also completes/drains 80 ms blocks.
  for (size_t offset = 0; offset < processing_samples; offset += num_samples_per_input_frame_) {
    bool ena_output_covered = false;
    // Only needed for real-time pacing below; NvAFX_Run timing comes from ApiTimer.
    std::chrono::high_resolution_clock::time_point start_tick;
    if (real_time_) start_tick = std::chrono::high_resolution_clock::now();
#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
    if (use_farend_input_) {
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

#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
    if (is_studio_voice_low_latency_ && ena_vad_enabled_) {
      std::array<NvAFX_Bool, 8> decisions{};
      unsigned int decision_count = static_cast<unsigned int>(decisions.size());
      CHECK_STATUS_AND_RETURN(NvAFX_GetBoolList(
          handle_, NVAFX_PARAM_ENA_VAD_RESULTS, decisions.data(),
          &decision_count));
      // An empty list means no aligned decisions for this returned audio, not silence.
      if (decision_count != 0) {
        const size_t expected_count =
            num_samples_per_output_frame_ / 480u;
        if (decision_count != expected_count) {
          LogError("ENA VAD result count does not match the returned audio frame");
          return false;
        }
        ena_output_covered = true;
        const size_t remaining = final_audio_samples - ena_output_samples;
        const size_t real_decisions = std::min<size_t>(decision_count, (remaining + 479u) / 480u);
        for (size_t decision = 0; decision < real_decisions; ++decision) {
          // NvAFX_Run already returned gated audio. Results are for diagnostics
          // only; do not mute it again or add application speech-hold policy.
          if (vad_result_dump_file.is_open()) {
            vad_result_dump_file << static_cast<int>(decisions[decision]) << ' ';
          }
          ++ena_decisions_written;
        }
      }
    }
#endif

    total_audio_duration += frame_in_secs;

    if (checkpoint <= 1.0f && expected_audio_duration > 0.0f &&
        (total_audio_duration / expected_audio_duration) >= checkpoint) {
      progress_bar[(int)(checkpoint * 10.0f)] = '=';
      std::ostringstream oss;
      oss << "Processed: " << progress_bar << std::fixed << std::setprecision(1) << checkpoint * 100.f << "%"
          << (checkpoint >= 1 ? "\n" : "\r");

      LogInfo(oss.str(), false);
      std::cout.flush();
      checkpoint += 0.1f;
    }

    // Trim padding in output units. Rate-changing effects/chains can emit more
    // samples than they consume; ENA retains its independent latency alignment.
    const size_t samples_to_write = align_ena_output
        ? (ena_output_covered ? std::min<size_t>(num_samples_per_output_frame_,
                                               final_audio_samples - ena_output_samples) : 0)
        : static_cast<size_t>(
              static_cast<uint64_t>(std::min<size_t>(
                  num_samples_per_input_frame_, final_audio_samples - offset)) *
              num_samples_per_output_frame_ / num_samples_per_input_frame_);
    const uint32_t bytes_to_write = static_cast<uint32_t>(samples_to_write * sizeof(float));
    if (bytes_to_write != 0 && !wav_write.writeChunk(frame.get(), bytes_to_write)) {
      LogError("Unable to write output wav file: " + output_wav);
      return false;
    }
    output_samples_written += samples_to_write;
    if (align_ena_output) {
      ena_output_samples += samples_to_write;
      if (offset + num_samples_per_input_frame_ >= final_audio_size &&
          ena_output_samples == final_audio_samples) {
        break;
      }
    }

    if (real_time_) {
      auto end_tick = std::chrono::high_resolution_clock::now();
      std::chrono::duration<float> elapsed = end_tick - start_tick;
      float sleep_time_secs = frame_in_secs - elapsed.count();
      if (sleep_time_secs > 0.0f) {
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(sleep_time_secs * 1000)));
      }
    }
  }

  if (align_ena_output && (ena_output_samples != final_audio_samples ||
      ena_decisions_written != (final_audio_samples + 479u) / 480u)) {
    LogError("ENA VAD did not return complete real-duration audio and decisions after draining");
    return false;
  }

  // Derive this file's NvAFX_Run total from ApiTimer (delta vs. the pre-loop
  // snapshot) so there is exactly one timing source for NvAFX_Run.
  const double run_total_secs_after = []() {
    const auto& stats = ApiTimer::GetStats();
    auto it = stats.find("NvAFX_Run");
    return it == stats.end() ? 0.0 : it->second.total_seconds;
  }();
  const float total_run_time = static_cast<float>(run_total_secs_after - run_total_secs_before);

  std::ostringstream oss;
  oss << "Processing time " << total_run_time << " secs for " << total_audio_duration << " secs audio file (";

  if (total_audio_duration != 0.0) {
    const float ratio = total_run_time / total_audio_duration;
    oss << ratio << " secs processing time per sec of audio";
    if (ratio > 0.0f) {
      oss << " => " << std::fixed << std::setprecision(2) << (1.0f / ratio) << "x real-time, "
          << (ratio < 1.0f ? "faster" : "slower") << " than real-time";
    }
    oss << ")";
  } else {
    oss << "N/A secs processing time per sec of audio)";
  }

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

  if (!wav_write.commitFile()) {
    LogError("Unable to finalize output wav file: " + output_wav);
    return false;
  }

  LogInfo("Output wav file written. " + output_wav + " Total " + std::to_string(output_samples_written) +
          " samples written");

  CHECK_STATUS_AND_RETURN(NvAFX_Reset(handle_));


  return true;
}

bool EffectsDemoApp::validate_config(const ConfigReader& config_reader,
                                     std::unordered_map<std::string, std::vector<std::string>>& map) {
  if (config_reader.IsConfigValueAvailable(kConfigEffectVariable) == false) {
    LogError(std::string("No ") + kConfigEffectVariable + " variable found");
    return false;
  }
  std::string effect = config_reader.GetConfigValue(kConfigEffectVariable);



#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (effect == "studio_voice_low_latency") {
    is_studio_voice_low_latency_ = true;
    std::string enable_ena_vad;
    if (config_reader.GetConfigValue(kConfigVadEnable, &enable_ena_vad) == false ||
        (enable_ena_vad != "0" && enable_ena_vad != "1")) {
      LogError(std::string("Studio Voice ") + kConfigVadEnable + " must be 0 or 1");
      return false;
    }
    map[kConfigVadEnable] = GetList(enable_ena_vad);
    ena_vad_enabled_ = enable_ena_vad == "1";
    use_farend_input_ = ena_vad_enabled_;
    if (ena_vad_enabled_) {
      if (config_reader.IsConfigValueAvailable(kConfigEnaVadModelVariable) == false) {
        LogError(std::string("No ") + kConfigEnaVadModelVariable + " variable found");
        return false;
      }
      std::string ena_vad_model = config_reader.GetConfigValue(kConfigEnaVadModelVariable);
      map[kConfigEnaVadModelVariable] = GetList(std::move(ena_vad_model));
    }
  }
#endif

  std::vector<std::string> effects = GetList(std::move(effect));
  map[kConfigEffectVariable] = std::move(effects);

// Keep both base-model loading paths in public sources; select using the compiler target.
#if defined(_M_ARM64)
#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (is_studio_voice_low_latency_) {
    // N1X CUDA embeds only the base SVLL weights; companions use external paths.
    map[kConfigFileModelVariable].resize(1);
  } else
#endif
#endif
  {
    if (config_reader.IsConfigValueAvailable(kConfigFileModelVariable) == false) {
      LogError(std::string("No ") + kConfigFileModelVariable + " variable found");
      return false;
    }
    std::string model = config_reader.GetConfigValue(kConfigFileModelVariable);
    map[kConfigFileModelVariable] = GetList(std::move(model));
  }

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


#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (is_studio_voice_low_latency_) {
    // Mic profiles are opt-in. Resolve mic_profile_id first so the mic profile
    // (mic-profile) companion model is only required when the user actually
    // requests a profile (-mp 0..5). Without -mp (or -mp -1) SVLL behaves
    // exactly as before and never looks for / loads the mic profile model.
    mic_profile_id_ = NVAFX_MIC_PROFILE_PASSTHROUGH;
    if (config_reader.IsConfigValueAvailable(kConfigMicProfileIdVariable)) {
      std::string mic_profile = config_reader.GetConfigValue(kConfigMicProfileIdVariable);
      map[kConfigMicProfileIdVariable] = GetList(std::move(mic_profile));
      mic_profile_id_ = static_cast<int>(std::strtol(map[kConfigMicProfileIdVariable][0].c_str(), nullptr, 10));
      if (mic_profile_id_ < NVAFX_MIC_PROFILE_PASSTHROUGH || mic_profile_id_ > NVAFX_MIC_PROFILE_MAX) {
        LogError(kConfigMicProfileIdVariable + std::string(" must be -1..5"));
        return false;
      }
    }

    if (mic_profile_id_ >= NVAFX_MIC_PROFILE_BRIGHT) {
      if (config_reader.IsConfigValueAvailable(kConfigMicProfileModelVariable) == false) {
        LogError(std::string("No ") + kConfigMicProfileModelVariable + " variable found");
        return false;
      }
      std::string mic_profile_model = config_reader.GetConfigValue(kConfigMicProfileModelVariable);
      map[kConfigMicProfileModelVariable] = GetList(std::move(mic_profile_model));
    }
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

#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (use_farend_input_ && config_reader.IsConfigValueAvailable(kConfigFileInputFarEndVariable)) {
    std::string input_farend = config_reader.GetConfigValue(kConfigFileInputFarEndVariable);
    map[kConfigFileInputFarEndVariable] = GetList(std::move(input_farend));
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

  const size_t num_models = map[kConfigFileModelVariable].size();
  if (map[kConfigIntensityRatioVariable].size() != num_models) {
    LogError(kConfigIntensityRatioVariable + std::string(" must have one value per model"));
    return false;
  }
  if (num_models != 1 && num_models != 2) {
    LogError(kConfigFileModelVariable + std::string(" must specify one model or a two-model chain"));
    return false;
  }
  if (num_models == 2) {
    if (map[kConfigFileInputSampleRateVariable].size() != num_models) {
      LogError(kConfigFileInputSampleRateVariable + std::string(" must have one value per model"));
      return false;
    }
    if (map[kConfigFileOutputSampleRateVariable].size() != num_models) {
      LogError(kConfigFileOutputSampleRateVariable + std::string(" must have one value per model"));
      return false;
    }
  }

  // Intensity Ratio Checking
  for (size_t i = 0; i < num_models; i++) {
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
  afx_sample::EffectHandle owned_effect(DestroyEffectTimed, [](NvAFX_Status status) {
    LogError("NvAFX_DestroyEffect failed with error " + GetErrorCodeString(status));
  });
  NvAFX_Handle& chained_handle = owned_effect.get();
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

  // Optimized lookup using find() with an immediate iterator check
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
  uint32_t output_sample_rate[2] = {
      (uint32_t)std::strtof(map[kConfigFileOutputSampleRateVariable][0].c_str(), nullptr),
      (uint32_t)std::strtof(map[kConfigFileOutputSampleRateVariable][1].c_str(), nullptr)};
  for (size_t i = 0; i < 2; ++i) {
    if (input_sample_rate[i] == 0 || output_sample_rate[i] == 0) {
      LogError("Invalid sample rate for chained model " + std::to_string(i + 1) +
               ". Input and output sample rates must be positive integers.");
      return false;
    }
  }
  if (output_sample_rate[0] != input_sample_rate[1]) {
    LogError("Incompatible chained sample rates: model 1 output is " + std::to_string(output_sample_rate[0]) +
             " Hz but model 2 input is " + std::to_string(input_sample_rate[1]) + " Hz.");
    return false;
  }
  CHECK_STATUS_AND_RETURN(NvAFX_SetU32List(chained_handle, NVAFX_PARAM_INPUT_SAMPLE_RATE, input_sample_rate,
                                           (unsigned int)map[kConfigFileInputSampleRateVariable].size()));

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

  for (size_t i = 0; i < 2; ++i) {
    if (input_sample_rate[i] != input_sample_rate_local[i] || output_sample_rate[i] != output_sample_rate_local[i]) {
      LogError("Configured sample rates for chained model " + std::to_string(i + 1) + " (" +
               std::to_string(input_sample_rate[i]) + " -> " + std::to_string(output_sample_rate[i]) +
               " Hz) do not match the loaded model (" + std::to_string(input_sample_rate_local[i]) + " -> " +
               std::to_string(output_sample_rate_local[i]) + " Hz).");
      return false;
    }
  }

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

  const bool processed = generate_output(config_reader, chained_handle);
  // close() clears ownership before calling the SDK, even when teardown fails.
  const NvAFX_Status destroy_status = owned_effect.close();
  if (destroy_status != NVAFX_STATUS_SUCCESS) {
    LogError("NvAFX_DestroyEffect failed with error " + GetErrorCodeString(destroy_status));
  }
  return processed && destroy_status == NVAFX_STATUS_SUCCESS;
}

bool EffectsDemoApp::run(const ConfigReader& config_reader,
                         std::unordered_map<std::string, std::vector<std::string>>& map) {
  if (validate_config(config_reader, map) == false) return false;

  if (real_time_ == true) {
    LogInfo("App will run in real time mode ...");
  }

  CHECK_STATUS_AND_RETURN(NvAFX_InitializeLogger(LOG_LEVEL_ERROR, LOG_TARGET_STDERR, "", nullptr, nullptr));
  struct LoggerScope {
    ~LoggerScope() { CHECK_STATUS(NvAFX_UninitializeLogger()); }
  } logger_scope;
  // Checking for Chaining
  if (map[kConfigFileModelVariable].size() == 2) {
    return chaining_run(config_reader, map);
  }

  afx_sample::EffectHandle owned_effect(DestroyEffectTimed, [](NvAFX_Status status) {
    LogError("NvAFX_DestroyEffect failed with error " + GetErrorCodeString(status));
  });
  NvAFX_Handle& handle = owned_effect.get();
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
      {"speaker_focus", EffectConfig(NVAFX_EFFECT_SPEAKER_FOCUS)},
#endif
  };

  // Optimized lookup using find() with an immediate iterator check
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

#if defined(_M_ARM64)
#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  // Only N1X CUDA SVLL embeds the base model; companion models remain external.
  if (!is_studio_voice_low_latency_)
#endif
#endif
  {
    std::string model_file = config_reader.GetConfigValue(kConfigFileModelVariable);
    if (!ValidateModelFile(model_file, "Model file")) return false;
    CHECK_STATUS_AND_RETURN(NvAFX_SetString(handle, NVAFX_PARAM_MODEL_PATH, model_file.c_str()));
  }


#if defined(_M_ARM64)
  unsigned int model_cache_mode = 0;
  CHECK_STATUS_AND_RETURN(NvAFX_SetU32(handle, NVAFX_MODEL_CACHE_MODE, model_cache_mode));

  std::string model_cache_directory = "";
  CHECK_STATUS_AND_RETURN(NvAFX_SetString(handle, NVAFX_MODEL_CACHE_DIRECTORY, model_cache_directory.c_str()));
#endif

#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (is_studio_voice_low_latency_) {
    CHECK_STATUS_AND_RETURN(NvAFX_SetBool(handle, NVAFX_PARAM_ENABLE_ENA_VAD,
                                          ena_vad_enabled_ ? NVAFX_TRUE : NVAFX_FALSE));
    if (ena_vad_enabled_) {
      std::string ena_vad_model_file = config_reader.GetConfigValue(kConfigEnaVadModelVariable);
      if (!ValidateModelFile(ena_vad_model_file, "ENA VAD model file")) return false;
      CHECK_STATUS_AND_RETURN(
          NvAFX_SetString(handle, NVAFX_PARAM_ENA_VAD_MODEL, ena_vad_model_file.c_str()));
    }
  }
  if (is_studio_voice_low_latency_ && mic_profile_id_ >= NVAFX_MIC_PROFILE_BRIGHT) {
    std::string mic_profile_model_file = config_reader.GetConfigValue(kConfigMicProfileModelVariable);
    if (!ValidateModelFile(mic_profile_model_file, "Microphone profile model file")) return false;
    CHECK_STATUS_AND_RETURN(NvAFX_SetString(handle, NVAFX_PARAM_MIC_PROFILE_MODEL, mic_profile_model_file.c_str()));
  }
#endif
  const uint32_t requested_input_sample_rate =
      (uint32_t)std::strtof(config_reader.GetConfigValue(kConfigFileInputSampleRateVariable).c_str(), nullptr);
  if (requested_input_sample_rate == 0) {
    LogError("Invalid input_sample_rate. Expected a positive integer value in Hz.");
    return false;
  }
  input_sample_rate_ = requested_input_sample_rate;
  CHECK_STATUS_AND_RETURN(NvAFX_SetU32(handle, NVAFX_PARAM_INPUT_SAMPLE_RATE, input_sample_rate_));

  const uint32_t requested_output_sample_rate =
      (uint32_t)std::strtof(config_reader.GetConfigValue(kConfigFileOutputSampleRateVariable).c_str(), nullptr);
  if (requested_output_sample_rate == 0) {
    LogError("Invalid output_sample_rate. Expected a positive integer value in Hz.");
    return false;
  }
  output_sample_rate_ = requested_output_sample_rate;
  CHECK_STATUS_AND_RETURN(NvAFX_SetU32(handle, NVAFX_PARAM_OUTPUT_SAMPLE_RATE, output_sample_rate_));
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
  // The legacy VAD property is supported only for denoiser and dereverb_denoiser.
  if (effect == "denoiser" || effect == "dereverb_denoiser") {
    CHECK_STATUS(NvAFX_SetU32(handle, NVAFX_PARAM_ENABLE_VAD, vad_supported_));
    // Enabling VAD based on SDK user input!
  }
#endif

  // Another option could be to use cudaGetDeviceCount for num
  int num_supported_devices = 0;
  auto _probe_start = std::chrono::high_resolution_clock::now();
  NvAFX_Status status = NvAFX_GetSupportedDevices(handle, &num_supported_devices, nullptr);
  auto _probe_end = std::chrono::high_resolution_clock::now();
  ApiTimer::Record("NvAFX_GetSupportedDevices",
                   std::chrono::duration<double>(_probe_end - _probe_start).count());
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
  _probe_start = std::chrono::high_resolution_clock::now();
  status = NvAFX_GetU32List(handle, NVAFX_PARAM_SUPPORTED_NUM_SAMPLES_PER_FRAME, supported_list.data(), &list_size);
  _probe_end = std::chrono::high_resolution_clock::now();
  ApiTimer::Record("NvAFX_GetU32List", std::chrono::duration<double>(_probe_end - _probe_start).count());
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

#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (is_studio_voice_low_latency_) {
    NvAFX_Bool ena_vad_enabled = NVAFX_FALSE;
    CHECK_STATUS(NvAFX_GetBool(handle, NVAFX_PARAM_ENABLE_ENA_VAD, &ena_vad_enabled));
    LogInfo("  - Echo Noise Aware VAD         : " +
            std::string(ena_vad_enabled == NVAFX_TRUE ? "enabled" : "disabled"));
    if (ena_vad_enabled == NVAFX_TRUE) {
      char ena_vad_model[1024] = {};
      CHECK_STATUS(NvAFX_GetString(handle, NVAFX_PARAM_ENA_VAD_MODEL, ena_vad_model,
                                   static_cast<int>(sizeof(ena_vad_model))));
      LogInfo("  - Echo Noise Aware VAD Model   : " + std::string(ena_vad_model));
    }
  }
  if (is_studio_voice_low_latency_ && mic_profile_id_ >= NVAFX_MIC_PROFILE_BRIGHT) {
    CHECK_STATUS_AND_RETURN(
        NvAFX_SetU32(handle, NVAFX_PARAM_MIC_PROFILE_ID, static_cast<unsigned int>(mic_profile_id_)));
  }
#endif


  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_INPUT_SAMPLE_RATE, &input_sample_rate_));
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_OUTPUT_SAMPLE_RATE, &output_sample_rate_));
  if (requested_input_sample_rate != input_sample_rate_ || requested_output_sample_rate != output_sample_rate_) {
    LogError("Configured sample rates (" + std::to_string(requested_input_sample_rate) + " -> " +
             std::to_string(requested_output_sample_rate) + " Hz) do not match the loaded model (" +
             std::to_string(input_sample_rate_) + " -> " + std::to_string(output_sample_rate_) + " Hz).");
    return false;
  }
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_NUM_INPUT_CHANNELS, &num_input_channels_));
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_NUM_OUTPUT_CHANNELS, &num_output_channels_));
  CHECK_STATUS_AND_RETURN(NvAFX_GetU32(handle, NVAFX_PARAM_NUM_SAMPLES_PER_INPUT_FRAME, &num_samples_per_input_frame_));
  CHECK_STATUS_AND_RETURN(
      NvAFX_GetU32(handle, NVAFX_PARAM_NUM_SAMPLES_PER_OUTPUT_FRAME, &num_samples_per_output_frame_));

  // VAD is supported only for denoiser and dereverb_denoiser effect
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
#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (is_studio_voice_low_latency_) {
    LogInfo("  - Enable Echo Noise Aware VAD   : " + std::to_string(ena_vad_enabled_ ? 1 : 0));
  } else
#endif
  {
    LogInfo("  - Enable VAD                 : " + std::to_string(vad_enabled_local));
  }

#if EFFECT_NVAFXSTUDIOVOICELOWLATENCY
  if (is_studio_voice_low_latency_ && mic_profile_id_ >= NVAFX_MIC_PROFILE_BRIGHT) {
    char mic_profile_model_local[1024] = {};
    unsigned int mic_profile_local = 0;
    CHECK_STATUS(NvAFX_GetString(handle, NVAFX_PARAM_MIC_PROFILE_MODEL, mic_profile_model_local,
                                 static_cast<int>(sizeof(mic_profile_model_local))));
    CHECK_STATUS(NvAFX_GetU32(handle, NVAFX_PARAM_MIC_PROFILE_ID, &mic_profile_local));
    LogInfo("  - Mic Profile Model          : " + std::string(mic_profile_model_local));
    const int mic_profile_signed = static_cast<int>(mic_profile_local);
    LogInfo("  - Mic Profile ID             : " + std::to_string(mic_profile_signed) + " (" +
            MicProfileLabel(mic_profile_signed) + " - " + MicProfileCharacter(mic_profile_signed) + ")");
  }
#endif

#if EFFECT_NVAFXDENOISER
  if (effect_version_supported_) LogInfo(" Effect Version : " + std::to_string(effect_version_));
#endif

  const bool processed = generate_output(config_reader, handle);
  // close() clears ownership before calling the SDK, even when teardown fails.
  const NvAFX_Status destroy_status = owned_effect.close();
  if (destroy_status != NVAFX_STATUS_SUCCESS) {
    LogError("NvAFX_DestroyEffect failed with error " + GetErrorCodeString(destroy_status));
  }
  return processed && destroy_status == NVAFX_STATUS_SUCCESS;
}

void ShowHelp(const char* bad_option) {
  if (bad_option) {
    LogError("Error parsing \"" + std::string(bad_option) + "\"");
  }
  LogInfo("Command Line Options: " + std::string("-c Config file"));
  LogInfo("Use -h or --help to display this help.");
}

#ifdef _MSC_VER
#define strncasecmp _strnicmp
#define strcasecmp _stricmp
#endif

enum class CommandLineResult { Run, Help, Error };

CommandLineResult ParseCommandLine(int argc, char* argv[], std::string* config_file) {
  if (argc == 1) {
    ShowHelp(nullptr);
    return CommandLineResult::Error;
  }

  for (int i = 1; i < argc; i++) {
    if (!strcasecmp(argv[i], "-h") || !strcasecmp(argv[i], "--help")) {
      ShowHelp(nullptr);
      return CommandLineResult::Help;
    }
    if (!strcasecmp(argv[i], "-c")) {
      if (i + 1 >= argc || !config_file->empty() || argv[i + 1][0] == '\0' ||
          !strcasecmp(argv[i + 1], "-c") || !strcasecmp(argv[i + 1], "-h") ||
          !strcasecmp(argv[i + 1], "--help")) {
        ShowHelp("-c");
        return CommandLineResult::Error;
      }
      config_file->assign(argv[++i]);
      continue;
    }

    ShowHelp(argv[i]);
    return CommandLineResult::Error;
  }
  return CommandLineResult::Run;
}

int main(int argc, char* argv[]) {
  // Rebuild argv as UTF-8 so Unicode command-line paths survive on Windows,
  // where the ANSI argv would otherwise mangle non-ASCII characters.
  int w_argc = 0;
  LPWSTR* w_argv = CommandLineToArgvW(GetCommandLineW(), &w_argc);
  std::vector<std::string> utf8_args;
  std::vector<char*> utf8_argv;
  if (w_argv != nullptr) {
    utf8_args.reserve(w_argc);
    for (int i = 0; i < w_argc; ++i) utf8_args.push_back(afx_sample::WideToUtf8(w_argv[i]));
    LocalFree(w_argv);
    utf8_argv.reserve(static_cast<size_t>(w_argc) + 1);
    for (auto& a : utf8_args) utf8_argv.push_back(a.empty() ? const_cast<char*>("") : &a[0]);
    utf8_argv.push_back(nullptr);
    argc = w_argc;
    argv = utf8_argv.data();
  }
  std::string config_file;
  int exit_code = EXIT_SUCCESS;
  try {
    const auto command_line_result = ParseCommandLine(argc, argv, &config_file);
    if (command_line_result != CommandLineResult::Run) {
      return command_line_result == CommandLineResult::Help ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    ConfigReader config_reader;
    if (config_reader.Load(config_file) == false) {
      LogError("Config file load failed");
      ApiTimer::PrintSummary();
      return EXIT_FAILURE;
    }
    std::unordered_map<std::string, std::vector<std::string>> effectConfigMap;
    EffectsDemoApp app;
    exit_code = app.run(config_reader, effectConfigMap) ? EXIT_SUCCESS : EXIT_FAILURE;
  } catch (const std::exception& e) {
    LogError("Exception Caught : " + std::string(e.what()));
    exit_code = EXIT_FAILURE;
  }
  ApiTimer::PrintSummary();
  return exit_code;
}
