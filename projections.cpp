/*
 projections.cpp
 
 A programme to create a sinogram from an image file, via rotating the input image and adding pixel values across each row
 
 Rado Faletič (rado.faletic@me.com), 5th June 2017
 */

#ifdef DEBUG
#include <iostream>
#include <sstream>
#endif

#include <future>
#include <limits>
#include <string>
#include <valarray>
#include <vector>

#include <Magick++.h>

#include "magickhelpers.h"
#include "projections.h"


/*
 define the “colourValarray”, basically a generic std::valarray where each stride represents one colour channel
 */
class colourValarray
{
private:
    std::size_t stride_;
    std::valarray<double> values_;
public:
    colourValarray(const std::size_t& size = 0, const unsigned short int& channels = 1) { this->resize(size, channels); };
    ~colourValarray() { };
    std::valarray<double> operator[] (const std::size_t& n) const { return this->values_[std::slice(n, 1, this->stride_)]; };
    double& operator() (const std::size_t& n, const unsigned short int& channel = 0) { return this->values_[channel * this->stride_ + n]; };
    double operator() (const std::size_t& n, const unsigned short int& channel = 0) const { return this->values_[channel * this->stride_ + n]; };
    std::size_t size() const { return this->stride_; };
    void resize(const std::size_t& size, const unsigned short int& channels = 1) { this->stride_ = size; this->values_.resize(this->stride_ * channels, 0.0); };
    double min() const { double min = this->max(); for (std::size_t i=0; i<this->values_.size(); i++) { if (this->values_[i] > 0.0) min = std::min(min, this->values_[i]); }; return min; };
    double max() const { return this->values_.max(); };
    double min(const unsigned short int& channel) const {
        double min = this->max(channel);
        for (std::size_t i=channel * this->stride_; i<(channel + 1) * this->stride_; i++) {
            if (this->values_[i] > 0.0) min = std::min(min, this->values_[i]);
        };
        return min;
    };
    double max(const unsigned short int& channel) const {
        return (this->values_[std::slice(channel * this->stride_, this->stride_, 1)]).max();
    };
};


/*
 add up all of the scalar colour values (for each channel) along each row of an image
 */
const double rayTraceNumericFloor = 1000.0 * std::numeric_limits<double>::epsilon();
void rayTrace(const Magick::Image& image, const Magick::IndexPacket* indexes, const std::size_t& resolution, const std::size_t& row, const unsigned short int& nChannels, colourValarray* outputData, const bool& normalise = true)
{
    std::valarray<double> projectedColours(0.0, nChannels);
    const Magick::PixelPacket* rowPixels = image.getConstPixels(0, row, resolution, 1);
    double nonZero = 0.0;
    for (std::size_t column=0; column<resolution; column++) {
        const double alpha = (nChannels == 4) ? double(MaxRGB - *(indexes + row * resolution + column)) / double(MaxRGB) : 1.0 - (Magick::Color(*(rowPixels + column))).alpha();
        if (alpha > 0.0) {
            for (unsigned short int channel=0; channel<nChannels; channel++) {
                switch (channel) {
                    case 0:
                        projectedColours[channel] += (nChannels == 1) ? alpha * (Magick::ColorGray(*(rowPixels + column))).shade() : alpha * (Magick::ColorRGB(*(rowPixels + column))).red();
                        break;
                    case 1:
                        projectedColours[channel] += alpha * (Magick::ColorRGB(*(rowPixels + column))).green();
                        break;
                    case 2:
                        projectedColours[channel] += alpha * (Magick::ColorRGB(*(rowPixels + column))).blue();
                        break;
                    case 3:
                        projectedColours[channel] += alpha * (Magick::ColorRGB(*(rowPixels + column))).alpha();
                        break;
                }
            }
            nonZero += alpha;
        }
    }
    for (unsigned short int channel=0; channel<nChannels; channel++) {
        (*outputData)(row, channel) = (nonZero >= rayTraceNumericFloor) ? ((!normalise) ? projectedColours[channel] : projectedColours[channel] / double(nonZero)) : 0.0;
    }
}


/*
 generate sinogram
 */
void projections(const std::string& inputFilename,
                 std::string outputFilename,
                 const bool& normalise,
                 const bool& harmonisedScaling,
                 const bool& fullWidth,
                 const bool& highQuality,
                 const bool& thumbnail)
{
    Magick::InitializeMagick(nullptr);
    const std::size_t thumbnailSize = 240;
    
    
    /*
     read image file
     */
    
#ifdef DEBUG
    std::cout << std::endl << "reading input image: “" << inputFilename << "”…";
    std::cout.flush();
#endif
    // read the file with Magick++ so we don’t have to deal with low-level image readers and the gazillions of permutations in file formats
    Magick::Image* originalImage = new Magick::Image;
    unsigned short int nChannels = 0;
    bool matte = false;
    readImage(originalImage, inputFilename, nChannels, matte);
    originalImage->modifyImage();
    switch (originalImage->orientation()) {
        case Magick::TopLeftOrientation:
            break;
        case Magick::TopRightOrientation:
            originalImage->flop();
            break;
        case Magick::BottomRightOrientation:
            originalImage->flip();
            originalImage->flop();
            break;
        case Magick::BottomLeftOrientation:
            originalImage->flip();
            break;
        case Magick::LeftTopOrientation:
            originalImage->rotate(90);
            originalImage->flip();
            break;
        case Magick::RightTopOrientation:
            originalImage->rotate(90);
            break;
        case Magick::RightBottomOrientation:
            originalImage->rotate(90);
            originalImage->flop();
            break;
        case Magick::LeftBottomOrientation:
            originalImage->rotate(270);
            break;
        case Magick::UndefinedOrientation: default:
            break;
    }
    std::size_t oCols = originalImage->columns();
    std::size_t oRows = originalImage->rows();
    if (thumbnail && (oCols > thumbnailSize || oRows > thumbnailSize)) {
        std::size_t thumbCols = oCols;
        std::size_t thumbRows = oRows;
        if (thumbCols == std::max(oCols, oRows)) {
            thumbCols = thumbnailSize;
            thumbRows = std::ceil(double(thumbnailSize * oRows) / double(oCols));
        } else {
            thumbCols = std::ceil(double(thumbnailSize * oCols) / double(oRows));
            thumbRows = thumbnailSize;
        }
        originalImage->resize(Magick::Geometry(thumbCols, thumbRows), Magick::MitchellFilter);
    }
    
    // find the minimum and maximum values in each colour channel
    std::valarray<double> minOriginalPixelValue(1.0, nChannels);
    std::valarray<double> maxOriginalPixelValue(0.0, nChannels);
    getMinMax(originalImage, nChannels, minOriginalPixelValue, maxOriginalPixelValue, matte);
    if (harmonisedScaling) {
        minOriginalPixelValue.resize(nChannels, minOriginalPixelValue.min());
        maxOriginalPixelValue.resize(nChannels, maxOriginalPixelValue.max());
    }
    std::string originalImageFiletype = originalImage->magick();
#ifdef DEBUG
    std::cout << " " << originalImageFiletype << "… " << nChannels << " colour" << ((nChannels != 1) ? "s" : "");
    if (matte) {
        std::cout << " (plus opacity)";
    }
    std::cout << std::endl;
    std::cout << "colour range: ";
    if (!harmonisedScaling) {
        std::cout << "(";
        for (unsigned short int channel=0; channel<nChannels; channel++) {
            if (channel) {
                std::cout << ", ";
            }
            std::cout << minOriginalPixelValue[channel];
        }
        std::cout << ") – (";
        for (unsigned short int channel=0; channel<nChannels; channel++) {
            if (channel) {
                std::cout << ", ";
            }
            std::cout << maxOriginalPixelValue[channel];
        }
        std::cout << ")";
    } else {
        std::cout << "(" << minOriginalPixelValue[0] << " – " << maxOriginalPixelValue[0] << ") (harmonised scaling)";
    }
    std::cout << std::endl;
#endif
    
    
    /*
     getting ready
     */
    
#ifdef DEBUG
    std::cout << std::endl << "setting up…" << std::endl;
#endif
    Magick::Color transparentBlack("black");
    switch (nChannels) {
        case 4:
        break;
        default:
        transparentBlack.alpha(1.0);
        break;
    }
    oCols = originalImage->columns();
    oRows = originalImage->rows();
    originalImage->modifyImage();
    originalImage->quality(100);
    // convert the image to a more useful type
    switch (originalImage->type()) {
        case Magick::PaletteType:
            originalImage->type(Magick::PaletteMatteType);
            break;
        case Magick::TrueColorType:
            originalImage->type(Magick::TrueColorMatteType);
            break;
        case Magick::BilevelType:
        case Magick::GrayscaleType:
            originalImage->type(Magick::GrayscaleMatteType);
            break;
        case Magick::ColorSeparationType:
            originalImage->type(Magick::ColorSeparationMatteType);
            break;
        case Magick::PaletteMatteType:
        case Magick::TrueColorMatteType:
        case Magick::GrayscaleMatteType:
        case Magick::ColorSeparationMatteType:
#ifdef DEBUG
            std::cout << " · flatenning opacity" << std::endl;
#endif
            flattenImage(originalImage, oCols, oRows, nChannels);
        default:
            break;
    }
    // stretch the image into a perfect square, and double the resolution if the high-quality option is enabled
    std::size_t resolution = std::max(oCols, oRows);
#ifdef DEBUG
    std::cout << " · setting resolution: " << resolution;
    if (thumbnail) {
        std::cout << " (thumbnail)";
    }
#endif
    if (highQuality) {
        resolution *= 2;
#ifdef DEBUG
        std::cout << " (with high-quality option)";
#endif
    }
#ifdef DEBUG
    std::cout << std::endl;
#endif
    Magick::Image* squareImage = new Magick::Image(*originalImage);
    squareImage->modifyImage();
    Magick::Geometry square(resolution, resolution);
    square.aspect(true);
    if (fullWidth) {
        std::size_t fittedResolution = std::ceil(std::sqrt((resolution * resolution) / 2.0));
        Magick::Geometry fittedSquare(fittedResolution, fittedResolution);
        squareImage->resize(fittedSquare, Magick::MitchellFilter);
        squareImage->extent(square, transparentBlack, Magick::CenterGravity);
    } else if (oCols != oRows || highQuality) {
        squareImage->resize(square, Magick::MitchellFilter);
    }
    std::vector< colourValarray > outputData(resolution);
    
    // set the default background colour to be transparent black
    squareImage->backgroundColor(transparentBlack);
    
    
    /*
     generate the sinogram values, angle-by-angle and row-by-row
     */
    
#ifdef DEBUG
    std::cout << std::endl << "performing ray tracing";
    if (thumbnail) {
        std::cout << " (creating thumbnail)";
    } else if (fullWidth && !normalise) {
        std::cout << " (full projection width & no normalisation)";
    } else if (!normalise) {
        std::cout << " (no normalisation)";
    } else if (fullWidth) {
        std::cout << " (full projection width)";
    }
    std::cout << "… ";
    unsigned short int percentage = 0;
    std::string percentageString = "0%";
    std::cout << percentageString;
    std::cout.flush();
#endif
    for (std::size_t angle=0; angle<resolution; angle++) {
        Magick::Image aImage = *squareImage;
        aImage.modifyImage();
        if (angle) {
            aImage.rotate(-double(angle * 180) / double(resolution));
            std::size_t aCols = aImage.columns();
            std::size_t aRows = aImage.rows();
            square.xOff((aCols > resolution) ? double(aCols - resolution) / 2.0 : 0);
            square.yOff((aRows > resolution) ? double(aRows - resolution) / 2.0 : 0);
            aImage.crop(square);
        }
        const Magick::IndexPacket* imageIndexes = (nChannels == 4) ? aImage.getIndexes() : nullptr;
        outputData[angle].resize(resolution, nChannels);
        
        std::vector< std::future<void> > rayTracers;
        for (std::size_t row=0; row<resolution; row++) {
            rayTracers.push_back(std::async(std::launch::async, rayTrace, aImage, imageIndexes, resolution, row, nChannels, &(outputData[angle]), normalise));
        }
        for (std::size_t i=0; i<rayTracers.size(); i++) {
            rayTracers[i].get();
        }
#ifdef DEBUG
        unsigned short int newPercentage = double(100 * angle) / double(resolution);
        if (newPercentage != percentage) {
            percentage = newPercentage;
            for (std::size_t ss=0; ss<percentageString.size(); ss++) {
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
    delete squareImage;
#ifdef DEBUG
    for (std::size_t i=0; i<percentageString.size(); i++) {
        std::cout << "\b";
    }
    std::cout << "100%… done" << std::endl;
#endif
    
    
    /*
     write image file
     */
    
    if (!outputFilename.size()) {
        outputFilename = inputFilename;
        std::size_t periodPosition = outputFilename.rfind(".");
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
    std::cout << std::endl << "writing output image: “" << outputFilename << "”… ";
    std::cout.flush();
#endif
    std::valarray<double> minPixelValue(1.0, nChannels);
    std::valarray<double> maxPixelValue(0.0, nChannels);
    for (unsigned short int channel=0; channel<nChannels; channel++) {
        minPixelValue[channel] = outputData[0].min(channel);
    }
    
    for (std::size_t angle=0; angle<resolution; angle++) {
        for (unsigned short int channel=0; channel<nChannels; channel++) {
            minPixelValue[channel] = std::min(minPixelValue[channel], outputData[angle].min(channel));
            maxPixelValue[channel] = std::max(maxPixelValue[channel], outputData[angle].max(channel));
        }
    }
    if (harmonisedScaling) {
        minPixelValue.resize(nChannels, minPixelValue.min());
        maxPixelValue.resize(nChannels, maxPixelValue.max());
    }
    std::valarray<double> scale(1.0, nChannels);
    std::valarray<double> shift(0.0, nChannels);
    for (unsigned short int channel=0; channel<nChannels; channel++) {
        scale[channel] = (maxPixelValue[channel] != minPixelValue[channel]) ? ((maxOriginalPixelValue[channel] - minOriginalPixelValue[channel]) / (maxPixelValue[channel] - minPixelValue[channel])) : 1.0;
        shift[channel] = minOriginalPixelValue[channel] - scale[channel] * minPixelValue[channel];
    }
    
    Magick::Geometry outputGeometry(resolution, resolution);
    
    Magick::Image outputImage(outputGeometry, "black");
    outputImage.modifyImage();
    outputImage.quality(100);
    switch (nChannels) {
        case 1:
            outputImage.type(Magick::GrayscaleMatteType);
            //outputImage.type(Magick::GrayscaleType);
            break;
        case 3:
            //outputImage.type(Magick::TrueColorMatteType);
            outputImage.type(Magick::TrueColorType);
            break;
        case 4:
            //outputImage.type(Magick::ColorSeparationMatteType);
            outputImage.type(Magick::ColorSeparationType);
            break;
        default:
            break;
    }
    for (std::size_t y=0; y<resolution; y++) {
        Magick::PixelPacket* outputRowPixelCache = outputImage.getPixels(0, y, resolution, 1);
        for (std::size_t x=0; x<resolution; x++) {
            Magick::Quantum colorQuantum = 0;
            Magick::Color color(colorQuantum, colorQuantum, colorQuantum, OpaqueOpacity);
            switch (nChannels) {
                case 1:
                    colorQuantum = MaxRGBDouble * (scale[0] * outputData[x](y, 0) + shift[0]);
                    color.redQuantum(colorQuantum);
                    color.greenQuantum(colorQuantum);
                    color.blueQuantum(colorQuantum);
                    break;
                case 3:
                    colorQuantum = MaxRGBDouble * (scale[0] * outputData[x](y, 0) + shift[0]);
                    color.redQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale[1] * outputData[x](y, 1) + shift[1]);
                    color.greenQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale[2] * outputData[x](y, 2) + shift[2]);
                    color.blueQuantum(colorQuantum);
                    break;
                case 4:
                    colorQuantum = MaxRGBDouble * (scale[0] * outputData[x](y, 0) + shift[0]);
                    color.redQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale[1] * outputData[x](y, 1) + shift[1]);
                    color.greenQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale[2] * outputData[x](y, 2) + shift[2]);
                    color.blueQuantum(colorQuantum);
                    colorQuantum = MaxRGBDouble * (scale[3] * outputData[x](y, 3) + shift[3]);
                    color.alphaQuantum(colorQuantum);
                    break;
                default:
                    break;
            }
            Magick::PixelPacket* outputPixel = outputRowPixelCache + x;
            *outputPixel = color;
        }
    }
    outputImage.syncPixels();
    outputImage.modifyImage();
    //outputImage.rotate(270);
    if (oCols != oRows || highQuality) {
        outputGeometry.width(oCols);
        outputGeometry.height(oRows);
        outputGeometry.aspect(true);
        outputImage.resize(outputGeometry, Magick::LanczosFilter);
    }
    
    if (resolution < 2048) {
#ifdef DEBUG
        std::cout << "enhancing… ";
        std::cout.flush();
#endif
        outputImage.enhance();
    }
    outputImage.syncPixels();
    
    outputImage.write(outputFilename);
#ifdef DEBUG
    std::cout << "done" << std::endl << std::endl;
#endif
}
