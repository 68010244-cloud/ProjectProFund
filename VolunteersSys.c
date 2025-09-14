#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RECORDS 100
#define MAX_LEN 100
#define CSV_FILE "volunteers_data.csv"

typedef struct{
    char name[MAX_LEN];
    char activity[MAX_LEN];
    char date[MAX_LEN];
    int hours;
} INFO;

INFO records[MAX_RECORDS];
int record_count = 0;

/*NeedFunction
void load_csv()
void save_csv()
void add_csv()
void search_csv()
void update_csv()
void delete_csv()
void display_menu()
*/

void load_csv() {
    FILE *f = fopen(CSV_FILE, "r");
    if ( f == NULL) {
        printf("No existing data found.\n");
        return;
    }
    char line[MAX_LEN];
    while (fgets(line , sizeof(line) , f)) {
        INFO rec ;
        sscanf(line, "%[^,],%[^,],%[^,],%d",
             rec.name, rec.activity, rec.date, &rec.hours);
        records[record_count++] = rec;
        /*printf("INFO: %s \n", line); //ctr+alt+n
        printf("Total records loaded: %d\n", record_count); */ // Num of records
    }
    fclose(f);
}

void save_csv() {
    FILE *f = fopen(CSV_FILE, "w");
    if (f == NULL) {
        perror("Failed to open file");
        return;
    }
    for (int i = 0; i < record_count; i++) {
        INFO rec = records[i];
        fprintf(f, "%s,%s,%s,%d\n", 
            rec.name, rec.activity, rec.date, rec.hours);
    }
    fclose(f);
}


int main() {
    load_csv();
    return 0;
}

