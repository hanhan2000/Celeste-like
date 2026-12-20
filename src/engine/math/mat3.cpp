#include "engine/math/mat3.h"

namespace celeste::math {

Mat3 Mat3::normalMatrix(const Mat4 &model) {
  Mat3 source;
  for (int column = 0; column < 3; column++) {
    for (int row = 0; row < 3; row++)
      source.m[column * 3 + row] = model.m[column * 4 + row];
  }

  const float a00 = source.m[0], a10 = source.m[1], a20 = source.m[2];
  const float a01 = source.m[3], a11 = source.m[4], a21 = source.m[5];
  const float a02 = source.m[6], a12 = source.m[7], a22 = source.m[8];

  const float determinant =
      a00 * (a11 * a22 - a12 * a21) - a01 * (a10 * a22 - a12 * a20) +
      a02 * (a10 * a21 - a11 * a20);

  Mat3 inverse;
  if (determinant > -0.000001f && determinant < 0.000001f)
    return Mat3();

  const float inverseDeterminant = 1.0f / determinant;
  inverse.m[0] = (a11 * a22 - a12 * a21) * inverseDeterminant;
  inverse.m[1] = (a12 * a20 - a10 * a22) * inverseDeterminant;
  inverse.m[2] = (a10 * a21 - a11 * a20) * inverseDeterminant;
  inverse.m[3] = (a02 * a21 - a01 * a22) * inverseDeterminant;
  inverse.m[4] = (a00 * a22 - a02 * a20) * inverseDeterminant;
  inverse.m[5] = (a02 * a10 - a00 * a12) * inverseDeterminant;
  inverse.m[6] = (a01 * a12 - a02 * a11) * inverseDeterminant;
  inverse.m[7] = (a01 * a20 - a00 * a21) * inverseDeterminant;
  inverse.m[8] = (a00 * a11 - a01 * a10) * inverseDeterminant;

  Mat3 result;
  for (int row = 0; row < 3; row++) {
    for (int column = 0; column < 3; column++)
      result.m[column * 3 + row] = inverse.m[row * 3 + column];
  }

  return result;
}

} // namespace celeste::math
