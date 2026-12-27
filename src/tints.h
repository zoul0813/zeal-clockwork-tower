/* The colors of the stone and the back wall on each floor: 7 + 6 of them,
 * from palette slot 4 */
#define TINT_FIRST  4
#define TINT_COLORS 13

#define C(r, g, b) RGB888_TO_RGB565(r##U, g##U, b##U)

static const uint16_t TINTS[][TINT_COLORS] = {
    { C(25, 22, 38), C(48, 36, 60), C(74, 54, 80), C(104, 78, 104),
      C(140, 112, 132), C(182, 156, 166), C(222, 206, 204), C(22, 17, 26),
      C(31, 23, 35), C(42, 31, 46), C(54, 40, 58), C(68, 51, 72),
      C(86, 66, 90) },
    { C(14, 26, 32), C(24, 46, 54), C(38, 70, 74), C(58, 98, 98),
      C(90, 132, 126), C(138, 174, 160), C(196, 216, 198), C(10, 18, 24),
      C(14, 26, 33), C(20, 36, 44), C(27, 48, 56), C(35, 61, 68),
      C(48, 78, 84) },
};
