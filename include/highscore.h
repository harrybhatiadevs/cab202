#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <stdbool.h>
#include <stdint.h>

#define HIGHSCORE_MAX_ENTRIES 5
#define HIGHSCORE_NAME_LIMIT 20

typedef struct
{
    uint16_t score;
    uint8_t name_length;
    char name[HIGHSCORE_NAME_LIMIT];
} highscore_entry_t;

void highscore_init(void);
bool highscore_is_top_score(uint16_t score);
void highscore_record(uint16_t score, const char *name, uint8_t length);
uint8_t highscore_count(void);
const highscore_entry_t *highscore_get(uint8_t index);

#endif
