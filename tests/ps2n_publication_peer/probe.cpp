#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace
{
void check(bool ok, const char* label)
{
    if (!ok)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}
std::vector<std::string> trace;
unsigned fail_at, failure, current;
std::array<int,5> handles{};
bool THREAD_VU1;
struct s_worker
{
    void WaitVU() { trace.push_back("wait"); }
} vu1Thread;
enum class EEProvider { Other, Ps2n };
struct s_options
{
    EEProvider ee;
    bool iop_ps2n;
} s_options;
bool s_new_code_counts_anew;
struct ModuleLists
{
    std::vector<int> ee_chosen;
};
std::vector<std::pair<void*,int>> s_game_modules;
std::vector<void*> s_swapped_modules;
std::vector<ModuleLists> s_swapped_lists;
int ps2n_images[]{1}, ps2n_vu_images[]{2}, ps2n_iop_images[]{3};
constexpr unsigned ps2n_image_count=1, ps2n_vu_image_count=1, ps2n_iop_image_count=1;
void PublishGameModules(ModuleLists* lists)
{
    check(lists==&s_swapped_lists.back(), "retained list");
    check(s_swapped_modules.size()==4, "all handles retained before publication");
    trace.push_back("publish");
}
std::vector<int> ChooseEeImages(const int* images, unsigned count, bool* found)
{
    check(images==ps2n_images&&count==1,"EE input");
    *found=true;
    trace.push_back("choose-ee");
    return {7};
}
namespace Path
{
std::string Combine(const std::string& a,const std::string& b){return a+"/"+b;}
}
namespace ps2n
{
using GameModuleEntry=void(*)();
constexpr const char* kGameModuleFiles[]={"ee","vu","iop"};
constexpr const char* kGameModuleEntry="entry";
namespace ee
{
void SetImages(const int* images,std::size_t count)
{
    check(count==1&&images[0]==7,"EE chosen");
    trace.push_back("ee");
}
void ReplaceImagesInUse(){trace.push_back("replace-ee");}
}
namespace vu
{
void SetImages(const int* images,std::size_t count)
{
    check(count==1&&images==ps2n_vu_images,"VU images");
    trace.push_back("vu");
}
}
namespace iop
{
void SetImages(const int* images,std::size_t count)
{
    check(count==1&&images==ps2n_iop_images,"IOP images");
    trace.push_back("iop");
}
}
}
void inert_entry(){std::abort();}
constexpr int RTLD_NOW=2, RTLD_LOCAL=0;
void* dlopen(const char* path,int flags)
{
    check(flags==(RTLD_NOW|RTLD_LOCAL),"loader flags");
    check(current<3&&std::string(path)=="fixture/"+std::string(ps2n::kGameModuleFiles[current]),"loader path");
    trace.push_back("load");
    if(current==fail_at)
    {
        switch(failure)
        {
            case 1:return nullptr;
            case 2:return &handles[3];
            case 3:return &handles[4];
            case 4:return &handles[0];
            default:break;
        }
    }
    return &handles[current];
}
const char* dlerror(){return "synthetic failure";}
void* dlsym(void* module,const char* name)
{
    check(module==&handles[current]&&std::string(name)==ps2n::kGameModuleEntry,"entry lookup");
    trace.push_back("symbol");
    return current==fail_at&&failure==5?nullptr:reinterpret_cast<void*>(&inert_entry);
}
bool TakeGameModule(ps2n::GameModuleEntry entry,const std::string& path,ModuleLists* lists)
{
    check(entry==&inert_entry&&path=="fixture/"+std::string(ps2n::kGameModuleFiles[current])&&lists!=nullptr,"validate module");
    trace.push_back("validate");
    const bool ok=!(current==fail_at&&failure==6);
    ++current;
    return ok;
}
#include "publication.inc"
void test(unsigned mode,unsigned fail,unsigned at)
{
    trace.clear();
    current=0;
    failure=fail;
    fail_at=at;
    THREAD_VU1=(mode&1)!=0;
    s_options={mode&2?EEProvider::Ps2n:EEProvider::Other,(mode&4)!=0};
    s_new_code_counts_anew=false;
    s_game_modules={{&handles[3],0}};
    s_swapped_modules={&handles[4]};
    s_swapped_lists.clear();
    const bool success=SwapGameModules("fixture");
    check(success==(fail==0),"swap status");
    std::vector<std::string> expected;
    if(THREAD_VU1){expected.push_back("wait");}
    for(unsigned i=0;i<3;++i)
    {
        expected.push_back("load");
        if(i==at&&fail>=1&&fail<=4){break;}
        expected.push_back("symbol");
        if(i==at&&fail==5){break;}
        expected.push_back("validate");
        if(i==at&&fail==6){break;}
    }
    if(success)
    {
        expected.push_back("publish");
        if(mode&2){expected.insert(expected.end(),{"choose-ee","ee","replace-ee"});}
        expected.push_back("vu");
        if(mode&4){expected.push_back("iop");}
        check(s_swapped_modules==std::vector<void*>{&handles[4],&handles[0],&handles[1],&handles[2]}&&s_swapped_lists.size()==1,"successful retention");
    }
    else
    {
        check(s_swapped_modules==std::vector<void*>{&handles[4]}&&s_swapped_lists.empty(),"no failed publication");
    }
    check(trace==expected&&s_new_code_counts_anew==success,"ordered callbacks");
    std::cout<<"swap "<<mode<<' '<<fail<<' '<<at<<' '<<success<<' '<<trace.size()<<'\n';
}
}
int main()
{
    for(unsigned mode=0;mode<8;++mode)
    {
        test(mode,0,3);
        for(unsigned fail=1;fail<=6;++fail)
        for(unsigned at=0;at<3;++at)
        {
            if(fail==4&&at==0){continue;}
            test(mode,fail,at);
        }
    }
}
