#pragma once
#include "text_style.hpp"
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

void shiftCharacterStylesForInsertion(std::map<std::size_t,TextStyle>& characterStyles,std::size_t p,std::size_t length);
void eraseCharacterStyleRange(std::map<std::size_t,TextStyle>& characterStyles,std::size_t a,std::size_t b);
std::string composeDeadKey(const std::string& dead,const std::string& value);
