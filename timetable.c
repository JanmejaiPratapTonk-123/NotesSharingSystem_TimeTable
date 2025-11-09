#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define DAYS 6
#define HOURS 8
#define MAX_SUBJ 50
#define MAX_TEACH 50
#define NAME_LEN 64

const char *day_names[DAYS] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
const char *time_slots[HOURS] = {"8-9","9-10","10-11","11-12","12-1","1-2","2-3","3-4"};

typedef struct {
    char name[NAME_LEN];
    char teacher[NAME_LEN];
    int req;
    int remaining;
    int is_lab;
} Subject;

typedef struct {
    char name[NAME_LEN];
    int unavailable[DAYS][HOURS];
} Teacher;

int subj_count = 0;
int teach_count = 0;
Subject subjects[MAX_SUBJ];
Teacher teachers[MAX_TEACH];
int timetable_idx[DAYS][HOURS];

int get_teacher_index(const char *name) {
    for (int i = 0; i < teach_count; ++i)
        if (strcmp(teachers[i].name, name) == 0) return i;
    if (teach_count >= MAX_TEACH) {
        printf("Exceeded teacher limit.\n");
        exit(1);
    }
    strcpy(teachers[teach_count].name, name);
    for (int d = 0; d < DAYS; ++d)
        for (int h = 0; h < HOURS; ++h)
            teachers[teach_count].unavailable[d][h] = 0;
    return teach_count++;
}

void trim_newline(char *s) {
    size_t n = strlen(s);
    if (n && s[n - 1] == '\n') s[n - 1] = '\0';
}

int teacher_available(int s_idx, int d, int h) {
    for (int t = 0; t < teach_count; ++t)
        if (strcmp(teachers[t].name, subjects[s_idx].teacher) == 0)
            return teachers[t].unavailable[d][h] == 0;
    return 1;
}

int violates_consecutive_rule(int s_idx, int d, int h) {
    if (h > 0 && timetable_idx[d][h - 1] == s_idx) return 1;
    return 0;
}

int subject_already_scheduled_today(int s_idx, int d) {
    for (int h = 0; h < HOURS; ++h)
        if (timetable_idx[d][h] == s_idx)
            return 1;
    return 0;
}

// --------------- LOAD SUBJECTS FROM FILE -----------------
void load_subjects_from_file(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        printf("Error: Could not open %s\n", filename);
        exit(1);
    }

    char line[256];
    fgets(line, sizeof(line), f); // skip header
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || strlen(line) < 3) continue;
        char subj[64], teacher[64];
        int req, lab;
        if (sscanf(line, "%63[^,],%63[^,],%d,%d", subj, teacher, &req, &lab) == 4) {
            strncpy(subjects[subj_count].name, subj, NAME_LEN);
            strncpy(subjects[subj_count].teacher, teacher, NAME_LEN);
            subjects[subj_count].req = req;
            subjects[subj_count].remaining = req;
            subjects[subj_count].is_lab = lab;
            get_teacher_index(teacher);
            subj_count++;
        }
    }
    fclose(f);
    printf("✅ Loaded %d subjects from %s\n", subj_count, filename);
}

// --------------- LOAD AVAILABILITY FROM FILE -----------------
void load_availability_from_file(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        printf("Warning: Could not open %s. Assuming all available.\n", filename);
        return;
    }

    char line[256], teacher[64], day[32], hour[16];
    int unavailable;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || strlen(line) < 3) continue;
        if (sscanf(line, "%63[^,],%31[^,],%15[^,],%d", teacher, day, hour, &unavailable) == 4) {
            int t_idx = get_teacher_index(teacher);

            // find day index
            int d = -1;
            for (int i = 0; i < DAYS; ++i)
                if (strcasecmp(day, day_names[i]) == 0) d = i;
            if (d == -1) continue;

            // find hour index
            int h = -1;
            for (int i = 0; i < HOURS; ++i)
                if (strcmp(hour, time_slots[i]) == 0) h = i;
            if (h == -1) continue;

            teachers[t_idx].unavailable[d][h] = unavailable;
        }
    }
    fclose(f);
    printf("✅ Loaded teacher availability from %s\n", filename);
}

// --------------- BACKTRACKING SOLVER -----------------
int solve_slot(int slot_idx) {
    if (slot_idx >= DAYS * HOURS) {
        for (int i = 0; i < subj_count; ++i)
            if (subjects[i].remaining > 0) return 0;
        return 1;
    }

    int d = slot_idx / HOURS;
    int h = slot_idx % HOURS;

    if (h == 5) return solve_slot(slot_idx + 1); // skip break
    if (timetable_idx[d][h] != -1) return solve_slot(slot_idx + 1);

    int order[MAX_SUBJ];
    for (int i = 0; i < subj_count; ++i) order[i] = i;
    for (int a = 0; a < subj_count - 1; ++a)
        for (int b = 0; b < subj_count - 1 - a; ++b)
            if (subjects[order[b]].remaining < subjects[order[b + 1]].remaining) {
                int t = order[b]; order[b] = order[b + 1]; order[b + 1] = t;
            }

    for (int oi = 0; oi < subj_count; ++oi) {
        int s = order[oi];
        if (subjects[s].remaining <= 0) continue;

        if (subjects[s].is_lab) {
            if (h >= HOURS - 1) continue;
            if (timetable_idx[d][h+1] != -1) continue;
            if (!teacher_available(s,d,h) || !teacher_available(s,d,h+1)) continue;
            if (subject_already_scheduled_today(s,d)) continue;

            timetable_idx[d][h] = s;
            timetable_idx[d][h+1] = s;
            subjects[s].remaining -= 2;

            if (solve_slot(slot_idx + 2)) return 1;

            timetable_idx[d][h] = -1;
            timetable_idx[d][h+1] = -1;
            subjects[s].remaining += 2;
            continue;
        }

        if (!teacher_available(s,d,h)) continue;
        if (violates_consecutive_rule(s,d,h)) continue;
        if (subject_already_scheduled_today(s,d)) continue;

        timetable_idx[d][h] = s;
        subjects[s].remaining--;

        if (solve_slot(slot_idx + 1)) return 1;

        timetable_idx[d][h] = -1;
        subjects[s].remaining++;
    }

    timetable_idx[d][h] = -1;
    if (solve_slot(slot_idx + 1)) return 1;

    return 0;
}

// --------------- DISPLAY & EXPORT -----------------
void print_timetable_console() {
    printf("\n================ SMART TIMETABLE ================\n\n");
    printf("%-10s", "Days");
    for (int h = 0; h < HOURS; ++h)
        printf("%-18s", time_slots[h]);
    printf("\n");
    printf("-------------------------------------------------------------------------------\n");

    for (int d = 0; d < DAYS; ++d) {
        printf("%-10s", day_names[d]);
        for (int h = 0; h < HOURS; ++h) {
            if (h == 5) { printf("%-18s", "Break"); continue; }
            int idx = timetable_idx[d][h];
            if (idx == -1) printf("%-18s", "-");
            else {
                char cell[128];
                snprintf(cell, sizeof(cell), "%s (%s)", subjects[idx].name, subjects[idx].teacher);
                printf("%-18s", cell);
            }
        }
        printf("\n");
    }
    printf("-------------------------------------------------------------------------------\n");
}

void export_csv(const char *filename) {
    FILE *f = fopen(filename, "w");
    if (!f) { printf("Error writing %s\n", filename); return; }

    fprintf(f, "Day");
    for (int h = 0; h < HOURS; ++h)
        fprintf(f, ",%s", time_slots[h]);
    fprintf(f, "\n");

    for (int d = 0; d < DAYS; ++d) {
        fprintf(f, "%s", day_names[d]);
        for (int h = 0; h < HOURS; ++h) {
            if (h == 5) { fprintf(f, ",Break"); continue; }
            int idx = timetable_idx[d][h];
            if (idx == -1) fprintf(f, ",");
            else fprintf(f, ",%s (%s)", subjects[idx].name, subjects[idx].teacher);
        }
        fprintf(f, "\n");
    }
    fclose(f);
    printf("✅ Timetable exported to %s\n", filename);
}

// --------------- MAIN -----------------
int main() {
    printf("==== SMART TIMETABLE SCHEDULER ====\n");
    for (int d = 0; d < DAYS; ++d)
        for (int h = 0; h < HOURS; ++h)
            timetable_idx[d][h] = -1;

    load_subjects_from_file("subjects.txt");
    load_availability_from_file("availability.txt");

    printf("\nScheduling...\n");
    int success = solve_slot(0);
    if (!success)
        printf("⚠ Partial timetable generated; constraints may not be fully satisfied.\n");
    else
        printf("✅ Timetable generated successfully!\n");

    print_timetable_console();
    export_csv("timetable.csv");

    return 0;
}
