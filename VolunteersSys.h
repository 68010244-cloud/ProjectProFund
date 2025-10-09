#ifndef VOLUNTEERS_SYS_H
#define VOLUNTEERS_SYS_H

#include <stdbool.h>

#define MAX_RECORDS 200
#define MAX_LEN 256

typedef struct {
    char id[7];
    char name[MAX_LEN];
    char activity[MAX_LEN];
    char date[MAX_LEN];
    int hours;
} INFO;

typedef struct {
    char activity[MAX_LEN];
    char date[MAX_LEN];
    int hours;
} ACTIVITY;

// มีแค่ extern = ประกาศว่าจะมีอยู่ที่อื่น
extern INFO records[MAX_RECORDS];
extern ACTIVITY activities[MAX_RECORDS];
extern int record_count;
extern int activity_count;

int find_records(const char *kw, int *idxs_out);
void add_record_direct(const char *id, const char *name,
                       const char *activity, const char *date, int hours);
bool id_exists(const char *id);
void generate_id(char *id_out);
bool is_valid_name(const char *s);

#endif
