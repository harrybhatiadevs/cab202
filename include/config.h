#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

/**
 * Update these constants to match the target student ID before submission.
 *
 * The CAB202 autograder expects the pseudo-random generator to be seeded with
 * the student's numeric ID (n########) represented as a full 32-bit hexadecimal
 * value, and the XY digits to match the final two digits of the same ID.
 *
 * Example for n12345678:
 *   STUDENT_ID_HEX = 0x12345678
 *   STUDENT_ID_XY  = 78
 */

#ifndef STUDENT_ID_HEX
#define STUDENT_ID_HEX 0x00000000UL
#endif

#ifndef STUDENT_ID_XY
#define STUDENT_ID_XY ((uint8_t)0U)
#endif

#endif
