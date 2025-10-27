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
    int req;            // required weekly periods
    int remaining;
    int is_lab;         // 1 if lab (needs 2 consecutive hours)
} Subject;

typedef struct {
    char name[NAME_LEN];
    int unavailable[DAYS][HOURS];
} Teacher;

int subj_count = 0;
int teach_count = 0;
Subject subjects[MAX_SUBJ];
Teacher teachers[MAX_TEACH];
int timetable_idx[DAYS][HOURS]; // subject index or -1

// ----------------- Helper Functions -----------------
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

// avoid same subject consecutively in a day
int violates_consecutive_rule(int s_idx, int d, int h) {
    if (h > 0 && timetable_idx[d][h - 1] == s_idx) return 1;
    return 0;
}

// avoid same subject more than once per day
int subject_already_scheduled_today(int s_idx, int d) {
    for (int h = 0; h < HOURS; ++h) {
        if (timetable_idx[d][h] == s_idx)
            return 1;
    }
    return 0;
}

// ----------------- Teacher Availability -----------------
void set_teacher_availability() {
    printf("\n--- Set Teacher Availability ---\n");
    for (int t = 0; t < teach_count; ++t) {
        printf("Set unavailable periods for teacher '%s' (1 = unavailable, 0 = available):\n", teachers[t].name);
        for (int d = 0; d < DAYS; ++d) {
            printf("%s:\n", day_names[d]);
            for (int h = 0; h < HOURS; ++h) {
                if (h == 5) continue; // skip break
                printf("  %s: ", time_slots[h]);
                int val;
                scanf("%d", &val);
                teachers[t].unavailable[d][h] = val ? 1 : 0;
            }
        }
    }
    getchar(); // clear newline
}

// ----------------- Backtracking Solver -----------------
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

// ----------------- Display -----------------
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
            if (h == 5) {
                printf("%-18s", "Break");
                continue;
            }
            int idx = timetable_idx[d][h];
            if (idx == -1)
                printf("%-18s", "-");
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
    printf("\n✅ Timetable exported to %s\n", filename);
}

// ----------------- Main -----------------
int main() {
    printf("==== SMART TIMETABLE SCHEDULER ====\n");
    printf("Grid: Days x Hours (6 x 8, Monday-Saturday, 8-9 to 3-4)\n\n");

    for (int d = 0; d < DAYS; ++d)
        for (int h = 0; h < HOURS; ++h)
            timetable_idx[d][h] = -1;

    printf("Enter number of subjects: ");
    scanf("%d", &subj_count); getchar();

    for (int i = 0; i < subj_count; ++i) {
        char line[128];

        printf("\nSubject %d name: ", i + 1);
        fgets(line, sizeof(line), stdin); trim_newline(line);
        strncpy(subjects[i].name, line, NAME_LEN); subjects[i].name[NAME_LEN-1]=0;

        printf("Teacher name for '%s': ", subjects[i].name);
        fgets(line, sizeof(line), stdin); trim_newline(line);
        strncpy(subjects[i].teacher, line, NAME_LEN); subjects[i].teacher[NAME_LEN-1]=0;

        get_teacher_index(subjects[i].teacher);

        printf("Required weekly periods for '%s' (0-%d): ", subjects[i].name, DAYS*HOURS);
        int req; scanf("%d", &req); getchar();
        subjects[i].req = req;
        subjects[i].remaining = req;

        printf("Is '%s' a lab subject? (1 = Yes, 0 = No): ", subjects[i].name);
        int lab_flag; scanf("%d", &lab_flag); getchar();
        subjects[i].is_lab = lab_flag;
    }

    set_teacher_availability();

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