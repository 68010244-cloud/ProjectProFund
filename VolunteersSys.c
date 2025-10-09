#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <ctype.h>
#include <assert.h>
#include <errno.h>

#include "VolunteersSys.h"
#include "tests.h"

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

#define MAX_RECORDS 200
#define MAX_LEN 256
#define VOL_FILE "volunteers_data.csv"
#define ACT_FILE "ActivityList.csv"

INFO records[MAX_RECORDS];
ACTIVITY activities[MAX_RECORDS];
int record_count = 0;
int activity_count = 0;

// -------------------- Utils --------------------
void trim_newline(char *s) {
    s[strcspn(s, "\n")] = 0;
}

void to_lower(char *s) {
    for (int i = 0; s[i]; i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] += 32;
    }
}

bool is_blank(const char *s) {
    for (int i = 0; s[i]; i++) {
        if (!isspace((unsigned char)s[i])) return false;
    }
    return true;
}

void normalize_str(char *s) {
    trim_newline(s);
    char *start = s;
    while (isspace((unsigned char)*start)) start++;
    char *end = s + strlen(s) - 1;
    while (end > start && isspace((unsigned char)*end)) *end-- = '\0';
    if (start != s) memmove(s, start, strlen(start) + 1);

    char *dst = s, *src = s;
    int space_flag = 0;
    while (*src) {
        if (isspace((unsigned char)*src)) {
            if (!space_flag) *dst++ = ' ';
            space_flag = 1;
        } else {
            *dst++ = *src;
            space_flag = 0;
        }
        src++;
    }
    *dst = '\0';
    to_lower(s);
}

bool str_case_contains_fuzzy(const char *src, const char *kw) {
    char s1[MAX_LEN], s2[MAX_LEN];
    strncpy(s1, src, MAX_LEN-1); s1[MAX_LEN-1] = '\0';
    strncpy(s2, kw,  MAX_LEN-1); s2[MAX_LEN-1] = '\0';
    normalize_str(s1);
    normalize_str(s2);
    return strstr(s1, s2) != NULL;
}

void normalize_id_digits(char *s) {
    char *dst = s, *src = s;
    while (*src) {
        if (isdigit((unsigned char)*src)) {
            *dst++ = *src;
        }
        src++;
    }
    *dst = '\0';
}

bool id_contains_flexible(const char *src_id, const char *kw) {
    char a[MAX_LEN], b[MAX_LEN];
    strncpy(a, src_id, MAX_LEN-1); a[MAX_LEN-1] = '\0';
    strncpy(b, kw,     MAX_LEN-1); b[MAX_LEN-1] = '\0';
    trim_newline(a); trim_newline(b);
    normalize_id_digits(a);
    normalize_id_digits(b);
    if (b[0] == '\0') return false;
    return strstr(a, b) != NULL;
}

bool is_valid_name(const char *s) {
    for (int i = 0; s[i]; i++) {
        if (!(isalpha((unsigned char)s[i]) || s[i] == ' ')) {
            return false;
        }
    }
    return strlen(s) > 0;
}

bool id_exists(const char *id) {
    for (int i = 0; i < record_count; i++) {
        if (strcmp(records[i].id, id) == 0) return true;
    }
    return false;
}

void generate_id(char *id_out) {
    while (1) {
        int num = rand() % 900000 + 100000;
        sprintf(id_out, "%06d", num);
        if (!id_exists(id_out)) break;
    }
}

bool ask_yes_no(const char *msg) {
    char input[MAX_LEN];
    int wrong = 0;
    while (1) {
        printf("%s (yes/no): ", msg);
        if (!fgets(input, sizeof(input), stdin)) return false;
        trim_newline(input);
        to_lower(input);

        if (strcmp(input, "yes") == 0) return true;
        if (strcmp(input, "no") == 0) return false;

        wrong++;
        if (wrong == 1) {
            printf("Please confirm with yes or no.\n");
        } else if (wrong == 2) {
            printf("Wrong again! Next time you will return to menu.\n");
        } else {
            printf("Too many invalid attempts. Returning to menu...\n");
            return false;  
        }
    }
}



int ask_selection(const char *prompt, int min, int max) {
    int choice, wrongCount = 0;
    char line[MAX_LEN];

    while (1) {
        printf("%s (%d-%d): ", prompt, min, max);
        if (!fgets(line, sizeof(line), stdin)) return -1;

        if (sscanf(line, "%d", &choice) == 1) {
            if (choice >= min && choice <= max) {
                return choice; 
            }
        }

        wrongCount++;
        if (wrongCount == 1) {
            printf("\n");
            if (ask_yes_no("Invalid choice. Do you want to go back to menu?")) {
                return -1; 
            }
        } else if (wrongCount == 2) {
            printf("\nWrong again! Next time you will return to menu.\n");
        } else {
            printf("\nToo many invalid attempts. Returning to menu...\n");
            return -1;
        }
    }
}

int ask_selection_strict(const char *prompt, int min, int max) {
    int choice;
    char line[MAX_LEN];
    int wrongCount = 0;
    int maxTries = 3;

    while (1) {
        printf("%s (%d-%d): ", prompt, min, max);
        if (!fgets(line, sizeof(line), stdin)) return -1; 

        if (sscanf(line, "%d", &choice) == 1) {
            if (choice >= min && choice <= max) return choice;
        }

        wrongCount++;
        int remain = maxTries - wrongCount;

        if (remain == 0) {
            printf("Too many invalid attempts. Returning to menu...\n");
            return -1; 
        }
        printf("Invalid choice.\nYou can try %d more time%s.\nTry again.\n",
               remain, (remain == 1 ? "" : "s"));
    }
}


// -------------------- CSV I/O --------------------
void load_volunteers() {
    FILE *f = fopen(VOL_FILE, "r");
    if (!f) {
        perror("load_volunteers fopen");
        return;
    }
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        INFO rec;
        if (sscanf(line, "%6[^,],%255[^,],%255[^,],%255[^,],%d",
                   rec.id, rec.name, rec.activity, rec.date, &rec.hours) == 5) {
            if (record_count < MAX_RECORDS) {
                records[record_count++] = rec;
            }
        }
    }
    fclose(f);
}

void save_volunteers() {
    FILE *f = fopen(VOL_FILE, "w");
    if (!f) {
        perror("save_volunteers fopen");
        return;
    }
    for (int i = 0; i < record_count; i++) {
        INFO rec = records[i];
        fprintf(f, "%s,%s,%s,%s,%d\n",
                rec.id, rec.name, rec.activity, rec.date, rec.hours);
    }
    fclose(f);
}

void load_activities() {
    FILE *f = fopen(ACT_FILE, "r");
    if (!f) {
        perror("load_activities fopen");
        return;
    }
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        ACTIVITY a;
        if (sscanf(line, "%255[^,],%255[^,],%d", a.activity, a.date, &a.hours) == 3) {
            if (activity_count < MAX_RECORDS) {
                activities[activity_count++] = a;
            }
        }
    }
    fclose(f);
}

// -------------------- Add --------------------
void add_csv() {
    if (record_count >= MAX_RECORDS) {
        printf("Cannot add more records. Max limit reached.\n");
        return;
    }
    if (activity_count == 0) {
        printf("No activities available.\n");
        return;
    }

    char chosen_act[MAX_LEN] = "";
    int chosen_date_idx = -1;
    INFO rec;

    // ---------------- เลือก Activity -----------
select_activity:
    {
        printf("\nAvailable activities:\n");
        char uniqueActs[MAX_RECORDS][MAX_LEN];
        int uniqueCount = 0;

        for (int i = 0; i < activity_count; i++) {
            bool exists = false;
            for (int j = 0; j < uniqueCount; j++) {
                if (strcasecmp(uniqueActs[j], activities[i].activity) == 0) {
                    exists = true; break;
                }
            }
            if (!exists) strcpy(uniqueActs[uniqueCount++], activities[i].activity);
        }

        for (int i = 0; i < uniqueCount; i++) {
            printf("%d) %s\n", i+1, uniqueActs[i]);
        }

        int anum = ask_selection_strict("Select activity", 1, uniqueCount);
        if (anum == -1) return;   
        strcpy(chosen_act, uniqueActs[anum-1]);
        printf("You selected activity: %s\n", chosen_act);

        int sel = ask_selection_strict("\n1. Confirm activity\n2. Back to menu\nSelect", 1, 2);
        if (sel == -1) return;   
        if (sel == 2) return;
    }

    // ---------------- เลือก Date ----------------
select_date:
    {
        printf("\nAvailable dates for %s:\n", chosen_act);
        int idxs[MAX_RECORDS], cnt = 0;
        for (int i = 0; i < activity_count; i++) {
            if (strcasecmp(activities[i].activity, chosen_act) == 0) {
                printf("%d) %s (%d hrs)\n", cnt+1, activities[i].date, activities[i].hours);
                idxs[cnt++] = i;
            }
        }
        if (cnt == 0) { printf("No dates found.\n"); return; }

        int dsel = ask_selection_strict("Select date", 1, cnt);
        if (dsel == -1) return;   
        chosen_date_idx = idxs[dsel-1];
        printf("You selected date: %s (Hours=%d)\n",
               activities[chosen_date_idx].date, activities[chosen_date_idx].hours);

        int sel = ask_selection_strict(
            "\n1. Confirm date\n2. Back to activity\n3. Back to menu\nSelect", 1, 3);
        if (sel == -1) return;   
        if (sel == 2) goto select_activity;
        if (sel == 3) return;
    }

    // ---------------- Confirmation สุดท้าย ----------------
    generate_id(rec.id);
    strcpy(rec.activity, chosen_act);
    strcpy(rec.date, activities[chosen_date_idx].date);
    rec.hours = activities[chosen_date_idx].hours;

    int wrong = 0;
    while (1) {
        printf("\nEnter volunteer name: ");
        if (!fgets(rec.name, sizeof(rec.name), stdin)) return;
        trim_newline(rec.name);

        if (is_valid_name(rec.name)) break;

        wrong++;
        if (wrong >= 3) {
            printf("Too many invalid attempts. Returning to menu...\n");
            return;
        }
        printf("Invalid name. Only letters and spaces are allowed. Try again (%d/3)\n", wrong);
    }

confirm_record:
    printf("\n--- Confirmation ---\n");
    printf("ID: %s | Name: %s | Activity: %s | Date: %s | Hours: %d\n",
           rec.id, rec.name, rec.activity, rec.date, rec.hours);

    int sel = ask_selection_strict(
        "1. Confirm and Save\n2. Back to activity\n3. Back to date\n4. Back to menu (cancel)\nSelect", 
        1, 4);

    if (sel == -1) return;  
    if (sel == 1) {
        records[record_count++] = rec;
        save_volunteers();
        printf("\nRecord saved successfully!\n");
    } else if (sel == 2) {
        goto select_activity;
    } else if (sel == 3) {
        goto select_date;
    } else {
        printf("Cancelled. Returning to menu.\n");
        return;
    }
}


// -------------------- Search --------------------
int find_records(const char *kw, int *idxs_out) {
    if (is_blank(kw)) return 0; 
    int count = 0;
    for (int i = 0; i < record_count; i++) {
        INFO rec = records[i];

        bool id_match = id_contains_flexible(rec.id, kw);

        bool other_match =
            str_case_contains_fuzzy(rec.name,     kw) ||
            str_case_contains_fuzzy(rec.activity, kw) ||
            str_case_contains_fuzzy(rec.date,     kw);

        if (id_match || other_match) {
            idxs_out[count++] = i;
        }
    }
    return count;
}


void search_csv() {
    char kw[MAX_LEN];
    printf("Enter keyword: ");
    if (!fgets(kw, sizeof(kw), stdin)) return;
    trim_newline(kw);

    int idxs[MAX_RECORDS], cnt = find_records(kw, idxs);
    if (cnt == 0) {
        printf("No records found.\n");
        return;
    }
    for (int i = 0; i < cnt; i++) {
        INFO rec = records[idxs[i]];
        printf("%d) %s | %s | %s | %s | %d\n",
               i+1, rec.id, rec.name, rec.activity, rec.date, rec.hours);
    }
}

// -------------------- Update --------------------
void update_csv() {
    char kw[MAX_LEN];
    printf("\nEnter keyword to update: ");
    if (!fgets(kw, sizeof(kw), stdin)) return;
    trim_newline(kw);

    int idxs[MAX_RECORDS], cnt = find_records(kw, idxs);
    if (cnt == 0) {
        printf("No records found.\n");
        return;
    }

    for (int i = 0; i < cnt; i++) {
        INFO rec = records[idxs[i]];
        printf("%d) %s | %s | %s | %s | %d\n",
               i+1, rec.id, rec.name, rec.activity, rec.date, rec.hours);
    }

    int sel = 1;
    if (cnt > 1) {
        sel = ask_selection_strict("\nSelect record to update", 1, cnt);
        if (sel == -1) return;
    }
    int idx = idxs[sel-1];
    INFO *rec = &records[idx];

    char line[MAX_LEN], old_value[MAX_LEN];

    // ---------- Update Name ----------
update_name:
    {
        printf("\n--- Update Name ---\n");
        int choice = ask_selection_strict("Do you want to update name?\n1. Yes\n2. No\n3. Back to menu", 1, 3);
        if (choice == -1 || choice == 3) return;

        if (choice == 2) {
            printf("Current name: %s\n", rec->name);
            int confirm = ask_selection_strict("\nKeep old name?\n1. Confirm keep\n2. Not confirm (re-check)\n3. Back to menu", 1, 3);
            if (confirm == -1 || confirm == 3) return;
            if (confirm == 2) goto update_name;
        } 
        else if (choice == 1) {
            int wrong = 0;
            do {
                printf("\nEnter new name: ");
                if (!fgets(line, sizeof(line), stdin)) return;
                trim_newline(line);

                if (!is_valid_name(line)) {
                    wrong++;
                    if (wrong >= 3) {
                        printf("Too many invalid attempts. Returning to menu\n");
                        return;
                    }
                    printf("Invalid name. Only letters and spaces are allowed. Try again (%d/3)\n", wrong);
                    continue;
                }

                strcpy(old_value, rec->name);
                strcpy(rec->name, line);
                printf("You entered new name: %s\n", rec->name);

                int confirm = ask_selection_strict("\nConfirm this name?\n1. Yes\n2. No (re-check)\n3. Back to menu", 1, 3);
                if (confirm == -1 || confirm == 3) return;
                if (confirm == 2) { strcpy(rec->name, old_value); goto update_name; }
                break;
            } while (1);
        }
    }

    // ---------- Update Activity ----------
update_activity:
    {
        printf("\n--- Update Activity ---\n");
        int choice = ask_selection_strict("Do you want to update activity?\n1. Yes\n2. No\n3. Back to menu\n4. Back to name", 1, 4);
        if (choice == -1 || choice == 3) return;
        if (choice == 4) goto update_name;

        if (choice == 1) {
            // เลือก Activity ใหม่
            printf("\nAvailable activities:\n");
            char uniqueActs[MAX_RECORDS][MAX_LEN];
            int uniqueCount = 0;

            for (int i = 0; i < activity_count; i++) {
                bool exists = false;
                for (int j = 0; j < uniqueCount; j++) {
                    if (strcasecmp(uniqueActs[j], activities[i].activity) == 0) {
                        exists = true; break;
                    }
                }
                if (!exists) strcpy(uniqueActs[uniqueCount++], activities[i].activity);
            }
            for (int i = 0; i < uniqueCount; i++) {
                printf("%d) %s\n", i+1, uniqueActs[i]);
            }

            int anum = ask_selection_strict("\nSelect new activity", 1, uniqueCount);
            if (anum == -1) return;
            strcpy(rec->activity, uniqueActs[anum-1]);
            printf("You selected new activity: %s\n", rec->activity);

        reselect_date_new_act:
            printf("\nAvailable dates for %s:\n", rec->activity);
            int idxs2[MAX_RECORDS], cnt2 = 0;
            for (int i = 0; i < activity_count; i++) {
                if (strcasecmp(activities[i].activity, rec->activity) == 0) {
                    printf("%d) %s (%d hrs)\n", cnt2+1, activities[i].date, activities[i].hours);
                    idxs2[cnt2++] = i;
                }
            }

            int dsel = ask_selection_strict("\nSelect new date", 1, cnt2);
            if (dsel == -1) return;

            strcpy(rec->date, activities[idxs2[dsel-1]].date);
            rec->hours = activities[idxs2[dsel-1]].hours;
            printf("You selected new date: %s (Hours=%d)\n", rec->date, rec->hours);

            int confirm = ask_selection_strict(
                "\n1. Confirm date\n2. Back to activity\n3. Back to menu\n4. Not confirm (re-enter date)\n5. Back to name", 1, 5);
            if (confirm == -1 || confirm == 3) return;
            if (confirm == 2) goto update_activity;
            if (confirm == 4) goto reselect_date_new_act;
            if (confirm == 5) goto update_name;

            goto final_confirm;
        }
        else if (choice == 2) {
            printf("Current activity: %s | Current date: %s\n", rec->activity, rec->date);
            int dchoice = ask_selection_strict("\nDo you want to update date (for the same activity)?\n1. Yes\n2. No\n3. Back to menu\n4. Back to name", 1, 4);
            if (dchoice == -1 || dchoice == 3) return;
            if (dchoice == 4) goto update_name;

            if (dchoice == 1) {
            reselect_date_same_act:
                printf("\nAvailable dates for %s:\n", rec->activity);
                int idxs2[MAX_RECORDS], cnt2 = 0;
                for (int i = 0; i < activity_count; i++) {
                    if (strcasecmp(activities[i].activity, rec->activity) == 0) {
                        printf("%d) %s (%d hrs)\n", cnt2+1, activities[i].date, activities[i].hours);
                        idxs2[cnt2++] = i;
                    }
                }

                int dsel = ask_selection_strict("\nSelect new date", 1, cnt2);
                if (dsel == -1) return;

                strcpy(rec->date, activities[idxs2[dsel-1]].date);
                rec->hours = activities[idxs2[dsel-1]].hours;
                printf("You selected new date: %s (Hours=%d)\n", rec->date, rec->hours);
            } else {
                printf("\nKeeping old activity+date: %s | %s\n", rec->activity, rec->date);
            }
            goto final_confirm;
        }
    }

    // ---------- Update Date only ----------
update_date:
    {
        printf("\n--- Update Date Only ---\n");
        printf("Current activity: %s | Current date: %s\n", rec->activity, rec->date);

    reselect_date_only:
        printf("\nAvailable dates for %s:\n", rec->activity);
        int idxs2[MAX_RECORDS], cnt2 = 0;
        for (int i = 0; i < activity_count; i++) {
            if (strcasecmp(activities[i].activity, rec->activity) == 0) {
                printf("%d) %s (%d hrs)\n", cnt2+1, activities[i].date, activities[i].hours);
                idxs2[cnt2++] = i;
            }
        }

        int dsel = ask_selection_strict("\nSelect new date", 1, cnt2);
        if (dsel == -1) return;

        strcpy(rec->date, activities[idxs2[dsel-1]].date);
        rec->hours = activities[idxs2[dsel-1]].hours;
        printf("You selected new date: %s (Hours=%d)\n", rec->date, rec->hours);

        int confirm = ask_selection_strict(
            "\n1. Confirm date\n2. Re-enter date\n3. Back to menu\n4. Back to name\n5. Back to activity", 1, 5);
        if (confirm == -1 || confirm == 3) return;
        if (confirm == 2) goto reselect_date_only;
        if (confirm == 4) goto update_name;
        if (confirm == 5) goto update_activity;
    }

    // ---------- Final Confirmation ----------
final_confirm:
    printf("\n--- Final Confirmation ---\n");
    printf("%s | %s | %s | %s | %d\n", rec->id, rec->name, rec->activity, rec->date, rec->hours);

    int final = ask_selection_strict(
        "\n1. Confirm and Save\n2. Edit Name\n3. Edit Activity\n4. Edit Date\n5. Cancel (back to menu)", 1, 5);

    if (final == -1 || final == 5) {
        printf("\nCancelled. Returning to menu.\n");
        return;
    }
    if (final == 2) goto update_name;
    if (final == 3) goto update_activity;
    if (final == 4) goto update_date;

    save_volunteers();
    printf("\nRecord updated successfully!\n");
}




// -------------------- Delete --------------------
void delete_csv() {
    char kw[MAX_LEN];
    printf("Enter keyword to delete: ");
    if (!fgets(kw, sizeof(kw), stdin)) return;
    trim_newline(kw);

    int idxs[MAX_RECORDS], cnt = find_records(kw, idxs);
    if (cnt == 0) {
        printf("No records found.\n");
        return;
    }

    
    for (int i = 0; i < cnt; i++) {
        INFO rec = records[idxs[i]];
        printf("%d) %s | %s | %s | %s | %d\n",
               i+1, rec.id, rec.name, rec.activity, rec.date, rec.hours);
    }

    int sel = 1;
    if (cnt > 1) {
        sel = ask_selection("Select record to delete", 1, cnt);
        if (sel == -1) return;
    }
    int idx = idxs[sel - 1];
    INFO rec = records[idx];

    
    printf("\n--- Record to Delete ---\n");
    printf("ID: %s\nName: %s\nActivity: %s\nDate: %s\nHours: %d\n",
           rec.id, rec.name, rec.activity, rec.date, rec.hours);
    printf("---------------------------\n");

    
    int confirmCount = 0;
    for (int i = 1; i <= 3; i++) {
        char msg[64];
        sprintf(msg, "Confirmation %d/3: Are you absolutely sure you want to delete this record?", i);
        if (ask_yes_no(msg)) {
            confirmCount++;
        } else {
            printf("Deletion cancelled.\n");
            return;
        }
    }

    // ถ้าผู้ใช้ตอบ yes ครบ 3 ครั้ง → ลบจริง
    if (confirmCount == 3) {
        for (int j = idx; j < record_count - 1; j++)
            records[j] = records[j + 1];
        record_count--;
        save_volunteers();
        printf("Record deleted successfully after 3 confirmations.\n");
    }
}

// -------------------- Menu --------------------
void display_menu() {
    int choice;
    char line[MAX_LEN];

    do {
        printf("\n--- Volunteer System ---\n");
        printf("1. Add Record\n");
        printf("2. Search Record\n");
        printf("3. Update Record\n");
        printf("4. Delete Record\n");
        printf("5. Run Unit Tests\n");
        printf("6. Run E2E Test\n");
        printf("7. Exit\n");
        printf("Choice: ");

        if (!fgets(line, sizeof(line), stdin)) break;
        if (sscanf(line, "%d", &choice) != 1) {
            printf("Invalid choice. Please enter a number.\n");
            continue;
        }

        switch (choice) {
            case 1: 
                add_csv(); 
                break;
            case 2: 
                search_csv(); 
                break;
            case 3: 
                update_csv(); 
                break;
            case 4: 
                delete_csv(); 
                break;
            case 5: 
                run_unit_tests(); 
                break;
            case 6: 
                run_e2e_tests(); 
                break;
            case 7: 
                printf("Goodbye!\n"); 
                break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 7);
}

// -------------------- Main --------------------
int main() {
    srand(time(NULL));
    load_volunteers();
    load_activities();
    display_menu();
    return 0;
}
