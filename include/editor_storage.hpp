#pragma once
#include <ctime>
#include <string>
inline constexpr const char* DOCUMENT_DIRECTORY = "sdmc:/3ds/Laura";
bool ensureDocumentDirectory();
bool safeBrowserName(const std::string& name);
bool isPlainPath(const std::string& path);
bool scopedDocumentPath(const std::string& path);
bool browserPath(const std::string& name,std::string& path);
bool isProtectedLicensePath(const std::string& path);
std::time_t readDocumentTimestamp(const std::string& path);
void writeDocumentTimestamp(const std::string& path,std::time_t timestamp);
bool writeAtomicTextFile(const std::string& path,const std::string& value);

bool commitStagedFile(const std::string& path);
bool restoreInterruptedWrite(const std::string& path);
bool sessionClosedCleanly(const std::string& path);

// Report a continuous failure once, on a frame where a notice can be shown.
struct AutosaveWarning
{
    bool failed=false,reported=false;
    void record(bool saved)
    {
        failed=!saved;
        if(saved) reported=false;
    }
    bool take()
    {
        if(!failed || reported) return false;
        reported=true;
        return true;
    }
};
