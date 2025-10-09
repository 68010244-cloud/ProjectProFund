#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "tests.h"
#include "VolunteersSys.h"   // ใช้ struct, records, add_record_direct

#define E2E_VOL_FILE "e2e_volunteers.csv"
#define E2E_ACT_FILE "e2e_activities.csv"

static int e2e_file_exists(const char *path) {
    FILE *f = fopen(path, "r"); if (!f) return 0; fclose(f); return 1;
}
static void e2e_remove_if_exists(const char *path) { if (e2e_file_exists(path)) remove(path); }
static int e2e_count_lines(const char *path) {
    FILE *f = fopen(path, "r"); assert(f && "e2e_count_lines: cannot open");
    int c = 0; char buf[1024]; while (fgets(buf, sizeof(buf), f)) c++; fclose(f); return c;
}
static void e2e_write_vol_file(const char *path) {
    FILE *f = fopen(path, "w"); assert(f && "e2e_write_vol_file: cannot open");
    for (int i = 0; i < record_count; i++) {
        fprintf(f, "%s,%s,%s,%s,%d\n", records[i].id, records[i].name,
                records[i].activity, records[i].date, records[i].hours);
    }
    fclose(f);
}
static void e2e_load_vol_file(const char *path) {
    record_count = 0;
    FILE *f = fopen(path, "r"); assert(f && "e2e_load_vol_file: cannot open");
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        INFO rec;
        if (sscanf(line, "%6[^,],%[^,],%[^,],%[^,],%d",
                   rec.id, rec.name, rec.activity, rec.date, &rec.hours) == 5) {
            assert(record_count < MAX_RECORDS && "records overflow");
            records[record_count++] = rec;
        } else {
            assert(!"Malformed volunteers CSV line");
        }
    }
    fclose(f);
}
static void e2e_load_act_file(const char *path) {
    activity_count = 0;
    FILE *f = fopen(path, "r"); assert(f && "e2e_load_act_file: cannot open");
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        ACTIVITY a;
        if (sscanf(line, "%[^,],%[^,],%d", a.activity, a.date, &a.hours) == 3) {
            assert(activity_count < MAX_RECORDS && "activities overflow");
            activities[activity_count++] = a;
        } else {
            assert(!"Malformed activities CSV line");
        }
    }
    fclose(f);
}
static int e2e_lookup_hours(const char *activity, const char *date) {
    for (int i = 0; i < activity_count; i++) {
        if (strcasecmp(activities[i].activity, activity) == 0 &&
            strcasecmp(activities[i].date,     date)     == 0) {
            return activities[i].hours;
        }
    }
    return -1;
}

void run_e2e_tests(void) {
    printf("\n=== E2E (simple, strict) START ===\n");

    e2e_remove_if_exists(E2E_VOL_FILE);
    e2e_remove_if_exists(E2E_ACT_FILE);
    assert(!e2e_file_exists(E2E_VOL_FILE) && !e2e_file_exists(E2E_ACT_FILE));

    {
        FILE *f = fopen(E2E_ACT_FILE, "w"); assert(f && "cannot create activities fixture");
        fputs(
            "Tree Planting,2025-01-15,4\n"
            "Tree Planting,2025-02-01,4\n"
            "Tree Planting,2025-02-18,2\n"
            "Beach Cleanup,2025-01-20,3\n"
            "Blood Donation,2025-02-10,2\n"
            "Blood Donation,2025-03-01,5\n"
            "Community Teaching,2025-02-15,5\n", f);
        fclose(f);
        assert(e2e_file_exists(E2E_ACT_FILE));
        assert(e2e_count_lines(E2E_ACT_FILE) == 7 && "activities rows must be 7");

        e2e_load_act_file(E2E_ACT_FILE);
        assert(activity_count == 7);
        assert(e2e_lookup_hours("Blood Donation", "2025-03-01") == 5);
        assert(e2e_lookup_hours("Tree Planting",  "2025-02-18") == 2);
    }


    { FILE *f = fopen(E2E_VOL_FILE, "w"); assert(f); fclose(f);
      assert(e2e_file_exists(E2E_VOL_FILE));
      assert(e2e_count_lines(E2E_VOL_FILE) == 0); }

    
    record_count = 0;
    add_record_direct("900001", "Alice Kim", "Tree Planting", "2025-02-01", 4);
    add_record_direct("900002", "Bob Smith", "Blood Donation", "2025-02-10", 2);
    assert(record_count == 2);
    e2e_write_vol_file(E2E_VOL_FILE);
    assert(e2e_count_lines(E2E_VOL_FILE) == 2);

    e2e_load_vol_file(E2E_VOL_FILE);
    assert(record_count == 2);
    int idxs[MAX_RECORDS], cnt;
    cnt = find_records("Alice", idxs);  assert(cnt == 1 && strcmp(records[idxs[0]].id, "900001") == 0);
    cnt = find_records("900-002", idxs); assert(cnt == 1 && strcmp(records[idxs[0]].id, "900002") == 0);
    printf("ADD + persist + reload passed\n");

    
    assert(find_records("2025-02", idxs) == 2);
    assert(find_records("TREE   PLANTING", idxs) == 1);
    assert(find_records("NoSuchName", idxs) == 0);
    printf("SEARCH scenarios passed\n");

    
    {
        cnt = find_records("900002", idxs); assert(cnt == 1);
        INFO *bob = &records[idxs[0]];
        int h = e2e_lookup_hours("Blood Donation", "2025-03-01");
        assert(h == 5 && "hours lookup must be 5");
        strcpy(bob->date, "2025-03-01");
        bob->hours = h;

        e2e_write_vol_file(E2E_VOL_FILE);
        e2e_load_vol_file(E2E_VOL_FILE);
        cnt = find_records("900002", idxs); assert(cnt == 1);
        INFO chk = records[idxs[0]];
        assert(strcmp(chk.date, "2025-03-01") == 0 && chk.hours == 5);
        printf("UPDATE date+hours passed\n");
    }

    
    {
        cnt = find_records("Alice", idxs); assert(cnt == 1);
        int del_idx = idxs[0];
        for (int j = del_idx; j < record_count - 1; j++) records[j] = records[j + 1];
        record_count--;
        assert(record_count == 1);

        e2e_write_vol_file(E2E_VOL_FILE);
        assert(e2e_count_lines(E2E_VOL_FILE) == 1);
        e2e_load_vol_file(E2E_VOL_FILE);
        assert(record_count == 1);
        assert(find_records("Alice", idxs) == 0);
        printf("DELETE passed\n");
    }

    
    {
        INFO rec;
        generate_id(rec.id);
        assert(!id_exists(rec.id) && "generate_id must be unique");
        strcpy(rec.name, "EVA GREEN");
        assert(is_valid_name(rec.name) && "name must be valid");
        strcpy(rec.activity, "Beach Cleanup");
        strcpy(rec.date, "2025-01-20");
        int h = e2e_lookup_hours(rec.activity, rec.date);
        assert(h == 3 && "Beach Cleanup 2025-01-20 must be 3 hours");
        rec.hours = h;

        assert(record_count < MAX_RECORDS);
        records[record_count++] = rec;

        e2e_write_vol_file(E2E_VOL_FILE);
        e2e_load_vol_file(E2E_VOL_FILE);
        assert(find_records("EVA", idxs) == 1);
        assert(id_exists(rec.id));
        printf("ADD(generate_id) passed\n");
    }

    
    e2e_remove_if_exists(E2E_VOL_FILE);
    e2e_remove_if_exists(E2E_ACT_FILE);
    printf("Cleanup passed\n");

    printf("\n=== E2E (simple, strict) PASSED ===\n");
}
