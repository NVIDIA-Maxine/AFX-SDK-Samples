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

#define _CRT_SECURE_NO_DEPRECATE

#include <sys/stat.h>

#include <cstdint>
#include <sstream>

#include <Shlwapi.h>
#include <io.h>
#include <windows.h>
#pragma comment(lib, "Shlwapi.lib")

#include "utf8_utils.h"

#include "waveReadWrite.hpp"

const float* CWaveFileRead::GetFloatPCMData() {
  int8_t* audioDataPtr = reinterpret_cast<int8_t*>(m_WaveData.get());

  if (m_floatWaveData.get()) return m_floatWaveData.get();

  m_floatWaveData.reset(new float[m_nNumSamples]);
  float* outputWaveData = m_floatWaveData.get();
  if (m_WaveFormatEx.wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
    memcpy(outputWaveData, audioDataPtr, m_nNumSamples * sizeof(float));
    return outputWaveData;
  }

  for (uint32_t i = 0; i < m_nNumSamples; i++) {
    switch (m_WaveFormatEx.wBitsPerSample) {
      case 8: {
        uint8_t audioSample = *(reinterpret_cast<uint8_t*>(audioDataPtr));
        outputWaveData[i] = (audioSample - 128) / 128.0f;
      } break;
      case 16: {
        int16_t audioSample = *(reinterpret_cast<int16_t*>(audioDataPtr));
        outputWaveData[i] = audioSample / 32768.0f;
      } break;
      case 24: {
        const uint8_t* sample = reinterpret_cast<const uint8_t*>(audioDataPtr);
        int32_t Value = (static_cast<int32_t>(sample[2]) << 24) |
                        (static_cast<int32_t>(sample[1]) << 16) |
                        (static_cast<int32_t>(sample[0]) << 8);
        Value >>= 8;
        outputWaveData[i] = Value / 8388608.0f;
      } break;
      case 32: {
        int32_t audioSample = *(reinterpret_cast<int32_t*>(audioDataPtr));
        outputWaveData[i] = audioSample / 2147483648.0f;
      } break;
    }
    audioDataPtr += m_WaveFormatEx.nBlockAlign;
  }

  return outputWaveData;
}

const float* CWaveFileRead::GetFloatPCMDataAligned(int alignSamples) {
  if (!GetFloatPCMData()) return nullptr;

  int totalAlignedSamples;
  if (!(m_nNumSamples % alignSamples))
    totalAlignedSamples = m_nNumSamples;
  else
    totalAlignedSamples = m_nNumSamples + (alignSamples - (m_nNumSamples % alignSamples));

  m_floatWaveDataAligned.reset(new float[totalAlignedSamples]());

  for (uint32_t i = 0; i < m_nNumSamples; i++) m_floatWaveDataAligned[i] = m_floatWaveData[i];

  m_NumAlignedSamples = totalAlignedSamples;
  return m_floatWaveDataAligned.get();
}

int CWaveFileRead::GetBitsPerSample() {
  if (m_WaveFormatEx.wBitsPerSample == 0) assert(0);

  return m_WaveFormatEx.wBitsPerSample;
}

const RiffChunk* CWaveFileRead::FindChunk(const uint8_t* data, size_t sizeBytes, uint32_t fourcc) {
  if (!data) return nullptr;

  const uint8_t* ptr = data;
  size_t remaining = sizeBytes;

  while (remaining >= sizeof(RiffChunk)) {
    const RiffChunk* header = reinterpret_cast<const RiffChunk*>(ptr);
    const size_t chunkSize = header->chunkSize;
    if (chunkSize > remaining - sizeof(RiffChunk)) return nullptr;

    if (header->chunkId == fourcc) return header;

    const size_t chunkBytes = sizeof(RiffChunk) + chunkSize;
    ptr += chunkBytes;
    remaining -= chunkBytes;
  }

  return nullptr;
}

CWaveFileRead::CWaveFileRead(std::string wavFile, bool allowEmpty)
    : m_wavFile(std::move(wavFile)),
      m_nNumSamples(0),
      m_validFile(false),
      m_floatWaveData(nullptr),
      m_WaveDataSize(0),
      m_NumAlignedSamples(0) {
  memset(&m_WaveFormatEx, 0, sizeof(m_WaveFormatEx));
  if (PathFileExistsW(afx_sample::Utf8ToWide(m_wavFile).c_str()))
  {
    if (readPCM(m_wavFile.c_str(), allowEmpty) == 0) m_validFile = true;
  }
}

inline bool loadFile(std::string const& infilename, std::string* outData) {
  std::string result;
  std::string filename = infilename;

  std::ifstream stream(afx_sample::Utf8ToWide(filename).c_str(), std::ios::binary | std::ios::in);
  if (!stream.is_open()) {
    return false;
  }

  stream.seekg(0, std::ios::end);
  result.reserve(stream.tellg());
  stream.seekg(0, std::ios::beg);

  result.assign((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());

  *outData = std::move(result);

  return true;
}

inline std::string loadFile(const std::string& infilename) {
  std::string result;
  loadFile(infilename, &result);

  return result;
}

int CWaveFileRead::readPCM(const char* szFileName, bool allowEmpty) {
  std::string fileData;
  if (loadFile(std::string(szFileName), &fileData) != true) {
    return -1;
  }

  const uint8_t* waveData = reinterpret_cast<const uint8_t*>(fileData.data());
  size_t waveDataSize = fileData.length();
  const uint8_t* waveEnd = waveData + waveDataSize;

  // Locate RIFF 'WAVE'
  const RiffChunk* riffChunk = FindChunk(waveData, waveDataSize, MAKEFOURCC('R', 'I', 'F', 'F'));
  if (!riffChunk || riffChunk->chunkSize < 4) {
    return -1;
  }

  const RiffHeader* riffHeader = reinterpret_cast<const RiffHeader*>(riffChunk);
  if (riffHeader->fileTag != MAKEFOURCC('W', 'A', 'V', 'E')) {
    return -1;
  }

  // Locate 'fmt '
  const uint8_t* ptr = reinterpret_cast<const uint8_t*>(riffHeader) + sizeof(RiffHeader);
  if ((ptr + sizeof(RiffChunk)) > waveEnd) {
    return -1;
  }

  const size_t riffDataSize = static_cast<size_t>(riffHeader->chunkSize) - sizeof(riffHeader->fileTag);
  if (riffDataSize > static_cast<size_t>(waveEnd - ptr)) {
    return -1;
  }

  const RiffChunk* fmtChunk = FindChunk(ptr, riffDataSize, MAKEFOURCC('f', 'm', 't', ' '));
  if (!fmtChunk || fmtChunk->chunkSize < sizeof(waveFormat_basic)) {
    return -1;
  }

  ptr = reinterpret_cast<const uint8_t*>(fmtChunk) + sizeof(RiffChunk);
  if (ptr + fmtChunk->chunkSize > waveEnd) {
    return -1;
  }

  const waveFormat_basic_nopcm* wf = reinterpret_cast<const waveFormat_basic_nopcm*>(ptr);

  if (!(wf->formatTag == WAVE_FORMAT_PCM || wf->formatTag == WAVE_FORMAT_IEEE_FLOAT)) {
    if (wf->formatTag == WAVE_FORMAT_EXTENSIBLE) {
      printf("WAVE_FORMAT_EXTENSIBLE is not supported. Please convert\n");
    }

    return -1;
  }

  // Validate all divisors and format geometry before sample-count arithmetic
  // or sample conversion. The basic format fields are shared by PCM and float.
  const auto* format = reinterpret_cast<const waveFormat_basic*>(wf);
  const bool supported_bits = wf->formatTag == WAVE_FORMAT_IEEE_FLOAT
      ? format->wBitsPerSample == 32
      : (format->wBitsPerSample == 8 || format->wBitsPerSample == 16 ||
         format->wBitsPerSample == 24 || format->wBitsPerSample == 32);
  const uint32_t expected_alignment =
      static_cast<uint32_t>(wf->nChannels) * (format->wBitsPerSample / 8u);
  const uint64_t expected_byte_rate =
      static_cast<uint64_t>(wf->nSamplesPerSec) * expected_alignment;
  if (wf->nChannels == 0 || wf->nChannels > MAX_CHANNELS ||
      wf->nSamplesPerSec == 0 || !supported_bits ||
      wf->nBlockAlign == 0 || wf->nBlockAlign != expected_alignment ||
      expected_byte_rate > UINT32_MAX || wf->nAvgBytesPerSec != expected_byte_rate) {
    printf("Invalid WAV geometry: channels=%u, sample_rate=%u, bits=%u, "
           "block_align=%u, byte_rate=%u. Expected nonzero channels/rate, "
           "supported bit depth, and consistent block alignment/byte rate.\n",
           wf->nChannels, wf->nSamplesPerSec, format->wBitsPerSample,
           wf->nBlockAlign, wf->nAvgBytesPerSec);
    return -1;
  }

  ptr = reinterpret_cast<const uint8_t*>(riffHeader) + sizeof(RiffHeader);
  if ((ptr + sizeof(RiffChunk)) > waveEnd) {
    return -1;
  }

  const RiffChunk* dataChunk = FindChunk(ptr, riffDataSize, MAKEFOURCC('d', 'a', 't', 'a'));
  if (!dataChunk || (!dataChunk->chunkSize && !allowEmpty)) {
    return -1;
  }

  ptr = reinterpret_cast<const uint8_t*>(dataChunk) + sizeof(RiffChunk);
  if (ptr + dataChunk->chunkSize > waveEnd) {
    return -1;
  }

  if (dataChunk->chunkSize % wf->nBlockAlign != 0) {
    printf("Invalid WAV geometry: data size is not a whole number of sample frames.\n");
    return -1;
  }
  m_WaveData = std::make_unique<uint8_t[]>(dataChunk->chunkSize);
  m_WaveDataSize = dataChunk->chunkSize;
  memcpy(m_WaveData.get(), ptr, dataChunk->chunkSize);
  // Uncompressed float WAVs can also have a 16-byte fmt chunk. Do not read
  // an extension past that chunk; no extension is required by this reader.
  memcpy(&m_WaveFormatEx, format, sizeof(waveFormat_basic));
  m_WaveFormatEx.cbSize = 0;

  m_nNumSamples = m_WaveDataSize / (m_WaveFormatEx.nBlockAlign / m_WaveFormatEx.nChannels);

  return 0;
}

CWaveFileWrite::CWaveFileWrite(std::string wavFile, uint32_t samplesPerSec, uint32_t numChannels,
                               uint16_t bitsPerSample, bool isFloat)
    : m_wavFile(std::move(wavFile)) {
  m_wfx.wFormatTag = isFloat ? WAVE_FORMAT_IEEE_FLOAT : WAVE_FORMAT_PCM;
  m_wfx.nChannels = static_cast<uint16_t>(numChannels);
  m_wfx.nSamplesPerSec = samplesPerSec;
  m_wfx.nBlockAlign = static_cast<uint16_t>((numChannels * bitsPerSample) / 8);
  m_wfx.nAvgBytesPerSec = samplesPerSec * m_wfx.nBlockAlign;
  m_wfx.wBitsPerSample = bitsPerSample;
  m_wfx.cbSize = 0;

  m_validState = true;
}

CWaveFileWrite::~CWaveFileWrite() {
  if (m_commitDone == false) commitFile();

  if (m_fp) {
    fclose(m_fp);
    m_fp = nullptr;
  }
}

bool CWaveFileWrite::writeChunk(const void* data, uint32_t len) {
  if (!m_validState) return false;

  if (!m_fp) {
    m_fp = _wfopen(afx_sample::Utf8ToWide(m_wavFile).c_str(), L"wb");
    if (!m_fp) return false;

    int64_t offset = sizeof(RiffHeader) + sizeof(RiffChunk) + sizeof(waveFormat_basic) + sizeof(RiffChunk);
    if (fseek(m_fp, static_cast<long>(offset), SEEK_SET) != 0) {
      fclose(m_fp);
      m_fp = nullptr;
      return false;
    }
  }

  size_t written = fwrite(data, len, 1, m_fp);
  if (written != 1) return false;

  m_cumulativeCount += len;
  return true;
}

bool CWaveFileWrite::commitFile() {
  if (!m_validState) return false;

  if (!m_fp) return false;

  // pull fp to start of file to write headers.
  fseek(m_fp, 0, SEEK_SET);

  // write the riff chunk header
  uint32_t fmtChunkSize = sizeof(waveFormat_basic);
  RiffHeader riffHeader;
  riffHeader.chunkId = MAKEFOURCC('R', 'I', 'F', 'F');
  riffHeader.chunkSize = 4 + sizeof(RiffChunk) + sizeof(RiffChunk) + fmtChunkSize + m_cumulativeCount;
  riffHeader.fileTag = MAKEFOURCC('W', 'A', 'V', 'E');
  if (fwrite(&riffHeader, sizeof(riffHeader), 1, m_fp) != 1) return false;

  // fmt riff chunk
  RiffChunk fmtChunk;
  fmtChunk.chunkId = MAKEFOURCC('f', 'm', 't', ' ');
  fmtChunk.chunkSize = sizeof(waveFormat_basic);
  if (fwrite(&fmtChunk, sizeof(RiffChunk), 1, m_fp) != 1) return false;

  // fixme: try using WAVEFORMATEX for size
  if (fwrite(&m_wfx, sizeof(waveFormat_basic), 1, m_fp) != 1) return false;

  // data riff chunk
  RiffChunk dataChunk;
  dataChunk.chunkId = MAKEFOURCC('d', 'a', 't', 'a');
  dataChunk.chunkSize = m_cumulativeCount;
  if (fwrite(&dataChunk, sizeof(RiffChunk), 1, m_fp) != 1) return false;

  fclose(m_fp);
  m_fp = nullptr;

  m_commitDone = true;
  m_validState = false;
  return true;
}
