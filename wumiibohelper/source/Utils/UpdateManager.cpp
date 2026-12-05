#include "UpdateManager.hpp"
#include "ProgramTransaction.hpp"
#include "UpdateEta.hpp"
#include <3ds.h>
#include <curl/curl.h>
#include <mbedtls/sha256.h>
#include <mbedtls/version.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <malloc.h>
#include <sys/stat.h>
#include <algorithm>
#include <new>
#include <memory>
#include <set>
namespace Utils::Updates {
namespace {
struct Sha {
    mbedtls_sha256_context ctx;
    bool ok;
    Sha(){mbedtls_sha256_init(&ctx);
#if MBEDTLS_VERSION_MAJOR >= 3
        ok=mbedtls_sha256_starts(&ctx,0)==0;
#else
        ok=mbedtls_sha256_starts_ret(&ctx,0)==0;
#endif
    }
    ~Sha(){mbedtls_sha256_free(&ctx);}
    void Add(const void* p,size_t n){
#if MBEDTLS_VERSION_MAJOR >= 3
        ok=ok&&mbedtls_sha256_update(&ctx,static_cast<const unsigned char*>(p),n)==0;
#else
        ok=ok&&mbedtls_sha256_update_ret(&ctx,static_cast<const unsigned char*>(p),n)==0;
#endif
    }
    std::string Finish(){
        unsigned char h[32]{};
#if MBEDTLS_VERSION_MAJOR >= 3
        ok=ok&&mbedtls_sha256_finish(&ctx,h)==0;
#else
        ok=ok&&mbedtls_sha256_finish_ret(&ctx,h)==0;
#endif
        if(!ok)return {};
        char out[65]{};for(int i=0;i<32;++i)snprintf(out+i*2,3,"%02x",h[i]);
        return out;
    }
};
bool Dir(const std::string& p){if(mkdir(p.c_str(),0777)==0)return true;struct stat st{};return stat(p.c_str(),&st)==0&&S_ISDIR(st.st_mode);}
std::string Slot(int slot){return std::string(kRoot)+"/db-"+std::to_string(slot)+".slot";}
bool ReadSlot(int i,std::string& data){
    std::string envelope;
    if(!ReadFile(Slot(i),envelope,kDbMax+65)||envelope.size()<66||envelope[64]!='\n')return false;
    auto hash=envelope.substr(0,64);data=envelope.substr(65);
    return ValidHash(hash)&&Digest(data)==hash;
}
struct Socket {
    void* buf=nullptr;bool net=false,curl=false;
    Socket(){
        buf=memalign(0x1000,0x100000);
        if(buf&&R_SUCCEEDED(socInit(static_cast<u32*>(buf),0x100000))){
            net=true;curl=curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
        }
    }
    ~Socket(){if(curl)curl_global_cleanup();if(net)socExit();free(buf);}
};
// Stage-local progress only: network, SD copy, hash verification and AM
// installation have different speeds; do not combine them into a false global ETA.
Progress Phase(const Status& status,const std::string& label,uint64_t total){
    return [status,label,total,eta=UpdateEta(0),start=uint64_t(0),last=uint64_t(0),shown=false,finished=false](uint64_t done) mutable {
        if(!status||finished)return;
        const uint64_t now=osGetTime();
        done=std::min(done,total);
        if(!shown){start=last=now;eta=UpdateEta(now,done);}
        eta.Observe(now,done);
        if(shown&&now>=last&&now-last<750&&done<total)return;
        shown=true;last=now;finished=done==total;
        const unsigned pct=total?unsigned(done*100/total):0;
        char size[100]{};
        if(total>=1024*1024)snprintf(size,sizeof(size),"%llu.%02llu / %llu.%02llu MB (%u%%)",
            (unsigned long long)(done/1048576),(unsigned long long)((done%1048576)*100/1048576),
            (unsigned long long)(total/1048576),(unsigned long long)((total%1048576)*100/1048576),pct);
        else snprintf(size,sizeof(size),"%llu / %llu KB (%u%%)",
            (unsigned long long)(done/1024),(unsigned long long)((total+1023)/1024),pct);
        const auto elapsed=now>=start?(now-start)/1000:0;
        std::string msg=label+"\n"+size+"\n";
        if(done==total)msg+="마무리 중";
        else if(eta.Stalled(now))msg+="처리 대기 중";
        else if(!eta.Ready(now))msg+="남은 시간 계산 중";
        else {
            const auto sec=eta.Seconds(total,done);
            msg+="남은 시간 약 "+std::to_string(sec/60)+"분 "+std::to_string(sec%60)+"초";
            msg+="\n속도 약 "+std::to_string(eta.KibPerSecond())+" KB/s";
        }
        msg+="\n경과 "+std::to_string(elapsed/60)+"분 "+std::to_string(elapsed%60)+"초";
        status(msg);
    };
}
struct Sink {FILE* f;uint64_t max,written=0;const Cancel* cancel;const Progress* progress;uint64_t start=0;long response=0;bool rangeOk=false;};
size_t HeaderNet(char* p,size_t a,size_t b,void* arg){
    auto& s=*static_cast<Sink*>(arg);
    if(a&&b>SIZE_MAX/a)return 0;
    const size_t n=a*b;
    std::string line(p,n);
    if(line.rfind("HTTP/",0)==0){
        auto space=line.find(' ');
        s.response=space==std::string::npos?0:strtol(line.c_str()+space+1,nullptr,10);
        s.rangeOk=false;
    }else if(s.start&&line.size()>=14){
        std::string prefix=line.substr(0,14);
        for(auto& ch:prefix)if(ch>='A'&&ch<='Z')ch+=32;
        if(prefix=="content-range:"){
            unsigned long long first=0,last=0,total=0;
            s.rangeOk=sscanf(line.c_str()+14," bytes %llu-%llu/%llu",&first,&last,&total)==3&&
                first==s.start&&total==s.max&&last==total-1&&first<=last;
        }
    }
    return n;
}
size_t WriteNet(char* p,size_t a,size_t b,void* arg){
    auto& s=*static_cast<Sink*>(arg);
    if(a&&b>SIZE_MAX/a)return 0;size_t n=a*b;
    if((s.cancel&&*s.cancel&&(*s.cancel)())||n>s.max-s.written)return 0;
    if(s.start&&(s.response!=206||!s.rangeOk))return 0;
    if(!s.start&&s.response!=200)return 0;
    size_t w=fwrite(p,1,n,s.f);s.written+=w;return w;
}
int Transfer(void* arg,curl_off_t,curl_off_t,curl_off_t,curl_off_t){
    auto& s=*static_cast<Sink*>(arg);
    if(s.cancel&&*s.cancel&&(*s.cancel)())return 1;
    if(s.progress&&*s.progress)(*s.progress)(s.written);
    return 0;
}
}
std::string Digest(const std::string& data){Sha s;s.Add(data.data(),data.size());return s.Finish();}
bool ValidHash(const std::string& h){return h.size()==64&&h.find_first_not_of("0123456789abcdef")==std::string::npos;}
bool ReadFile(const std::string& path,std::string& data,size_t max){
    FILE* f=fopen(path.c_str(),"rb");if(!f)return false;
    bool ok=fseek(f,0,SEEK_END)==0;long n=ok?ftell(f):-1;
    ok=ok&&n>=0&&uint64_t(n)<=max&&fseek(f,0,SEEK_SET)==0;
    if(ok){data.resize(n);ok=fread(data.data(),1,data.size(),f)==data.size();}
    if(fclose(f)!=0)ok=false;if(!ok)data.clear();return ok;
}
bool WriteFile(const std::string& path,const std::string& data){
    FILE* f=fopen(path.c_str(),"wb");if(!f)return false;
    bool ok=fwrite(data.data(),1,data.size(),f)==data.size();
    if(fflush(f)!=0)ok=false;if(fclose(f)!=0)ok=false;
    return ok;
}
bool MakeDirs(){return Dir("/3ds")&&Dir("/3ds/wumiibo")&&Dir(kRoot);}
// Large sequential reads reduce SD/FS IPC overhead. Heap allocation avoids
// enlarging the worker stack. Fall back to 4 KiB if memory is constrained.
namespace {
constexpr size_t kIoChunk=64*1024;
bool ExactSize(const std::string& path,uint64_t size){
    struct stat st{};
    return stat(path.c_str(),&st)==0&&S_ISREG(st.st_mode)&&st.st_size>=0&&uint64_t(st.st_size)==size;
}
}
bool FileDigest(const std::string& path,std::string& hash,uint64_t& size,const Progress& progress,const Cancel& cancel){
    FILE* f=fopen(path.c_str(),"rb");if(!f)return false;
    std::unique_ptr<unsigned char[]> heap(new(std::nothrow) unsigned char[kIoChunk]);
    unsigned char small[4096];auto* buf=heap?heap.get():small;
    const size_t cap=heap?kIoChunk:sizeof(small);
    Sha h;size=0;bool ok=true;if(progress)progress(0);
    for(;;){
        if(cancel&&cancel()){ok=false;break;}
        size_t n=fread(buf,1,cap,f);
        if(n){h.Add(buf,n);size+=n;if(progress)progress(size);}
        if(n<cap)break;
    }
    if(ferror(f))ok=false;if(fclose(f)!=0)ok=false;
    hash=ok?h.Finish():std::string();return ok&&ValidHash(hash);
}
bool VerifyFile(const std::string& path,uint64_t size,const std::string& hash,const Progress& progress,const Cancel& cancel){
    if(!ExactSize(path,size))return false;
    std::string actual;uint64_t n=0;return ValidHash(hash)&&FileDigest(path,actual,n,progress,cancel)&&n==size&&actual==hash;
}
bool CopyVerified(const std::string& from,const std::string& to,const std::string& hash,uint64_t size,const Progress& copy,const Progress& verify,const Cancel& cancel){
    if(from==to)return VerifyFile(from,size,hash,verify,cancel);
    if(!ExactSize(from,size)||!ValidHash(hash)||(cancel&&cancel()))return false;
    FILE* in=fopen(from.c_str(),"rb");if(!in)return false;
    FILE* out=fopen(to.c_str(),"wb");if(!out){fclose(in);return false;}
    std::unique_ptr<unsigned char[]> heap(new(std::nothrow) unsigned char[kIoChunk]);
    unsigned char small[4096];auto* buf=heap?heap.get():small;
    const size_t cap=heap?kIoChunk:sizeof(small);
    bool ok=true;uint64_t total=0;if(copy)copy(0);
    for(;;){
        if(cancel&&cancel()){ok=false;break;}
        size_t n=fread(buf,1,cap,in);
        if(n){total+=n;if(total>size||fwrite(buf,1,n,out)!=n){ok=false;break;}if(copy)copy(total);}
        if(n<cap)break;
    }
    if(ferror(in))ok=false;if(fclose(in)!=0)ok=false;
    if(fflush(out)!=0)ok=false;if(fclose(out)!=0)ok=false;
    heap.reset();
    // Validate the actual on-disk destination against the expected release
    // hash. This also verifies the source bytes without a separate read.
    return ok&&total==size&&VerifyFile(to,size,hash,verify,cancel);
}
bool Fetch(const std::string& url,const std::string& path,uint64_t max,const Cancel& cancel,const Progress& progress,std::string* error,bool resume){
    if(error)error->clear();
    auto fail=[&](const std::string& msg){if(error)*error=msg;return false;};
    if(url.rfind("https://raw.githubusercontent.com/Propeex/wumiibo/",0)!=0&&
       url.rfind("https://github.com/Propeex/wumiibo/releases/download/",0)!=0)return fail("허용되지 않은 URL");
    resume=resume&&max>0&&url.rfind("https://github.com/Propeex/wumiibo/releases/download/",0)==0;
    uint64_t offset=0;
    struct stat st{};
    if(resume&&stat(path.c_str(),&st)==0&&S_ISREG(st.st_mode)&&st.st_size>0&&uint64_t(st.st_size)<max)
        offset=uint64_t(st.st_size);
    Socket socket;if(!socket.curl)return fail("네트워크 초기화 실패");
    FILE* f=fopen(path.c_str(),offset?"ab":"wb");if(!f)return fail("SD 파일 생성 실패 ("+std::to_string(errno)+")");
    CURL* c=curl_easy_init();if(!c){fclose(f);return fail("다운로드 초기화 실패");}
    Sink sink{f,max,offset,&cancel,&progress,offset};
    if(progress)progress(offset);
    curl_easy_setopt(c,CURLOPT_URL,url.c_str());curl_easy_setopt(c,CURLOPT_USERAGENT,"Wumiibo-KR/0.8");
    const bool release = url.rfind("https://github.com/Propeex/wumiibo/releases/download/",0)==0;
    bool tls = curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L)==CURLE_OK &&
        curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L)==CURLE_OK &&
        curl_easy_setopt(c,CURLOPT_CAINFO,"romfs:/ca-bundle.crt")==CURLE_OK &&
        curl_easy_setopt(c,CURLOPT_PROTOCOLS,(long)CURLPROTO_HTTPS)==CURLE_OK &&
        curl_easy_setopt(c,CURLOPT_REDIR_PROTOCOLS,(long)CURLPROTO_HTTPS)==CURLE_OK &&
        curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,release?1L:0L)==CURLE_OK &&
        curl_easy_setopt(c,CURLOPT_MAXREDIRS,4L)==CURLE_OK;
    if(!tls){curl_easy_cleanup(c);fclose(f);remove(path.c_str());return fail("HTTPS 검증 설정 실패");}
    curl_easy_setopt(c,CURLOPT_FAILONERROR,1L);
    curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,15L);curl_easy_setopt(c,CURLOPT_TIMEOUT,max>4*1024*1024ULL?1800L:300L);
    curl_easy_setopt(c,CURLOPT_LOW_SPEED_LIMIT,64L);curl_easy_setopt(c,CURLOPT_LOW_SPEED_TIME,25L);
    curl_easy_setopt(c,CURLOPT_HEADERFUNCTION,HeaderNet);curl_easy_setopt(c,CURLOPT_HEADERDATA,&sink);
    if(offset)curl_easy_setopt(c,CURLOPT_RESUME_FROM_LARGE,static_cast<curl_off_t>(offset));
    curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,WriteNet);curl_easy_setopt(c,CURLOPT_WRITEDATA,&sink);
    curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,Transfer);curl_easy_setopt(c,CURLOPT_XFERINFODATA,&sink);
    curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
    const auto r=curl_easy_perform(c);long code=0;curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
    curl_easy_cleanup(c);
    bool ok=r==CURLE_OK&&(offset?code==206&&sink.rangeOk:code==200)&&sink.written>0&&(!resume||sink.written==max);
    if(ok&&progress)progress(sink.written);
    bool sdError=ferror(f)!=0;
    if(fflush(f)!=0)sdError=true;if(fclose(f)!=0)sdError=true;
    ok=ok&&!sdError;
    if(ok)return true;
    const bool accepted=offset?code==206&&sink.rangeOk:code==200;
    // Only a valid response prefix is retained; never append a 200 response
    // to a partial file. The final complete file must still match SHA256.
    const bool keep=resume&&!sdError&&sink.written>0&&sink.written<max&&
        ((accepted&&(r==CURLE_OPERATION_TIMEDOUT||r==CURLE_PARTIAL_FILE||r==CURLE_RECV_ERROR||r==CURLE_ABORTED_BY_CALLBACK||r==CURLE_OK))||
         (offset&&sink.written==offset&&code==0));
    if(!keep)remove(path.c_str());
    if(cancel&&cancel())return fail(keep?"사용자 취소 (이어받기 저장)":"사용자 취소");
    if(sdError)return fail("SD 파일 쓰기 실패");
    std::string detail="CURL "+std::to_string(static_cast<int>(r))+" / HTTP "+std::to_string(code);
    if(r==CURLE_OPERATION_TIMEDOUT)detail="다운로드 시간 초과\n"+detail;
    else if(r==CURLE_WRITE_ERROR)detail="파일 쓰기 또는 용량 제한 오류\n"+detail;
    return fail(detail+"\n수신 "+std::to_string(sink.written/1024)+" KB"+(keep?"\n다시 실행하면 이어받기":""));
}
bool LoadDb(DynamicJsonDocument& doc,uint32_t& version,int& slot){
    std::string selected,data;uint32_t best=0,v=0;slot=-1;bool selectedInDoc=false;
    if(ReadFile("romfs:/database.json",data,kDbMax)&&ValidateDb(data,doc,v)){selected=data;best=v;selectedInDoc=true;}
    for(int i=0;i<2;++i){
        if(!ReadSlot(i,data))continue;
        selectedInDoc=false;
        if(ValidateDb(data,doc,v)&&v>best){best=v;selected=data;slot=i;selectedInDoc=true;}
    }
    if(!best)return false;
    version=best;return selectedInDoc||ValidateDb(selected,doc,v);
}
namespace {
std::string Channel(const char* kind){return std::string("https://raw.githubusercontent.com/Propeex/wumiibo/korean-localization/updates/")+kind+".json";}
std::string Asset(const char* kind,uint32_t v,const char* name){return std::string("https://github.com/Propeex/wumiibo/releases/download/")+kind+"-v"+std::to_string(v)+"/"+name;}
struct FileSpec {std::string hash;uint64_t size=0;};
bool Spec(JsonObject files,const char* name,uint64_t max,FileSpec& f){
    auto obj=files[name].as<JsonObject>();if(obj.isNull()||!obj["size"].is<uint64_t>())return false;
    f.size=obj["size"].as<uint64_t>();f.hash=obj["sha256"]|"";return f.size>0&&f.size<=max&&ValidHash(f.hash);
}
// A version-specific partial file is never installed or trusted until its
// exact published size and digest are independently checked from SD.
bool FetchAsset(const std::string& url,const std::string& path,const FileSpec& spec,const Cancel& cancel,
                const Status& status,const std::string& label,std::string& error){
    if(ExactSize(path,spec.size)){
        if(VerifyFile(path,spec.size,spec.hash,Phase(status,label+" 검증",spec.size),cancel))return true;
        if(cancel&&cancel()){error="사용자 취소";return false;}
        remove(path.c_str());
    }
    if(!Fetch(url,path,spec.size,cancel,Phase(status,label+" 다운로드",spec.size),&error,true))return false;
    if(VerifyFile(path,spec.size,spec.hash,Phase(status,label+" 검증",spec.size),cancel))return true;
    if(cancel&&cancel()){error="사용자 취소";return false;}
    remove(path.c_str());error="크기/SHA256 불일치";return false;
}
bool Manifest(const std::string& text,const char* kind,DynamicJsonDocument& d,uint32_t& v){
    if(deserializeJson(d,text.c_str(),text.size())||!d.is<JsonObject>()||d["schema"].as<int>()!=1||std::string(d["kind"]|"")!=kind||!d["version"].is<uint32_t>())return false;
    v=d["version"].as<uint32_t>();return true;
}
bool ChannelManifest(const char* kind,std::string& text,DynamicJsonDocument& d,uint32_t& v,const Cancel& cancel){
    if(!MakeDirs())return false;
    const auto p=std::string(kRoot)+"/channel.tmp";
    bool ok=Fetch(Channel(kind),p,65536,cancel)&&ReadFile(p,text,65536)&&Manifest(text,kind,d,v);
    remove(p.c_str());return ok;
}
bool CommitSlot(int slot,const std::string& data){
    auto path=Slot(slot),tmp=path+".tmp";const auto hash=Digest(data);
    if(!ValidHash(hash)||!WriteFile(tmp,hash+"\n"+data))return false;
    if(!VerifyFile(tmp,data.size()+65,Digest(hash+"\n"+data))){remove(tmp.c_str());return false;}
    // Inactive slot only. The currently selected slot remains untouched.
    if(remove(path.c_str())!=0&&errno!=ENOENT){remove(tmp.c_str());return false;}
    if(rename(tmp.c_str(),path.c_str())!=0){remove(tmp.c_str());return false;}
    return true;
}
std::string ProgramDir(uint32_t version){return std::string(kRoot)+"/program-"+std::to_string(version);}
const char* const kFiles[]={"wumiibohelper.cia","0004013000004002.cxi","wumiibohelper.3dsx"};
const uint64_t kMax[] = {64*1024*1024ULL,4*1024*1024ULL,64*1024*1024ULL};
}
std::string UpdateDatabase(const Cancel& cancel,const Status& status){
    DynamicJsonDocument d(65536);uint32_t remote=0;std::string text;
    status("GitHub 데이터베이스 버전 확인 중");
    if(!ChannelManifest("database",text,d,remote,cancel))return "업데이트 확인 실패\n기존 데이터 유지";
    DynamicJsonDocument current(2*1024*1024);uint32_t local=0;int slot=-1;
    if(!LoadDb(current,local,slot))return "기존 데이터 확인 실패";
    if(remote==0)return "아직 배포된 DB 업데이트가 없습니다."; 
    if(remote<=local)return "현재 데이터베이스가 최신입니다.";
    if(!d["min_app"].is<uint32_t>()||d["min_app"].as<uint32_t>()>kAppVersion)return "프로그램 업데이트가 먼저 필요합니다.";
    FileSpec spec;if(!Spec(d["files"].as<JsonObject>(),"database.json",kDbMax,spec))return "잘못된 업데이트 정보\n기존 데이터 유지";
    const auto temp=std::string(kRoot)+"/db-download.tmp";std::string bytes;uint32_t parsed=0;
    status("데이터베이스 다운로드 및 검증 중");
    bool ok=Fetch(Asset("database",remote,"database.json"),temp,spec.size,cancel,Phase(status,"DB 다운로드",spec.size))&&VerifyFile(temp,spec.size,spec.hash,Phase(status,"DB 무결성 검증",spec.size),cancel)&&ReadFile(temp,bytes,kDbMax)&&ValidateDb(bytes,current,parsed)&&parsed==remote;
    remove(temp.c_str());
    if(!ok||(cancel&&cancel()))return "다운로드 또는 검증 실패\n기존 데이터 유지";
    if(!CommitSlot(slot==0?1:0,bytes))return "데이터 저장 실패\n기존 데이터 유지";
    return "데이터베이스 업데이트 완료\n앱을 종료하고 다시 실행하세요.";
}
bool HasPendingProgram(){std::string s;return ReadFile(std::string(kRoot)+"/pending",s,32)&&!s.empty();}
bool HasRollback(){struct stat st{};return stat((std::string(kRoot)+"/rollback.json").c_str(),&st)==0;}
// Download a verified rollback package for the currently published version.
// Users never need to copy a release manifest to the SD card.
namespace {
bool PreparePrevious(uint32_t version,const Cancel& cancel,const Status& status,std::string& error){
    auto fail=[&](const std::string& msg){error=msg;return false;};
    auto dir=ProgramDir(version);
    if(!Dir(dir))return fail("복구 폴더 생성 실패");
    auto path=dir+"/manifest.json",tmp=path+".part";
    DynamicJsonDocument d(65536);uint32_t parsed=0;std::string bytes;
    auto load=[&](const std::string& file){
        d.clear();return ReadFile(file,bytes,65536)&&Manifest(bytes,"program",d,parsed)&&parsed==version;
    };
    FileSpec spec;
    if(!load(path)||!Spec(d["files"].as<JsonObject>(),kFiles[0],kMax[0],spec)){
        status("이전 버전 복구 정보 확인 중");
        if(!Fetch(Asset("program",version,"program-manifest.json"),tmp,65536,cancel,{},&error)){
            remove(tmp.c_str());return false;
        }
        if(!load(tmp)||!Spec(d["files"].as<JsonObject>(),kFiles[0],kMax[0],spec)){
            remove(tmp.c_str());return fail("복구 manifest 불일치");
        }
        if(remove(path.c_str())!=0&&errno!=ENOENT)return fail("복구 정보 교체 실패");
        if(rename(tmp.c_str(),path.c_str())!=0)return fail("복구 정보 저장 실패");
    }
    auto cia=dir+"/"+kFiles[0];
    // Existing release package: size check only at staging. Snapshot
    // checks the actual copied rollback bytes before modifying anything.
    if(ExactSize(cia,spec.size))return true;
    if(cancel&&cancel())return fail("사용자 취소");
    status("이전 CIA 복구 파일 준비 중");
    auto partial=cia+".part";
    // Do not truncate any resumable download while checking a local CIA.
    const auto localTemp=cia+".local";
    bool ok=CopyVerified("/cias/wumiibohelper.cia",localTemp,spec.hash,spec.size,
          Phase(status,"이전 CIA 복구 파일 복사",spec.size),Phase(status,"복사된 복구 CIA 검증",spec.size),cancel);
    if(ok){
        if(remove(partial.c_str())!=0&&errno!=ENOENT)ok=false;
        if(ok&&rename(localTemp.c_str(),partial.c_str())!=0)ok=false;
    }
    remove(localTemp.c_str());
    const std::string local="/cias/wumiibohelper.cia";
    const std::string localReason=ExactSize(local,spec.size)?"로컬 CIA 복사/검증 실패":"로컬 CIA 없음 또는 크기 불일치";
    if(!ok&&!(cancel&&cancel())){
        std::string netError;
        ok=FetchAsset(Asset("program",version,kFiles[0]),partial,spec,cancel,status,"이전 CIA 복구 파일",netError);
        if(!ok)error=localReason+"\n"+netError;
    }
    if(!ok||(cancel&&cancel())){
        if(cancel&&cancel())return fail("사용자 취소 (준비 파일 유지)");
        return false;
    }
    if(remove(cia.c_str())!=0&&errno!=ENOENT)return fail("복구 CIA 교체 실패");
    // The temporary file was just re-read and verified; rename within the
    // same directory changes its name, not its contents. Snapshot verifies
    // the file again before any actual installation or module modification.
    if(rename(partial.c_str(),cia.c_str())!=0||!ExactSize(cia,spec.size))return fail("복구 CIA 저장 실패");
    return true;
}
}
std::string StageProgram(const Cancel& cancel,const Status& status){
    if(HasRollback())return "복구 작업이 남아 있습니다.\n앱을 종료 후 다시 실행하세요.";
    auto pending=std::string(kRoot)+"/pending";
    if(remove(pending.c_str())!=0&&errno!=ENOENT)return "기존 준비 정보 정리 실패";
    DynamicJsonDocument d(65536);uint32_t v=0;std::string text;
    status("GitHub 프로그램 버전 확인 중");
    if(!ChannelManifest("program",text,d,v,cancel))return "업데이트 확인 실패\n기존 버전 유지";
    if(v==0)return "아직 배포된 프로그램 업데이트가 없습니다.";
    if(v<=kAppVersion)return "현재 프로그램이 최신입니다.";
    if(v>65535||!d["min_recovery"].is<uint32_t>()||d["min_recovery"].as<uint32_t>()>kAppVersion)return "복구 프로그램을 먼저 갱신해야 합니다.";
    FileSpec specs[3];for(int i=0;i<3;++i)if(!Spec(d["files"].as<JsonObject>(),kFiles[i],kMax[i],specs[i]))return "잘못된 업데이트 정보";
    u64 installedId=kTitle;AM_TitleInfo installed{};
    if(R_FAILED(AM_GetTitleInfo(MEDIATYPE_SD,1,&installedId,&installed))||
       installed.titleID!=kTitle||installed.version!=kAppVersion)
        return "현재 설치 버전 확인 실패\n기존 프로그램 유지";
    if(cancel&&cancel())return "업데이트 취소";
    std::string error;
    if(!PreparePrevious(installed.version,cancel,status,error)){
        WriteFile(std::string(kRoot)+"/last-error.txt",error+"\n");
        return "이전 CIA 준비 실패\n"+error+"\n기존 프로그램 유지";
    }
    auto dir=ProgramDir(v);
    if(!Dir(dir))return "업데이트 폴더 생성 실패";
    // The installed title and active CXI are the only transaction targets.
    // The optional recovery 3DSX is published but never replaced here.
    for(int i=0;i<2;++i){
        const auto label=std::string("프로그램 ")+std::to_string(i+1)+"/2";
        status(label+" 준비 중");
        auto path=dir+"/"+kFiles[i];
        if(!VerifyFile(path,specs[i].size,specs[i].hash,Phase(status,label+" 기존 파일 검증",specs[i].size),cancel)){
            bool reused=false;
            if(i==1){
                const std::string active="/luma/sysmodules/0004013000004002.cxi",disabled="/luma/sysmodules/wumiibo.cxi";
                // The installed module may already be the exact target.
                // CopyVerified checks actual destination before reuse.
                const std::string local=ExactSize(active,specs[i].size)?active:disabled;
                const auto temp=path+".local";
                reused=CopyVerified(local,temp,specs[i].hash,specs[i].size,{}, {},cancel);
                if(reused){if(remove((path+".part").c_str())!=0&&errno!=ENOENT)reused=false;
                    else reused=rename(temp.c_str(),(path+".part").c_str())==0;}
                remove(temp.c_str());
            }
            if(!reused&&!FetchAsset(Asset("program",v,kFiles[i]),path+".part",specs[i],cancel,status,label,error)){
                WriteFile(std::string(kRoot)+"/last-error.txt",label+"\n"+error+"\n");
                return label+" 준비 실패\n"+error+"\n기존 프로그램 유지";
            }
            if(remove(path.c_str())!=0&&errno!=ENOENT)return "준비 파일 교체 실패";
            if(rename((path+".part").c_str(),path.c_str())!=0)return "준비 파일 저장 실패";
        }
    }
    if(cancel&&cancel())return "업데이트 취소";
    if(!WriteFile(dir+"/manifest.json",text)||!VerifyFile(dir+"/manifest.json",text.size(),Digest(text))||
       !WriteFile(pending,std::to_string(v)))return "준비 정보 저장 실패";
    return "다운로드 및 검증 완료\nA: 설치 시작  B: 취소\n기존 프로그램은 변경하지 않았습니다.";
}
}

namespace Utils::Updates {
namespace {
const std::string Root=kRoot;
const std::string Journal=Root+"/rollback.json";
const std::string Backup=Root+"/rollback";
const std::string Pending=Root+"/pending";
const std::string CiaAttempted=Root+"/cia-attempted";
const std::string Active="/luma/sysmodules/0004013000004002.cxi";
const std::string Disabled="/luma/sysmodules/wumiibo.cxi";
const std::string Homebrew="/3ds/wumiibohelper/wumiibohelper.3dsx";
bool Exists(const std::string& p){struct stat st{};return stat(p.c_str(),&st)==0&&S_ISREG(st.st_mode);}
bool Remove(const std::string& p){return remove(p.c_str())==0||errno==ENOENT;}
bool WriteNewFile(const std::string& path,const std::string& bytes){
    const auto tmp=path+".tmp";
    if(!WriteFile(tmp,bytes)||!VerifyFile(tmp,bytes.size(),Digest(bytes)))return false;
    if(!Remove(path))return false;
    return rename(tmp.c_str(),path.c_str())==0;
}
bool CurrentVersion(uint32_t& v){
    u64 id=kTitle;AM_TitleInfo info{};
    if(R_FAILED(AM_GetTitleInfo(MEDIATYPE_SD,1,&id,&info))||info.titleID!=kTitle)return false;
    v=info.version;return true;
}
bool CiaInfo(const std::string& path,uint32_t v){
    Handle f=0;
    if(R_FAILED(FSUSER_OpenFileDirectly(&f,ARCHIVE_SDMC,fsMakePath(PATH_EMPTY,NULL),fsMakePath(PATH_ASCII,path.c_str()),FS_OPEN_READ,0)))return false;
    AM_TitleInfo info{};Result r=AM_GetCiaFileInfo(MEDIATYPE_SD,&info,f);FSFILE_Close(f);
    return R_SUCCEEDED(r)&&info.titleID==kTitle&&info.version==v;
}
bool InstallCia(const std::string& path,uint32_t v,const FileSpec& spec,const Status& status,bool markCommit=false){
    // The AM stream below is hashed in full BEFORE FinishCiaInstall.
    // Avoid a duplicate standalone read of the same file.
    if(!ExactSize(path,spec.size)||!CiaInfo(path,v))return false;
    FS_ArchiveResource space{};
    if(R_FAILED(FSUSER_GetSdmcArchiveResource(&space))||
        uint64_t(space.clusterSize)*space.freeClusters<spec.size+8*1024*1024ULL)return false;
    FILE* file=fopen(path.c_str(),"rb");if(!file)return false;
    Handle install=0;Result r=AM_StartCiaInstall(MEDIATYPE_SD,&install);
    if(R_FAILED(r)){fclose(file);return false;}
    auto* buf=new(std::nothrow) unsigned char[65536];
    bool ok=buf!=nullptr;uint64_t offset=0;Sha sha;
    auto progress=Phase(status,"CIA 설치 중",spec.size);progress(0);
    while(ok){
        const size_t n=fread(buf,1,65536,file);if(!n)break;
        if(n>spec.size-offset){ok=false;break;}
        sha.Add(buf,n);
        u32 written=0;r=FSFILE_Write(install,&written,offset,buf,n,0);
        if(R_FAILED(r)||written!=n){ok=false;break;}
        offset+=n;
        progress(offset);
    }
    if(ferror(file)||offset!=spec.size||sha.Finish()!=spec.hash)ok=false;
    if(fclose(file)!=0)ok=false;delete[] buf;
    if(!ok){AM_CancelCIAInstall(install);return false;}
    // Never delete the running title/ticket. This mirrors the self-update
    // exception in FBI. Verify the full stream before AM commits it.
    if(markCommit&&!WriteNewFile(CiaAttempted,"1")){AM_CancelCIAInstall(install);return false;}
    status("CIA 설치 최종 처리 중");
    r=AM_FinishCiaInstall(install);
    if(R_FAILED(r)){AM_CancelCIAInstall(install);return false;}
    uint32_t now=0;return CurrentVersion(now)&&now==v;
}
bool ReadProgramManifest(const std::string& manifest,uint32_t v,FileSpec (&specs)[3]){
    std::string text;DynamicJsonDocument d(65536);uint32_t parsed=0;
    if(!ReadFile(manifest,text,65536)||!Manifest(text,"program",d,parsed)||parsed!=v)return false;
    if(!d["min_recovery"].is<uint32_t>()||d["min_recovery"].as<uint32_t>()>kAppVersion)return false;
    for(int i=0;i<3;++i)if(!Spec(d["files"].as<JsonObject>(),kFiles[i],kMax[i],specs[i]))return false;
    return true;
}
bool Staged(uint32_t& v,FileSpec (&specs)[3]){
    std::string data;if(!ReadFile(Pending,data,32)||data.empty()||data.find_first_not_of("0123456789")!=std::string::npos)return false;
    auto n=strtoul(data.c_str(),nullptr,10);if(!n||n>65535)return false;v=n;
    auto dir=ProgramDir(v);
    if(!ReadProgramManifest(dir+"/manifest.json",v,specs))return false;
    // Replacement verifies the destination module, and InstallCia
    // verifies the exact streamed bytes before committing the title.
    for(int i=0;i<2;++i)if(!ExactSize(dir+"/"+kFiles[i],specs[i].size))return false;
    return CiaInfo(dir+"/"+kFiles[0],v);
}
struct BackupInfo{
    uint32_t old=0,next=0;
    bool enabled=true,homebrew=false;
    FileSpec files[3];
};
bool BackupValid(const BackupInfo& b){
    if(!b.old||b.old>65535||b.next<=b.old||b.next>65535)return false;
    for(int i=0;i<3;++i){
        if(i==2&&!b.homebrew)continue;
        if(!b.files[i].size||b.files[i].size>kMax[i]||!VerifyFile(Backup+"/"+kFiles[i],b.files[i].size,b.files[i].hash))return false;
    }
    return CiaInfo(Backup+"/"+kFiles[0],b.old);
}
bool LoadJournal(BackupInfo& b){
    std::string envelope;if(!ReadFile(Journal,envelope,16384)||envelope.size()<66||envelope[64]!='\n')return false;
    auto payload=envelope.substr(65);
    if(!ValidHash(envelope.substr(0,64))||Digest(payload)!=envelope.substr(0,64))return false;
    DynamicJsonDocument d(16384);
    if(deserializeJson(d,payload)||d["schema"].as<int>()!=1||!d["old"].is<uint32_t>()||!d["next"].is<uint32_t>()||!d["enabled"].is<bool>()||!d["homebrew"].is<bool>())return false;
    b.old=d["old"].as<uint32_t>();b.next=d["next"].as<uint32_t>();b.enabled=d["enabled"].as<bool>();b.homebrew=d["homebrew"].as<bool>();
    for(int i=0;i<3;++i){if(i==2&&!b.homebrew)continue;if(!Spec(d["files"].as<JsonObject>(),kFiles[i],kMax[i],b.files[i]))return false;}
    // Parse and validate the journal independently. Expensive backup
    // hashes are necessary on rollback, not on a successful new boot.
    return b.old>0&&b.old<=65535&&b.next>b.old&&b.next<=65535;
}
bool SaveJournal(const BackupInfo& b){
    DynamicJsonDocument d(16384);d["schema"]=1;d["old"]=b.old;d["next"]=b.next;d["enabled"]=b.enabled;d["homebrew"]=b.homebrew;
    auto files=d.createNestedObject("files");
    for(int i=0;i<3;++i){if(i==2&&!b.homebrew)continue;auto f=files.createNestedObject(kFiles[i]);f["size"]=b.files[i].size;f["sha256"]=b.files[i].hash;}
    std::string bytes;serializeJson(d,bytes);auto hash=Digest(bytes);
    return ValidHash(hash)&&WriteNewFile(Journal,hash+"\n"+bytes);
}
bool Snapshot(BackupInfo& b,const Status& status){
    if(HasRollback()||!Remove(CiaAttempted))return false;
    bool active=Exists(Active),disabled=Exists(Disabled);
    if(active==disabled)return false; // ambiguous/missing module: do not modify it
    b.enabled=active;
    // The optional recovery 3DSX may itself be executing. Keep that exact
    // recovery binary instead of replacing it in the same transaction.
    b.homebrew=false;
    FileSpec specs[3];auto previous=ProgramDir(b.old);
    const auto cia=previous+"/"+kFiles[0];
    if(!ReadProgramManifest(previous+"/manifest.json",b.old,specs)||!ExactSize(cia,specs[0].size)||!Dir(Backup))return false;
    if(!CiaInfo(cia,b.old)){
        // Confirm actual corruption before discarding a cached package.
        if(!VerifyFile(cia,specs[0].size,specs[0].hash))Remove(cia);
        return false;
    }
    b.files[0]=specs[0];
    status("현재 설치 파일 백업 및 검증 중");
    if(!CopyVerified(cia,Backup+"/"+kFiles[0],b.files[0].hash,b.files[0].size,
        Phase(status,"현재 CIA 백업 복사",b.files[0].size),Phase(status,"현재 CIA 백업 검증",b.files[0].size))){
        // On a failed copy only, distinguish a bad source from an SD
        // write error. A bad source is fetched again on the next check.
        if(!VerifyFile(cia,b.files[0].size,b.files[0].hash))Remove(cia);
        return false;
    }
    if(!CiaInfo(Backup+"/"+kFiles[0],b.old))return false;
    const std::string module=b.enabled?Active:Disabled;
    if(!FileDigest(module,b.files[1].hash,b.files[1].size)||!CopyVerified(module,Backup+"/"+kFiles[1],b.files[1].hash,b.files[1].size))return false;
    if(b.homebrew&&(!FileDigest(Homebrew,b.files[2].hash,b.files[2].size)||!CopyVerified(Homebrew,Backup+"/"+kFiles[2],b.files[2].hash,b.files[2].size)))return false;
    // The journal is written only after the rollback package has been re-read.
    return SaveJournal(b);
}
bool Replace(const std::string& source,const std::string& target,const FileSpec& spec){
    if(VerifyFile(target,spec.size,spec.hash))return true;
    auto temp=target+".kr-new",old=target+".kr-old";
    if(!CopyVerified(source,temp,spec.hash,spec.size))return false;
    // The durable backup is already verified. Preserve a local previous copy
    // during the rename window, and restore it immediately on rename failure.
    if(!Remove(old))return false;
    if(Exists(target)&&rename(target.c_str(),old.c_str())!=0)return false;
    if(rename(temp.c_str(),target.c_str())!=0){if(Exists(old))rename(old.c_str(),target.c_str());return false;}
    // Same-directory rename of the verified temp preserves its bytes.
    return ExactSize(target,spec.size);
}
void CleanLocal(const std::string& target){Remove(target+".kr-new");Remove(target+".kr-old");}
bool Rollback(const BackupInfo& b,const Status& status){
    if(!BackupValid(b))return false;
    const auto module=b.enabled?Active:Disabled;
    // Never delete a separately enabled/disabled module outside the transaction.
    if(Exists(b.enabled?Disabled:Active))return false;
    status("이전 버전 복원 중");
    bool ok=Replace(Backup+"/"+kFiles[1],module,b.files[1]);
    if(b.homebrew)ok=Replace(Backup+"/"+kFiles[2],Homebrew,b.files[2])&&ok;
    uint32_t version=0;
    // AM installation failure is normally non-destructive. If the prior
    // installed version is still present, do not reinstall it unnecessarily.
    if(Exists(CiaAttempted)||!CurrentVersion(version)||version!=b.old)ok=InstallCia(Backup+"/"+kFiles[0],b.old,b.files[0],status)&&ok;
    if(!ok)return false;
    CleanLocal(module);if(b.homebrew)CleanLocal(Homebrew);
    // Clear journal last. Retain verified backup files even on success.
    return Remove(Pending)&&Remove(CiaAttempted)&&Remove(Journal);
}
bool IsInstallerProcess(){
    u64 id=0;u8 media=0;
    if(envIsHomebrew()){
        u32 pid=0;FS_ProgramInfo info{};
        return R_SUCCEEDED(svcGetProcessId(&pid,CUR_PROCESS_HANDLE))&&
            R_SUCCEEDED(FSUSER_GetProgramLaunchInfo(&info,pid))&&info.programId!=kTitle;
    }
    return R_SUCCEEDED(APT_GetAppletInfo((NS_APPID)envGetAptAppId(),&id,&media,nullptr,nullptr,nullptr))
        &&id==kTitle&&media==MEDIATYPE_SD;
}
bool CandidateMatches(const BackupInfo& b){
    uint32_t installed=0;FileSpec specs[3];
    const auto module=b.enabled?Active:Disabled;
    if(!CurrentVersion(installed)||installed!=b.next||!Exists(CiaAttempted)||
        Exists(b.enabled?Disabled:Active))return false;
    return ReadProgramManifest(ProgramDir(b.next)+"/manifest.json",b.next,specs)&&
        VerifyFile(module,specs[1].size,specs[1].hash);
}

}
namespace {
bool SupersededJournal(const BackupInfo& b){
    if(kAppVersion!=146||envIsHomebrew()||kAppVersion<=b.next)return false;
    uint32_t installed=0;
    if(!CurrentVersion(installed)||installed!=kAppVersion)return false;
    // This patch leaves the v144/v145 module byte-identical (CI enforces).
    if(Exists(Active)==Exists(Disabled))return false;
    return VerifyFile(Exists(Active)?Active:Disabled,144384,
        "fc5b9bb4ec0736dab7e2df03835492e05c17f194e272a3ecad76ab9c2bd0ee1a");
}
bool ArchiveSuperseded(){
    const auto saved=Journal+".superseded";
    if(Exists(saved))return false; // preserve existing archived records
    if(!Remove(Pending)||!Remove(CiaAttempted))return false;
    return rename(Journal.c_str(),saved.c_str())==0;
}
}
bool NeedsRecoveryScreen(){
    if(!HasRollback())return envIsHomebrew()&&HasPendingProgram();
    BackupInfo b;bool valid=LoadJournal(b);
    if(valid&&SupersededJournal(b)&&ArchiveSuperseded())return false;
    const bool candidate=valid&&kAppVersion==b.next&&CandidateMatches(b);
    return DecideBoot(true,valid,candidate,candidate,envIsHomebrew())==BootDecision::Recover;
}
bool ConfirmProgramBoot(){
    if(!HasRollback())return true;
    if(envIsHomebrew())return false;
    BackupInfo b;
    if(!LoadJournal(b)||kAppVersion!=b.next||!CandidateMatches(b))return false;
    const auto module=b.enabled?Active:Disabled;
    // Only a subsequent launch of the verified new app can close the journal.
    CleanLocal(module);
    return Remove(Pending)&&Remove(CiaAttempted)&&Remove(Journal);
}
std::string ApplyProgram(const Status& status){
    if(!IsInstallerProcess())return "설치 권한 또는 실행 환경 확인 실패";
    if(HasRollback()){
        BackupInfo b;
        if(!LoadJournal(b))return "복구 정보 또는 백업 손상\n파일을 보존하고 수동 복구가 필요합니다.";
        return Rollback(b,status)?"이전 버전 복원 완료\n본체를 재시작하세요.":"복구 실패\n백업 및 복구 정보를 보존했습니다.";
    }
    if(!HasPendingProgram())return "설치 대기 중인 업데이트 없음";
    BackupInfo b;FileSpec specs[3];
    if(!CurrentVersion(b.old)||(!envIsHomebrew()&&b.old!=kAppVersion)||
        !Staged(b.next,specs)||b.next<=b.old)return "설치 버전 또는 준비 파일 검증 실패\n현재 버전 유지";
    const auto dir=ProgramDir(b.next);
    auto result=RunTransaction(
        [&]{return Snapshot(b,status);},
        [&]{
            status("모듈 업데이트 중");
            return Replace(dir+"/"+kFiles[1],b.enabled?Active:Disabled,specs[1]);
        },
        [&]{return InstallCia(dir+"/"+kFiles[0],b.next,specs[0],status,true);},
        [&]{return CandidateMatches(b);},
        [&]{return Rollback(b,status);}
    );
    switch(result){
        case InstallOutcome::Refused:return "이전 설치 파일 백업 실패\n현재 버전 유지";
        case InstallOutcome::AwaitingBoot:return "프로그램 설치 완료\nB 종료 후 본체 재시작\n다음 실행에서 업데이트 확인";
        case InstallOutcome::Restored:return "업데이트 실패\n이전 버전 복원 완료\n본체를 재시작하세요.";
        default:return "업데이트 및 자동 복구 실패\n백업을 보존했습니다.\nFBI 또는 복구용 홈브루로 복원하세요.";
    }
}
}
