#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RECORDS 100
#define MAX_LEN 100
#define FILE_CSV "volunteers.csv"

typedef struct{
    char name[MAX_LEN];
    char activity[MAX_LEN];
    char date[MAX_LEN];
    int hours;
} Volunteer;

Volunteer records[MAX_RECORDS];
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



