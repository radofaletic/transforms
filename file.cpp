/*
 file.cpp
 
 Functions for reading/writing a local image file, and putting it into an appropriate data array. Basically, a purpose-specific wrapper for Magick++ (a C++ interface for the GraphicsMagick libraries, http://www.graphicsmagick.org/).
 
 Rado Faletič (rado.faletic@me.com), 14th March 2017
 */

#include <algorithm>
#include <cmath>
#include <string>
#include <valarray>
#include <vector>

#include <Magick++.h>

#include "file.h"

bool imageRead(const std::string& myImgFilename,
			   size_t& nCols, size_t& nRows,
			   std::vector< std::valarray<double> >& pixelData,
			   bool& vertical)
{
	Magick::InitializeMagick(nullptr);
	
	// read the file with Magick++ so we don’t have to deal with low-level image readers and the gazillions of permutations in file formats
	Magick::Image myImage;
	myImage.quiet(false);
	try {
		myImage.read(myImgFilename);
	} catch (...) {
		return false;
	}
	nRows = myImage.rows();
	nCols = myImage.columns();
	if (nRows > nCols) {
		myImage.rotate(-90.0);
		nRows = myImage.rows();
		nCols = myImage.columns();
		vertical = true;
	}
	
	// optimize the colorspace description
	//myImage.type(Magick::OptimizeType);
	
	// convert to a useable linear colorspace
	Magick::ColorspaceType myColorSpace = myImage.colorSpace();
	switch (myColorSpace) {
			// convert these to straight RGB
		case Magick::UndefinedColorspace:
		case Magick::OHTAColorspace:
		case Magick::XYZColorspace:
		case Magick::YCCColorspace:
		case Magick::YIQColorspace:
		case Magick::YPbPrColorspace:
		case Magick::YUVColorspace:
		case Magick::sRGBColorspace:
		case Magick::HSLColorspace:
		case Magick::HWBColorspace:
		case Magick::LABColorspace:
		case Magick::CineonLogRGBColorspace:
		case Magick::Rec601YCbCrColorspace:
		case Magick::Rec709YCbCrColorspace:
			myImage.colorSpace(Magick::RGBColorspace);
			break;
			
			// convert these to grayscale
		case Magick::Rec601LumaColorspace:
		case Magick::Rec709LumaColorspace:
			myImage.colorSpace(Magick::GRAYColorspace);
			break;
			
			// leave these alone
		case Magick::RGBColorspace:
		case Magick::TransparentColorspace:
		case Magick::GRAYColorspace:
		case Magick::CMYKColorspace:
		default:
			break;
	}
	
	// ready the data arrays
	size_t nChannels = 0;
	Magick::ImageType myImageType = myImage.type();
	switch (myImageType) {
		case Magick::PaletteType:
		case Magick::PaletteMatteType:
		case Magick::TrueColorType:
		case Magick::TrueColorMatteType:
			nChannels = 3;
			break;
		case Magick::BilevelType:
		case Magick::GrayscaleType:
		case Magick::GrayscaleMatteType:
			nChannels = 1;
			break;
		case Magick::ColorSeparationType:
		case Magick::ColorSeparationMatteType:
			nChannels = 4;
			break;
		default:
			break;
	}
	pixelData.resize(nChannels);
	for (size_t i=0; i<pixelData.size(); i++) {
		pixelData[i].resize(nCols * nRows, 0.0);
	}
	std::vector<double> backgroundColors;
	Magick::ColorRGB myBackgroundColorRGB;
	Magick::ColorGray myBackgroundColorGray;
	switch (myImageType) {
		case Magick::PaletteMatteType:
		case Magick::TrueColorMatteType:
			backgroundColors.resize(nChannels);
			myBackgroundColorRGB = myImage.backgroundColor();
			backgroundColors[0] = 0.0;//myBackgroundColorRGB.red();
			backgroundColors[1] = 0.0;myBackgroundColorRGB.green();
			backgroundColors[2] = 0.0;myBackgroundColorRGB.blue();
			break;
		case Magick::GrayscaleMatteType:
			backgroundColors.resize(nChannels);
			myBackgroundColorGray = myImage.backgroundColor();
			backgroundColors[0] = 0.0;myBackgroundColorGray.shade();
			break;
		case Magick::ColorSeparationMatteType:
			backgroundColors.resize(nChannels);
			for (size_t bgc_=0; bgc_<backgroundColors.size(); bgc_++) {
				backgroundColors[0] = 0.0;myBackgroundColorRGB.red();
				backgroundColors[1] = 0.0;myBackgroundColorRGB.green();
				backgroundColors[2] = 0.0;myBackgroundColorRGB.blue();
				backgroundColors[3] = 0.0;myBackgroundColorRGB.alpha();
			}
			break;
		default:
			break;
	}
	
	// put pixel color values into data arrays, correcting for opacity where necessary
	Magick::Image myOpacity;
	bool opacity = false;
	switch (myImageType) {
		case Magick::PaletteMatteType:
		case Magick::TrueColorMatteType:
		case Magick::GrayscaleMatteType:
		case Magick::ColorSeparationMatteType:
			opacity = true;
			myOpacity = myImage;
			myOpacity.channel(Magick::OpacityChannel);
			break;
		default:
			break;
	}
	for (size_t c_=0; c_<nChannels; c_++) {
		Magick::Image myImageChannel(myImage);
		switch (myImageType) {
			case Magick::PaletteType:
			case Magick::PaletteMatteType:
			case Magick::TrueColorType:
			case Magick::TrueColorMatteType:
				switch (c_) {
					case 0:
						myImageChannel.channel(Magick::RedChannel);
						break;
					case 1:
						myImageChannel.channel(Magick::GreenChannel);
						break;
					case 2:
						myImageChannel.channel(Magick::BlueChannel);
						break;
				}
				break;
			case Magick::BilevelType:
			case Magick::GrayscaleType:
			case Magick::GrayscaleMatteType:
				myImageChannel.channel(Magick::GrayChannel);
				break;
			case Magick::ColorSeparationType:
			case Magick::ColorSeparationMatteType:
				switch (c_) {
					case 0:
						myImageChannel.channel(Magick::CyanChannel);
						break;
					case 1:
						myImageChannel.channel(Magick::MagentaChannel);
						break;
					case 2:
						myImageChannel.channel(Magick::YellowChannel);
						break;
					case 3:
						myImageChannel.channel(Magick::BlackChannel);
						break;
				}
				break;
			default:
				break;
		}
		
		for (size_t y_=0; y_<nRows; y_++) {
			const Magick::PixelPacket* myRowPixelCache = myImageChannel.getConstPixels(0, y_, nCols, 1);
			Magick::PixelPacket* myOpacityRowPixelCache;
			if (opacity) {
				myOpacityRowPixelCache = myOpacity.getPixels(0, y_, nCols, 1);
			}
			for (size_t x_=0; x_<nCols; x_++) {
				const Magick::PixelPacket* myPixel = myRowPixelCache + x_;
				const Magick::ColorGray myPixelColor(*myPixel);
				double newColor = 0.0;
				if (opacity) {
					// Perform alpha blending: newColor = opacity * backgroundColor + (1 - opacity) * originalColor
					const Magick::PixelPacket* myPixelOpacity = myOpacityRowPixelCache + x_;
					const Magick::ColorGray myOpacityPixelColour(*myPixelOpacity);
					double myOpacityShade = myOpacityPixelColour.shade();
					newColor = myOpacityShade * backgroundColors[c_] + (1.0 - myOpacityShade) * myPixelColor.shade();
					if (newColor < 0.0) {
						newColor = 0.0;
					}
				} else {
					newColor = myPixelColor.shade();
				}
				const size_t myX = x_;
				const size_t myY = nRows - 1 - y_;
				pixelData[c_][myY * nCols + myX] = newColor;
			}
		}
	}
	return true;
}



bool imageWrite(const std::string& myImgFilename,
				const size_t& nCols, const size_t& nRows,
				const std::vector< std::valarray<double> >& pixelData,
				const std::valarray<bool>& blanks,
				const bool& vertical)
{
	if (!pixelData.size()) {
		return false;
	}
	bool transparency = true;
	// calculate value to scale the data to Magic++ internal values (newvalue = scale * oldvalue + shift)
	double minPixelValue = 0.0;
	double maxPixelValue = 0.0;
	for (size_t i=0; i<pixelData.size(); i++) {
		minPixelValue = std::min(minPixelValue, pixelData[i][!blanks].min());
		maxPixelValue = std::max(maxPixelValue, pixelData[i].max());
	}
	const double scale = (maxPixelValue != minPixelValue) ? (MaxRGBDouble / std::abs(maxPixelValue - minPixelValue)) : 1.0;
	const double shift = - scale * minPixelValue;
	
	Magick::InitializeMagick(nullptr);
	Magick::Geometry myGeometry(nCols, nRows);
	
	Magick::Image myImage(myGeometry, "black");
	myImage.quality(100);
	
	const size_t nChannels = pixelData.size();
	switch (nChannels) {
		case 1:
			if (transparency) {
				myImage.type(Magick::GrayscaleMatteType);
			} else {
				myImage.type(Magick::GrayscaleType);
			}
			break;
		case 3:
			if (transparency) {
				myImage.type(Magick::TrueColorMatteType);
			} else {
				myImage.type(Magick::TrueColorType);
			}
			break;
		case 4:
			if (transparency) {
				myImage.type(Magick::ColorSeparationMatteType);
			} else {
				myImage.type(Magick::ColorSeparationType);
			}
			break;
		default:
			break;
	}
	Magick::IndexPacket* myImageIndexes = myImage.getIndexes();
	for (size_t y_=0; y_<nRows; y_++) {
		Magick::PixelPacket* myRowPixelCache = myImage.getPixels(0, y_, nCols, 1);
		for (size_t x_=0; x_<nCols; x_++) {
			Magick::Quantum myColorQuantum = 0;
			Magick::Color myColor(myColorQuantum, myColorQuantum, myColorQuantum, OpaqueOpacity);
			const size_t myPosition = (nRows - 1 - y_) * nCols + x_;
			switch (nChannels) {
				case 1:
					if (transparency && blanks[myPosition]) {
						myColor.alphaQuantum(MaxRGB);
					} else {
						myColorQuantum = (scale * pixelData[0][myPosition] + shift);
						myColor.redQuantum(myColorQuantum);
						myColor.greenQuantum(myColorQuantum);
						myColor.blueQuantum(myColorQuantum);
					}
					break;
				case 3:
					if (transparency && blanks[myPosition]) {
						myColor.alphaQuantum(MaxRGB);
					} else {
						myColorQuantum = (scale * pixelData[0][myPosition] + shift);
						myColor.redQuantum(myColorQuantum);
						myColorQuantum = (scale * pixelData[1][myPosition] + shift);
						myColor.greenQuantum(myColorQuantum);
						myColorQuantum = (scale * pixelData[2][myPosition] + shift);
						myColor.blueQuantum(myColorQuantum);
					}
					break;
				case 4:
					if (!blanks[myPosition]) {
						myColorQuantum = (scale * pixelData[0][myPosition] + shift);
						myColor.redQuantum(myColorQuantum);
						myColorQuantum = (scale * pixelData[2][myPosition] + shift);
						myColor.greenQuantum(myColorQuantum);
						myColorQuantum = (scale * pixelData[1][myPosition] + shift);
						myColor.blueQuantum(myColorQuantum);
						myColorQuantum = (scale * pixelData[3][myPosition] + shift);
						myColor.alphaQuantum(myColorQuantum);
					}
					break;
				default:
					break;
			}
			Magick::PixelPacket* myPixel = myRowPixelCache + x_;
			*myPixel = myColor;
			if (nChannels == 4 && transparency && blanks[myPosition]) {
				Magick::IndexPacket* myImageIndex = myImageIndexes + y_ * nCols + x_;
				*myImageIndex = MaxRGB;
			}
		}
	}
	if (!vertical && nRows > nCols) {
		myImage.rotate(-90.0);
	}
	
	try {
		myImage.write(myImgFilename);
	} catch (...) {
		return false;
	}
	return true;
}
