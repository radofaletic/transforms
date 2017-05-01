/*
 geometry.h
 
 Classes and functions for geometric structures. Lines, segments, squares.
 
 Rado Faletič (rado.faletic@me.com), 14th March 2017
 */

#ifndef _GEOMETRY_H_
#define _GEOMETRY_H_

#include <limits>
#include <mutex>
#include <numeric>
#include <valarray>
#include <vector>


// // // // // // // // //
// generic math helpers //
// // // // // // // // //

// are_equal_within_limits = eq(a, b);
inline bool eq(const double& a, const double& b = 0.0, const double& e = 1.0) { return (a == b || std::abs(b-a) <= std::abs(e) * std::numeric_limits<double>::epsilon()) ? true : false; };

// two_vectors_are_equal_within_precision = eq(u, v)
inline bool eq(const std::valarray<double>&, const std::valarray<double>&, const double& = 1.0);
inline bool eq(const std::valarray<double>*, const std::valarray<double>*, const double& = 1.0);

// are_equal_within_limits_regardless_of_sign = eq(u, v);
inline bool eqAbs(const std::valarray<double>*, const std::valarray<double>*, const double& = 1.0);

// is_zero = is_zero(a);
inline bool isZero(const double& a, const double& e = 1.0) { return eq(a, 0.0, e); };

// dot product of two vectors
inline double dot(const std::valarray<double>& u, const std::valarray<double>& v) { return (u * v).sum(); };

// norm^2 of a vector
inline double norm2(const std::valarray<double>& u) { return dot(u, u); };

// norm of a vector
inline double norm(const std::valarray<double>& u) { return std::sqrt(norm2(u)); };

// norm of the difference between two vectors
inline double norm(const std::valarray<double>* v1, const std::valarray<double>* v2) { return norm(*v2 - *v1); };


// // // // // // // // //
// rotation functional  //
// // // // // // // // //

class rotation
{
private:
	std::valarray<double> rotationMatrix_;
public:
	rotation(const double& angle = 0.0) { this->rotationMatrix_.resize(4); this->set(angle); };
	~rotation() { };
	void set(const double& = 0.0);
	std::valarray<double> operator()(const std::valarray<double>&) const;
};


// // // // // // // // //
// two-dimensional line //
// // // // // // // // //

// line, described by a fixed point (zero_) and a gradient vector (gradient_)
class line
{
private:
	std::valarray<double> zero_;
	std::valarray<double> gradient_;
public:
	line() { };
	~line() { };
	line(const std::valarray<double>& gr, const std::valarray<double>& ze) { this->init(gr, ze); };
	line(const std::valarray<double>* pt1, const std::valarray<double>* pt2) { this->init(pt1, pt2); };
	void init(const std::valarray<double>&, const std::valarray<double>&);
	void init(const std::valarray<double>* pt1, const std::valarray<double>* pt2) { this->init(*pt2 - *pt1, *pt1); };
	const std::valarray<double>* gradient_p() const { return &(this->gradient_); };
	std::valarray<double> zero() const { return this->zero_; };
	std::valarray<double> evaluate(const double& tValue = 0.0) const { return this->zero_ + (this->gradient_ * tValue); };
	double distance_p(const std::valarray<double>*) const;
	double distance(const std::valarray<double>& pt) const { return this->distance_p(&pt); };
	std::valarray<double> closest(const std::valarray<double>& pt) const { return this->evaluate(((pt - this->zero_) * this->gradient_).sum()); };
	bool contains_p(const std::valarray<double>* pt) const { return isZero(this->distance_p(pt)); };
	bool contains(const std::valarray<double>& pt) const { return this->contains_p(&pt); };
	bool intersect(const line&, std::valarray<double>&, bool&) const;
	bool intersect(const line& l, bool& e) const { std::valarray<double> t; return this->intersect(l, t, e); };
};


// // // // // // // //
// segment of a line //
// // // // // // // //

// segment, being two points on a line
class segment
{
private:
	std::valarray< const std::valarray<double>* > node_;
	line container_;
	std::valarray<double> operator[] (const size_t& n) const { return *(this->node_[n]); };
public:
	segment() { };
	~segment() { };
	segment(const std::valarray<double>* pt1, const std::valarray<double>* pt2) { this->init(pt1, pt2); };
	void init(const std::valarray<double>*, const std::valarray<double>*);
	const std::valarray<double>* p(const size_t& n) const { return this->node_[n]; };
	const std::valarray<double>* gradient_p() const { return this->container_.gradient_p(); };
	double distance_p(const std::valarray<double>*) const;
	double distance(const std::valarray<double>& p) const { return this->distance_p(&p); };
	bool contains_p(const std::valarray<double>*) const;
	bool contains(const std::valarray<double>& p) const { return this->contains_p(&p); };
	bool intersect(const line&, std::valarray<double>&, bool&) const;
	bool intersect(const line& l, bool& e) const { std::valarray<double> t; return this->intersect(l, t, e); };
	size_t adjacent(const segment&, const bool& = true) const;
};


// // // // // // // // // //
// square from four points //
// // // // // // // // // //

// square, described by four points (first point is bottom-left corner, second point is top-left corner, third is top-right corner, and fourth is bottom-right corner)
class square
{
private:
	std::valarray< const std::valarray<double>* > node_;
	std::vector< segment > edge_;
	std::valarray<double> operator[] (const size_t& n) const { return *(this->node_[n]); };
public:
	square() { };
	~square() { };
	square(const std::valarray<double>* pt1, const std::valarray<double>* pt2, const std::valarray<double>* pt3, const std::valarray<double>* pt4) { this->init(pt1, pt2, pt3, pt4); };
	void init(const std::valarray<double>*, const std::valarray<double>*, const std::valarray<double>*, const std::valarray<double>*);
	const std::valarray<double>* p(const size_t& n) const { return this->node_[n]; };
	double distance_p(const std::valarray<double>*) const;
	double distance(const std::valarray<double>& pt) const { return this->distance_p(&pt); };
	bool contains_p(const std::valarray<double>* pt) const { return isZero(this->distance_p(pt)); };
	bool contains(const std::valarray<double>& pt) const { return this->contains_p(&pt); };
	double intersect(const line&, std::valarray<double>&, bool&) const;
	bool intersect(const line& l, bool& e) const { std::valarray<double> t; return !isZero(this->intersect(l, t, e)); };
	const segment* face(const size_t& n) const { return &(this->edge_[n]); };
	size_t adjacent(const square&, const bool& = true) const;
};


// // // // // // // // // // // // // // // // // // // // //
// helper to represent a surface cell from a grid structure //
// // // // // // // // // // // // // // // // // // // // //

class surface
{
private:
	const size_t cellNumber_; // proper grid cell that this surface structure belongs to
	const square* cell_; // the surface structure
public:
	~surface() { };
	surface(const size_t& n, const square* s) : cellNumber_(n), cell_(s) { };
	const size_t cellNumber() const { return cellNumber_; };
	const square* cell() const { return cell_; };
};


// // // // // // //
// grid structure //
// // // // // // //

class grid
{
private:
	size_t nCols_; // cells in the x direction
	size_t nRows_; // cells in the y direction
	std::vector< std::valarray<double> > node_; // grid nodes
	std::vector< square > cell_; // grid cells
	square boundary_; // bounding cell
	std::vector< std::valarray<size_t> > neighbour_; // adjacent neighbours
	std::vector< surface > surface_; // surface cells
	std::vector< std::valarray<size_t> > surfaceNeighbour_; // surface neighbours
	std::vector< std::valarray<double> > data_; // data
	size_t surfaceWalk_; // last cut on the surface
	std::mutex sWm_;
public:
	grid(const size_t&, const size_t&);
	~grid() { };
	void setData(const std::vector< std::valarray<double> >&);
	std::valarray<size_t> getNeighbours(const size_t& n) const { return this->neighbour_[n]; };
	bool rayTrace(const line&, bool*, std::vector<double*>, const bool& = true);
	double intersect(const line& l) const { std::valarray<double> t; bool e; return this->boundary_.intersect(l, t, e); };
};

#endif /* _GEOMETRY_H_ */
