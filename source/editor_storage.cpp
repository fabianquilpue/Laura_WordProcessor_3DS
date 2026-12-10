#include "editor_storage.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>

bool ensureDocumentDirectory()
{
    mkdir("sdmc:/3ds",0777);
    mkdir(DOCUMENT_DIRECTORY,0777);
    struct stat st;
    return stat(DOCUMENT_DIRECTORY,&st)==0 && S_ISDIR(st.st_mode);
}

bool safeBrowserName(const std::string& name)
{
    if(name.size()<=4 || name.size()>255 || name.front()=='.') return false;
    for(unsigned char ch:name)
        if(ch<32 || ch==127 || ch=='/' || ch=='\\' || ch==':' ||
           ch=='*' || ch=='?' || ch=='"' || ch=='<' || ch=='>' || ch=='|') return false;
    std::string ext=name.substr(name.size()-4);
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    return ext==".rtf" || ext==".txt";
}

bool isPlainPath(const std::string& path)
{
    if(path.size()<4) return false;
    std::string ext=path.substr(path.size()-4);
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    return ext==".txt";
}

bool scopedDocumentPath(const std::string& path)
{
    const std::string prefix=std::string(DOCUMENT_DIRECTORY)+"/";
    return path.compare(0,prefix.size(),prefix)==0 && safeBrowserName(path.substr(prefix.size()));
}

bool browserPath(const std::string& name,std::string& path)
{
    if(!safeBrowserName(name)) return false;
    path=std::string(DOCUMENT_DIRECTORY)+"/"+name;
    struct stat info{};
    return stat(path.c_str(),&info)==0 && S_ISREG(info.st_mode);
}

bool isProtectedLicensePath(const std::string& path)
{
    std::string filename=path.substr(path.find_last_of("/\\")+1);
    std::transform(filename.begin(),filename.end(),filename.begin(),
        [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
    return filename=="license.rtf";
}

std::time_t readDocumentTimestamp(const std::string& path)
{
    struct stat info{};
    if(stat(path.c_str(),&info)==0)
    {
        if(info.st_mtime>0) return info.st_mtime;
        if(info.st_ctime>0) return info.st_ctime;
    }

    // Algunas combinaciones de FAT/libctru no exponen st_mtime de forma
    // consistente. Laura conserva una copia persistente de la fecha.
    const std::string metadataPath=path+".laura-meta";
    FILE* metadata=std::fopen(metadataPath.c_str(),"rb");
    if(metadata)
    {
        long long stored=0;
        const bool valid=std::fscanf(metadata,"%lld",&stored)==1 && stored>0;
        std::fclose(metadata);
        if(valid) return static_cast<std::time_t>(stored);
    }
    return 0;
}

void writeDocumentTimestamp(const std::string& path,std::time_t timestamp)
{
    if(timestamp<=0) return;
    const std::string metadataPath=path+".laura-meta";
    FILE* metadata=std::fopen(metadataPath.c_str(),"wb");
    if(!metadata) return;
    std::fprintf(metadata,"%lld\n",static_cast<long long>(timestamp));
    std::fclose(metadata);
}

bool writeAtomicTextFile(const std::string& path,const std::string& value)
{
    const std::string temporary=path+".tmp";
    FILE* file=std::fopen(temporary.c_str(),"wb");
    if(!file) return false;
    const std::size_t written=value.empty()?0:std::fwrite(value.data(),1,value.size(),file);
    const int closeResult=std::fclose(file);
    if(written!=value.size() || closeResult!=0)
    {
        std::remove(temporary.c_str());
        return false;
    }
    std::remove(path.c_str());
    if(std::rename(temporary.c_str(),path.c_str())!=0)
    {
        std::remove(temporary.c_str());
        return false;
    }
    return true;
}
