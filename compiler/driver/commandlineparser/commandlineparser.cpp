#include "commandlineparser.h"

#include <iostream>
#include <cstdlib>
#include <algorithm>

#include "utils/pretty_print/commandline.h"

void CommandLineParser::setApplicationDescription(const std::string& description)
{
    applicationDescription = description;
}

void CommandLineParser::addVersionOption(const std::string& version)
{
    applicationVersion = version;
    versionOptionAdded = true;
}

void CommandLineParser::addHelpOption()
{
    helpOptionAdded = true;
}

void CommandLineParser::addPositionalArgument(const std::string& name, const std::string& description)
{
    positionalArgumentDefs.push_back({name, description});
}

void CommandLineParser::addOption(const CommandLineOption& option)
{
    std::size_t index = options.size();
    options.push_back(option);

    for (const std::string& alias : option.names) {
        nameToOptionIndex[alias] = index;
    }
}

void CommandLineParser::reportError(const std::string& message) const
{
    std::cerr << "error: " << message << std::endl;
}

void CommandLineParser::printHelp() const
{
    printBsmLogo();

    if(!applicationDescription.empty()) {
        std::cout << applicationDescription << "\n" << std::endl;
    }

    std::cout << "Usage:";
    for(const PositionalArgument& pos : positionalArgumentDefs) {
        std::cout << " <" << pos.name << ">";
    }
    if(!options.empty() || helpOptionAdded || versionOptionAdded) {
        std::cout << " [options]";
    }
    std::cout << "\n" << std::endl;

    if(!positionalArgumentDefs.empty()) {
        std::cout << "Arguments:\n";
        for (const PositionalArgument& pos : positionalArgumentDefs) {
            std::cout << "  " << pos.name << "\t" << pos.description << std::endl;
        }
        std::cout << std::endl;
    }

    std::cout << "Options:\n";

    // indentation + max_length della stringa di opzioni (es: "-h, --help")
    const std::size_t spacer = 23;

    if(helpOptionAdded) 
    {
        CommandLineOption h(std::vector<std::string>{"h", "help"}, "Display this help message");
        printOption(h, spacer);
    }

    if(versionOptionAdded) 
    {
        CommandLineOption v(std::vector<std::string>{"v", "version"}, "Prints the application version");
        printOption(v, spacer);
    }
    
    for (const CommandLineOption& opt : options) {
        printOption(opt, spacer);
    }
}

void CommandLineParser::process(int argc, char* argv[])
{
    std::vector<std::string> args(argv + 1, argv + argc);

    std::size_t i = 0;

    while (i < args.size()) {
        const std::string& arg = args[i];

        // rimozione dei prefissi - o --
        std::string name;
        bool isOption = false;

        if (arg.rfind("--", 0) == 0) {
            name = arg.substr(2);
            isOption = true;
        } 
        else if (arg.rfind("-", 0) == 0 && arg.size() > 1) {
            name = arg.substr(1);
            isOption = true;
        }

        if(!isOption) {
            parsedPositionalArguments.push_back(arg);
            ++i;
            continue;
        }

        if(helpOptionAdded && (name == "h" || name == "help")) {
            printHelp();
            std::exit(0);
        }

        if(versionOptionAdded && (name == "v" || name == "version")) {
            std::cout << applicationVersion << std::endl;
            std::exit(0);
        }

        auto it = nameToOptionIndex.find(name);
        if (it == nameToOptionIndex.end()) {
            reportError("unknown option: " + arg);
            std::exit(1);
        }

        const CommandLineOption& opt = options[it->second];
        const std::string& canonicalName = opt.names.front();

        if (!opt.valueName.empty()) {
            if (i + 1 >= args.size()) {
                reportError("missing value for option: " + arg);
                std::exit(1);
            }
            parsedValues[canonicalName] = args[i + 1];
            i += 2;
        } else {
            parsedValues[canonicalName] = "";
            ++i;
        }
    }

    // applicazione dei default per le opzioni con valore non impostate
    for (const CommandLineOption& opt : options) 
    {
        const std::string& canonicalName = opt.names.front();

        if (!opt.valueName.empty() && parsedValues.find(canonicalName) == parsedValues.end()
            && !opt.defaultValue.empty()) {
            parsedValues[canonicalName] = opt.defaultValue;
        }
    }

    return;
}

bool CommandLineParser::isSet(const std::string& name) const
{
    auto it = nameToOptionIndex.find(name);
    if (it == nameToOptionIndex.end()) {
        return false;
    }
    const std::string& canonicalName = options[it->second].names.front();
    return parsedValues.find(canonicalName) != parsedValues.end();
}

std::string CommandLineParser::value(const std::string& name) const
{
    auto it = nameToOptionIndex.find(name);
    if (it == nameToOptionIndex.end()) {
        return "";
    }
    const std::string& canonicalName = options[it->second].names.front();
    auto valIt = parsedValues.find(canonicalName);
    return (valIt != parsedValues.end()) ? valIt->second : "";
}

std::vector<std::string> CommandLineParser::positionalArguments() const
{
    return parsedPositionalArguments;
}