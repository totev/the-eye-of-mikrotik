#include "signal_processing.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int failures;

#define CHECK(cond)                                                                                \
  do {                                                                                             \
    if (!(cond)) {                                                                                 \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                       \
      failures++;                                                                                  \
    }                                                                                              \
  } while (0)

static int approx(double a, double b) { return fabs(a - b) < 1e-9; }

int main(void) {
  moving_average_t f;

  CHECK(ma_init(NULL, 5) == -1);
  CHECK(ma_init(&f, 0) == -1);
  CHECK(ma_init(&f, -1) == -1);
  CHECK(ma_init(&f, 5) == 0);

  /* Warm-up: average over samples seen so far. */
  CHECK(approx(ma_update(&f, 10.0), 10.0));
  CHECK(approx(ma_update(&f, 20.0), 15.0));
  CHECK(approx(ma_update(&f, 30.0), 20.0));

  /* Fill the window, then the oldest sample drops out. */
  CHECK(approx(ma_update(&f, 40.0), 25.0));
  CHECK(approx(ma_update(&f, 50.0), 30.0));
  CHECK(approx(ma_update(&f, 60.0), 40.0)); /* 20,30,40,50,60 */

  /* NULL / uninitialised filter passes the value through. */
  moving_average_t empty = {0};
  CHECK(approx(ma_update(NULL, 7.0), 7.0));
  CHECK(approx(ma_update(&empty, 7.0), 7.0));

  ma_reset(&f);
  CHECK(approx(ma_update(&f, 100.0), 100.0));
  ma_reset(NULL);
  ma_free(&f);
  CHECK(f.buffer == NULL);
  ma_free(NULL);

  if (failures) {
    printf("%d check(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("signal_processing: all checks passed\n");
  return EXIT_SUCCESS;
}
