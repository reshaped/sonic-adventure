/* Load the field's tables without starting any walkers. */
#include <assert.h>
#include <string.h>
#include "system/task.h"

float _builtin_fsrra(float);
void _builtin_fsca(int, float *, float *);
#define task_create(...) NULL
#include "adv02/crowd.c"

struct field_messages field_messages;
Uint8 event_flags[FLAG_COUNT];
int text_language;
const struct script_row
    mystic_ruins_script_table[TEXT_LANGUAGES][MYSTIC_RUINS_SCRIPT_ROWS] = {0};

static struct script_row rows[11];
static struct script_row *lines, *scripts;
static int character, reads;
static const char *expected[2], *available;

int get_character(void)
{
    return character;
}

void script_set_lines_table(struct script_row *table)
{
    lines = table;
}

void script_set_table(struct script_row *table)
{
    scripts = table;
}

int loader_read_file(char *name, void *dest)
{
    assert(dest == &field_messages);
    assert(reads < 2 && expected[reads]);
    assert(!strcmp(name, expected[reads]));
    reads++;
    if (!available || strcmp(name, available)) {
        return -1;
    }
    field_messages.people = 11;
    field_messages.table = rows;
    return 0;
}

static void load(const char *first, const char *second, const char *file)
{
    expected[0] = first;
    expected[1] = second;
    available = file;
    reads = 0;
    scripts = NULL;
    lines = file ? NULL : rows;
    mystic_ruins_messages_load();
    assert(reads == (second ? 2 : 1));
    assert(scripts == mystic_ruins_script_table[text_language]);
    assert(lines == (file ? rows : NULL));
    assert(field_messages.table == lines);
    assert(field_messages.people == (file ? 11 : 0));
}

int main(void)
{
    character = CHARACTER_KNUCKLES;
    text_language = TEXT_GERMAN;
    load("mr_mes_k_g.bin", NULL, "mr_mes_k_g.bin");
    load("mr_mes_k_g.bin", "mr_mes_k_e.bin", "mr_mes_k_e.bin");
    load("mr_mes_k_g.bin", "mr_mes_k_e.bin", NULL);
    text_language = TEXT_ENGLISH;
    load("mr_mes_k_e.bin", NULL, "mr_mes_k_e.bin");
    text_language = TEXT_GERMAN;
    event_flags[FLAG_LAST_STORY] = 1;
    load("mr_mes_l_g.bin", NULL, NULL);
    event_flags[FLAG_LAST_STORY] = 0;
    character = CHARACTER_SONIC;
    load("mr_mes_s_g.bin", NULL, NULL);
    return 0;
}
