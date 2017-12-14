/*
 radon.cpp
 
 A simple front-end for the radonTransform.cpp program.
 
 Rado Faletič (rado.faletic@me.com), 14th December 2017
 */

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "radonTransform.hpp"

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

std::vector<args> get_args(const int& argc, char* argv[])
{
    std::vector<args> output;
    
    for (auto i=0; i<argc - 1; i++) {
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

unsigned short int hex2dec(std::string hex)
{
    unsigned short int dec;
    std::stringstream ss;
    ss << std::hex << hex;
    ss >> dec;
    return dec;
}

int main(int argc, char* argv[])
{
    std::vector<std::string> inputFilenames = { };
    std::string outputFilename = "";
    bool normalise = true;
    bool harmonisedScaling = true;
    bool sinogram = false;
    bool highQuality = false;
    bool thumbnail = false;
    std::string forceGPU = "off";
    
    std::vector<args> fswitches = get_args(argc, argv);
    if (fswitches.size() == 0) {
        fswitches.resize(1);
        fswitches[0].var() = "help";
        fswitches[0].val() = "";
    }
    for (const auto& fswitch : fswitches) {
        if (fswitch.var("help")) {
            std::cout << std::endl;
            std::cout << "by Rado Faletič 2017" << std::endl;
            std::cout << "usage: " << argv[0] << " file [options] " << std::endl << std::endl;
            std::cout << "below is a list of option flags:" << std::endl << std::endl;
            std::cout << "--input=<inputfile>" << std::endl << "\tthe input PNG file" << ((inputFilenames.size()) ? " (“" + inputFilenames[0] + "”)" : "") << std::endl;
            std::cout << "--output=<outputfile>" << std::endl << "\tthe output PNG file" << ((outputFilename.length()) ? " (“" + outputFilename + "”)" : "") << std::endl;
            std::cout << "--normalise=<on|off>" << std::endl << "\tnormalise the projections (“" << (!normalise ? "off" : "on") << "”)" << std::endl;
            std::cout << "--harmonisedscaling=<on|off>" << std::endl << "\tscale all colours by the same amounts (“" << (!harmonisedScaling ? "off" : "on") << "”)" << std::endl;
            std::cout << "--sinogram" << std::endl << "\tkeep the full width of projection data (“" << (sinogram ? "on" : "off") << "”), turns off “normalise”" << std::endl;
            std::cout << "--highquality" << std::endl << "\tuse the high-quality option (“" << (highQuality ? "on" : "off") << "”)" << std::endl;
            std::cout << "--thumbnail" << std::endl << "\tcreate a quick thumbnail (“" << (thumbnail ? "on" : "off") << "”)" << std::endl;
            std::cout << "--gpu=<cuda|opencl|cpu|off>" << std::endl << "\tforce the use of CUDA or OpenCL GPU directives (“" << forceGPU << "”)" << std::endl;
            std::cout << std::endl;
            return 1;
        } else if (fswitch.var("input") || fswitch.var("i")) {
            inputFilenames.push_back(fswitch.val());
        } else if (fswitch.var("output") || fswitch.var("o")) {
            outputFilename = fswitch.val();
        } else if (fswitch.var("normalise") || fswitch.var("normalize")) {
            std::string n = fswitch.val();
            normalise = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE" || n == "off" || n == "OFF") ? false : true;
        } else if (fswitch.var("harmonise") || fswitch.var("harmonize") || fswitch.var("harmonised") || fswitch.var("harmonized") || fswitch.var("harmonisedscaling") || fswitch.var("harmonizedscaling") || fswitch.var("harmonisedScaling") || fswitch.var("harmonizedScaling")) {
            std::string n = fswitch.val();
            harmonisedScaling = (n == "no" || n == "NO" || n == "n" || n == "N" || n == "0" || n == "false" || n == "FALSE" || n == "off" || n == "OFF") ? false : true;
        } else if (fswitch.var("sinogram")) {
            std::string y = fswitch.val();
            sinogram = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch.var("highquality") || fswitch.var("high-quality") || fswitch.var("hq")) {
            std::string y = fswitch.val();
            highQuality = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch.var("thumbnail") || fswitch.var("thumb-nail")) {
            std::string y = fswitch.val();
            thumbnail = (y == "yes" || y == "YES" || y == "y" || y == "Y" || y == "1" || y == "true" || y == "TRUE" || y == "on" || y == "ON") ? true : false;
        } else if (fswitch.var("gpu") || fswitch.var("GPU")) {
            std::string gpu = fswitch.val();
            if (gpu == "cuda" || gpu == "CUDA") {
                forceGPU = "CUDA";
            } else if (gpu == "ocl" || gpu == "OCL" || gpu == "opencl" || gpu == "OpenCL" || gpu == "OPENCL") {
                forceGPU = "OpenCL";
            } else if (gpu == "cpu" || gpu == "CPU") {
                forceGPU = "CPU";
            }
        } else {
            std::cout << "Unrecognised option '" << fswitch.var() << "'." << std::endl << " Use the --help option to learn more." << std::endl;
            throw; return 1;
        }
    }
    
    if (inputFilenames.size() > 1) {
        outputFilename = "";
    }
    if (sinogram) {
        normalise = false;
    }
    for (const auto& inputFilename : inputFilenames) {
        if (inputFilename.size()) {
            radonTransform(inputFilename, outputFilename, normalise, harmonisedScaling, sinogram, highQuality, thumbnail, forceGPU);
        }
    }
    
    return 0;
}
