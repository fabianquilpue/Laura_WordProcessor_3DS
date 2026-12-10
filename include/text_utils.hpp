#pragma once
#include <cstddef>
#include <string>

// Byte offsets; preserve the editor's UTF-8 navigation semantics.
std::size_t nextUTF8(const std::string& s,std::size_t p);
std::size_t previousUTF8(const std::string& s,std::size_t p);
std::size_t countCharacters(const std::string& s,std::size_t a,std::size_t b);
bool isSeparator(char c);
bool isWhitespace(const std::string& c);
