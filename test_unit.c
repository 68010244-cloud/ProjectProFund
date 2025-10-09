#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "tests.h"
#include "VolunteersSys.h"   // header หลักที่มี struct + records + find_records
#define TEST_VOL_FILE "unit_test_volunteers.csv"

// -------------------- Unit Tests --------------------
void add_record_direct(const char *id, const char *name,
                       const char *activity, const char *date, int hours) {
    if (record_count >= MAX_RECORDS) return;
    INFO rec;
    strncpy(rec.id, id, sizeof(rec.id));
    strncpy(rec.name, name, sizeof(rec.name));
    strncpy(rec.activity, activity, sizeof(rec.activity));
    strncpy(rec.date, date, sizeof(rec.date));
    rec.hours = hours;
    records[record_count++] = rec;
}

// ===== Unit Test CSV Helpers =====
static void seed_demo_csv(void) {
    FILE *f = fopen(TEST_VOL_FILE, "w");
    assert(f && "cannot open test csv");

    fprintf(f, "100001,Alice Kim,Tree Planting,2025-01-15,4\n");
    fprintf(f, "100002,Bob Smith,Beach Cleanup,2025-01-20,3\n");
    fprintf(f, "100003,Charlie   Puth,Blood Donation,2025-02-10,2\n");
    fprintf(f, "100004,alice    kim,Community Teaching,2025-02-15,5\n");
    fprintf(f, "100005,David Johnson,Tree Planting,2025-02-18,2\n");
    fprintf(f, "100006,EVA GREEN,Food Donation,2025-03-01,4\n");

    fclose(f);
}

static void load_demo_records(void) {
    record_count = 0;
    FILE *f = fopen(TEST_VOL_FILE, "r");
    assert(f && "cannot open test csv to load");

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        INFO rec;
        if (sscanf(line, "%6[^,],%[^,],%[^,],%[^,],%d",
                   rec.id, rec.name, rec.activity, rec.date, &rec.hours) == 5) {
            if (record_count < MAX_RECORDS) {
                records[record_count++] = rec;
            }
        }
    }
    fclose(f);
}

static void cleanup_demo_csv(void) {
    remove(TEST_VOL_FILE);
}


static int find_index_by_id(const char *id) {
    for (int i = 0; i < record_count; i++) {
        if (strcmp(records[i].id, id) == 0) return i;
    }
    return -1;
}

static bool delete_record_at_index(int idx) {
    if (idx < 0 || idx >= record_count) return false;
    for (int j = idx; j < record_count - 1; j++) records[j] = records[j + 1];
    record_count--;
    return true;
}

static void debug_print_actual_ids(const int *idxs, int cnt) {
    printf("  [DEBUG] actual ids: ");
    for (int i = 0; i < cnt; i++)
        printf("%s%s", records[idxs[i]].id, (i + 1 < cnt ? ", " : "\n"));
}

// ไม่สน "ลำดับ" ของผลลัพธ์
static void assert_search_ids_unordered(const char *kw, const char *expected_ids[], int expected_cnt) {
    int idxs[MAX_RECORDS];
    int cnt = find_records(kw, idxs);

    if (cnt != expected_cnt) {
        printf("  [DEBUG] kw='%s' -> actual count=%d, expected=%d\n", kw, cnt, expected_cnt);
        debug_print_actual_ids(idxs, cnt);
        assert(cnt == expected_cnt);
    }

    bool used[MAX_RECORDS] = {0};
    for (int e = 0; e < expected_cnt; e++) {
        bool found = false;
        for (int i = 0; i < cnt; i++) {
            if (!used[i] && strcmp(records[idxs[i]].id, expected_ids[e]) == 0) {
                used[i] = true; found = true; break;
            }
        }
        if (!found) {
            printf("  [DEBUG] kw='%s' missing expected id: %s\n", kw, expected_ids[e]);
            debug_print_actual_ids(idxs, cnt);
        }
        assert(found);
    }
}

static void assert_search_exact_one(const char *kw, const char *expected_id) {
    int idxs[MAX_RECORDS]; int cnt = find_records(kw, idxs);
    if (cnt != 1) {
        printf("  [DEBUG] kw='%s' -> actual count=%d, expected=1\n", kw, cnt);
        debug_print_actual_ids(idxs, cnt);
    }
    assert(cnt == 1);
    assert(strcmp(records[idxs[0]].id, expected_id) == 0);
}

static void assert_search_count_only(const char *kw, int expected_cnt) {
    int idxs[MAX_RECORDS]; int cnt = find_records(kw, idxs);
    if (cnt != expected_cnt) {
        printf("  [DEBUG] kw='%s' -> actual count=%d, expected=%d\n", kw, cnt, expected_cnt);
        debug_print_actual_ids(idxs, cnt);
    }
    assert(cnt == expected_cnt);
}

// ---------- SEARCH Tests (expanded) ----------
static void run_search_tests(void) {
    printf("\n[Unit] SEARCH tests\n");

    seed_demo_csv();
    load_demo_records(); 
    assert_search_ids_unordered("Alice Kim", (const char*[]){"100001","100004"}, 2);
    seed_demo_csv();
    load_demo_records(); 
    assert_search_ids_unordered("  alice    kim  ", (const char*[]){"100001","100004"}, 2);
    printf(" - name full/case/extra spaces PASSED\n");

    seed_demo_csv();
    load_demo_records(); 
    assert_search_ids_unordered("Ali", (const char*[]){"100001","100004"}, 2);
    seed_demo_csv();
    load_demo_records(); 
    assert_search_ids_unordered("kim", (const char*[]){"100001","100004"}, 2);
    printf(" - partial substrings PASSED\n");

    seed_demo_csv();
    load_demo_records(); 
    assert_search_ids_unordered("  TREE   PLANTING  ", (const char*[]){"100001","100005"}, 2);
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("BEACH", "100002");
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("2025-02-18", "100005");
    seed_demo_csv();
    load_demo_records(); 
    assert_search_ids_unordered("2025-02", (const char*[]){"100003","100004","100005"}, 3);
    printf(" - activity/date searches PASSED\n");

    
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("100006", "100006");
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("100-006", "100006");
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("  100 006  ", "100006");
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("100,006", "100006");
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("\t100  006\t", "100006");
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("   100001", "100001");
    printf(" - flexible ID forms PASSED\n");


    seed_demo_csv();
    load_demo_records(); 
    assert_search_ids_unordered("Alice", (const char*[]){"100001","100004"}, 2);
    seed_demo_csv();
    load_demo_records(); 
    assert_search_count_only("NoSuchName", 0);
    printf(" - non-digit keyword doesn't match ID PASSED\n");

    
    seed_demo_csv();
    load_demo_records(); 
    assert_search_count_only("Zoe", 0);
    seed_demo_csv();
    load_demo_records();    
    assert_search_count_only("999999", 0);
    printf(" - not found cases PASSED\n");

    
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("Charlie Puth", "100003");
    printf(" - internal multiple spaces handled PASSED\n");

    
    seed_demo_csv();
    load_demo_records(); 
    assert_search_count_only("", 0);
    seed_demo_csv();
    load_demo_records(); 
    assert_search_count_only("     ", 0);
    printf(" - blank/space-only keyword -> returns none PASSED\n");

    
    seed_demo_csv();
    load_demo_records(); 
    assert_search_exact_one("id:100-001", "100001");
    printf(" - alpha+digits mixed keyword PASSED\n");

    printf("SEARCH tests PASSED \n");
}

// ---------- DELETE Tests (expanded) ----------
static void run_delete_tests(void) {
    printf("\n[Unit] DELETE tests\n");

    
    seed_demo_csv();
    load_demo_records(); 
    {
        int idx = find_index_by_id("100003");
        assert(idx >= 0);
        assert(strcmp(records[idx + 1].id, "100004") == 0);
        assert(delete_record_at_index(idx) == true);
        assert(record_count == 5);
        assert(strcmp(records[idx].id, "100004") == 0);
        assert(strcmp(records[idx].name, "alice    kim") == 0);
        assert(strcmp(records[idx].activity, "Community Teaching") == 0);
        printf(" - delete middle PASSED\n");
    }

    
    seed_demo_csv();
    load_demo_records(); 
    {
        assert(delete_record_at_index(0) == true);
        assert(record_count == 5);
        assert(strcmp(records[0].id, "100002") == 0);
        printf(" - delete head PASSED\n");
    }

    
    seed_demo_csv();
    load_demo_records(); 
    {
        int last = record_count - 1;
        assert(strcmp(records[last].id, "100006") == 0);
        assert(delete_record_at_index(last) == true);
        assert(record_count == 5);
        assert(strcmp(records[record_count - 1].id, "100005") == 0);
        printf(" - delete tail PASSED\n");
    }


    seed_demo_csv();
    load_demo_records();
    {
        int before = record_count;
        assert(delete_record_at_index(-1) == false);
        assert(delete_record_at_index(999) == false);
        assert(record_count == before);
        printf(" - delete invalid indices -> no-op PASSED\n");
    }

    
    seed_demo_csv();
    load_demo_records(); 
    {
        int idxs[MAX_RECORDS], cnt;
        cnt = find_records("100-006", idxs);
        assert(cnt == 1);
        int idx = idxs[0];
        assert(strcmp(records[idx].id, "100006") == 0);
        assert(delete_record_at_index(idx) == true);
        assert(id_exists("100006") == false);
        cnt = find_records("100 006", idxs);
        assert(cnt == 0);
        printf(" - delete via flexible-ID search PASSED\n");
    }

    
    seed_demo_csv();
    load_demo_records(); 
    {
        while (record_count > 0) assert(delete_record_at_index(0) == true);
        assert(record_count == 0);
        assert(delete_record_at_index(0) == false);
        printf(" - delete all then no-op on empty PASSED\n");
    }
    printf("DELETE tests PASSED \n");
}
void run_unit_tests(void) {
    printf("\n--- Running Unit Tests (Search + Delete) ---\n");
    run_search_tests();
    run_delete_tests();
    cleanup_demo_csv();
    printf("\nAll Unit Tests PASSED\n");
}
