#include "ImageCache.hpp"
#include "ImageCatalog.hpp"
#include <3ds.h>
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#include <map>
#include <algorithm>
namespace Utils::Images {
namespace {
using namespace Updates;
constexpr const char* Receipt="/3ds/wumiibo/images/.verified";
constexpr const char* Marker="/3ds/wumiibo/images/.migration";
constexpr const char* Remote="/3ds/wumiibo/images/.catalog";
constexpr const char* OldCia="/3ds/wumiibo/update/program-137/wumiibohelper.cia";
constexpr const char* RollbackCia="/3ds/wumiibo/update/rollback/wumiibohelper.cia";
bool Directory(const char* path){struct stat st{};return mkdir(path,0777)==0||(stat(path,&st)==0&&S_ISDIR(st.st_mode));}
bool Info(const std::string& p,uint64_t size,int64_t& time){
    struct stat st{};if(stat(p.c_str(),&st)!=0||!S_ISREG(st.st_mode)||st.st_size<0||uint64_t(st.st_size)!=size)return false;
    time=st.st_mtime;return true;
}
struct ReceiptRow {std::string hash;int64_t time=0;};
using Receipts=std::map<std::string,ReceiptRow>;
Receipts LoadReceipts(){
    std::string text;Receipts result;
    if(!ReadFile(Receipt,text,256*1024))return result;
    std::istringstream in(text);std::string name;ReceiptRow r;
    while(in>>name>>r.hash>>r.time){if(Name(name)&&Hex(r.hash,64))result[name]=r;if(result.size()>2048)return {};}
    return result;
}
bool Save(const std::string& path,const std::string& text){
    const auto tmp=path+".tmp";if(!WriteFile(tmp,text))return false;
    if(remove(path.c_str())!=0&&errno!=ENOENT){remove(tmp.c_str());return false;}
    return rename(tmp.c_str(),path.c_str())==0;
}
bool StoreReceipts(const Receipts& rows){
    std::string text;for(const auto& p:rows)text+=p.first+" "+p.second.hash+" "+std::to_string(p.second.time)+"\n";
    return Save(Receipt,text);
}
bool Extract(FILE* cia,const Entry& e,const std::string& temp,const Cancel& cancel){
    if(!cia||!e.offset||(cancel&&cancel())||fseek(cia,static_cast<long>(e.offset),SEEK_SET)!=0)return false;
    std::string bytes;bytes.resize(e.size);
    if(fread(bytes.data(),1,bytes.size(),cia)!=bytes.size()||Digest(bytes)!=e.hash)return false;
    return WriteFile(temp,bytes)&&VerifyFile(temp,e.size,e.hash,{},cancel);
}
}
bool Sync(const Updates::Cancel& cancel,const Updates::Status& status,bool online){
    using namespace Updates;
    if(!MakeDirs()||!Directory(Root))return false;
    std::string bundled,ref,localMark;
    std::vector<Entry> rows;
    if(!ReadFile("romfs:/images.tsv",bundled,256*1024)||!Parse(bundled,ref,rows))return false;
    const auto marker=Digest(bundled);
    if(!online&&ReadFile(Marker,localMark,128)&&localMark==marker)return true;
    // Network only during explicit program/DB update. A cached catalogue
    // can be reused without retrieving every image.
    if(online){
        const std::string meta=std::string(Root)+"/.channel.tmp";
        std::string text;
        DynamicJsonDocument d(2048);
        if(Fetch("https://raw.githubusercontent.com/Propeex/wumiibo/korean-localization/updates/images.json",meta,4096,cancel)&&
            ReadFile(meta,text,4096)&&!deserializeJson(d,text)&&d["schema"].as<int>()==1&&d["version"].is<uint32_t>()){
            const uint32_t v=d["version"].as<uint32_t>();
            const uint64_t size=d["size"].as<uint64_t>();
            const std::string hash=d["sha256"]|"";
            std::string catalog,remoteRef;std::vector<Entry> remoteRows;
            if(v&&size&&size<=256*1024&&ValidHash(hash)){
                bool ok=VerifyFile(Remote,size,hash,{},cancel);
                const auto tmp=std::string(Remote)+".tmp";
                if(!ok&&Fetch("https://github.com/Propeex/wumiibo/releases/download/images-v"+std::to_string(v)+"/images.tsv",tmp,size,cancel)&&VerifyFile(tmp,size,hash,{},cancel)&&ReadFile(tmp,catalog,256*1024)&&Parse(catalog,remoteRef,remoteRows)){
                    ok=Save(Remote,catalog);
                }
                remove(tmp.c_str());
                if(ok&&ReadFile(Remote,catalog,256*1024)&&Parse(catalog,remoteRef,remoteRows)){rows=std::move(remoteRows);ref=remoteRef;}
            }
        }
        remove(meta.c_str());
    }
    if(cancel&&cancel())return false;
    auto receipts=LoadReceipts();
    FILE* cia=fopen(OldCia,"rb");
    if(!cia)cia=fopen(RollbackCia,"rb");
    size_t done=0,missing=0,downloaded=0,extracted=0;
    for(const auto& e:rows){
        if(cancel&&cancel())break;
        const auto target=std::string(Root)+"/"+e.name,temp=target+".part";
        int64_t stamp=0;
        auto found=receipts.find(e.name);
        bool ok=Info(target,e.size,stamp)&&found!=receipts.end()&&found->second.hash==e.hash&&found->second.time==stamp;
        if(!ok&&Info(target,e.size,stamp))ok=VerifyFile(target,e.size,e.hash,{},cancel);
        if(!ok){
            if(status)status("아미보 이미지 확인 "+std::to_string(done+1)+"/"+std::to_string(rows.size())+"\n추출 "+std::to_string(extracted)+" / 다운로드 "+std::to_string(downloaded));
            bool ready=Extract(cia,e,temp,cancel);
            if(ready)++extracted;
            else if(online&&!(cancel&&cancel())){
                ready=Fetch("https://raw.githubusercontent.com/Propeex/wumiibo/"+ref+"/wumiibohelper/romfs/images/"+e.name,temp,e.size,cancel)&&VerifyFile(temp,e.size,e.hash,{},cancel);
                if(ready)++downloaded;
            }
            if(ready){
                // A verified replacement is ready; keep the previous image
                // unless the new bytes have been checked.
                auto previous=target+".old";
                remove(previous.c_str());
                struct stat st{};bool exists=stat(target.c_str(),&st)==0;
                if(!exists||rename(target.c_str(),previous.c_str())==0){
                    if(rename(temp.c_str(),target.c_str())==0){remove(previous.c_str());ok=Info(target,e.size,stamp);}
                    else if(exists)rename(previous.c_str(),target.c_str());
                }
            }
            remove(temp.c_str());
        }
        if(ok&&Info(target,e.size,stamp))receipts[e.name]={e.hash,stamp};
        else {receipts.erase(e.name);++missing;}
        ++done;
        if(done%32==0&&status)status("아미보 이미지 확인 "+std::to_string(done)+"/"+std::to_string(rows.size()));
    }
    if(cia)fclose(cia);
    const bool saved=StoreReceipts(receipts);
    // No repeated full migration at normal boot; explicit updates repair
    // missing images and stale receipts. Never mark a cancelled pass.
    if(!online&&done==rows.size()&&saved)Save(Marker,marker);
    return done==rows.size()&&missing==0&&saved;
}
}
