#pragma once
#include <3ds.h>
#include <citro3d.h>
#include <string>
#include <vector>

// No photo management API: only capture and exclusive creation.
bool Capture_ReadTop(C3D_RenderTarget* target,std::vector<u8>& rgb);
bool Capture_NormalizeName(const char* input,std::string& name);
bool Capture_NameExists(const std::string& name);
enum class CaptureResult { Saved, Exists, Error, AlbumError };
CaptureResult Capture_Save(const std::vector<u8>& rgb,const std::string& name);
