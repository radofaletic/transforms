/*
 main.cpp
 
 A simple front-end for the projection.cpp and fourierslice.cpp programs.
 
 Rado Faletič (rado.faletic@me.com), 5th June 2017
 */

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "projections.h"

class args {
private:
    std::string var_;
    std::string val_;
public:
    args(const std::string& var = "", const std::string& val = "") : var_(var), val_(val) { };
    std::string var() const { return this->var_; };
    std::string& var() { return this->var_; };
    bool var(const std::string& cmp) const { return (this->var_ == cmp); };
    std::string val() const { return this->val_; };
    std::string& val() { return this->val_; };
    bool val(const std::string& cmp) const { return (this->val_ == cmp); };
};

std::vector<args> get_args(const int& argc, char* argv[]) {
    std::vector<args> output;
    
    for (std::size_t i=0; i<argc - 1; i++) {
        std::string istring(argv[i+1]);
        if (istring.substr(0,2) == std::string("--")) {
            std::string::size_type f1 = istring.find("--") + 2;
            std::string::size_type f2 = istring.find("=");
            if (f2 == std::string::npos) {
                std::string iVar = istring.substr(f1);
                std::string iVal = "on";
                if (iVar.size() && iVal.size()) {
                    output.push_back(args(iVar, iVal));
                }
            } else if (f2 > f1) {
                std::string iVar = istring.substr(f1, f2 - f1);
                f2++;
                std::string iVal = istring.substr(f2, istring.size() - f2);
                if (iVar.size() && iVal.size()) {
                    output.push_back(args(iVar, iVal));
                }
            }
        } else {
            output.push_back(args("input", istring));
        }
    }
    return output;
}

int main(int argc, char* argv[])
{
    std::vector<std::string> inputFilename = { "" };
    std::string outputFilename = "";
    std::string method = "projection";
    bool normalise = true;
    bool harmonisedScaling = true;
    bool fullWidth = false;
    bool highQuality = false;
    bool thumbnail = false;
    
    std::vector<args> fswitch = get_args(argc, argv);
    if (fswitch.size() == 0) {
        fswitch.resize(1);
        fswitch[0].var() = "help";
        fswitch[0].val() = "";
    }
    for (std::size_t i=0; i<fswitch.size(); i++) {
        if (fswitch[i].var("help")) {
            std::cout << "\nby Rado Faletič 2017" << std::endl;
            std::cout << "usage: " << argv[0] << " file [options] " << std::endl << std::endl;
            std::cout << "below is a list of option flags:" << std::endl << std::endl;
            std::cout << "--input=<inputfile>" << std::endl << "\tthe input PNG file (" << inputFilename[0] << ")" << std::endl;
            std::cout << "--output=<outputfile>" << std::endl << "\tthe output PNG file (" << outputFilename << ")" << std::endl;
            std::cout << "--normalise=<on|off>" << std::endl << "\tnormalise the projections (" << (!normalise ? "off" : "on") << ")" << std::endl;
            std::cout << "--harmonisedscaling=<on|off>" << std::endl << "\tscale all colours by the same amounts (" << (!harmonisedScaling ? "off" : "on") << ")" << std::endl;
            std::cout << "--fullwidth" << std::endl << "\tkeep the full width of projection data (" << (fullWidth ? "on" : "off") << ")" << std::endl;
            std::cout << "--highquality" << std::endl << "\tuse the high-quality option (" << (highQuality ? "on" : "off") << ")" << std::endl;
            std::cout << "--thumbnail" << std::endl << "\tcreate a quick thumbnail (" << (thumbnail ? "on" : "off") << ")" << std::endl;
            std::cout << std::endl;
            return 1;
        } else if (fswitch[i].var("input") || fswitch[i].var("i")) {
            inputFilename.push_back(fswitch[i].val());
        } else if (fswitch[i].var("output") || fswitch[i].var("o")) {
            outputFilename = fswitch[i].val();
        } else if (fswitch[i].var("normalise") || fswitch[i].var("normalize")) {
            std::string n = fswitch[i].val();
            normalise = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE" || n == "off" || n == "OFF") ? false : true;
        } else if (fswitch[i].var("harmonise") || fswitch[i].var("harmonize") || fswitch[i].var("harmonised") || fswitch[i].var("harmonized") || fswitch[i].var("harmonisedscaling") || fswitch[i].var("harmonizedscaling") || fswitch[i].var("harmonisedScaling") || fswitch[i].var("harmonizedScaling")) {
            std::string n = fswitch[i].val();
            harmonisedScaling = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE" || n == "off" || n == "OFF") ? false : true;
        } else if (fswitch[i].var("fullwidth") || fswitch[i].var("fullWidth") || fswitch[i].var("full-width")) {
            std::string y = fswitch[i].val();
            fullWidth = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch[i].var("highquality") || fswitch[i].var("high-quality") || fswitch[i].var("hq")) {
            std::string y = fswitch[i].val();
            highQuality = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch[i].var("thumbnail") || fswitch[i].var("thumb-nail")) {
            std::string y = fswitch[i].val();
            thumbnail = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else {
            std::cout << "Unrecognised option '" << fswitch[i].var() << "'." << std::endl << " Use the --help option to learn more." << std::endl;
            throw; return 1;
        }
    }
    
    if (inputFilename.size() > 1) {
        outputFilename = "";
    }
    for (std::size_t i=0; i<inputFilename.size(); i++) {
        if (inputFilename[i].size()) {
            projections(inputFilename[i], outputFilename, normalise, harmonisedScaling, fullWidth, highQuality, thumbnail);
        }
    }
    
    return 0;
}
