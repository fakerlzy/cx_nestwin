#ifndef ENVELOPE_MATH_H
#define ENVELOPE_MATH_H
#include "clipper2/clipper.h"
#include"global.h"
class DLL_EXPORT EnvelopemMath
{
public:
    EnvelopemMath();
    ~EnvelopemMath();

private:
    Clipper2Lib::Path64 outline = {};  //包络可用单条完整多段线描述
};

#endif // !ENVELOPE_MATH_H
