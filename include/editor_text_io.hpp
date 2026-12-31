#pragma once
#include <string>
#include <string_view>
#include <cstdint>
#include <map>

int rtfParameter(const char* value);
bool buildPlainRecovery(const std::string& document,std::string& out);
bool appendRtfText(std::string& out,std::string_view input);
std::string rtfEscapeText(const std::string& input);
void appendUtf8(std::string& out,std::uint32_t cp);
void appendCp1252(std::string& out,unsigned char value);
std::map<int,int> readRtfListStyles(const std::string& input);
bool parsePlainDocument(const std::string& data,std::string& out,void (*progress)()=nullptr);
