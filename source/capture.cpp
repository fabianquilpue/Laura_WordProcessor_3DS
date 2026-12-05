#include "capture.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

namespace {
constexpr int W=400,H=240,PHOTO_W=640,PHOTO_H=480;
constexpr const char* NAMED_DIR="sdmc:/3ds/Laura/Capturas";
constexpr const char* ALBUM_ROOT="sdmc:/DCIM";
bool directory(const std::string& path)
{
    struct stat st{};
    if(mkdir(path.c_str(),0777)!=0 && errno!=EEXIST) return false;
    return stat(path.c_str(),&st)==0 && S_ISDIR(st.st_mode);
}
std::string lower(std::string name)
{
    for(char& c:name) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}
bool validName(const std::string& name)
{
    if(name.size()<5 || name.size()>120 || name.front()=='.' ||
       lower(name.substr(name.size()-4))!=".jpg") return false;
    for(unsigned char c:name)
        if(c<32 || c==127 || c=='/' || c=='\\' || c==':' || c=='*' ||
           c=='?' || c=='"' || c=='<' || c=='>' || c=='|') return false;
    return true;
}
bool exists(const std::string& path)
{
    struct stat st{};
    return stat(path.c_str(),&st)==0;
}
void jpegOutput(void* context,void* data,int size)
{
    auto& out=*static_cast<std::vector<u8>*>(context);
    const auto* bytes=static_cast<const u8*>(data);
    out.insert(out.end(),bytes,bytes+size);
}
bool encode(const std::vector<u8>& pixels,int w,int h,std::vector<u8>& jpeg)
{
    jpeg.clear();
    return stbi_write_jpg_to_func(jpegOutput,&jpeg,w,h,3,pixels.data(),96)!=0 && jpeg.size()>2;
}
// Standard TIFF/Exif tags and a JPEG thumbnail; the caption records the chosen name.
void addExif(std::vector<u8>& jpeg,const std::string& name,const std::vector<u8>& thumbnail)
{
    std::vector<u8> tiff;
    auto u16be=[&](unsigned v){tiff.push_back(v>>8);tiff.push_back(v);};
    auto u32be=[&](unsigned v){tiff.push_back(v>>24);tiff.push_back(v>>16);tiff.push_back(v>>8);tiff.push_back(v);};
    auto patch=[&](size_t p,unsigned v){for(int j=0;j<4;++j)tiff[p+j]=static_cast<u8>(v>>(24-8*j));};
    auto entry=[&](unsigned tag,unsigned type,unsigned count,unsigned value){u16be(tag);u16be(type);u32be(count);u32be(value);};
    tiff.push_back('M');tiff.push_back('M');u16be(42);u32be(8);
    const std::time_t now=std::time(nullptr); char date[20]="2001:01:01 00:00:00";
    if(const std::tm* dt=std::localtime(&now)) std::strftime(date,sizeof(date),"%Y:%m:%d %H:%M:%S",dt);
    const std::string make="Nintendo",model="Nintendo 3DS",software="Laura";
    u16be(8);
    entry(0x0100,4,1,PHOTO_W); entry(0x0101,4,1,PHOTO_H);
    std::array<size_t,5> offsets{};
    const std::array<std::string,5> strings={name,make,model,software,date};
    const unsigned tags[]={0x010e,0x010f,0x0110,0x0131,0x0132};
    for(int i=0;i<5;++i){offsets[i]=tiff.size()+8;entry(tags[i],2,strings[i].size()+1,0);}
    const size_t exifPointer=tiff.size()+8;entry(0x8769,4,1,0);
    const size_t next=tiff.size();u32be(0);
    for(int i=0;i<5;++i)
    {
        patch(offsets[i],tiff.size());
        tiff.insert(tiff.end(),strings[i].begin(),strings[i].end());tiff.push_back(0);
        if(tiff.size()%2)tiff.push_back(0);
    }
    patch(exifPointer,tiff.size());
    u16be(3);entry(0x9000,7,4,0x30323230);entry(0xa002,4,1,PHOTO_W);entry(0xa003,4,1,PHOTO_H);u32be(0);
    if(!thumbnail.empty())
    {
        patch(next,tiff.size());u16be(3);entry(0x0103,3,1,6u<<16);
        const size_t thumbPointer=tiff.size()+8;entry(0x0201,4,1,0);entry(0x0202,4,1,thumbnail.size());u32be(0);
        patch(thumbPointer,tiff.size());tiff.insert(tiff.end(),thumbnail.begin(),thumbnail.end());
    }
    if(tiff.size()+8>65535) return;
    std::vector<u8> segment={0xff,0xe1,static_cast<u8>((tiff.size()+8)>>8),static_cast<u8>(tiff.size()+8),'E','x','i','f',0,0};
    segment.insert(segment.end(),tiff.begin(),tiff.end());
    jpeg.insert(jpeg.begin()+2,segment.begin(),segment.end());
}
enum class WriteResult{OK,Exists,Error};
WriteResult writeNew(const std::string& path,const std::vector<u8>& jpeg)
{
    // O_EXCL: never open an existing file for writing, even on a name race.
    const int fd=open(path.c_str(),O_WRONLY|O_CREAT|O_EXCL,0666);
    if(fd<0) return errno==EEXIST?WriteResult::Exists:WriteResult::Error;
    size_t pos=0;bool ok=true;
    while(pos<jpeg.size())
    {
        const ssize_t n=write(fd,jpeg.data()+pos,jpeg.size()-pos);
        if(n<=0){ok=false;break;}pos+=static_cast<size_t>(n);
    }
    if(close(fd)!=0)ok=false;
    // Do not unlink anything in DCIM, including failed exports.
    return ok?WriteResult::OK:WriteResult::Error;
}
bool writeAlbum(const std::vector<u8>& jpeg)
{
    if(!directory(ALBUM_ROOT)) return false;
    // Reuse native Nintendo folders. A new folder must have a free DCF number,
    // even if a different camera already uses that number with another suffix.
    std::array<bool,1000> used{};
    std::vector<std::string> native;
    DIR* root=opendir(ALBUM_ROOT);
    if(!root)return false;
    while(dirent* item=readdir(root))
    {
        const std::string name=item->d_name;
        if(name.size()!=8 || !std::isdigit(static_cast<unsigned char>(name[0])) ||
           !std::isdigit(static_cast<unsigned char>(name[1])) ||
           !std::isdigit(static_cast<unsigned char>(name[2])))continue;
        const int number=(name[0]-'0')*100+(name[1]-'0')*10+name[2]-'0';
        used[number]=true;
        if(number<100 || lower(name.substr(3,3))!="nin" ||
           !std::isdigit(static_cast<unsigned char>(name[6])) ||
           !std::isdigit(static_cast<unsigned char>(name[7])))continue;
        const std::string path=std::string(ALBUM_ROOT)+"/"+name;
        struct stat st{};
        if(stat(path.c_str(),&st)==0 && S_ISDIR(st.st_mode))native.push_back(path);
    }
    closedir(root);
    std::sort(native.begin(),native.end());
    auto writeIn=[&](const std::string& dir)
    {
        for(int i=1;i<=9999;++i)
        {
            char file[24];std::snprintf(file,sizeof(file),"/HNI_%04d",i);
            const std::string stem=dir+file;
            if(exists(stem+".JPG")||exists(stem+".MPO")||exists(stem+".AVI"))continue;
            const auto result=writeNew(stem+".JPG",jpeg);
            if(result!=WriteResult::Exists)return result;
        }
        return WriteResult::Exists;
    };
    for(auto it=native.rbegin();it!=native.rend();++it)
    {
        const auto result=writeIn(*it);
        if(result!=WriteResult::Exists)return result==WriteResult::OK;
    }
    for(int d=100;d<=999;++d)
    {
        if(used[d])continue;
        char dir[64];std::snprintf(dir,sizeof(dir),"%s/%03dNIN03",ALBUM_ROOT,d);
        // mkdir must succeed exclusively; don't adopt an unexpected path.
        if(mkdir(dir,0777)!=0) { if(errno==EEXIST)continue; return false; }
        const auto result=writeIn(dir);
        if(result!=WriteResult::Exists)return result==WriteResult::OK;
    }
    return false;
}
}

bool Capture_ReadTop(C3D_RenderTarget* target,std::vector<u8>& rgb)
{
    if(!target || target->frameBuf.width!=H || target->frameBuf.height!=W)return false;
    constexpr size_t bytes=W*H*3;
    auto* raw=static_cast<u8*>(linearAlloc(bytes));
    if(!raw)return false;
    C3D_FrameSync();
    GSPGPU_FlushDataCache(raw,bytes);
    C3D_SyncDisplayTransfer(static_cast<u32*>(target->frameBuf.colorBuf),GX_BUFFER_DIM(H,W),
        reinterpret_cast<u32*>(raw),GX_BUFFER_DIM(H,W),target->transferFlags);
    GSPGPU_InvalidateDataCache(raw,bytes);
    rgb.resize(bytes);
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)
    {
        const size_t src=(x*H+(H-1-y))*3,dst=(y*W+x)*3;
        rgb[dst]=raw[src+2];rgb[dst+1]=raw[src+1];rgb[dst+2]=raw[src];
    }
    linearFree(raw);return true;
}

bool Capture_NormalizeName(const char* input,std::string& name)
{
    name=input?input:"";
    while(!name.empty() && std::isspace(static_cast<unsigned char>(name.front())))name.erase(name.begin());
    while(!name.empty() && std::isspace(static_cast<unsigned char>(name.back())))name.pop_back();
    if(name.size()>=4 && lower(name.substr(name.size()-4))==".jpg") name.resize(name.size()-4);
    if(name.empty()||name.back()=='.'||name.back()==' ')return false;
    name+=".JPG";return validName(name);
}
bool Capture_NameExists(const std::string& name)
{
    return validName(name)&&exists(std::string(NAMED_DIR)+"/"+name);
}
CaptureResult Capture_Save(const std::vector<u8>& rgb,const std::string& name)
{
    if(!validName(name)||rgb.size()!=W*H*3||!directory(NAMED_DIR))return CaptureResult::Error;
    if(Capture_NameExists(name))return CaptureResult::Exists;
    std::vector<u8> photo(PHOTO_W*PHOTO_H*3),jpeg,thumbnail(160*120*3),thumbJpeg;
    // Preserve the 5:3 screen aspect ratio with cream letterboxing in the 4:3 camera image.
    for(int y=0;y<PHOTO_H;++y)for(int x=0;x<PHOTO_W;++x)
    {
        auto* dst=&photo[(y*PHOTO_W+x)*3];
        if(y<48||y>=432){dst[0]=247;dst[1]=245;dst[2]=238;}
        else
        {
            const int sx=x*W/PHOTO_W,sy=(y-48)*H/384;
            std::memcpy(dst,&rgb[(sy*W+sx)*3],3);
        }
    }
    for(int y=0;y<120;++y)for(int x=0;x<160;++x)
        std::memcpy(&thumbnail[(y*160+x)*3],&photo[(y*4*PHOTO_W+x*4)*3],3);
    if(!encode(photo,PHOTO_W,PHOTO_H,jpeg))return CaptureResult::Error;
    encode(thumbnail,160,120,thumbJpeg);addExif(jpeg,name,thumbJpeg);
    const auto named=writeNew(std::string(NAMED_DIR)+"/"+name,jpeg);
    if(named==WriteResult::Exists)return CaptureResult::Exists;
    if(named!=WriteResult::OK)return CaptureResult::Error;
    return writeAlbum(jpeg)?CaptureResult::Saved:CaptureResult::AlbumError;
}
