#pragma once

#include <string>
#include <cstdint>

bool compute_file_sha256(const std::string& filepath, std::string& out_hash, uint64_t& out_size);
