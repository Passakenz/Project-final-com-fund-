#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

#define FILE_NAME "customer.csv"
#define Max_Booking 200
#define MAX_LINE_LENGTH 128


typedef struct
{
    char BookingID[20];
    char CustomerName[100];
    char ServiceType[40];
    char StartDate[20];
    char EndDate[20];
}BOOK;

BOOK Bookings[Max_Booking];
int bookingCount = 0;

void trim_newline(char *s){
    if (!s) return;
    size_t n = strlen(s);
    while (n && (s[n-1]=='\n' || s[n-1]=='\r' || s[n-1]==' ' || s[n-1]=='\t')){
        s[--n] = '\0';
    }
}

int contains_icase(const char *haystack, const char *needle){
    if (!haystack || !needle || !*needle) return 0;
    for (const char *p = haystack; *p; ++p){
        const char *h = p;
        const char *n = needle;
        while (*h && *n &&
               tolower((unsigned char)*h) == tolower((unsigned char)*n)){
            ++h; ++n;
        }
        if (!*n) return 1; 
    }
    return 0;
}

int isLeapYear(int y){ return (y%4==0 && y%100!=0) || (y%400==0); }

int daysInMonth(int y,int m){
    int md[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    if (m==2 && isLeapYear(y)) return 29;
    return md[m];
}

int isValidDate(int y, int m, int d){
    if (y < 1900 || m < 1 || m > 12 || d < 1) return 0;
    return d <= daysInMonth(y, m);
}

int splitDate(char date[], int *y, int *m, int *d){
    if (sscanf(date, "%d-%d-%d", y, m, d) != 3) return 0;
    return isValidDate(*y, *m, *d);
}

int parseExactYMD(const char *s, int *y, int *m, int *d){
    if (!s) return 0;
    if (strlen(s) != 10) return 0;
    if (s[4] != '-' || s[7] != '-') return 0;
    for (int i=0;i<10;i++){
        if (i==4 || i==7) continue;
        if (s[i]<'0' || s[i]>'9') return 0;
    }
    *y = (s[0]-'0')*1000 + (s[1]-'0')*100 + (s[2]-'0')*10 + (s[3]-'0');
    *m = (s[5]-'0')*10   + (s[6]-'0');
    *d = (s[8]-'0')*10   + (s[9]-'0');
    return isValidDate(*y,*m,*d);
}

void getToday(int *y, int *m, int *d){
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    *y = t->tm_year + 1900;
    *m = t->tm_mon + 1;
    *d = t->tm_mday;
}

long daysSince1900(int y,int m,int d){
    long days = 0;
    for (int yr = 1900; yr < y; ++yr) days += isLeapYear(yr) ? 366 : 365;
    for (int mo = 1; mo < m; ++mo)    days += daysInMonth(y, mo);
    days += d;
    return days;
}

int isStartDateValid(char startDate[]){
    int ys,ms,ds;
    int yt,mt,dt;

    if (!parseExactYMD(startDate, &ys, &ms, &ds)){
        printf(" รูปแบบวันที่ต้องเป็น YYYY-MM-DD\n");
        return 0;
    }
    getToday(&yt,&mt,&dt);

    long startDays = daysSince1900(ys,ms,ds);
    long todayDays = daysSince1900(yt,mt,dt);
    long limitDays = todayDays + 90;

    if (startDays < todayDays){
        printf(" ห้ามเลือกวันย้อนหลัง!\n");
        return 0;
    }
    if (startDays > limitDays){
        printf(" จองล่วงหน้าได้ไม่เกิน 90 วัน!\n");
        return 0;
    }
    return 1;
}

int isEndAfterStart(char startDate[], char endDate[]){
    int ys, ms, ds, ye, me, de;
    if (!splitDate(startDate, &ys, &ms, &ds)) return 0;
    if (!splitDate(endDate,   &ye, &me, &de)) return 0;
    long s = daysSince1900(ys,ms,ds);
    long e = daysSince1900(ye,me,de);
    return e >= s;
}


void loadBooking(){
    FILE *fp = fopen(FILE_NAME, "r");
    if (fp == NULL){
        printf("ไม่พบไฟล์ %s\n",FILE_NAME);
        return;
    }
    char line[MAX_LINE_LENGTH];
    bookingCount = 0;

    fgets(line, sizeof(line), fp);

    while (fgets(line,sizeof(line), fp) && bookingCount < Max_Booking){
        char *token;
        trim_newline(line);

        token = strtok(line,",");
        if (token) strcpy(Bookings[bookingCount].BookingID, token);

        token = strtok(NULL,",");
        if (token) strcpy(Bookings[bookingCount].CustomerName, token);

        token = strtok(NULL,",");
        if (token) strcpy(Bookings[bookingCount].ServiceType, token);

        token = strtok(NULL,",");
        if (token) strcpy(Bookings[bookingCount].StartDate, token);

        token = strtok(NULL,",");
        if (token) strcpy(Bookings[bookingCount].EndDate, token);

        bookingCount++;
    }

    fclose(fp);
    printf("โหลดข้อมูล %d จากรายการ %s เสร็จสิ้น\n", bookingCount, FILE_NAME);
}


void saveBookings(){
    FILE *fp = fopen(FILE_NAME, "w");
    if (fp == NULL){
        printf("เกิดข้อผิดพลาดในการบันทึกไฟล์\n");
        return;
    }

    fprintf(fp, "BookingID,CustomerName,ServiceType,StartDate,EndDate\n");

    for (int i = 0; i < bookingCount; i++){
        fprintf(fp, "%s,%s,%s,%s,%s\n",
            Bookings[i].BookingID,
            Bookings[i].CustomerName,
            Bookings[i].ServiceType,
            Bookings[i].StartDate,
            Bookings[i].EndDate);
    }

    fclose(fp);
    printf("บันทึกข้อมูลลงใน %s เรียบร้อย\n", FILE_NAME);
}


void displayALLBookings(){
    printf("\n--- ข้อมูลการจองทั้งหมด (%d รายการ) ---\n", bookingCount);
    printf("%-15s %-20s %-15s %-15s %-15s\n", "Booking ID", "Customer Name", "Service Type", "Start Date", "End Date");
    printf("----------------------------------------------------------------------------------\n");
    for (int i = 0; i < bookingCount; i++){
        printf("%-15s %-20s %-15s %-15s %-15s\n",
            Bookings[i].BookingID,
            Bookings[i].CustomerName,
            Bookings[i].ServiceType,
            Bookings[i].StartDate,
            Bookings[i].EndDate);
    }
    printf("----------------------------------------------------------------------------------\n");
}


void addBooking(){
    if (bookingCount >= Max_Booking){
        printf("ไม่สามารถเพิ่มได้เนื่องจากระบบเต็ม\n");
        return;
    }

    printf("\n--- เพิ่มข้อมูลการจอง ---\n");
    BOOK newBooking;

    printf("ใส่หมายเลขการจอง(เช่น R020): ");
    fgets(newBooking.BookingID, sizeof(newBooking.BookingID), stdin);
    trim_newline(newBooking.BookingID);

    printf("ใส่ชื่อผู้จอง: ");
    fgets(newBooking.CustomerName, sizeof(newBooking.CustomerName), stdin);
    trim_newline(newBooking.CustomerName);

    printf("ประเภทบริการ: ");
    fgets(newBooking.ServiceType, sizeof(newBooking.ServiceType), stdin);
    trim_newline(newBooking.ServiceType);

    while (1) {
        printf("ใส่วันที่เริ่มจอง(YYYY-MM-DD): ");
        fgets(newBooking.StartDate, sizeof(newBooking.StartDate), stdin);
        trim_newline(newBooking.StartDate);

        if (!isStartDateValid(newBooking.StartDate)) {
            printf(" วันที่ไม่ถูกต้อง\n");
            continue;
        }
        break;
    }
    
    while (1) {
        printf("ใส่วันที่สิ้นสุด(YYYY-MM-DD): ");
        fgets(newBooking.EndDate, sizeof(newBooking.EndDate), stdin);
        trim_newline(newBooking.EndDate);

        if (!isEndAfterStart(newBooking.StartDate, newBooking.EndDate)) {
            printf(" วันที่ไม่ถูกต้อง\n");
            continue;
        }
        break;
    }

    Bookings[bookingCount] = newBooking;
    bookingCount++;
    printf("เพิ่มข้อมูลการจองสำเร็จ\n");
}


void searchBooking(){
    int choice;
    char keyword[100];
    int found = 0;

    printf("\n---  ค้นหาข้อมูลการจอง ---\n");
    printf("1.ค้นหาจากหมายเลขการจอง(Booking ID)\n");
    printf("2.ค้นหาจากชื่อผู้จอง(Customer Name)\n");
    printf("เลือกวิธีที่จะทำการค้นหา: ");
    scanf("%d", &choice);
    getchar();

    printf("กรอกคำค้นหา: ");
    fgets(keyword, sizeof(keyword), stdin);
    trim_newline(keyword);

    printf("\n--- ผลการค้นหา ---\n");
    printf("%-15s %-20s %-15s %-15s %-15s\n", "Booking ID", "Customer Name", "Service Type", "Start Date", "End Date");
    printf("----------------------------------------------------------------------------------\n");

    for (int i=0; i < bookingCount; i++){
        if ((choice == 1 && strcmp(Bookings[i].BookingID, keyword) == 0) ||
            (choice == 2 && contains_icase(Bookings[i].CustomerName, keyword) > 0)){
            printf("%-15s %-20s %-15s %-15s %-15s\n",
            Bookings[i].BookingID,
            Bookings[i].CustomerName,
            Bookings[i].ServiceType,
            Bookings[i].StartDate,
            Bookings[i].EndDate);
        found = 1;
        }
    }

    if (!found){
        printf("ไม่พบข้อมูลที่ค้นหา\n");
    }
    printf("----------------------------------------------------------------------------------\n");
}


void updateBooking(){
    char bookingIDToUpdate[20];
    int foundindex = -1;

    printf("\n--- อัปเดตข้อมูลการจอง ---\n");
    printf("ใส่หมายเลขการจองที่ต้องการอัปเดต: ");
    fgets(bookingIDToUpdate, sizeof(bookingIDToUpdate), stdin);
    trim_newline(bookingIDToUpdate);

    for (int i = 0; i < bookingCount; i++){
        if (strcmp(Bookings[i].BookingID, bookingIDToUpdate) == 0){
            foundindex = i;
            break;
        }
    }

    if (foundindex != -1){
        printf("พบข้อมูล กรอกข้อมูลใหม่ (หากไม่ต้องการเปลี่ยนกด Enter)\n");
        char temp[100];

        printf("ชื่อผู้จอง (%s): ", Bookings[foundindex].CustomerName);
        fgets(temp, sizeof(temp), stdin);
        trim_newline(temp);
        if (strlen(temp)>0) strcpy(Bookings[foundindex].CustomerName, temp);
        
        printf("ประเภทบริการ (%s): ", Bookings[foundindex].ServiceType);
        fgets(temp, sizeof(temp), stdin);
        trim_newline(temp);
        if (strlen(temp)>0) strcpy(Bookings[foundindex].ServiceType, temp);

         printf("วันที่เริ่มจอง (%s): ", Bookings[foundindex].StartDate);
        fgets(temp, sizeof(temp), stdin);
        trim_newline(temp);
        if (strlen(temp)>0) {
            while (!isStartDateValid(temp)) {
                printf(" วันที่เริ่มจองไม่ถูกต้อง\n");
                printf("กรอกใหม่ (YYYY-MM-DD): ");
                fgets(temp, sizeof(temp), stdin);
                trim_newline(temp);
                if (strlen(temp)==0) break;
            }
            if (strlen(temp)>0) strcpy(Bookings[foundindex].StartDate, temp);
        }

        printf("วันที่สิ้นสุดการจอง (%s): ", Bookings[foundindex].EndDate);
        fgets(temp, sizeof(temp), stdin);
        trim_newline(temp);
        if (strlen(temp)>0) {
            while (!isEndAfterStart(Bookings[foundindex].StartDate, temp)) {
                printf(" วันที่สิ้นสุดต้องมากกว่าหรือเท่ากับวันเริ่มจอง\n");
                printf("กรอกใหม่ (YYYY-MM-DD): ");
                fgets(temp, sizeof(temp), stdin);
                trim_newline(temp);
                if (strlen(temp)==0) break; 
            }
            if (strlen(temp)>0) strcpy(Bookings[foundindex].EndDate, temp);
        }

        printf("อัปเดตสำเร็จ\n");
    }else{
        printf("ไม่พบหมายเลขการจอง '%s'\n", bookingIDToUpdate);
    }
}


void deleteBooking(){
    char bookingIDToDelete[20];
    int foundindex = -1;

    printf("\n--- ลบข้อมูลการจอง ---\n");
    printf("ใส่หมายเลขที่ต้องการลบ: ");
    fgets(bookingIDToDelete, sizeof(bookingIDToDelete), stdin);
    trim_newline(bookingIDToDelete);

    for (int i = 0; i < bookingCount; i++){
        if (strcmp(Bookings[i].BookingID, bookingIDToDelete) == 0){
            foundindex = i;
            break;
        }
    }

    if (foundindex != -1){
        for (int i = foundindex; i < bookingCount - 1; i++ ){
            Bookings[i] = Bookings[i+1];
        }
        bookingCount--;
        printf("ลบข้อมูลการจอง '%s' สำเร็จ\n", bookingIDToDelete);
    }else{
        printf("ไม่พบหมายเลขการจอง '%s'\n", bookingIDToDelete);
    }
}


void DisplayMenu(){
    printf("\n===================================================\n");
    printf("       ระบบจัดการข้อมูลการสั่งจองบริการรถเช่า\n");
    printf("===================================================\n");
    printf("1. แสดงข้อมูลการจองทั้งหมด\n");
    printf("2. เพิ่มข้อมูลการจอง (Add)\n");
    printf("3. ค้นหาข้อมูลการจอง (Search)\n");
    printf("4. อัปเดตข้อมูลการจอง (Update)\n");
    printf("5. ลบข้อมูลการจอง (Delete)\n");
    printf("6. บันทึกข้อมูลและออกจากระบบ (Save & Exit)\n"); 
    printf("===================================================\n");
    printf("เลือกเมนู(1-6): ");
}

int main(){
    loadBooking();
    int choice = 0;

    while (choice != 6){
        DisplayMenu();
        scanf("%d", &choice);
        getchar();

        switch (choice){
            case 1:
                displayALLBookings();
                break;
            case 2:
                addBooking();
                break;
            case 3:
                searchBooking();
                break;
            case 4:
                updateBooking();
                break;
            case 5:
                deleteBooking();
                break;
            case 6:
                saveBookings();
                printf("กำลังออกจากระบบ...\n");
                break;
            default:
                printf("ไม่ถูกต้องเลือกใหม่อีกครั้ง\n");
        }
    }

    return 0;
}