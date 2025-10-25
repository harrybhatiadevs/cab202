#include "highscore.h"

#include <string.h>

static highscore_entry_t s_entries[HIGHSCORE_MAX_ENTRIES];
static uint8_t s_count = 0U;

void highscore_init(void)
{
    s_count = 0U;
}

static void clamp_length(uint8_t *length)
{
    if (*length > HIGHSCORE_NAME_LIMIT)
    {
        *length = HIGHSCORE_NAME_LIMIT;
    }
}

bool highscore_is_top_score(uint16_t score)
{
    if (s_count < HIGHSCORE_MAX_ENTRIES)
    {
        return true;
    }
    uint16_t lowest = s_entries[s_count - 1U].score;
    return score >= lowest;
}

void highscore_record(uint16_t score, const char *name, uint8_t length)
{
    clamp_length(&length);

    uint8_t insert_index = s_count;
    for (uint8_t i = 0; i < s_count; ++i)
    {
        if (score > s_entries[i].score)
        {
            insert_index = i;
            break;
        }
    }

    if (insert_index < s_count)
    {
        uint8_t limit = (s_count < HIGHSCORE_MAX_ENTRIES) ? s_count : (HIGHSCORE_MAX_ENTRIES - 1U);
        for (int8_t idx = limit; idx >= (int8_t)insert_index; --idx)
        {
            if (idx + 1 < HIGHSCORE_MAX_ENTRIES)
            {
                s_entries[idx + 1] = s_entries[idx];
            }
        }
    }

    if (s_count < HIGHSCORE_MAX_ENTRIES)
    {
        s_count += 1U;
    }

    highscore_entry_t *entry = &s_entries[insert_index];
    entry->score = score;
    entry->name_length = length;
    if (length > 0U)
    {
        memcpy(entry->name, name, length);
    }
}

uint8_t highscore_count(void)
{
    return s_count;
}

const highscore_entry_t *highscore_get(uint8_t index)
{
    if (index >= s_count)
    {
        return 0;
    }
    return &s_entries[index];
}
