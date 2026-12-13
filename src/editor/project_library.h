#pragma once
#include <filesystem>
#include <nlohmann/json.hpp>
#include "src/io/asset_io.h"
#include "src/io/json_budget.h"
#ifdef __linux__
#include <sys/syscall.h>
#endif

// Stored in the existing SDL profile; the old projects.json array is still
// readable without migration and a removable drive may be offline at startup.
namespace ProjectLibrary {
namespace FS=std::filesystem;
using Paths=std::vector<std::string>;
constexpr size_t MaxPaths=128, MaxPath=8192, MaxListBytes=2*1024*1024;
inline std::string ValidatePath(const std::string& path) {
    if(path.size()>=MaxPath)throw std::runtime_error("Project path is too long");
    CheckLocalAssetPath(path);
    return AbsoluteAssetPath(path);
}
inline bool IsUnder(const std::string& candidate,const std::string& base) {
    if(candidate.empty()||base.empty())return false;
#ifdef _WIN32
    // Windows comparison must include non-ASCII case variants.
    auto equal=[](const std::string& a,const std::string& b) {
        if(a.empty()||b.empty())return a==b;
        auto left=WidePath(a),right=WidePath(b);
        return CompareStringOrdinal(left.data(),int(left.size()),right.data(),int(right.size()),TRUE)==CSTR_EQUAL;
    };
    size_t a=0,b=0;
    while(b<base.size()) {
        size_t c=candidate.find('/',a),d=base.find('/',b);
        if(!equal(candidate.substr(a,c==std::string::npos?c:c-a),
                  base.substr(b,d==std::string::npos?d:d-b)))return false;
        if(d==std::string::npos)return true;
        if(c==std::string::npos)return false;
        a=c+1;b=d+1;
    }
    return true;
#else
    const auto prefix=base+(base.back()=='/'?"":"/");
    return candidate==base||candidate.compare(0,prefix.size(),prefix)==0;
#endif
}
inline bool SamePath(const std::string& a,const std::string& b) {
    return IsUnder(a,b)&&IsUnder(b,a);
}
inline Paths ReadList(const std::string& file) {
    if(!FS::exists(FS::u8path(file)))return {};
    auto bytes=ReadAssetFile(file,MaxListBytes);
    CheckJsonBudget(bytes.begin(),bytes.end());
    auto list=nlohmann::json::parse(bytes);
    if(!list.is_array()||list.size()>MaxPaths)throw std::runtime_error("Invalid project list");
    Paths result;
    for(const auto& item:list) {
        if(!item.is_string())continue;
        try {
            auto raw=item.get<std::string>();
            if(!AbsolutePath(raw))continue;
            auto path=ValidatePath(raw);
            if(std::none_of(result.begin(),result.end(),[&](const auto& p){return SamePath(path,p);}))
                result.push_back(std::move(path));
        }catch(const std::exception&){}
    }
    return result;
}
inline Paths ReplacePath(Paths paths,const std::string& old,const std::string& replacement) {
    auto at=paths.end();
    if(!old.empty())at=std::find_if(paths.begin(),paths.end(),[&](const auto& p){return SamePath(p,old);});
    if(at!=paths.end()) {
        if(replacement.empty()){paths.erase(at);return paths;}
        *at=replacement;
        auto index=size_t(at-paths.begin());
        for(size_t i=paths.size();i-- >0;) {
            if(i!=index && SamePath(paths[i],replacement)) {
                paths.erase(paths.begin()+i);
                if(i<index)--index;
            }
        }
    }else if(!replacement.empty() && std::none_of(paths.begin(),paths.end(),[&](const auto& p){return SamePath(p,replacement);})) {
        if(paths.size()>=MaxPaths)throw std::runtime_error("Project list is full");
        paths.insert(paths.begin(),replacement);
    }
    return paths;
}
inline void SaveList(const std::string& file,const Paths& paths) {
    if(file.empty())throw std::runtime_error("Project list settings folder is unavailable");
    const auto json=nlohmann::json(paths).dump();
    WriteAssetFileAtomic(file,json.data(),json.size());
}
inline std::string ExistingFolder(const std::string& input) {
    auto root=CanonicalAssetPath(ValidatePath(input));
    AssetDirectoryAnchor pinned(root);
    const auto manifest=root+(root.back()=='/'?"":"/")+"project.lunoryx";
    if(!FS::is_regular_file(FS::symlink_status(FS::u8path(manifest))) ||
       !SamePath(CanonicalAssetPath(manifest),manifest))throw std::runtime_error("Expected a plain project manifest");
    auto data=ReadAssetFile(manifest,32*1024*1024);
    CheckJsonBudget(data.begin(),data.end());
    auto doc=nlohmann::json::parse(data);
    if(!doc.is_object()||!doc.contains("project")||!doc["project"].is_object()||
       !doc["project"].contains("directory_format")||doc["project"]["directory_format"]!=1||
       !doc.contains("schema")||!doc["schema"].is_number_integer()||
       !doc.contains("objects")||!doc["objects"].is_array())
        throw std::runtime_error("Not an Amiryx project folder");
    return root;
}
// Hold the parent directory objects for both the forward move and rollback.
struct FolderMove {
    std::string Source,Target,SourceName,TargetName;
    AssetDirectoryAnchor From,To;
    explicit FolderMove(const std::string& source,const std::string& target)
        :Source(source),Target(target),
         SourceName(Source.substr(Source.find_last_of('/')+1)),
         TargetName(Target.substr(Target.find_last_of('/')+1)),
         From(PathDirectory(Source)),To(PathDirectory(Target)) {
        if(SourceName.empty()||TargetName.empty())throw std::runtime_error("Expected named project folders");
    }
    void Rename(bool undo=false) const {
        const auto& from=undo?To:From;
        const auto& to=undo?From:To;
        const auto& oldName=undo?TargetName:SourceName;
        const auto& newName=undo?SourceName:TargetName;
#ifdef _WIN32
        HANDLE file=RelativeWindowsOpen(from.Handles.back(),oldName,
            DELETE|FILE_READ_ATTRIBUTES,1,1);
        if(file==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot open folder for move");
        auto held=WindowsHandleLease(file);
        BY_HANDLE_FILE_INFORMATION info{};
        if(!GetFileInformationByHandle(file,&info)||(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))
            throw std::runtime_error("Cannot move a reparse folder");
        const auto name=WidePath(newName);
        std::vector<unsigned char> bytes(offsetof(FILE_RENAME_INFO,FileName)+name.size()*sizeof(wchar_t));
        auto* rename=reinterpret_cast<FILE_RENAME_INFO*>(bytes.data());
        rename->ReplaceIfExists=FALSE;
        rename->RootDirectory=to.Handles.back();
        rename->FileNameLength=DWORD(name.size()*sizeof(wchar_t));
        std::memcpy(rename->FileName,name.data(),rename->FileNameLength);
        if(!RenameWindowsHandle(file,rename,DWORD(bytes.size()))) {
            auto error=GetLastError();
            throw std::runtime_error("Folder must be on the same disk and new name must be free (Windows "+
                                     std::to_string(error)+")");
        }
#else
        struct stat st{};
        if(fstatat(from.Descriptor,oldName.c_str(),&st,AT_SYMLINK_NOFOLLOW)!=0||!S_ISDIR(st.st_mode))
            throw std::runtime_error("Source is not a plain directory");
        int renamed=-1;
#if defined(__linux__) && defined(SYS_renameat2)
        // RENAME_NOREPLACE: unlike ordinary rename, reject an empty target dir.
        renamed=int(syscall(SYS_renameat2,from.Descriptor,oldName.c_str(),to.Descriptor,newName.c_str(),1u));
#elif defined(__APPLE__)
        renamed=renameatx_np(from.Descriptor,oldName.c_str(),to.Descriptor,newName.c_str(),RENAME_EXCL);
#else
        errno=ENOTSUP;
#endif
        if(renamed!=0)throw std::runtime_error("Cannot move without replacement: "+std::string(std::strerror(errno)));
#endif
    }
};
}
