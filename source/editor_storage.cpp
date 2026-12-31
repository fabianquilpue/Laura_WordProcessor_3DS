#include "editor_storage.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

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

// The caller has already checked both the write and the close of path.tmp.
static bool commitStagedFile(const std::string& path)
{
    const std::string temporary=path+".tmp";
    const std::string backup=path+".bak";
    struct stat info{};
    const bool exists=stat(path.c_str(),&info)==0;
    if((exists && !S_ISREG(info.st_mode)) || (!exists && errno!=ENOENT))
    {
        std::remove(temporary.c_str());
        return false;
    }
    // Prefer a single rename. Some FAT implementations require a vacant target.
    if(std::rename(temporary.c_str(),path.c_str())==0) return true;
    if(exists && stat(backup.c_str(),&info)!=0 && errno==ENOENT &&
       std::rename(path.c_str(),backup.c_str())==0)
    {
        if(std::rename(temporary.c_str(),path.c_str())==0)
        {
            std::remove(backup.c_str());
            return true;
        }
        // If rollback also fails, leave the last good copy in place as .bak.
        std::rename(backup.c_str(),path.c_str());
    }
    std::remove(temporary.c_str());
    return false;
}

static bool writeAndClose(FILE* file,const std::string& value)
{
    const auto written=value.empty()?0:std::fwrite(value.data(),1,value.size(),file);
    return std::fclose(file)==0 && written==value.size();
}

bool createExclusiveTextFile(const std::string& path,const std::string& value)
{
    const int fd=open(path.c_str(),O_WRONLY|O_CREAT|O_EXCL,0666);
    if(fd<0) return false;
    FILE* file=fdopen(fd,"wb");
    if(!file) close(fd);
    else if(writeAndClose(file,value)) return true;
    std::remove(path.c_str());
    return false;
}

AtomicWriteResult saveAtomicTextFile(const std::string& path,const std::string& value)
{
    const std::string temporary=path+".tmp";
    FILE* file=std::fopen(temporary.c_str(),"wb");
    if(!file) return AtomicWriteResult::CreateFailed;
    if(!writeAndClose(file,value))
    {
        std::remove(temporary.c_str());
        return AtomicWriteResult::WriteFailed;
    }
    return commitStagedFile(path)?AtomicWriteResult::Saved:AtomicWriteResult::ReplaceFailed;
}

// Only for Laura's own recovery files. Never promote an incomplete .tmp.
bool restoreInterruptedWrite(const std::string& path)
{
    const std::string backup=path+".bak";
    struct stat info{};
    if(stat(path.c_str(),&info)==0)
    {
        if(!S_ISREG(info.st_mode)) return false;
        if(stat(backup.c_str(),&info)==0 && S_ISREG(info.st_mode))
            std::remove(backup.c_str());
        return true;
    }
    if(errno!=ENOENT || stat(backup.c_str(),&info)!=0 || !S_ISREG(info.st_mode)) return false;
    return std::rename(backup.c_str(),path.c_str())==0;
}

bool sessionClosedCleanly(const std::string& path)
{
    FILE* file=std::fopen(path.c_str(),"rb");
    if(!file) return false;
    char state[7];
    const auto count=std::fread(state,1,sizeof(state),file);
    const bool closed=!std::ferror(file) && count==6 && std::string(state,count)=="CLOSED";
    return std::fclose(file)==0 && closed;
}
