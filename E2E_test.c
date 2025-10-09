// test_e2e.c
// Build: gcc -std=c11 -O2 -Wall test_e2e.c -o test_e2e
// Run  : ./test_e2e   (Windows: .\test_e2e.exe)

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>

// ✅ รีเนม main ของโปรแกรมจริง เพื่อเรียกใช้ได้
#define main program_main
#include "car_rental_system.c"   // ต้องวางไฟล์นี้ในโฟลเดอร์เดียวกัน
#undef main

/* ---------- Helpers: วันที่สัมพันธ์กับ "วันนี้" ---------- */

// แปลง "จำนวนวันตั้งแต่ 1900-01-01" -> (y,m,d)
// (เป็น inverse ของ daysSince1900 ในโปรเจกต์)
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
    sprintf(out, "%04d-%02d-%02d", y, m, d);  // YYYY-MM-DD
}

/* ---------- Helpers: I/O redirect (แบบง่าย ไม่มี restore) ---------- */
static void feed_stdin_from_string(const char* s, const char* fname){
    FILE* f = fopen(fname, "w");
    assert(f && "cannot open temp input file");
    fputs(s, f);
    fclose(f);
    freopen(fname, "r", stdin);
}

/* ---------- สำรอง/กู้คืนไฟล์ CSV ของโปรเจกต์ ---------- */
static void backup_csv(){
    FILE* f = fopen(FILE_NAME, "rb");
    if (f){
        fclose(f);
        remove("customer.csv.bak");
        rename(FILE_NAME, "customer.csv.bak");
    }
}
static void restore_csv(){
    FILE* f = fopen("customer.csv.bak", "rb");
    if (f){
        fclose(f);
        remove(FILE_NAME);
        rename("customer.csv.bak", FILE_NAME);
    }else{
        // ไม่มีแบ็กอัพ ก็ลบไฟล์ทดสอบทิ้งเฉย ๆ
        remove(FILE_NAME);
    }
}

/* ---------- ตรวจไฟล์ว่ามีสตริงบางอย่างอยู่หรือไม่ ---------- */
static int file_contains(const char* path, const char* needle){
    FILE* f = fopen(path, "r");
    if (!f) return 0;
    char buf[8192]; size_t n = fread(buf,1,sizeof(buf)-1,f);
    buf[n] = 0; fclose(f);
    return strstr(buf, needle) != NULL;
}

int main(void){
    printf("=== E2E Test: Car Rental System (menu-driven) ===\n\n");

    backup_csv();  // สำรองไฟล์ผู้ใช้ (ถ้ามี)

    /* ----------------------------------------------------
       Phase 1: เริ่มโปรแกรม → เพิ่ม 1 รายการ → เซฟ & ออก
       ---------------------------------------------------- */
    {
        // สร้างข้อมูลวันที่: start = วันนี้+2, end = วันนี้+4 (ผ่านข้อกำหนด ≤ 90 วัน)
        char start[11], endd[11];
        makeDateStrOffset(2, start);
        makeDateStrOffset(4, endd);

        // ลำดับอินพุตผ่านเมนู:
        // 2(Add) -> กรอก BookingID/Name/Type/Start/End -> 6(Save & Exit)
        char input[1024];
        snprintf(input, sizeof(input),
            "2\n"                 // เลือกเมนู Add
            "E2E100\n"            // BookingID
            "Tester One\n"        // Name
            "SUV\n"               // Type
            "%s\n"                // StartDate
            "%s\n"                // EndDate
            "6\n",                // Save & Exit
            start, endd
        );

        feed_stdin_from_string(input, "e2e_phase1.in");
        program_main();   // เรียก main ของโปรแกรมจริง

        // ตรวจว่ามีไฟล์ CSV และมี BookingID E2E100 ถูกบันทึก
        assert(file_contains(FILE_NAME, "E2E100") && "CSV should contain E2E100 after phase 1 save");
        printf("Phase 1: OK (added & saved to CSV)\n");
    }

    /* ----------------------------------------------------
       Phase 2: เปิดใหม่ → โหลดจาก CSV → ลบรายการ → เซฟ & ออก
       ---------------------------------------------------- */
    {
        // เปิดโปรแกรมอีกครั้ง (จะ load CSV เข้าหน่วยความจำ)
        // ลำดับอินพุต:
        // 1(Display) → 5(Delete) → [พิมพ์ E2E100] → 6(Save & Exit)
        char input[512];
        snprintf(input, sizeof(input),
            "1\n"
            "5\n"
            "E2E100\n"
            "6\n"
        );

        feed_stdin_from_string(input, "e2e_phase2.in");
        program_main();

        // ตอนนี้เซฟทับแล้ว → ตรวจว่า E2E100 ไม่อยู่ในไฟล์ CSV
        assert(!file_contains(FILE_NAME, "E2E100") && "CSV should not contain E2E100 after deletion");
        printf("Phase 2: OK (deleted & saved to CSV)\n");
    }

    /* ----------------------------------------------------
       Phase 3: เปิดใหม่ → ควรโหลดแล้วไม่พบ E2E100 → ออก
       ---------------------------------------------------- */
    {
        char input[] = "1\n6\n";  // แสดงทั้งหมด แล้วออก
        feed_stdin_from_string(input, "e2e_phase3.in");
        program_main();

        // ตรวจซ้ำไฟล์ CSV ว่าไม่มี E2E100
        assert(!file_contains(FILE_NAME, "E2E100") && "After phase 3, still should not find E2E100");
        printf("Phase 3: OK (no E2E100 remains)\n");
    }

    restore_csv();  // กู้คืนไฟล์ของผู้ใช้

    printf("\n✅ E2E PASSED\n");
    return 0;
}
