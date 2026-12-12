#include <assert.h>
#include <stdio.h>
#include "xbox_controller_feel.h"
static float integrate(int hz, int ads)
{
    struct xboxlookstate s = {0};
    float total = 0, x, y;
    for (int i = 0; i < hz; i++) {
        xboxLookResponse(&s, 32767, 0, 60, 1.f / hz, ads, &x, &y);
        total += x / hz;
    }
    return total;
}
int main(void)
{
    float x, y;
    struct xboxlookstate s = {0};
    xboxStickRadial(3000, 2000, &x, &y);
    assert(x == 0 && y == 0);
    xboxStickRadial(32767, 32767, &x, &y);
    assert(fabsf(hypotf(x, y) - 1) < .00001);
    xboxLookResponse(&s, 5000, 0, 60, 1.f / 60, 0, &x, &y);
    assert(x > 0 && x < 1 && y == 0);
    xboxLookResponse(&s, 0, 0, 60, 1.f / 60, 0, &x, &y);
    assert(x == 0 && y == 0 && s.boost == 0);
    float hip = integrate(60, 0), ads = integrate(60, 1);
    assert(fabsf(hip - 365) < .02 && fabsf(ads - 120) < .02);
    assert(fabsf(integrate(30, 0) - hip) < .02 && fabsf(integrate(144, 0) - hip) < .02);
    xboxLookResponse(&s, 32767, 0, 60, .5, 0, &x, &y);
    assert(s.boost == .5f);
    xboxLookResponse(&s, -32767, 0, 60, .01, 0, &x, &y);
    assert(s.boost < .02 && x < 0);
    xboxLookResponse(&s, 32767, 0, 60, .01, 1, &x, &y);
    assert(s.boost == 0 && fabsf(x - 120) < .01);
    xboxLookResponse(&s, 0, 32767, 60, .01, 0, &x, &y);
    assert(fabsf(y - 170) < .01);
    xboxLookResponse(&s, 0, 32767, 30, .01, 1, &x, &y);
    assert(y > 0 && y < 102);
    puts("PASS radial deadzone, diagonal normalization, fine aim, immediate stop, rates, ADS/FOV, "
         "reversal, 30/60/144 Hz boost");
}
