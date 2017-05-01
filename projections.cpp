/*
 sinogram.cpp
 
 A programme to create a sinogram from an image file.
 
 Rado Faletič (rado.faletic@me.com), 22nd March 2017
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

#include <Magick++.h>

#include "sinogram.h"

class colourValarray
{
private:
    size_t stride_;
    std::valarray<double> values_;
public:
    colourValarray(const size_t& size = 0, const size_t& channels = 1) { this->resize(size, channels); };
    ~colourValarray() { };
    std::valarray<double> operator[] (const size_t& n) const { return this->values_[std::slice(n, 1, this->stride_)]; };
    double& operator() (const size_t& n, const size_t& channel = 0) { return this->values_[channel * this->stride_ + n]; };
    double operator() (const size_t& n, const size_t& channel = 0) const { return this->values_[channel * this->stride_ + n]; };
    size_t size() const { return this->stride_; };
    void resize(const size_t& size, const size_t& channels = 1) { this->stride_ = size; this->values_.resize(this->stride_ * channels, 0.0); };
    double min() const { double min = this->max(); for (size_t i=0; i<this->values_.size(); i++) { if (this->values_[i] > 0.0) min = std::min(min, this->values_[i]); }; return min; };
    double max() const { return this->values_.max(); };
};

void getMinMax(const Magick::Image& originalImage, const size_t& nChannels, double& min, double& max, const bool& matte = false)
{
    const size_t nCols = originalImage.columns();
    const size_t nRows = originalImage.rows();
    bool first = true;
    Magick::Image opacityChannel = ((matte) ? originalImage : nullptr);
    if (matte) {
        opacityChannel.modifyImage();
        opacityChannel.channel(Magick::OpacityChannel);
    }
    for (size_t channel=0; channel<nChannels; channel++) {
        Magick::Image image = originalImage;
        image.modifyImage();
        switch (nChannels) {
            case 1:
            image.channel(Magick::GrayChannel);
            break;
            case 3:
            switch (channel) {
                case 0:
                image.channel(Magick::RedChannel);
                break;
                case 1:
                image.channel(Magick::GreenChannel);
                break;
                case 2:
                image.channel(Magick::BlueChannel);
                break;
            }
            break;
            case 4:
            switch (channel) {
                case 0:
                image.channel(Magick::CyanChannel);
                break;
                case 1:
                image.channel(Magick::MagentaChannel);
                break;
                case 2:
                image.channel(Magick::YellowChannel);
                break;
                case 3:
                image.channel(Magick::BlackChannel);
                break;
            }
            break;
            default:
            return;
            break;
        }
        for (size_t row=0; row<nRows; row++) {
            const Magick::PixelPacket* rowPixels = image.getConstPixels(0, row, nCols, 1);
            const Magick::PixelPacket* rowOpacityPixels = (matte) ? opacityChannel.getConstPixels(0, row, nCols, 1) : nullptr;
            for (size_t column=0; column<nCols; column++) {
                const Magick::PixelPacket* pixel = rowPixels + column;
                const Magick::ColorGray pixelColour(*pixel);
                double colour = pixelColour.shade();
                bool opaque = false;
                if (matte) {
                    // Perform alpha blending: newColor = opacity * backgroundColor + (1 - opacity) * originalColor (note: we are assuming backgroundColor is zero)
                    const Magick::PixelPacket* pixelOpacity = rowOpacityPixels + column;
                    const Magick::ColorGray pixelOpacityColour(*pixelOpacity);
                    if (pixelOpacityColour.shade() == 1.0) {
                        opaque = true;
                    } else {
                        colour = (1.0 - pixelOpacityColour.shade()) * colour;
                    }
                }
                if (!opaque) {
                    if (first) {
                        min = colour;
                        max = colour;
                        first = false;
                    } else {
                        min = std::min(min, colour);
                        max = std::max(max, colour);
                    }
                }
            }
        }
    }
}

void rayTrace(const Magick::Image& image, const Magick::Image& opacity, const size_t& nCols, const bool& matte, const size_t& row, const size_t& channel, colourValarray* outputData)
{
    double projectedColour = 0.0;
    const Magick::PixelPacket* rowPixels = image.getConstPixels(0, row, nCols, 1);
    const Magick::PixelPacket* rowOpacityPixels = (matte) ? opacity.getConstPixels(0, row, nCols, 1) : nullptr;
    size_t nonZeros = 0;
    for (size_t column=0; column<nCols; column++) {
        const Magick::PixelPacket* pixel = rowPixels + column;
        const Magick::ColorGray pixelColour(*pixel);
        double newColour = 0.0;
        double pixelColourShade = pixelColour.shade();
        if (pixelColourShade > 0.0) {
            if (matte) {
                // Perform alpha blending: newColor = opacity * backgroundColor + (1 - opacity) * originalColor (note: we are assuming backgroundColor is zero)
                const Magick::PixelPacket* pixelOpacity = rowOpacityPixels + column;
                const Magick::ColorGray pixelOpacityColour(*pixelOpacity);
                newColour = (1.0 - pixelOpacityColour.shade()) * pixelColourShade;
                if (newColour < 0.0) {
                    newColour = 0.0;
                } else {
                    nonZeros++;
                }
            } else {
                newColour = pixelColourShade;
                nonZeros++;
            }
            projectedColour += newColour;
        }
    }
    if (nonZeros) {
        (*outputData)(row, channel) = projectedColour / nonZeros;
    }
}

void sinogram(const std::string& inputFilename,
              std::string outputFilename,
              double start,
              bool normalise)
{
    Magick::InitializeMagick(nullptr);
    
    /*
     read image file
     */
    
#ifdef DEBUG
    std::cout << std::endl << "reading input image: “" << inputFilename << "”…";
    std::cout.flush();
#endif
    // read the file with Magick++ so we don’t have to deal with low-level image readers and the gazillions of permutations in file formats
    Magick::Image originalImage;
    originalImage.modifyImage();
    originalImage.quiet(false);
    originalImage.read(inputFilename);
    // convert to a useable linear colorspace
    switch (originalImage.colorSpace()) {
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
        originalImage.colorSpace(Magick::RGBColorspace);
        break;
        // convert these to grayscale
        case Magick::Rec601LumaColorspace:
        case Magick::Rec709LumaColorspace:
        originalImage.colorSpace(Magick::GRAYColorspace);
        break;
        // leave these alone
        case Magick::RGBColorspace:
        case Magick::TransparentColorspace:
        case Magick::GRAYColorspace:
        case Magick::CMYKColorspace:
        default:
        break;
    }
    // get the number of colour channels and the matte/opacity
    size_t nChannels = 0;
    bool matte = false;
    Magick::ImageType myImageType = originalImage.type();
    switch (myImageType) {
        case Magick::PaletteType:
        case Magick::TrueColorType:
        nChannels = 3;
        break;
        case Magick::PaletteMatteType:
        case Magick::TrueColorMatteType:
        nChannels = 3;
        matte = true;
        break;
        case Magick::BilevelType:
        case Magick::GrayscaleType:
        nChannels = 1;
        break;
        case Magick::GrayscaleMatteType:
        nChannels = 1;
        matte = true;
        break;
        case Magick::ColorSeparationType:
        nChannels = 4;
        break;
        case Magick::ColorSeparationMatteType:
        nChannels = 4;
        matte = true;
        break;
        default:
        break;
    }
    double minOriginalPixelValue = 0.0;
    double maxOriginalPixelValue = 0.0;
    getMinMax(originalImage, nChannels, minOriginalPixelValue, maxOriginalPixelValue);
    std::string originalImageFiletype = originalImage.magick();
#ifdef DEBUG
    std::cout << " " << originalImageFiletype << "… " << nChannels << " colour" << ((nChannels != 1) ? "s" : "");
    if (matte) {
        std::cout << " (plus opacity)";
    }
    std::cout << std::endl;
    std::cout << "colour range: " << minOriginalPixelValue << " – " << maxOriginalPixelValue << std::endl;
#endif
    
    /*
     getting ready
     */
    
    originalImage.backgroundColor("black");
    size_t oRows = originalImage.rows();
    size_t oCols = originalImage.columns();
    double startingAngle = 0.0;
    bool vertical = false;
    if (oRows > oCols) {
        startingAngle = -90.0;
        vertical = true;
    }
    // set up basic quantities
#ifdef DEBUG
    std::cout << std::endl << "setting up projection quantities…";
    std::cout.flush();
#endif
    size_t resolution = std::max(oCols, oRows);
    size_t nAngles = std::min(oCols, oRows);
    std::vector< colourValarray > outputData(nAngles);
    size_t cpus = std::thread::hardware_concurrency();
#ifdef DEBUG
    std::cout << " " << nAngles << " angles and ~" << resolution << "± projections per angle" << std::endl;
    std::cout << std::endl << "number of computer cores available… " << cpus << std::endl;
#endif
    
    /*
     generate the sinogram values, angle-by-angle and row-by-row
     */
    
#ifdef DEBUG
    std::cout << std::endl << "performing ray tracing… ";
    size_t percentage = 0;
    std::string percentageString = "0%";
    std::cout << percentageString;
    std::cout.flush();
    size_t counter = 0;
    size_t denominator = nAngles * nChannels;
#endif
    for (size_t angle=0; angle<nAngles; angle++) {
        Magick::Image aImage = originalImage;
        aImage.modifyImage();
        aImage.rotate(-(startingAngle + (double(angle * 180)) / double(nAngles)));
        Magick::Image opacityChannel;
        if (matte) {
            opacityChannel = aImage;
            opacityChannel.modifyImage();
            opacityChannel.channel(Magick::OpacityChannel);
        }
        size_t nRows = aImage.rows();
        size_t nCols = aImage.columns();
        outputData[angle].resize(nRows, nChannels);
        for (size_t channel=0; channel<nChannels; channel++) {
            Magick::Image colourChannel(aImage);
            switch (nChannels) {
                case 1:
                colourChannel.channel(Magick::GrayChannel);
                break;
                case 3:
                switch (channel) {
                    case 0:
                    colourChannel.channel(Magick::RedChannel);
                    break;
                    case 1:
                    colourChannel.channel(Magick::GreenChannel);
                    break;
                    case 2:
                    colourChannel.channel(Magick::BlueChannel);
                    break;
                }
                break;
                case 4:
                switch (channel) {
                    case 0:
                    colourChannel.channel(Magick::CyanChannel);
                    break;
                    case 1:
                    colourChannel.channel(Magick::MagentaChannel);
                    break;
                    case 2:
                    colourChannel.channel(Magick::YellowChannel);
                    break;
                    case 3:
                    colourChannel.channel(Magick::BlackChannel);
                    break;
                }
                break;
            }
            std::vector< std::future<void> > rayTracers;
            for (size_t row=0; row<nRows; row++) {
                if (rayTracers.size() >= cpus) {
                    rayTracers[0].get();
                    rayTracers.erase(rayTracers.begin());
                }
                rayTracers.push_back(std::async(std::launch::async, rayTrace, colourChannel, opacityChannel, nCols, matte, row, channel, &(outputData[angle])));
            }
            for (size_t i=0; i<rayTracers.size(); i++) {
                rayTracers[i].get();
            }
#ifdef DEBUG
            counter += 100;
            size_t newPercentage = counter / denominator;
            if (newPercentage != percentage) {
                percentage = newPercentage;
                for (size_t ss=0; ss<percentageString.size(); ss++) {
                    std::cout << "\b";
                }
                std::ostringstream percentageStream;
                percentageStream << percentage << "%";
                percentageString = percentageStream.str();
                std::cout << percentageString;
                std::cout.flush();
            }
#endif
        }
    }
    
#ifdef DEBUG
    for (size_t i=0; i<percentageString.size(); i++) {
        std::cout << "\b";
    }
    std::cout << "100%… done" << std::endl;
#endif
    
    
    /*
     write image file
     */
    
    if (!outputFilename.size()) {
        outputFilename = inputFilename;
        size_t periodPosition = outputFilename.rfind(".");
        if (periodPosition != std::string::npos && inputFilename.size() - 5 <= periodPosition) {
            outputFilename = inputFilename.substr(0, periodPosition);
        }
        outputFilename += ".sinogram";
        if (originalImageFiletype == "JPEG" || originalImageFiletype == "JPG" || originalImageFiletype == "JBIG" || originalImageFiletype == "JP2" || originalImageFiletype == "JPC" || originalImageFiletype == "JNG" || originalImageFiletype == "MPEG" || originalImageFiletype == "MPG" || originalImageFiletype == "M2V") {
            outputFilename += ".jpg";
        } else {
            outputFilename += ".png";
        }
    }
    
#ifdef DEBUG
    std::cout << std::endl << "writing output image: “" << outputFilename << "”…";
#endif
    double minPixelValue = outputData[0].min();
    double maxPixelValue = 0.0;
    size_t maxResolution = 0;
    for (size_t angle=0; angle<nAngles; angle++) {
        minPixelValue = std::min(minPixelValue, outputData[angle].min());
        maxPixelValue = std::max(maxPixelValue, outputData[angle].max());
        maxResolution = std::max(maxResolution, outputData[angle].size());
    }
    //const double scale = (maxPixelValue != minPixelValue) ? (MaxRGBDouble / std::abs(maxPixelValue - minPixelValue)) : 1.0;
    //const double shift = - scale * minPixelValue;
    const double scale = (maxPixelValue != minPixelValue) ? ((maxOriginalPixelValue - minOriginalPixelValue) / (maxPixelValue - minPixelValue)) : 1.0;
    const double shift = minOriginalPixelValue - scale * minPixelValue;
    
    Magick::Geometry myGeometry(nAngles, maxResolution);
    
    Magick::Image outputImage(myGeometry, "black");
    outputImage.modifyImage();
    outputImage.quality(100);
    switch (nChannels) {
        case 1:
        outputImage.type(Magick::GrayscaleMatteType);
        //outputImage.type(Magick::GrayscaleType);
        break;
        case 3:
        outputImage.type(Magick::TrueColorMatteType);
        //outputImage.type(Magick::TrueColorType);
        break;
        case 4:
        outputImage.type(Magick::ColorSeparationMatteType);
        //outputImage.type(Magick::ColorSeparationType);
        break;
        default:
        break;
    }
    Magick::IndexPacket* outputImageIndexes = outputImage.getIndexes();
    for (size_t y=0; y<maxResolution; y++) {
        Magick::PixelPacket* outputRowPixelCache = outputImage.getPixels(0, y, nAngles, 1);
        for (size_t x=0; x<nAngles; x++) {
            size_t realY = y;
            bool blank = false;
            size_t outputDataSize = outputData[x].size();
            if (maxResolution != outputDataSize) {
                size_t resolutionShift = (maxResolution - outputDataSize) / 2;
                if (resolutionShift && (y < resolutionShift || resolutionShift + outputDataSize <= y)) {
                    blank = true;
                }
                realY = y - resolutionShift;
            }
            if (blank) {
                /*
                 if (nChannels == 4) {
                 Magick::IndexPacket* outputImageIndex = outputImageIndexes + y * nAngles + x;
                 *outputImageIndex = MaxRGB;
                 } else {
                 Magick::Color color(0, 0, 0, TransparentOpacity);
                 Magick::PixelPacket* outputPixel = outputRowPixelCache + x;
                 *outputPixel = color;
                 }
                 */
            } else {
                Magick::Quantum colorQuantum = 0;
                Magick::Color color(colorQuantum, colorQuantum, colorQuantum, OpaqueOpacity);
                switch (nChannels) {
                    case 1:
                    colorQuantum = MaxRGBDouble * (scale * outputData[x](realY, 0) + shift);
                    color.redQuantum(colorQuantum);
                    color.greenQuantum(colorQuantum);
                    color.blueQuantum(colorQuantum);
                    break;
                    case 3:
                    colorQuantum = MaxRGBDouble * (scale * outputData[x](realY, 0) + shift);
                    color.redQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale * outputData[x](realY, 1) + shift);
                    color.greenQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale * outputData[x](realY, 2) + shift);
                    color.blueQuantum(colorQuantum);
                    break;
                    case 4:
                    colorQuantum = MaxRGBDouble * (scale * outputData[x](realY, 0) + shift);
                    color.redQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale * outputData[x](realY, 1) + shift);
                    color.greenQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale * outputData[x](realY, 2) + shift);
                    color.blueQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale * outputData[x](realY, 3) + shift);
                    color.alphaQuantum(colorQuantum);
                    break;
                    default:
                    break;
                }
                Magick::PixelPacket* outputPixel = outputRowPixelCache + x;
                *outputPixel = color;
            }
        }
    }
    
    if (!vertical && maxResolution > nAngles) {
        outputImage.rotate(90.0);
    }
    outputImage.write(outputFilename);
#ifdef DEBUG
    std::cout << "done" << std::endl << std::endl;
#endif
}
