/*
 main.cpp
 
 A simple front-end for the sinogram.cpp program.
 
 Rado Faletič (rado.faletic@me.com), 14th February 2017
 */

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "sinogram.h"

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
	size_t resolution = 0;
	size_t nAngles = 0;
	double start = 0.0;
	bool normalise = true;
	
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
			std::cout << "--resolution=<res>" << std::endl << "\tthe number of data points in each projection (determined by file)" << std::endl;
			std::cout << "--angles=<nAngles>" << std::endl << "\tthe number of angles, or projections (determined by file)" << std::endl;
			std::cout << "--start=<angle>" << std::endl << "\tstarting angle (" << start << "°)" << std::endl;
			std::cout << "--normalise=<yes/no>" << std::endl << "\tnormalise the projections (" << (normalise ? "yes" : "no") << ")" << std::endl << std::endl;
			return 1;
		} else if (fswitch[i].var("input") || fswitch[i].var("i")) {
			inputFilename = fswitch[i].val();
		} else if (fswitch[i].var("output") || fswitch[i].var("o")) {
			outputFilename = fswitch[i].val();
		} else if (fswitch[i].var("resolution") || fswitch[i].var("res")) {
			std::istringstream choice(fswitch[i].val());
			choice >> resolution;
		} else if (fswitch[i].var("angles")) {
			std::istringstream choice(fswitch[i].val());
			choice >> nAngles;
		} else if (fswitch[i].var("start") || fswitch[i].var("starting")) {
			std::istringstream choice(fswitch[i].val());
			choice >> start;
		} else if (fswitch[i].var("normalise")) {
			std::istringstream choice(fswitch[i].val());
			std::string n;
			choice >> n;
			normalise = ((n == "yes" || n == "YES" || n == "true" || n == "normalise") ? true : false);
		} else {
			std::cout << "Unrecognised option '" << fswitch[i].var() << "'." << std::endl << " Use the --help option to learn more." << std::endl;
			throw; return 1;
		}
	}
	
#ifdef DEBUG
	std::cout << std::endl << "starting…" << std::endl;
#endif
	sinogram(inputFilename, outputFilename, resolution, nAngles, start, normalise);
	
	return 0;
}
