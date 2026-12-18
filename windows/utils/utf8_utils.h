/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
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

// Shared UTF-8 <-> wide (UTF-16) conversion helpers for the public sample apps.
// Unicode file names and command-line paths need wide Windows APIs; these
// helpers keep the samples self-contained (no SDK dependency) and avoid each
// sample redefining its own copy. Header-only: include directly where needed.

#pragma once

#include <string>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace afx_sample {

// Convert a UTF-8 string to a wide (UTF-16) string.
// Returns an empty string for empty input or on conversion failure.
inline std::wstring Utf8ToWide(const std::string& s) {
  if (s.empty()) return std::wstring();
  int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
  if (len <= 0) return std::wstring();
  std::wstring w(static_cast<size_t>(len), L'\0');
  int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], len);
  if (n <= 0) return std::wstring();
  w.resize(static_cast<size_t>(len - 1));
  return w;
}

// Convert a wide (UTF-16) string to a UTF-8 string.
// Returns an empty string for null/empty input or on conversion failure.
inline std::string WideToUtf8(const wchar_t* w) {
  if (!w || !w[0]) return std::string();
  int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
  if (len <= 0) return std::string();
  std::string s(static_cast<size_t>(len), '\0');
  int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], len, nullptr, nullptr);
  if (n <= 0) return std::string();
  s.resize(static_cast<size_t>(len - 1));
  return s;
}

}  // namespace afx_sample
