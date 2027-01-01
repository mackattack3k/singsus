/* car.c - whether the car moves. From Android Auto+ (aaayd), trimmed, through Senstream. */
#include "unit.h"
volatile int car_moving;

/* AbstractQVICIFHUInfoCallBack. Its third entry tells the speed level and whether the driver's use of the screen is restricted.
 * The car tells changes only, not how it stands now: an app opened while driving may not hear of it until the next change. */
static void hu_other(void *self, int a, int b) { (void)self; (void)a; (void)b; }
static void hu_gone(void *self) { (void)self; }
static void hu_speed(void *self, int level, int r)
{
  static int before = -1;
  (void)self;
  r = (r & 0xFF) != 0;
  if (before != level * 2 + r) LOG("[car] speed level %d, the driver is %s", level, r ? "restricted" : "free to use everything");
  before = level * 2 + r;
  car_moving = r;
}
static void *const hu_calls[20] = { (void *)hu_gone, (void *)hu_other, (void *)hu_speed, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other,
                                    (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other, (void *)hu_other };
static const void *const hu_listener[1] = { hu_calls };

static DWORD car_thread(void *unused)
{
  (void)unused;
  Sleep(1000);
  void *(*info)(void) = qvi("?GetInstance@QVICIFHUInfo@@SAPAV1@XZ");
  unsigned char (*listen)(void *, const void *) = qvi("?AddEventCallback@QVICIFHUInfo@@QAA_NPBVAbstractQVICIFHUInfoCallBack@@@Z");
  void *hu = info ? info() : 0;
  LOG("[car] the car's speed messages are heard: %d", hu && listen ? listen(hu, hu_listener) & 0xFF : 0);
  return 0;
}
void car_start(void) { thread_start("car", car_thread, 0, 0, 252); }
