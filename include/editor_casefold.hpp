#pragma once
#include <string>
#include <string_view>

std::string foldSearchText(const std::string& value,void (*progress)()=nullptr);
std::string foldBrowserName(std::string name);
std::size_t findSearchTerm(std::string_view text,std::string_view needle,
                           std::size_t start,void (*progress)());
