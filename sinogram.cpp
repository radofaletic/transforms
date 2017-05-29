/*
 main.cpp
 
 A simple front-end for the projection.cpp and fourierslice.cpp programs.
 
 Rado Faletič (rado.faletic@me.com), 13th April 2017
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
    args() : var_(""), val_("") { };
    std::string var() const { return this->var_; };
    std::string& var() { return this->var_; };
    bool var(const std::string& cmp) const { return (this->var_ == cmp); };
    std::string val() const { return this->val_; };
    std::string& val() { return this->val_; };
    bool val(const std::string& cmp) const { return (this->val_ == cmp); };
};

std::vector<args> get_args(const int& argc, char* argv[]) {
    std::vector<args> output;
    
    for (size_t i=0; i<argc - 1; i++) {
        std::string istring(argv[i+1]);
        if (istring.substr(0,2) == std::string("--")) {
            std::string::size_type f1 = istring.find("--") + 2;
            std::string::size_type f2 = istring.find("=");
            if (f2 > f1) {
                std::string iVar = istring.substr(f1, f2 - f1);
                f2++;
                std::string iVal = istring.substr(f2, istring.size() - f2);
                if (iVar.size() && iVal.size()) {
                    args iArgs;
                    iArgs.var() = iVar;
                    iArgs.val() = iVal;
                    output.push_back(iArgs);
                }
            }
        }
    }
    return output;
}

int main(int argc, char* argv[])
{
    std::string inputFilename = "./input.png";
    std::string outputFilename = "";
    std::string method = "projection";
    bool normalise = true;
    bool harmonisedScaling = false;
    bool fullWidth = false;
    bool highQuality = false;
    
    std::vector<args> fswitch = get_args(argc, argv);
    if (fswitch.size() == 0) {
        fswitch.resize(1);
        fswitch[0].var() = "help";
        fswitch[0].val() = "";
    }
    for (size_t i=0; i<fswitch.size(); i++) {
        if (fswitch[i].var("help")) {
            std::cout << "\nby Rado Faletič 2017" << std::endl;
            std::cout << "below is a list of flags:" << std::endl << std::endl;
            std::cout << "--input=<inputfile>" << std::endl << "\tthe input PNG file (" << inputFilename << ")" << std::endl;
            std::cout << "--output=<outputfile>" << std::endl << "\tthe output PNG file (" << outputFilename << ")" << std::endl;
            std::cout << "--normalise=<yes|no>" << std::endl << "\tnormalise the projections (" << (!normalise ? "no" : "yes") << ")" << std::endl;
            std::cout << "--harmonisedscaling=<yes|no>" << std::endl << "\tscale all colours by the same amounts (" << (harmonisedScaling ? "yes" : "no") << ")" << std::endl;
            std::cout << "--fullwidth=<yes|no>" << std::endl << "\tkeep the full width of projection data (" << (fullWidth ? "yes" : "no") << ")" << std::endl;
            std::cout << "--highquality=<yes|no>" << std::endl << "\tuse the high-quality option (" << (highQuality ? "yes" : "no") << ")" << std::endl;
            std::cout << std::endl;
            return 1;
        } else if (fswitch[i].var("input") || fswitch[i].var("i")) {
            inputFilename = fswitch[i].val();
        } else if (fswitch[i].var("output") || fswitch[i].var("o")) {
            outputFilename = fswitch[i].val();
        } else if (fswitch[i].var("normalise") || fswitch[i].var("normalize")) {
            std::string n = fswitch[i].val();
            normalise = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE") ? false : true;
        } else if (fswitch[i].var("harmonise") || fswitch[i].var("harmonize") || fswitch[i].var("harmonised") || fswitch[i].var("harmonized") || fswitch[i].var("harmonisedscaling") || fswitch[i].var("harmonizedscaling") || fswitch[i].var("harmonisedScaling") || fswitch[i].var("harmonizedScaling")) {
            std::string y = fswitch[i].val();
            harmonisedScaling = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch[i].var("fullwidth") || fswitch[i].var("fullWidth") || fswitch[i].var("full-width")) {
            std::string y = fswitch[i].val();
            fullWidth = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch[i].var("highquality") || fswitch[i].var("high-quality") || fswitch[i].var("hq")) {
            std::string y = fswitch[i].val();
            highQuality = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else {
            std::cout << "Unrecognised option '" << fswitch[i].var() << "'." << std::endl << " Use the --help option to learn more." << std::endl;
            throw; return 1;
        }
    }
    
    projections(inputFilename, outputFilename, normalise, harmonisedScaling, fullWidth, highQuality);
    
    return 0;
}
