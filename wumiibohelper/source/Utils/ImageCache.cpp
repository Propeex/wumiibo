#include "ImageCache.hpp"
#include "ImageCatalog.hpp"
#include <3ds.h>
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#include <dirent.h>
#include <set>
#include <map>
#include <algorithm>
namespace Utils::Images {
namespace {
using namespace Updates;
constexpr const char* Receipt="/3ds/wumiibo/images/.verified";
constexpr const char* Marker="/3ds/wumiibo/images/.migration";
constexpr const char* Remote="/3ds/wumiibo/images/.catalog";
constexpr const char* Complete="/3ds/wumiibo/images/.complete-v2";
constexpr const char* OldCia="/3ds/wumiibo/update/program-137/wumiibohelper.cia";
constexpr const char* RollbackCia="/3ds/wumiibo/update/rollback/wumiibohelper.cia";
bool Directory(const char* path){struct stat st{};return mkdir(path,0777)==0||(stat(path,&st)==0&&S_ISDIR(st.st_mode));}
bool Info(const std::string& p,uint64_t size,int64_t& time){
    struct stat st{};if(stat(p.c_str(),&st)!=0||!S_ISREG(st.st_mode)||st.st_size<0||uint64_t(st.st_size)!=size)return false;
    time=st.st_mtime;return true;
}
// One directory traversal; never stat/open/hash every unchanged texture.
bool ListNames(std::set<std::string>& names,const Cancel& cancel){
    DIR* d=opendir(Root);if(!d)return false;
    bool ok=true;
    for(;;){
        if(cancel&&cancel()){ok=false;break;}
        errno=0;auto* e=readdir(d);
        if(!e){if(errno)ok=false;break;}
        const std::string n=e->d_name;
        if(Name(n))names.insert(n);
    }
    if(closedir(d)!=0)ok=false;
    return ok;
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
    // Image data is optional; verify source bytes once and require a
    // successful complete write, rather than re-reading every texture.
    return WriteFile(temp,bytes);
}
}
bool Sync(const Updates::Cancel& cancel,const Updates::Status& status,bool online){
    using namespace Updates;
    if(!MakeDirs()||!Directory(Root))return false;
    std::string bundled,ref,localMark;
    std::vector<Entry> rows;
    if(!ReadFile("romfs:/images.tsv",bundled,256*1024)||!Parse(bundled,ref,rows))return false;
    const auto marker=Digest(bundled);
    // Ordinary boot never walks the image directory. The v1 migration marker
    // is accepted for compatibility; the next explicit check detects gaps.
    if(!online&&((ReadFile(Complete,localMark,128)&&localMark==marker)||
        (ReadFile(Marker,localMark,128)&&localMark==marker)))return true;
    bool channelOk=true;
    std::string expected=marker;
    if(online){
        const std::string meta=std::string(Root)+"/.channel.tmp";
        std::string text;
        DynamicJsonDocument d(2048);
        channelOk=false;
        if(Fetch("https://raw.githubusercontent.com/Propeex/wumiibo/korean-localization/updates/images.json",meta,4096,cancel)&&
            ReadFile(meta,text,4096)&&!deserializeJson(d,text)&&d["schema"].as<int>()==1&&d["version"].is<uint32_t>()){
            const uint32_t v=d["version"].as<uint32_t>();
            const uint64_t size=d["size"].as<uint64_t>();
            const std::string hash=d["sha256"]|"";
            std::string catalog,remoteRef;std::vector<Entry> remoteRows;
            if(v&&size&&size<=256*1024&&ValidHash(hash)){
                if(hash==marker&&size==bundled.size())channelOk=true; // already bundled: zero transfer
                else {
                    bool ok=ReadFile(Remote,catalog,256*1024)&&catalog.size()==size&&Digest(catalog)==hash&&Parse(catalog,remoteRef,remoteRows);
                    const auto tmp=std::string(Remote)+".tmp";
                    if(!ok&&Fetch("https://github.com/Propeex/wumiibo/releases/download/images-v"+std::to_string(v)+"/images.tsv",tmp,size,cancel)&&
                        ReadFile(tmp,catalog,256*1024)&&catalog.size()==size&&Digest(catalog)==hash&&Parse(catalog,remoteRef,remoteRows)){
                        ok=Save(Remote,catalog);
                    }
                    remove(tmp.c_str());
                    if(ok){rows=std::move(remoteRows);ref=remoteRef;expected=hash;channelOk=true;}
                }
            }
        }
        remove(meta.c_str());
        // A failed channel lookup must not revert newer local images to
        // the embedded older catalogue. Program/DB updating may proceed.
        if(!channelOk)return false;
    }
    if(cancel&&cancel())return false;
    std::set<std::string> present;
    if(status)status("이미지 파일 개수 확인 중");
    if(!ListNames(present,cancel))return false;
    // Same expected catalogue and all names present: no individual file
    // operations or receipt rewriting. Count alone cannot detect swaps;
    // comparing names from the SAME readdir pass costs no extra SD calls.
    const bool knownComplete=ReadFile(Complete,localMark,128)&&localMark==expected;
    // v1 is the original, unchanged resource set. Existing names are
    // sufficient even if an earlier interrupted pass lost its receipts.
    struct stat remoteStat{};
    std::string oldRemote;
    const bool original=expected==marker&&marker=="273458f9e65bf09c5e8c71b07c72d0695d74326528e178776d87dac809526254"&&
        (stat(Remote,&remoteStat)!=0||(ReadFile(Remote,oldRemote,256*1024)&&Digest(oldRemote)==marker));
    if((knownComplete||original)&&AllPresent(rows,present)){
        if(!knownComplete)Save(Complete,expected);
        return true;
    }
    auto receipts=LoadReceipts();
    FILE* cia=nullptr;
    bool triedCia=false,changed=false,networkFailed=false;
    size_t done=0,missing=0,downloaded=0,extracted=0;
    for(const auto& e:rows){
        if(cancel&&cancel())break;
        const auto target=std::string(Root)+"/"+e.name,temp=target+".part";
        int64_t stamp=0;
        auto found=receipts.find(e.name);
        const bool exists=present.count(e.name)!=0;
        // Receipts are written only after successful content verification.
        // Trust the previously verified hash while the filename remains.
        if(exists&&(original||(found!=receipts.end()&&found->second.hash==e.hash))){++done;continue;}
        bool ok=exists&&Info(target,e.size,stamp)&&VerifyFile(target,e.size,e.hash,{},cancel);
        if(!ok){
            if(status)status("아미보 이미지 확인 "+std::to_string(done+1)+"/"+std::to_string(rows.size())+"\n추출 "+std::to_string(extracted)+" / 다운로드 "+std::to_string(downloaded));
            if(!triedCia){
                triedCia=true;cia=fopen(OldCia,"rb");
                if(!cia)cia=fopen(RollbackCia,"rb");
            }
            bool ready=Extract(cia,e,temp,cancel);
            if(ready)++extracted;
            else if(online&&!networkFailed&&!(cancel&&cancel())){
                ready=Fetch("https://raw.githubusercontent.com/Propeex/wumiibo/"+ref+"/wumiibohelper/romfs/images/"+e.name,temp,e.size,cancel)&&VerifyFile(temp,e.size,e.hash,{},cancel);
                if(ready)++downloaded;
                else networkFailed=true; // do not repeat hundreds of failing connections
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
        if(ok){receipts[e.name]={e.hash,stamp};changed=true;}
        else {if(receipts.erase(e.name))changed=true;++missing;}
        ++done;
        if(done%32==0&&status)status("아미보 이미지 확인 "+std::to_string(done)+"/"+std::to_string(rows.size()));
    }
    if(cia)fclose(cia);
    const bool saved=!changed||StoreReceipts(receipts);
    const bool complete=done==rows.size()&&missing==0&&saved&&!(cancel&&cancel());
    if(complete){
        if(!Save(Complete,expected))return false;
        // Bundled migration is complete; no work on the next ordinary boot.
        if(expected==marker)Save(Marker,marker);
    }else remove(Complete);
    return complete;
}
}
