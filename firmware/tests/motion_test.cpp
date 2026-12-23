// Checks every movement on a computer, with no robot connected.
#include <cstdio>
#include "../Spidertronic/Motions.h"

int main() {
  const uint8_t rest[8] = {90, 90, 90, 90, 90, 90, 90, 90};
  const uint8_t stand[8] = {135, 45, 45, 135, 0, 180, 0, 180};
  const char* names[] = {"rest", "stand", "forward", "backward", "left", "right", "wave", "dance", "swim", "pushup",
                         "bow", "cute", "freaky", "shake", "shrug", "dead", "crab", "point", "worm"};
  int failed = 0;

  for (const char* name : names) {
    Motion::Plan plan;
    bool ok = plan.build(name, rest) && plan.valid && plan.count > 0 && plan.count <= 64;
    for (int i = 0; ok && i < plan.count; i++)
      for (uint8_t angle : plan.f[i].a) ok = ok && angle <= 180;
    // Every movement except these two has to finish in the Stand pose.
    if (ok && strcmp(name, "rest") && strcmp(name, "dead"))
      ok = !memcmp(plan.f[plan.count - 1].a, stand, 8);
    printf("%s %s (%d frames)\n", ok ? "PASS" : "FAIL", name, plan.count);
    failed += !ok;
  }

  Motion::Plan plan;
  if (plan.build("unknown", rest)) { puts("FAIL unknown movement was accepted"); failed++; }
  printf("%d failed\n", failed);
  return failed != 0;
}
