/*
 * SPDX-FileCopyrightText: Copyright (c) 2019-2025 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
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

#include "ConfigReader.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

bool ConfigReader::Load(const std::string & config_filename)
{
  std::ifstream configFile;
  configFile.open(config_filename, std::ios_base::in);
  int line_number = 0;
  if (configFile.is_open()) {
    // read stream line by line
    for (std::string line; std::getline(configFile, line);) {
      line_number++;

      // Strip whitespace
      std::size_t start = line.find_first_not_of(" \n\r\t");
      if (start == std::string::npos) {
        continue;
      }
      line = line.substr(start);
      // Ignore comments
      if (line[0] == '#') {
        continue;
      }

      // Get the name
      std::size_t end = line.find_first_of(" \t");
      if (end == std::string::npos) {
        std::cerr << "Invalid config file at line " << line_number << std::endl;
        return false;
      }
      std::string name = line.substr(start, end - start);
      line = line.substr(end);

      // Strip whitespace between name value pair
      start = line.find_first_not_of(" \t");
      if (start == std::string::npos) {
        std::cerr << "Invalid config file at line " << line_number << std::endl;
        return false;
      }
      std::string value = line.substr(start);
#ifdef __linux__
      // Remove trailing \r s
      if (value.size() && value[value.size() -1] == '\r')
      {
        value.pop_back();
      }
#endif
      config_dict_.insert({ name, value });
    }
    configFile.close();
  }
  else {
    std::cerr << "Unable to open file: " << config_filename << std::endl;
    return false;
  }

  loaded_ = true;
  return true;
}

bool ConfigReader::IsConfigValueAvailable(const std::string& name) const {
  if (!loaded_) {
    std::cout << "Not loaded" << std::endl;
    return false;
  }

  return config_dict_.find(name) != config_dict_.end();
}

bool ConfigReader::GetConfigValue(const std::string& name, std::string* value) const {
  if (!loaded_) {
    std::cout << "Not loaded" << std::endl;
    return false;
  }

  auto iter = config_dict_.find(name);
  if (iter == config_dict_.end()) {
    std::cerr << "Unable to find \"" << name << " effect\" configuration" << std::endl;
    return false;
  }

  *value = iter->second;
  return true;
}

std::string ConfigReader::GetConfigValue(const std::string & name) const
{
  std::string value;
  if (GetConfigValue(name, &value) == false) {
    std::cerr << "Config value not found" << std::endl;
    return value;
  }

  return value;
}

std::vector<std::string> ConfigReader::GetConfigValueList(const std::string & name) const
{
  std::string value_list;
  if (GetConfigValue(name, &value_list) == false) {
    std::cerr << "Config value list not found" << std::endl;
    return std::vector<std::string>();
  }

  std::vector<std::string> list;
  // Split on whitespace; values wrapped in double-quotes are treated as a
  // single token, allowing UTF-8 file paths that contain spaces.
  std::istringstream ss(value_list);
  char c;
  while (ss >> std::ws && !ss.eof()) {
    std::string value;
    if (ss.peek() == '"') {
      ss.get(c);  // consume opening quote
      std::getline(ss, value, '"');
    } else {
      ss >> value;
    }
    if (!value.empty())
      list.push_back(value);
  }

  return list;
}

