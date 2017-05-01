/*
 sinogram.cpp
 
 A programme to create a sinogram from an image file.
 
 Rado Faletič (rado.faletic@me.com), 14th March 2017
 (drawn from: Rado Faletič. Tomographic reconstruction of shock layers flows. PhD thesis, The Australian National University, Canberra, May 2005.)
 */

#ifdef DEBUG
#include <iostream>
#endif

#include <cmath>
#include <future>
#include <sstream>
#include <string>
#include <thread>
#include <valarray>
#include <vector>

#include "file.h"
#include "geometry.h"
#include "sinogram.h"

void sinogram(const std::string& inputFilename,
			  std::string outputFilename,
			  size_t resolution,
			  size_t nAngles,
			  double start,
			  bool normalise)
{
	bool vertical = false;
#ifdef DEBUG
	std::cout << std::endl << "reading input image: “" << inputFilename << "”…";
	std::cout.flush();
#endif
	// read image file
	std::vector< std::valarray<double> > inputData;
	size_t nRows, nCols;
	if (!imageRead(inputFilename, nCols, nRows, inputData, vertical)) {
		throw;
		return;
	}
#ifdef DEBUG
	std::cout << " " << inputData.size() << " colour" << ((inputData.size() != 1) ? "s" : "") << std::endl;
#endif
	
#ifdef DEBUG
	std::cout << std::endl << "creating " << nCols << "×" << nRows << " grid…";
	std::cout.flush();
#endif
	// set up grid
	grid myGrid(nCols, nRows);
	myGrid.setData(inputData);
#ifdef DEBUG
	std::cout << " done" << std::endl;
#endif
	
#ifdef DEBUG
	std::cout << std::endl << "setting up projection quantities…";
	std::cout.flush();
#endif
	// set up basic quantities
	if (resolution == 0) {
		resolution = std::max(nCols, nRows); // this ensures we capture full side-on projections, but not full 45° projections
	}
	if (nAngles == 0) {
		//nAngles = size_t(std::sqrt(double(nCols * nCols + nRows * nRows)) + 0.5); // create a pretty sinogram, that is longer than it is tall
		nAngles = std::min(nCols, nRows);
	}
	std::vector< std::valarray<double> > outputData(inputData.size());
	for (size_t i=0; i<outputData.size(); i++) {
		outputData[i].resize(resolution * nAngles, 0.0);
	}
	std::valarray<bool> blanks(false, outputData[0].size());
	rotation rotate(0.0);
	std::vector< std::valarray<double> > iPoints(0);
	for (size_t i=0; i<resolution; i++) {
		std::valarray<double> iNode(0.0, 2);
		iNode[1] = (double(i) - double(resolution - 1) / 2);
		iPoints.push_back(iNode);
	}
	std::valarray<double> iGradient(0.0, 2);
	iGradient[0] = 1.0;
	size_t cpus = std::thread::hardware_concurrency();
#ifdef DEBUG
	std::cout << " " << nAngles << " angles and " << resolution << " projections per angle" << std::endl;
	std::cout << std::endl << "number of computer cores available… " << cpus << std::endl;
#endif
	
#ifdef DEBUG
	size_t percent = 0;
	std::cout << std::endl << "performing ray tracing… " << percent << "%";
	std::cout.flush();
#endif
	std::vector< std::future<bool> > rayTracers;
	for (size_t a=0; a<nAngles; a++) {
		rotate.set( ((double(180 * a)) / (double(nAngles)) + start ));
		std::valarray<double> gradient = rotate(iGradient);
		for (size_t r=0; r<resolution; r++) {
			size_t outputPosition = r * nAngles + a;
			std::vector<double*> projection(outputData.size());
			for (size_t i=0; i<projection.size(); i++) {
				projection[i] = &outputData[i][outputPosition];
			}
			if (rayTracers.size() >= cpus) {
				rayTracers[0].get();
				rayTracers.erase(rayTracers.begin());
				//for (size_t i=0; i<rayTracers.size(); i++) {
				//	rayTracers[i].get();
				//}
				//rayTracers.clear();
			}
            rayTracers.push_back(std::async(std::launch::async, &grid::rayTrace, &myGrid, line(gradient, rotate(iPoints[r])), &blanks[outputPosition], projection, normalise));
			//myGrid.rayTrace(line(gradient, rotate(iPoints[r])), &blanks[outputPosition], projection, normalise);
#ifdef DEBUG
			size_t newPercent = 100 * (a * resolution + r) / (resolution * nAngles);
			if (newPercent != percent) {
				std::ostringstream percentStream;
				percentStream << percent;
				for (size_t i=0; i<percentStream.str().size(); i++) {
					std::cout << "\b";
				}
				percent = newPercent;
				std::cout << "\b" << percent << "%";
				std::cout.flush();
			}
#endif
		}
	}
#ifdef DEBUG
	std::ostringstream percentStream;
	percentStream << percent;
	for (size_t i=0; i<percentStream.str().size(); i++) {
		std::cout << "\b";
	}
	std::cout << "\b100%… done" << std::endl;
	for (size_t i=0; i<rayTracers.size(); i++) {
		rayTracers[i].get();
	}
#endif
	
	if (!outputFilename.size()) {
		std::ostringstream outputFilenameStream;
		outputFilenameStream << inputFilename << "." << resolution << "r_" << nAngles << "a";
		outputFilenameStream << ((outputData.size() == 4) ? ".jpg" : ".png");
		outputFilename = outputFilenameStream.str();
	}
	
#ifdef DEBUG
	std::cout << std::endl << "writing output image: “" << outputFilename << "”…" << std::endl;
#endif
	if (!imageWrite(outputFilename, nAngles, resolution, outputData, blanks, vertical)) {
		throw;
		return;
	}
}
