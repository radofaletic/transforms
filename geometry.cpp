/*
 geometry.cpp
 
 Classes and functions for geometric structures. Lines, segments, squares.
 
 Rado Faletič (rado.faletic@me.com), 14th March 2017
 */

#include <mutex>
#include <numeric>
#include <valarray>
#include <vector>

#include "geometry.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846264338327950288
#endif /* M_PI */


// // // // // // // // //
// generic math helpers //
// // // // // // // // //

// two_vectors_are_equal_within_precision = eq(u, v)
inline bool eq(const std::valarray<double>& u, const std::valarray<double>& v, const double& e)
{
    if (u.size() != v.size()) {
        return false;
    }
    for (size_t i=0; i<u.size(); i++) {
        if (!eq(u[i], v[i], e))  {
            return false;
        }
    }
    return true;
}

// two_vectors_are_equal_within_precision = eq(u, v)
inline bool eq(const std::valarray<double>* u, const std::valarray<double>* v, const double& e)
{
    if (u->size() != v->size() ) {
        return false;
    }
    for (size_t i=0; i<u->size(); i++) {
        if (!eq((*u)[i], (*v)[i], e)) {
            return false;
        }
    }
    return true;
}

// two_vectors_are_equal_within_precision_and_regardless_of_direction = eqAbs(u, v)
inline bool eqAbs(const std::valarray<double>* u, const std::valarray<double>* v, const double& e)
{
    if (u->size() != v->size()) {
        return false;
    }
    bool p = true;
    for (size_t i=0; i<u->size(); i++) {
        if (!eq(std::abs((*u)[i]), std::abs((*v)[i]), e)) {
            p = false;
        }
    }
    return p;
}


// // // // // // // // //
// rotation functional  //
// // // // // // // // //

// rotation::set
void rotation::set(const double& angle)
{
    if (isZero(angle)) {
        this->rotationMatrix_[0] = 1.0;
        this->rotationMatrix_[1] = 0.0;
        this->rotationMatrix_[2] = 0.0;
        this->rotationMatrix_[3] = 1.0;
    } else if (eq(angle, 90.0) || eq(angle, -270.0)) {
        this->rotationMatrix_[0] = 0.0;
        this->rotationMatrix_[1] = -1.0;
        this->rotationMatrix_[2] = 1.0;
        this->rotationMatrix_[3] = 0.0;
    } else if (eq(angle, 180.0) || eq(angle, -180.0)) {
        this->rotationMatrix_[0] = -1.0;
        this->rotationMatrix_[1] = 0.0;
        this->rotationMatrix_[2] = 0.0;
        this->rotationMatrix_[3] = -1.0;
    } else if (eq(angle, 270.0) || eq(angle, -90.0)) {
        this->rotationMatrix_[0] = 0.0;
        this->rotationMatrix_[1] = 1.0;
        this->rotationMatrix_[2] = -1.0;
        this->rotationMatrix_[3] = 0.0;
    } else {
        double angleInRadians = angle * M_PI / 180.0;
        this->rotationMatrix_[0] = std::cos(angleInRadians);
        this->rotationMatrix_[1] = -std::sin(angleInRadians);
        this->rotationMatrix_[2] = std::sin(angleInRadians);
        this->rotationMatrix_[3] = std::cos(angleInRadians);
    }
}

// rotation::operator()
std::valarray<double> rotation::operator()(const std::valarray<double>& initialVector) const
{
    std::valarray<double> v = initialVector;
    std::valarray<double> outputVector(2);
    outputVector[0] = (this->rotationMatrix_[std::slice(0, 2, 1)] * v).sum();
    outputVector[1] = (this->rotationMatrix_[std::slice(2, 2, 1)] * v).sum();
    return outputVector;
}


// // // // // // // // //
// two-dimensional line //
// // // // // // // // //

// line::init
void line::init(const std::valarray<double>& gr, const std::valarray<double>& ze)
{
    if (gr.size() != 2 || ze.size() != 2) {
        throw; return;
    }
    this->gradient_.resize(gr.size());
    this->gradient_ = gr;
    this->zero_.resize(ze.size());
    this->zero_ = ze;
}

// line::distance_p
double line::distance_p(const std::valarray<double>* pt) const
{
    // use projected length along the line, then Pythagoras
    std::valarray<double> tmp = *pt - this->zero_;
    double d = std::abs(norm2(tmp) - std::abs(dot(tmp, this->gradient_)));
    if (eq(d, 1.0)) {
        return 1.0;
    }
    return (isZero(d)) ? 0.0 : std::sqrt(d);
    
}

// line::intersect
bool line::intersect(const line& line2, std::valarray<double>& intercept, bool& parallel) const
{
    intercept.resize(0);
    parallel = false;
    if (eqAbs(&(this->gradient_), line2.gradient_p())) { // parallel lines do not intersect
        if (this->contains(line2.zero())) {
            parallel = true;
            return true;
        }
        return false;
    }
    const std::valarray<double>& zero2 = line2.zero();
    const std::valarray<double>& gradient2 = *(line2.gradient_p());
    
    intercept.resize(2);
    const double determinant = (this->gradient_[0] * gradient2[1]) - (this->gradient_[1] * gradient2[0]);
    const double t = (((this->zero_[1] - zero2[1]) * gradient2[0]) + ((zero2[0] - this->zero_[0]) * gradient2[1])) / determinant;
    intercept = this->evaluate(t);
    return true;
}


// // // // // // // //
// segment of a line //
// // // // // // // //

// segment::init
void segment::init(const std::valarray<double>* pt1, const std::valarray<double>* pt2)
{
    this->node_.resize(2);
    this->node_[0] = pt1;
    this->node_[1] = pt2;
    this->container_.init(this->node_[0], this->node_[1]);
}

// segment::distance_p
double segment::distance_p(const std::valarray<double>* pt) const
{
    if (this->contains(this->container_.closest(*pt)) ) {
        return this->container_.distance_p(pt);
    }
    return std::min(norm(this->node_[0], pt), norm(this->node_[1], pt));
}

// segment::contains_p
bool segment::contains_p(const std::valarray<double>* pt) const
{
    if (eq(pt, this->node_[0]) || eq(pt, this->node_[1])) {
        return true;
    }
    for (size_t i=0; i<2; i++) {
        if ((*pt)[i] < std::min((*(this->node_[0]))[i],(*(this->node_[1]))[i]) || std::max((*(this->node_[0]))[i],(*(this->node_[1]))[i]) < (*pt)[i]) {
            return false;
        }
    }
    // see if the point lies in the line
    if (!this->container_.contains_p(pt)) {
        return false;
    }
    return true;
}

// segment::intersect
bool segment::intersect(const line& line2, std::valarray<double>& cut, bool& parallel) const
{
    cut.resize(0);
    parallel = false;
    
    // see if the segment lies in the line
    if (eqAbs(line2.gradient_p(), this->container_.gradient_p())) {
        if (line2.contains_p(this->node_[0])) {
            cut.resize(4);
            cut[std::slice(0, 2, 1)] = *(this->node_[0]);
            cut[std::slice(2, 2, 1)] = *(this->node_[1]);
            parallel = true;
            return true;
        }
    }
    // check the intersection properties
    if (!this->container_.intersect(line2, cut, parallel)) {
        cut.resize(0);
        parallel = false;
        return false;
    }
    parallel = false;
    for (size_t i=0; i<2; i++) {
        if (cut[i] < std::min((*(this->node_[0]))[i], (*(this->node_[1]))[i]) ||
            std::max((*(this->node_[0]))[i], (*(this->node_[1]))[i]) < cut[i]) {
            cut.resize(0);
            return false;
        }
    }
    return true;
}

// segment::adjacent
size_t segment::adjacent(const segment& s, const bool& quick) const
{
    size_t counter = 0;
    for (size_t i=0; i<2; i++) {
        for (size_t j=0; j<2; j++) {
            if (this->node_[i] == s.p(j)) {
                counter++;
                if (quick) {
                    return counter;
                }
            }
        }
    }
    return counter;
}


// // // // // // // // // //
// square from four points //
// // // // // // // // // //

// square::init
void square::init(const std::valarray<double>* pt1, const std::valarray<double>* pt2, const std::valarray<double>* pt3, const std::valarray<double>* pt4)
{
    this->node_.resize(4);
    this->node_[0] = pt1;
    this->node_[1] = pt2;
    this->node_[2] = pt3;
    this->node_[3] = pt4;
    this->edge_.resize(4);
    this->edge_[0].init(this->node_[0], this->node_[1]);
    this->edge_[1].init(this->node_[1], this->node_[2]);
    this->edge_[2].init(this->node_[2], this->node_[3]);
    this->edge_[3].init(this->node_[3], this->node_[0]);
}

// square::distance_p
double square::distance_p(const std::valarray<double>* pt) const
{
    double distance = 0.0;
    if ((*pt)[0] < (*this->node_[0])[0] || (*this->node_[2])[0] < (*pt)[0] ||
        (*pt)[1] < (*this->node_[0])[1] || (*this->node_[2])[1] < (*pt)[1]) {
        distance = this->edge_[0].distance_p(pt);
        for (size_t i=1; i<this->edge_.size(); i++) {
            distance = std::min(distance, this->edge_[i].distance_p(pt));
        }
    }
    return distance;
}

// square::intersect
double square::intersect(const line& l, std::valarray<double>& intercept, bool& parallel) const
{
    intercept.resize(0);
    parallel = false;
    std::vector< std::valarray<double> > iTemp(0);
    
    for (size_t i=0; i<this->edge_.size(); i++) {
        bool thisEdge = false;
        if (!isZero((this->edge_[i]).intersect(l, intercept, thisEdge)) ) {
            if (thisEdge) {
                parallel = true;
            }
            for (size_t j=0; j<intercept.size()/2; j++) {
                iTemp.push_back(intercept[std::slice(j * 2, 2, 1)]);
            }
        }
    }
    
    bool erc = false;
    while (!erc && iTemp.size() > 1) {
        for (size_t i=0; i<iTemp.size(); i++) {
            if (!iTemp[i].size()) {
                iTemp.erase(iTemp.begin() + i);
                break;
            }
            for (size_t j=i+1; j<iTemp.size(); j++) {
                if (eq(iTemp[i], iTemp[j], 100.0) ) { // an ‘e’ of 10^2 * std::numeric_limits<double>::epsilon() seems to work here
                    iTemp.erase(iTemp.begin() + j);
                    erc = true;
                    break;
                }
            }
            if (erc) {
                erc = false;
                break;
            }
            if (i == iTemp.size() - 1) {
                erc = true;
            }
        }
    }
    
    intercept.resize(iTemp.size() * 2);
    for (size_t i=0; i<iTemp.size(); i++) {
        intercept[std::slice(i * 2, 2, 1)] = iTemp[i];
    }
    
    double crossDistance = 0.0;
    if (intercept.size()) {
        for (size_t i=0; i<iTemp.size(); i++) {
            for (size_t j=i+1; j<iTemp.size(); j++) {
                crossDistance = std::max(crossDistance, norm(iTemp[j] - iTemp[i]));
            }
        }
    }
    return crossDistance;
}

// square::adjacent
size_t square::adjacent(const square& s, const bool& quick) const
{
    size_t counter = 0;
    for (size_t i=0; i<4; i++) {
        for (size_t j=0; j<4; j++) {
            if (this->node_[i] == s.p(j)) {
                counter++;
                if (quick) {
                    return counter;
                }
            }
        }
    }
    return counter;
}


// // // // // // //
// grid structure //
// // // // // // //

// grid::grid
grid::grid(const size_t& nCols, const size_t& nRows)
{
    this->nCols_ = nCols;
    this->nRows_ = nRows;
    size_t nX = nCols + 1;
    size_t nY = nRows + 1;
    
    this->node_.resize(nX * nY);
    this->cell_.resize(this->nCols_ * this->nRows_);
    this->neighbour_.resize(this->nCols_ * this->nRows_);
    
    for (size_t y=0; y<nY; y++) {
        for (size_t x=0; x<nX; x++) {
            // create grid node
            size_t nodePosition = y * nX + x;
            this->node_[nodePosition].resize(2);
            this->node_[nodePosition][0] = x - ((nX - 1) / 2.0);
            this->node_[nodePosition][1] = y - ((nY - 1) / 2.0);
            if (x && y) {
                // create grid cell
                size_t cellPosition = (y - 1) * this->nCols_ + (x - 1);
                this->cell_[cellPosition].init(&this->node_[nodePosition - nX - 1], &this->node_[nodePosition - 1], &this->node_[nodePosition], &this->node_[nodePosition - nX]);
                
                // create grid cell neighbours
                if (x == 1 && y == 1) {
                    this->neighbour_[cellPosition].resize(3);
                    this->neighbour_[cellPosition][0] = cellPosition + this->nCols_;
                    this->neighbour_[cellPosition][1] = cellPosition + this->nCols_ + 1;
                    this->neighbour_[cellPosition][2] = cellPosition + 1;
                } else if (x == 1 && y == nY - 1) {
                    this->neighbour_[cellPosition].resize(3);
                    this->neighbour_[cellPosition][0] = cellPosition + 1;
                    this->neighbour_[cellPosition][1] = cellPosition - this->nCols_ + 1;
                    this->neighbour_[cellPosition][2] = cellPosition - this->nCols_;
                } else if (x == nX - 1 && y == nY - 1) {
                    this->neighbour_[cellPosition].resize(3);
                    this->neighbour_[cellPosition][0] = cellPosition - this->nCols_;
                    this->neighbour_[cellPosition][1] = cellPosition - this->nCols_ - 1;
                    this->neighbour_[cellPosition][2] = cellPosition - 1;
                } else if (x == nX - 1 && y == 1) {
                    this->neighbour_[cellPosition].resize(3);
                    this->neighbour_[cellPosition][0] = cellPosition - 1;
                    this->neighbour_[cellPosition][1] = cellPosition - 1 + this->nCols_;
                    this->neighbour_[cellPosition][2] = cellPosition + this->nCols_;
                } else if (x == 1) {
                    this->neighbour_[cellPosition].resize(5);
                    this->neighbour_[cellPosition][0] = cellPosition + this->nCols_;
                    this->neighbour_[cellPosition][1] = cellPosition + this->nCols_ + 1;
                    this->neighbour_[cellPosition][2] = cellPosition + 1;
                    this->neighbour_[cellPosition][3] = cellPosition - this->nCols_ + 1;
                    this->neighbour_[cellPosition][4] = cellPosition - this->nCols_;
                } else if (y == nY - 1) {
                    this->neighbour_[cellPosition].resize(5);
                    this->neighbour_[cellPosition][0] = cellPosition + 1;
                    this->neighbour_[cellPosition][1] = cellPosition + 1 - this->nCols_;
                    this->neighbour_[cellPosition][2] = cellPosition - this->nCols_;
                    this->neighbour_[cellPosition][3] = cellPosition - this->nCols_ - 1;
                    this->neighbour_[cellPosition][4] = cellPosition - 1;
                } else if (x == nX - 1) {
                    this->neighbour_[cellPosition].resize(5);
                    this->neighbour_[cellPosition][0] = cellPosition - this->nCols_;
                    this->neighbour_[cellPosition][1] = cellPosition - this->nCols_ - 1;
                    this->neighbour_[cellPosition][2] = cellPosition - 1;
                    this->neighbour_[cellPosition][3] = cellPosition - 1 + this->nCols_;
                    this->neighbour_[cellPosition][4] = cellPosition + this->nCols_;
                } else if (y == 1) {
                    this->neighbour_[cellPosition].resize(5);
                    this->neighbour_[cellPosition][0] = cellPosition - 1;
                    this->neighbour_[cellPosition][1] = cellPosition - 1 + this->nCols_;
                    this->neighbour_[cellPosition][2] = cellPosition + this->nCols_;
                    this->neighbour_[cellPosition][3] = cellPosition + this->nCols_ + 1;
                    this->neighbour_[cellPosition][4] = cellPosition + 1;
                } else {
                    this->neighbour_[cellPosition].resize(8);
                    this->neighbour_[cellPosition][0] = cellPosition - 1;
                    this->neighbour_[cellPosition][1] = cellPosition - 1 + this->nCols_;
                    this->neighbour_[cellPosition][2] = cellPosition + this->nCols_;
                    this->neighbour_[cellPosition][3] = cellPosition + this->nCols_ + 1;
                    this->neighbour_[cellPosition][4] = cellPosition + 1;
                    this->neighbour_[cellPosition][5] = cellPosition - this->nCols_ + 1;
                    this->neighbour_[cellPosition][6] = cellPosition - this->nCols_;
                    this->neighbour_[cellPosition][7] = cellPosition - this->nCols_ - 1;
                }
                
                // identify grid cells near the surface
                if (x == 1 || x == nX - 1 || y == 1 || y == nY - 1) {
                    surface thisSurface(cellPosition, &this->cell_[cellPosition]);
                    this->surface_.push_back(thisSurface);
                    size_t thisSurfaceIndex = this->surface_.size() - 1;
                    std::valarray<size_t> thisSurfaceNeighbour(2);
                    if (x == 1 && y == 1) {
                        thisSurfaceNeighbour[0] = thisSurfaceIndex + this->nCols_;
                        thisSurfaceNeighbour[1] = thisSurfaceIndex + 1;
                    } else if (x == 1 && y == nY - 1) {
                        thisSurfaceNeighbour[0] = thisSurfaceIndex + 1;
                        thisSurfaceNeighbour[1] = thisSurfaceIndex - 2;
                    } else if (x == nX - 1 && y == nY - 1) {
                        thisSurfaceNeighbour[0] = thisSurfaceIndex - this->nCols_;
                        thisSurfaceNeighbour[1] = thisSurfaceIndex - 1;
                    } else if (x == nX - 1 && y == 1) {
                        thisSurfaceNeighbour[0] = thisSurfaceIndex - 1;
                        thisSurfaceNeighbour[1] = thisSurfaceIndex + 2;
                    } else if (x == 1 || x == nX - 1) {
                        thisSurfaceNeighbour[0] = thisSurfaceIndex + 2;
                        thisSurfaceNeighbour[1] = thisSurfaceIndex - 2;
                    } else if (y == nY - 1 || y == 1) {
                        thisSurfaceNeighbour[0] = thisSurfaceIndex + 1;
                        thisSurfaceNeighbour[1] = thisSurfaceIndex - 1;
                    }
                    this->surfaceNeighbour_.push_back(thisSurfaceNeighbour);
                }
                
            }
        }
    }
    
    this->boundary_.init(&this->node_[0], &this->node_[(nX * nY) - nX], &this->node_[(nX * nY) - 1], &this->node_[nX - 1]);
    
    this->data_.resize(1);
    this->data_[0].resize(this->nCols_ * this->nRows_, 1.0);
    
    this->surfaceWalk_ = 0;
}

// grid::setData
void grid::setData(const std::vector< std::valarray<double> >& data)
{
    this->data_.resize(data.size());
    for (size_t i=0; i<data.size(); i++) {
        this->data_[i].resize(data[i].size());
        this->data_[i] = data[i];
    }
}

// grid::rayTrace
bool grid::rayTrace(const line& rayline, bool* blank, std::vector<double*> projectedSums, const bool& normalise)
{
    bool parallel = false;
    
    if (!this->boundary_.intersect(rayline, parallel)) {
        *blank = true;
        return false;
    }
    
    std::valarray<double> cuts;
    
    // Find a face which the line passes through, so we have a starting cell that is on the boundary.
    // We also need to keep a copy so that we make sure that the ray tracing does not miss any non-convex regions
    
    // next in line to be checked
    std::vector<size_t> nextInLine(0);
    
    // check local surface neighbours, for faster ray-tracing
    sWm_.lock();
    size_t walk = this->surfaceWalk_;
    if ((this->surface_[walk]).cell()->intersect(rayline, parallel)) {
        nextInLine.push_back((this->surface_[walk]).cellNumber());
    } else {
        for (size_t i=0; i<this->surfaceNeighbour_[walk].size(); i++) {
            size_t tsn = this->surfaceNeighbour_[walk][i];
            if ((this->surface_[tsn]).cell()->intersect(rayline, parallel)) {
                nextInLine.push_back((this->surface_[tsn]).cellNumber());
                walk = tsn;
                break;
            }
        }
    }
    
    // check all surface cells (in the case that the quicksearch failed)
    if (!nextInLine.size()) {
        for (size_t i=0; i<this->surface_.size(); i++) {
            if ((this->surface_[i]).cell()->intersect(rayline, cuts, parallel)) {
                nextInLine.push_back((this->surface_[i]).cellNumber());
                walk = i;
                break;
            }
        }
    }
    
    if (!nextInLine.size()) {
        *blank = true;
        return false;
    }
    this->surfaceWalk_ = walk;
    sWm_.unlock();
    
    std::sort(nextInLine.begin(), nextInLine.end());
    std::vector<size_t>::iterator nextInLine_u_p = std::unique(nextInLine.begin(), nextInLine.end());
    nextInLine.erase(nextInLine_u_p, nextInLine.end());
    
    // set up an array of flags to store information about
    // which cells have already been dealt with
    std::valarray<bool> checked(false, this->cell_.size());
    for (size_t i=0; i<nextInLine.size(); i++)  {
        checked[nextInLine[i]] = true;
    }
    
    // Now for the actual ray tracing.
    // We scan only the natural neighbours, and follow EVERY single path.
    // This will be okay since most paths will end on that neighbour, and there should only be one path which continues along the ray.
    double rayLength = 0.0;
    double norm = 1.0;
    while (nextInLine.size()) {
        std::vector<size_t> hits(0);
        for (size_t i=0; i<nextInLine.size(); i++) {
            rayLength = (this->cell_[nextInLine[i]]).intersect(rayline, cuts, parallel);
            if (normalise) {
                norm = this->intersect(rayline);
            }
            if (cuts.size()) {
                hits.push_back(nextInLine[i]);
                if (rayLength) {
                    for (size_t d=0; d<projectedSums.size(); d++) {
                        if (normalise) {
                            *(projectedSums[d]) += (parallel) ? rayLength * (this->data_[d])[nextInLine[i]] / (2.0 * norm): rayLength * (this->data_[d])[nextInLine[i]] / norm;
                        } else {
                            *(projectedSums[d]) += (parallel) ? rayLength * (this->data_[d])[nextInLine[i]] / 2.0 : rayLength * (this->data_[d])[nextInLine[i]];
                        }
                    }
                }
            }
        }
        nextInLine.clear();
        for (size_t i=0; i<hits.size(); i++) {
            for (size_t j=0; j<this->neighbour_[hits[i]].size(); j++) {
                if (!checked[this->neighbour_[hits[i]][j]]) {
                    nextInLine.push_back(this->neighbour_[hits[i]][j]);
                    checked[this->neighbour_[hits[i]][j]] = true;
                }
            }
        }
    }
    
    return true;
}
