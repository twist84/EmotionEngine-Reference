#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "compile_at_menu.h"
#include "child_process.h"

namespace menu = ps2n::host::compile_at_menu;
using stage = menu::Status::Stage;

namespace
{
struct s_fixture
{
    bool files = true, create = true, write = true, rename = true, launch = true;
    bool running = true, publish = true, existing = false;
    int exit_code = 0;
    unsigned starts = 0, kills = 0, writes = 0, publishes = 0;
    menu::Met met{2,3,4};
    std::vector<std::string> lines, trace;
} fixture;

void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}
bool ends(const std::string& path, const char* suffix)
{
    return path.ends_with(suffix);
}
void event(const std::string& name)
{
    fixture.trace.push_back(name);
}
unsigned count(const char* name)
{
    return static_cast<unsigned>(std::count(fixture.trace.begin(), fixture.trace.end(), name));
}
}

namespace Path
{
std::string Combine(const std::string& a, const std::string& b)
{
    return a + "/" + b;
}
}
namespace FileSystem
{
bool FileExists(const char* path)
{
    check(ends(path,"ps2n-remake") || ends(path,"make.txt"), "availability path");
    return fixture.files;
}
bool DirectoryExists(const char* path)
{
    check(std::string(path).find("/paused-") != std::string::npos, "capture path");
    return fixture.existing;
}
bool RecursiveDeleteDirectory(const char* path)
{
    event(std::string(path).find("/work/") != std::string::npos ? "delete-work" : "delete-capture");
    return true;
}
bool CreateDirectoryPath(const char* path, bool recursive)
{
    check(recursive, "recursive directory");
    const bool work = std::string(path).find("/work/") != std::string::npos;
    event(work ? "create-work" : "create-captures");
    return !work || fixture.create;
}
bool RenamePath(const char* from, const char* to)
{
    check(std::string(from).starts_with("fixture/work/paused-") &&
        std::string(to).starts_with("fixture/captures/paused-"), "rename coordinates");
    check(std::string(from).substr(13) == std::string(to).substr(17), "capture name parity");
    event("rename");
    return fixture.rename;
}
bool DeleteFilePath(const char* path)
{
    const std::string p(path);
    if (ends(p,"stop-paused"))
    {
        event("clear-stop");
    }
    else if (ends(p,"compiled-from.txt"))
    {
        event("clear-manifest");
    }
    else
    {
        check(p == "modules/ready", "ready marker");
        event("clear-ready");
    }
    return true;
}
bool WriteStringToFile(const char* path, const char* content)
{
    check(std::string(path) == "fixture/work/stop-paused" && std::string(content) == "\n", "stop request");
    event("stop");
    return true;
}
}

namespace ps2n::host
{
struct ChildProcess::Impl {};
ChildProcess::ChildProcess() = default;
ChildProcess::~ChildProcess() = default;
bool ChildProcess::Start(const std::string& program, const std::vector<std::string>& args,
    const std::string& directory, std::string* why)
{
    check(program == "fixture/ps2n-remake" && directory == "fixture" &&
        args == std::vector<std::string>{"--paused","fixture"}, "child launch coordinates");
    ++fixture.starts;
    event("launch");
    *why = "fixture launch failure";
    return fixture.launch;
}
std::vector<std::string> ChildProcess::ReadLines()
{
    auto result = std::move(fixture.lines);
    fixture.lines.clear();
    return result;
}
bool ChildProcess::Running()
{
    return fixture.running;
}
int ChildProcess::ExitCode() const
{
    return fixture.exit_code;
}
void ChildProcess::Kill()
{
    ++fixture.kills;
    fixture.running = false;
    fixture.exit_code = 9;
}
}

// The full authenticated source is compiled unchanged. This inclusion also
// permits a directed elapsed-time boundary without a real 15-second wait.
#include "compile_at_menu.cpp"

namespace
{
void configure()
{
    menu::Set({"fixture", [] { return fixture.met; },
        [](const std::string& path)
        {
            check(path.starts_with("fixture/work/paused-"), "record coordinates");
            ++fixture.writes;
            event("record");
            return fixture.write;
        },
        [](const std::string& path)
        {
            check(path == "modules", "publish coordinates");
            ++fixture.publishes;
            event("publish");
            return fixture.publish;
        }});
}

void start()
{
    std::string why;
    check(menu::Available() && menu::Pending(), "initial pending");
    check(menu::Start(&why), "start");
    check(menu::Current().stage == stage::Running && !menu::Pending(), "running pending");
    check(menu::Start(&why) && fixture.starts == 1 && fixture.writes == 1, "idempotent start");
    menu::Acknowledge();
    check(menu::Current().stage == stage::Running, "running acknowledge");
    check(fixture.trace == std::vector<std::string>{
        "create-work","record","create-captures","rename","clear-stop","launch"}, "start event order");
}

void terminal(unsigned n)
{
    start();
    const bool cancel = (n & 1u) != 0;
    const bool ready = (n & 2u) != 0;
    const bool nothing = (n & 4u) != 0;
    const bool fail_exit = (n & 8u) != 0;
    fixture.publish = (n & 16u) == 0;
    fixture.lines = {"stage linking","progress 2 7","progress invalid"};
    if (ready)
    {
        fixture.lines.push_back("ready modules");
    }
    if (nothing)
    {
        fixture.lines.push_back("nothing");
    }
    fixture.lines.push_back("failed supplied reason");
    const auto progress = menu::Poll();
    check(progress.stage == stage::Running && progress.done == 2 && progress.total == 7 &&
        progress.what == "linking" && fixture.publishes == 0, "progress or early publication");
    if (cancel)
    {
        menu::Cancel();
        menu::Cancel();
        check(count("stop") == 1 && menu::Current().what == "Stopping", "cancel idempotence");
    }
    fixture.running = false;
    fixture.exit_code = fail_exit ? 3 : 0;
    const bool attempt = !fail_exit && ready;
    const auto expected = cancel && !attempt ? stage::Cancelled :
        attempt ? (fixture.publish ? stage::Done : stage::Failed) :
        !fail_exit && nothing ? stage::Nothing : stage::Failed;
    const auto observed = menu::Poll();
    check(observed.stage == expected && fixture.publishes == unsigned(attempt), "terminal precedence");
    const bool reset = expected == stage::Done || expected == stage::Nothing;
    check(menu::Pending() == !reset, "baseline policy");
    check(count("clear-ready") == unsigned(attempt && !fixture.publish) &&
        count("clear-manifest") == unsigned(attempt && !fixture.publish), "publication cleanup");
    if (expected == stage::Failed)
    {
        check(observed.what == (attempt ? "The modules it compiled could not be loaded." :
            "supplied reason"), "failure reason");
    }
    check(menu::Poll().stage == expected && fixture.publishes == unsigned(attempt), "terminal idempotence");
    menu::Acknowledge();
    check(menu::Current().stage == stage::Idle && menu::Pending() == !reset, "acknowledge baseline");
    ++fixture.met.iop;
    check(menu::Pending(), "new work after acknowledgement");
    std::cout << "terminal " << n << ' ' << static_cast<unsigned>(observed.stage) << ' '
        << fixture.publishes << ' ' << reset << ' ' << count("clear-ready") << '\n';
}

void boundary(unsigned n)
{
    std::string why;
    switch (n)
    {
        case 0: menu::Set({}); check(!menu::Available() && !menu::Pending() &&
            !menu::Start(&why) && fixture.trace.empty(), "unset runner"); break;
        case 1: fixture.files = false; check(!menu::Start(&why) && fixture.trace.empty(), "missing files"); break;
        case 2: fixture.create = false; check(!menu::Start(&why) && fixture.trace ==
            std::vector<std::string>{"create-work"}, "create failure"); break;
        case 3: fixture.write = false; check(!menu::Start(&why) && fixture.trace ==
            std::vector<std::string>{"create-work","record"}, "write failure"); break;
        case 4: fixture.rename = false; check(!menu::Start(&why) && fixture.trace ==
            std::vector<std::string>{"create-work","record","create-captures","rename"}, "rename failure"); break;
        case 5: fixture.launch = false; check(!menu::Start(&why) && fixture.trace ==
            std::vector<std::string>{"create-work","record","create-captures","rename","clear-stop","launch"}, "launch failure"); break;
        case 6:
            fixture.existing = true;
            check(menu::Start(&why) && fixture.trace == std::vector<std::string>{
                "delete-work","create-work","record","create-captures","delete-capture","rename","clear-stop","launch"}, "existing capture replacement");
            fixture.running = false;
            fixture.lines = {"nothing"};
            check(menu::Poll().stage == stage::Nothing, "existing capture terminal");
            break;
        case 7:
            start();
            menu::Cancel();
            menu::s_stop_asked = menu::Clock::now() - std::chrono::seconds(14);
            check(menu::Poll().stage == stage::Running && fixture.kills == 0, "before deadline");
            menu::s_stop_asked = menu::Clock::now() - std::chrono::seconds(16);
            check(menu::Poll().stage == stage::Cancelled && fixture.kills == 1, "after deadline");
            break;
        case 8:
            start();
            fixture.running = false;
            fixture.lines = {"ready modules"};
            menu::Finish();
            check(menu::Current().stage == stage::Idle && fixture.publishes == 1 &&
                !menu::Pending(), "finish ready publication");
            break;
        case 9:
            fixture.met = {};
            check(!menu::Pending(), "zero pending");
            for (auto member : {&menu::Met::ee,&menu::Met::vu,&menu::Met::iop})
            {
                fixture.met = {};
                fixture.met.*member = 1;
                check(menu::Pending(), "independent pending counter");
            }
            break;
        default: std::abort();
    }
    if (n < 6)
    {
        check(menu::Current().stage == stage::Idle && !why.empty() &&
            fixture.publishes == 0, "failed start state");
    }
    std::cout << "boundary " << n << ' ' << static_cast<unsigned>(menu::Current().stage)
        << ' ' << fixture.starts << ' ' << fixture.writes << ' ' << fixture.publishes << ' '
        << fixture.kills << '\n';
}
}

int main(int argc, char** argv)
{
    check(argc == 2, "case index");
    configure();
    const auto index = std::stoul(argv[1]);
    if (index < 32)
    {
        terminal(static_cast<unsigned>(index));
    }
    else
    {
        boundary(static_cast<unsigned>(index - 32));
    }
}
