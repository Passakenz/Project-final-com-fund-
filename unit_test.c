
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>

#define main dont_use_main
#include "car_rental_system.c"  
#undef main

static void ymdFromDaysSince1900(long days, int* y,int* m,int* d){
    int year = 1900;
    while (1){
        long ydays = isLeapYear(year) ? 366 : 365;
        if (days > ydays) { days -= ydays; year++; }
        else break;
    }
    int month = 1;
    while (1){
        int mdays = daysInMonth(year, month);
        if (days > mdays) { days -= mdays; month++; }
        else break;
    }
    *y = year;
    *m = month;
    *d = (int)days;
}

static void makeDateStrOffset(int offset, char out[11]){
    int yt, mt, dt; getToday(&yt,&mt,&dt);
    long base = daysSince1900(yt,mt,dt);
    long tgt  = base + offset;
    int y,m,d; ymdFromDaysSince1900(tgt, &y,&m,&d);
    sprintf(out, "%04d-%02d-%02d", y, m, d);
}


static void feed_stdin_from_string(const char* s, const char* fname){
    FILE* f = fopen(fname, "w");
    assert(f && "cannot open temp input file");
    fputs(s, f);
    fclose(f);
    freopen(fname, "r", stdin);
}


#define ASSERT_TRUE(expr, msg) do{ \
    if (!(expr)) { printf("[-] FAIL: %s\n", msg); fails++; } \
    else { passes++; } \
}while(0)

static int passes = 0, fails = 0;

static void reset_state(){
    bookingCount = 0;
    memset(Bookings, 0, sizeof(Bookings));
}

static void test_addBooking_reject_over90_then_accept_valid(){
    printf("Running test_addBooking_reject_over90_then_accept_valid...\n");
    reset_state();

    char start_bad[11], start_ok[11], end_ok[11];
    makeDateStrOffset(91, start_bad);   // เกิน 90 → ต้องโดนบล็อก
    makeDateStrOffset(5,  start_ok);    // ถูกต้อง (ภายใน 90 วัน)
    makeDateStrOffset(7,  end_ok);      // ≥ start_ok

    // อินพุตตามลำดับ prompt ของ addBooking() ในไฟล์จริง:
    // BookingID\n CustomerName\n ServiceType\n Start(bad)\n Start(ok)\n End(ok)\n
    char input[512];
    snprintf(input, sizeof(input),
        "R777\n"
        "Alice Wonderland\n"
        "SUV\n"
        "%s\n"
        "%s\n"
        "%s\n",
        start_bad, start_ok, end_ok
    );

    feed_stdin_from_string(input, "tmp_in_add.txt");

    addBooking();

    ASSERT_TRUE(bookingCount == 1, "addBooking should add exactly 1 record");
    ASSERT_TRUE(strcmp(Bookings[0].BookingID,   "R777") == 0, "ID must be R777");
    ASSERT_TRUE(strcmp(Bookings[0].CustomerName,"Alice Wonderland") == 0, "Name must be Alice Wonderland");
    ASSERT_TRUE(strcmp(Bookings[0].ServiceType, "SUV") == 0, "Type must be SUV");
    ASSERT_TRUE(strcmp(Bookings[0].StartDate,   start_ok) == 0, "StartDate must be within 90 days");
    ASSERT_TRUE(strcmp(Bookings[0].EndDate,     end_ok)   == 0, "EndDate must be ≥ StartDate");
    printf("✓ test_addBooking_reject_over90_then_accept_valid PASSED\n\n");
}

// ทดสอบ deleteBooking: ลบรายการตรงกลาง และต้องเลื่อนไปทับถูกต้อง
static void test_deleteBooking_remove_middle_and_shift(){
    printf("Running test_deleteBooking_remove_middle_and_shift...\n");
    reset_state();

    strcpy(Bookings[0].BookingID,   "B1");
    strcpy(Bookings[0].CustomerName,"John");
    strcpy(Bookings[0].ServiceType, "Sedan");
    strcpy(Bookings[0].StartDate,   "2025-01-01");
    strcpy(Bookings[0].EndDate,     "2025-01-02");

    strcpy(Bookings[1].BookingID,   "B2");
    strcpy(Bookings[1].CustomerName,"Jane");
    strcpy(Bookings[1].ServiceType, "SUV");
    strcpy(Bookings[1].StartDate,   "2025-02-01");
    strcpy(Bookings[1].EndDate,     "2025-02-03");

    strcpy(Bookings[2].BookingID,   "B3");
    strcpy(Bookings[2].CustomerName,"Alice");
    strcpy(Bookings[2].ServiceType, "Truck");
    strcpy(Bookings[2].StartDate,   "2025-03-01");
    strcpy(Bookings[2].EndDate,     "2025-03-04");

    bookingCount = 3;

    // ลบ B2 (ส่งอินพุตให้ deleteBooking อ่าน)
    feed_stdin_from_string("B2\n", "tmp_in_del.txt");
    deleteBooking();

    ASSERT_TRUE(bookingCount == 2, "after delete, bookingCount must be 2");
    ASSERT_TRUE(strcmp(Bookings[0].BookingID, "B1") == 0, "first remains B1");
    ASSERT_TRUE(strcmp(Bookings[1].BookingID, "B3") == 0, "second becomes B3 (shift success)");
    printf("✓ test_deleteBooking_remove_middle_and_shift PASSED\n\n");
}

// ทดสอบ deleteBooking: ลบ ID ที่ไม่มี → จำนวนไม่ลด
static void test_deleteBooking_nonexistent_keeps_count(){
    printf("Running test_deleteBooking_nonexistent_keeps_count...\n");
    reset_state();

    strcpy(Bookings[0].BookingID,   "X1");
    strcpy(Bookings[0].CustomerName,"A");
    strcpy(Bookings[0].ServiceType, "T");
    strcpy(Bookings[0].StartDate,   "2025-01-01");
    strcpy(Bookings[0].EndDate,     "2025-01-03");
    bookingCount = 1;

    feed_stdin_from_string("NOPE\n", "tmp_in_del2.txt");
    deleteBooking();

    ASSERT_TRUE(bookingCount == 1, "nonexistent ID should not change count");
    ASSERT_TRUE(strcmp(Bookings[0].BookingID, "X1") == 0, "record should remain intact");
    printf("✓ test_deleteBooking_nonexistent_keeps_count PASSED\n\n");
}

int main(void){
    printf("=== Unit Tests: addBooking & deleteBooking (using real functions) ===\n\n");
    test_addBooking_reject_over90_then_accept_valid();
    test_deleteBooking_remove_middle_and_shift();
    test_deleteBooking_nonexistent_keeps_count();
    printf("=== Result: %d passed, %d failed ===\n", passes, fails);
    return fails ? 1 : 0;
}
