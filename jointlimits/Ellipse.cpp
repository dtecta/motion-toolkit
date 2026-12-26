/*  IK - Sample Code for Rotational Joint Limits in Quaternion Space
    Copyright (c) 2016 Gino van den Bergen, DTECTA

    Source published under the terms of the MIT License. 
    For details please see COPYING file or visit 
    http://opensource.org/licenses/MIT
*/

#include "Ellipse.hpp"

#if USE_SSE
#include <xmmintrin.h>
#endif

namespace ik
{   
    Scalar Ellipse::sTolerance = ScalarTraits::epsilon() * 10;

#if USE_SSE
    static FORCEINLINE float sum2_sse(__m128 v)
    {
        return _mm_cvtss_f32(_mm_add_ss(v, _mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 1, 1, 1))));
    }
#endif

    void Ellipse::clamp(Scalar& x, Scalar& y, int k) const
    {
#if USE_SSE
        const __m128 vp = _mm_setr_ps(x, y, 0.0f, 0.0f);
        const __m128 vr = _mm_setr_ps(mA, mB, 1.0f, 1.0f);
        const __m128 vones = _mm_set1_ps(1.0f);
        const __m128 vinvR = _mm_div_ps(vones, vr);
        __m128 vu = _mm_mul_ps(vp, vinvR);
        __m128 vu2 = _mm_mul_ps(vu, vu);

        // (x, y) outside the ellipse?
        Scalar f = sum2_sse(vu2) - Scalar(1);
        if (mt::ispositive(f))
        {
            const __m128 va2 = _mm_mul_ps(vr, vr);
            const __m128 vnum = _mm_mul_ps(vp, vr);

            // Guaranteed lower bound t0 <= t* from monotonicity and convexity of F(t)
            const Scalar rMax = mt::max(mA, mB);
            const Scalar numNorm = mt::sqrt(sum2_sse(_mm_mul_ps(vnum, vnum)));
            Scalar t = mt::max(Scalar(0), numNorm - rMax * rMax);
            t = mt::max(t, mt::abs(x) * mA - mA * mA);
            t = mt::max(t, mt::abs(y) * mB - mB * mB);

            __m128 vinv;
            if (k != 0 && mt::ispositive(t))
            {
                vinv = _mm_div_ps(vones, _mm_add_ps(va2, _mm_set1_ps(t)));
                vu = _mm_mul_ps(vnum, vinv);
                vu2 = _mm_mul_ps(vu, vu);
                f = sum2_sse(vu2) - Scalar(1);
            }
            else
            {
                t = Scalar(0);
                vinv = _mm_mul_ps(vinvR, vinvR);
            }

            while (k != 0 && f > sTolerance)
            {
                const Scalar negHalfDf = sum2_sse(_mm_mul_ps(vu2, vinv));
                t += (Scalar(0.5) * f) / negHalfDf;
                vinv = _mm_div_ps(vones, _mm_add_ps(va2, _mm_set1_ps(t)));
                vu = _mm_mul_ps(vnum, vinv);
                vu2 = _mm_mul_ps(vu, vu);
                f = sum2_sse(vu2) - Scalar(1);
                --k;
            }

            // Set the point (x, y) to the closest point on the boundary of the ellipse
            float out[4];
            _mm_storeu_ps(out, _mm_mul_ps(vp, _mm_mul_ps(va2, vinv)));
            x = out[0];
            y = out[1];
        }
#else
        // (x, y) outside the ellipse?
        const Scalar invMA = Scalar(1) / mA;
        const Scalar invMB = Scalar(1) / mB;
        Scalar u = x * invMA;
        Scalar v = y * invMB;
        Scalar u2 = u * u;
        Scalar v2 = v * v;
        Scalar f = (u2 + v2) - Scalar(1);
        if (mt::ispositive(f))
        {
            const Scalar a2 = mA * mA;
            const Scalar b2 = mB * mB;
            const Scalar xa = x * mA;
            const Scalar yb = y * mB;

            const Scalar rMax = mt::max(mA, mB);
            const Scalar numNorm = mt::sqrt(xa * xa + yb * yb);
            Scalar t = mt::max(Scalar(0), numNorm - rMax * rMax);
            t = mt::max(t, mt::abs(xa) - a2);
            t = mt::max(t, mt::abs(yb) - b2);

            Scalar invA, invB;
            if (k != 0 && mt::ispositive(t))
            {
                invA = Scalar(1) / (a2 + t);
                invB = Scalar(1) / (b2 + t);
                u = xa * invA;
                v = yb * invB;
                u2 = u * u;
                v2 = v * v;
                f = (u2 + v2) - Scalar(1);
            }
            else
            {
                t = Scalar(0);
                invA = invMA * invMA;
                invB = invMB * invMB;
            }

            while (k != 0 && f > sTolerance)
            {
                const Scalar negHalfDf = u2 * invA + v2 * invB;
                t += (Scalar(0.5) * f) / negHalfDf;
                invA = Scalar(1) / (a2 + t);
                invB = Scalar(1) / (b2 + t);
                u = xa * invA;
                v = yb * invB;
                u2 = u * u;
                v2 = v * v;
                f = (u2 + v2) - Scalar(1);
                --k;
            }
            
            // Set the point (x, y) to the closest point on the boundary of the ellipse
            x *= a2 * invA;
            y *= b2 * invB;
        }
#endif
    }
        
}
