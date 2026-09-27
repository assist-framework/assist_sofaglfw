#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace {

std::filesystem::path launcherDirectory(const char * argv0)
{
#if defined(__linux__)
    std::error_code ec;
    auto self = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (!ec && !self.empty())
        return self.parent_path();
#endif
    std::filesystem::path p(argv0 ? argv0 : "assist_sofa");
    if (p.has_parent_path())
        return std::filesystem::absolute(p).parent_path();
    return {};
}

std::string findAssistMain(const char * argv0)
{
    if (const char * explicitPath = std::getenv("ASSIST_MAIN_EXECUTABLE"); explicitPath && *explicitPath)
        return explicitPath;

    const auto dir = launcherDirectory(argv0);
    if (!dir.empty()) {
        const auto sibling = dir / "assist_main";
        std::error_code ec;
        if (std::filesystem::exists(sibling, ec) && !ec)
            return sibling.string();
    }

    return "assist_main";
}

void printHelp(const char * argv0)
{
    std::cout
        << "Usage: " << (argv0 ? argv0 : "assist_sofa") << " [ASSIST arguments] <scene>\n\n"
        << "Starts the normal ASSIST executable in SOFA-primary mode. The file is\n"
        << "forwarded unchanged to ASSIST, so .scn, .flow, .ts, .cm and any future\n"
        << "extension supported by AstParserRegistry keep using the normal loader.\n\n"
        << "Behaviour:\n"
        << "  - the first SofaRoot is opened automatically in upstream SofaImGui;\n"
        << "  - the ASSIST window is kept alive but hidden while SOFA is primary;\n"
        << "  - F10 in the SOFA window shows/focuses ASSIST;\n"
        << "  - closing the SOFA GUI brings ASSIST back instead of exiting.\n\n"
        << "Environment:\n"
        << "  ASSIST_MAIN_EXECUTABLE=/path/to/assist_main  override executable lookup\n";
}

} // namespace

int main(int argc, char ** argv)
{
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--assist-sofa-help") == 0) {
            printHelp(argv[0]);
            return 0;
        }
    }

#if defined(__linux__) || defined(__APPLE__)
    setenv("ASSIST_SOFA_STANDALONE", "1", 1);
    setenv("ASSIST_SOFA_AUTOSTART", "1", 1);

    const std::string assistMain = findAssistMain(argv[0]);
    std::vector<char*> forwarded;
    forwarded.reserve(static_cast<std::size_t>(argc) + 1);
    forwarded.push_back(const_cast<char*>(assistMain.c_str()));
    for (int i = 1; i < argc; ++i)
        forwarded.push_back(argv[i]);
    forwarded.push_back(nullptr);

    execvp(assistMain.c_str(), forwarded.data());
    std::cerr << "assist_sofa: cannot execute '" << assistMain << "': "
              << std::strerror(errno) << "\n"
              << "Set ASSIST_MAIN_EXECUTABLE if assist_main is not next to assist_sofa or in PATH.\n";
    return 127;
#else
    std::cerr << "assist_sofa launcher is currently implemented for POSIX systems.\n";
    return 2;
#endif
}
