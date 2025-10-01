#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RECORDS 100
#define MAX_LEN 256
#define CSV_FILE "volunteers_data.csv"

typedef struct{
    char name[MAX_LEN];
    char activity[MAX_LEN];
    char date[MAX_LEN];
    int hours;
} INFO;

INFO records[MAX_RECORDS];
int record_count = 0;


void load_csv() {
    FILE *f = fopen(CSV_FILE, "r");
    if ( f == NULL) {
        printf("No existing data found. Starting fresh.\n");
        return;
    }
    char line[512];
    while (fgets(line , sizeof(line) , f) != NULL) {
        INFO rec ;
        if (sscanf(line, "%[^,],%[^,],%[^,],%d",
           rec.name, rec.activity, rec.date, &rec.hours) == 4) {
            if (record_count < MAX_RECORDS) {
                records[record_count++] = rec;
            } else {
                printf("Warning: too many records in CSV\n");
                break; 
            }
    }
        //printf("data loaded: %s, %s, %s, %d\n", rec.name, rec.activity, rec.date, rec.hours);
        printf("data %s",line);
    }
    fclose(f);
}


void save_csv() {
    FILE *f = fopen(CSV_FILE, "w");
    if (f == NULL) {
        printf("Failed to open file");
        return;
    }
    for (int i = 0; i < record_count; i++) {
        INFO rec = records[i];
        fprintf(f, "%s,%s,%s,%d\n", 
            rec.name, rec.activity, rec.date, rec.hours);
    }
    fclose(f);
}

//void add_csv()
//มีข้อผิดพลาดเรื่องวันที่ ถ้าเกินเวลาปัจจุบันบันทึกได้
void add_csv() {
    INFO rec;
    printf("Enter Name: ");
    scanf(" %[^\n]", rec.name);
    printf("Enter Activity: ");
    scanf(" %[^\n]", rec.activity);
    printf("Enter Date (YYYY-MM-DD): ");
    scanf(" %[^\n]", rec.date);
    printf("Enter Hours: ");
    scanf("%d", &rec.hours);
    while (getchar() != '\n');

    if (record_count >= MAX_RECORDS) {
    printf("Error: record storage is full.\n");
    return;
    }
    records[record_count++] = rec;
    save_csv();
    printf("Record added successfully.\n");
}


//void search_csv()
/*ข้อผิดพลาดเยอะ
- เสิร์ชชื่อถ้าเป็นตัวใหญ่ตัวเล็กจะไม่เจอและถ้าใส่แค่บางส่วนก็จะไม่เจอ
- ถ้ามีชื่อซ้ำกันจะเจอแค่ชื่อแรก
- เสิร์ชได้แต่ชื่อยังทำให้เสิร์ชกิจกรรมไม่ได้ อยากให้เสริชได้ทั้งชื่อและกิจกรรมขึ้นทุกอัน
*/
void search_csv() {
    char name[MAX_LEN];
    printf("Enter Name to search: ");
    scanf(" %[^\n]", name);
    for (int i = 0; i < record_count; i++) {
        if (strcmp(records[i].name, name) == 0) {
            INFO rec = records[i];
            printf("Record found: %s, %s, %s, %d\n", 
                rec.name, rec.activity, rec.date, rec.hours);
            return;
        }
    }
    printf("Record not found.\n");
}

//void update_csv()
// ถ้าเป็นชื่อเดียวกันจะเซฟทับไปเลยไม่เก็บข้อมูลเก่าไว้ ไม่บวกชั่วโมงเพิ่ม
void update_csv() {
    char name[MAX_LEN];
    printf("Enter Name to update: ");
    scanf(" %[^\n]", name);
    for (int i = 0; i < record_count; i++) {
        if (strcmp(records[i].name, name) == 0) {
            printf("Enter new Activity: ");
            scanf(" %[^\n]", records[i].activity);
            printf("Enter new Date (YYYY-MM-DD): ");
            scanf(" %[^\n]", records[i].date);
            printf("Enter new Hours: ");
            scanf("%d", &records[i].hours);
            while (getchar() != '\n');
            save_csv();
            printf("Record updated successfully.\n");
            return;
        }
    }
    printf("Record not found.\n");
}

//void delete_csv()
//มีข้อผิดพลาดถ้ามีชื่อซ้ำกันจะลบแค่ชื่อแรก เขียนตัวเล็กตัวใหญ่ไม่ได้
void delete_csv() {
    char name[MAX_LEN];
    printf("Enter Name to delete: ");
    scanf(" %[^\n]", name);
    for (int i = 0; i < record_count; i++) {
        if (strcmp(records[i].name, name) == 0) {
            for (int j = i; j < record_count - 1; j++) {
                records[j] = records[j + 1];
            }
            record_count--;
            save_csv();
            printf("Record deleted successfully.\n");
            return;
        }
    }
    printf("Record not found.\n");
}


void display_menu() {
    int choice;
    do {
        printf("\nVolunteer System Menu:\n");
        printf("1.Add Record\n");
        printf("2.Search Record\n");
        printf("3.Save file\n");
        printf("4.Update Record\n");
        printf("5.Delete Record\n");
        printf("6.Unit Test (incomplete)\n");
        printf("7.Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
        while (getchar() != '\n'); 

        switch (choice) {
            case 1:
                add_csv();
                break;
            case 2:
                search_csv();
                break;
            case 3:
                save_csv();
                break;
            case 4:
                update_csv();
                break;
            case 5:
                delete_csv();
                break;
            case 6:
                //unit_test();ยังไม่เสร็จ เลือกทำ 2 ฟังก์ชันก่อน
                break;
            case 7:
                printf("Exit\n");
                break;
            default:
                printf("Invalid choice. Please try again.\n");
        }
    } while (choice != 7);
}



int main() {
    load_csv();
    display_menu();
    return 0;
}

