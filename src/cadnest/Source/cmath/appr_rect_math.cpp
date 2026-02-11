#include "appr_rect_math.h"
#include "appr_rect_math.h"
#include <rect_math.h>

ApprRectMath::ApprRectMath()
{
}

ApprRectMath::~ApprRectMath()
{
}

ApprRectMath::ApprRectMath(const ApprRectMath &other):rectIndex(other.rectIndex), dVector(other.dVector), rVector(other.rVector)
{
	
}

ApprRectMath &ApprRectMath::operator=(const ApprRectMath &other)
{
    if (this != &other) {
     
    }
    return *this;
}

ApprRectMath::ApprRectMath(Clipper2Lib::Path64 outline)
{

}

ApprRectMath::ApprRectMath(Clipper2Lib::Paths64 outline)
{
}

void ApprRectMath::setRectMath(RectMath data)
{
	rectIndex = data;
}

void ApprRectMath::set_dVector(Clipper2Lib::Point64 data)
{
	rVector.clear();
	dVector = data;
	rVector.push_back(data.x);
	rVector.push_back(data.y);
}

Clipper2Lib::Point64 ApprRectMath::get_dVector()
{
	return dVector;
}

void ApprRectMath::addDataTo_rVector(int64_t data)
{
	rVector.push_back(data);
}

void ApprRectMath::addDataTo_rVector(std::vector<int64_t> data)
{
	for (int64_t m_data : data)
	{
		rVector.push_back(m_data);
	}
}

std::vector<int64_t> ApprRectMath::get_rVector()
{
	return rVector;
}

ApprRectMath& ApprRectMath::getBestSolution(std::vector<ApprRectMath>& data)
{
	std::sort(data.begin(), data.end(), [](ApprRectMath a, ApprRectMath b) {
		int sumA = a.rectIndex.getWidth() + a.rectIndex.getHeight();
		int sumB = b.rectIndex.getWidth() + b.rectIndex.getHeight();
		if (sumA != sumB) {
			return sumA < sumB;
		}

		int x_a = a.get_dVector().x;
		int x_b = b.get_dVector().x;
		if (x_a != x_b) {
			return x_a < x_b;
		}

		int y_a = a.get_dVector().y;
		int y_b = b.get_dVector().y;
		return y_a < y_b;
		
		});

	return data[0];
}

