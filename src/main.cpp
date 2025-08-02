#include "cmd_parser.hpp"

int main(int argc, char *argv[])
{
    if (argc < 2)
        return 0;

    // developer info
    if (strcmp(argv[1], "about") == 0) 
    {
        std::cerr << "© copyright by crystal ray: all rights reversed." << std::endl;
        std::cerr << "contact me with telegram via @RMA1308." << std::endl;
        return 0;
    }

    cmd::cmd_parser p;

    // read info
    if (strcmp(argv[1], "info") == 0) 
    {
        std::string arg = argv[2];

        if (arg == "device") 
            p.get_device_info();
        else if (arg == "system")
            p.get_system_info();
        else if (arg == "battery")
            p.get_battery_info();

        return 0;
    }

    // list packages
    else if (strcmp(argv[1], "list") == 0) 
    {
        if (argc == 3 && strcmp(argv[2], "bloatware") == 0) 
        {
            p.get_packages_bloatwares();
            return 0;
        }
        else if (argc == 3 && strcmp(argv[2], "running") == 0) 
        {
            p.get_packages_running();
            return 0;
        }

        std::string prefix;
        for (int i = 2; i < argc; i++)
        {
            if (strcmp(argv[i], "system") == 0)
                prefix += " -s";
            else if (strcmp(argv[i], "user") == 0)
                prefix += " -3";
            else if (strcmp(argv[i], "disabled") == 0)
                prefix += " -d";
            else if (strcmp(argv[i], "enabled") == 0)
                prefix += " -e";
            else if (strcmp(argv[i], "all") == 0)
                prefix += " -u";
        }

        p.get_packages_name(prefix);
        return 0;
    }

    // read package info
    else if (strcmp(argv[1], "package") == 0 ||
             strcmp(argv[1], "package-info") == 0) 
    {
        bool info_only = strcmp(argv[1], "package-info") == 0;

        std::string arg = argv[2];
        if ((argc == 3) && 
            (arg != "system" && arg != "user" &&
            arg != "disabled" && arg != "enabled" &&
            arg != "all"))
        {
            p.get_package_info(arg, info_only);
            return 0;
        }

        std::string prefix;
        for (int i = 2; i < argc; i++)
        {
            if (strcmp(argv[i], "system") == 0)
                prefix += " -s";
            else if (strcmp(argv[i], "user") == 0)
                prefix += " -3";
            else if (strcmp(argv[i], "disabled") == 0)
                prefix += " -d";
            else if (strcmp(argv[i], "enabled") == 0)
                prefix += " -e";
            else if (strcmp(argv[i], "all") == 0)
                prefix += " -u";
        }

        p.get_packages_info(prefix, info_only);

        return 0;
    }

    return 0;
}
