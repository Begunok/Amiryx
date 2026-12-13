#include "src/editor/project_library.h"
#include <cassert>
#include <iostream>

int main(int argc,char** argv) {
    namespace lib=ProjectLibrary;
    namespace fs=std::filesystem;
    fs::path scratch;
    try {
        const auto temporary=fs::temp_directory_path();
        for(int attempt=0;attempt<32;++attempt) {
            auto candidate=temporary/("amiryx-project-list-"+std::to_string(std::random_device{}()));
            if(fs::create_directory(candidate)){scratch=std::move(candidate);break;}
        }
        if(scratch.empty())throw std::runtime_error("Could not create a private test directory");
        const auto root=CanonicalAssetPath(scratch.u8string());
        const auto source=root+u8"/Мой проект", other=root+"/Other", target=root+u8"/Новый проект";
        const auto file=root+"/projects.json";
        fs::create_directories(fs::u8path(source+"/assets"));
        fs::create_directories(fs::u8path(source+"/scripts"));
        fs::create_directory(fs::u8path(other));
        const auto doc=R"({"project":{"directory_format":1},"schema":4,"objects":[]})";
        WriteAssetFileAtomic(source+"/project.lunoryx",doc,std::strlen(doc));
        WriteAssetFileAtomic(source+"/assets/preserved.bin","asset",5);
        WriteAssetFileAtomic(source+"/scripts/preserved.amiryx","script",6);
        auto old=nlohmann::json::array({source,nullptr,source,other}).dump();
        WriteAssetFileAtomic(file,old.data(),old.size());
        assert(lib::ReadList(file)==lib::Paths({source,other}));
        assert(lib::ExistingFolder(source)==source);
        try{lib::ExistingFolder(other);assert(false);}catch(const std::exception&){}
        auto saved=lib::ReplacePath(lib::ReadList(file),"",source);
        assert(saved==lib::Paths({source,other}));
        lib::SaveList(file,lib::ReplacePath(saved,other,""));
        assert(lib::ReadList(file)==lib::Paths({source}));
        assert(fs::is_directory(fs::u8path(other)));
        bool refused=false;
        try{lib::FolderMove(source,other).Rename();}catch(const std::exception&){refused=true;}
        assert(refused && fs::is_directory(fs::u8path(other)));
        assert(lib::ReadList(file)==lib::Paths({source}));
        lib::FolderMove move(source,target);
        move.Rename();
        assert(!fs::exists(fs::u8path(source)));
        assert(AssetExists(target+"/assets/preserved.bin")&&AssetExists(target+"/scripts/preserved.amiryx"));
        move.Rename(true);
        assert(AssetExists(source+"/project.lunoryx")&&!fs::exists(fs::u8path(target)));
        // Retry and replace only the one saved entry after publishing the move.
        move.Rename();
        lib::SaveList(file,lib::ReplacePath(lib::ReadList(file),source,target));
        assert(lib::ReadList(file)==lib::Paths({target}));
        assert(lib::ExistingFolder(target)==target);
#ifndef _WIN32
        fs::create_directory_symlink(fs::u8path(target),fs::u8path(source));
        refused=false;
        try{lib::FolderMove(source,root+"/do-not-move").Rename();}catch(const std::exception&){refused=true;}
        assert(refused && fs::is_symlink(fs::u8path(source)));
#endif
        assert(lib::IsUnder(target+"/child",target) && !lib::IsUnder(target+"ish",target));
        // Optional real second-volume fixture. The caller supplies a newly
        // created scratch directory; nothing outside its unused child moves.
        if(argc==2) {
            const auto otherVolume=CanonicalAssetPath(argv[1]);
            if(!fs::is_directory(fs::u8path(otherVolume))||!fs::is_empty(fs::u8path(otherVolume)))
                throw std::runtime_error("Expected an empty second-volume scratch directory");
#ifndef _WIN32
            struct stat left{},right{};
            if(stat(target.c_str(),&left)!=0 || stat(otherVolume.c_str(),&right)!=0 || left.st_dev==right.st_dev)
                throw std::runtime_error("Scratch directories must be on distinct mounts");
#endif
            const auto copy=otherVolume+"/cross-volume-project";
            bool crossVolumeRefused=false;
            try{lib::FolderMove(target,copy).Rename();}catch(const std::exception&){crossVolumeRefused=true;}
            assert(crossVolumeRefused&&!fs::exists(fs::u8path(copy)));
            assert(lib::ReadList(file)==lib::Paths({target}));
            const auto originalAssets=ReadAssetFile(target+"/assets/preserved.bin");
            const auto originalScript=ReadAssetFile(target+"/scripts/preserved.amiryx");
            fs::copy(fs::u8path(target),fs::u8path(copy),fs::copy_options::recursive);
            assert(lib::ExistingFolder(copy)==copy);
            lib::SaveList(file,lib::ReplacePath(lib::ReadList(file),target,copy));
            assert(lib::ReadList(file)==lib::Paths({copy}));
            for(const auto& folder:{target,copy}) {
                assert(ReadAssetFile(folder+"/assets/preserved.bin")==originalAssets);
                assert(ReadAssetFile(folder+"/scripts/preserved.amiryx")==originalScript);
            }
            std::cout<<"PASS: cross-volume move refused without mutation; manual copy and reconnect preserve both trees\n";
        }
        std::cout<<"PASS: legacy list, persistent add/remove/relink, shared asset/script moves, no overwrite, rollback\n";
    }catch(const std::exception& error) {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
    ConfinedAssetPolicies().clear();
    AssetRootAnchors().clear();
    fs::remove_all(scratch);
}
