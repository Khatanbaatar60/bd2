/* APL121 - Бие даалт №2: Хадгаламжийн дансны менежер (топик №10)
 * Компайл: gcc -Wall -Wextra -o bank main.c
 * Ажиллуулах: ./bank   (data/accounts.txt файл ижил хавтсанд байна)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_ACC   100
#define ID_LEN    16
#define NAME_LEN  64
#define LINE_LEN  256
#define MAX_MONEY 1000000000000.0
#define DATA_FILE "data/accounts.txt"

/* [Шаардлага 1] struct */
typedef struct {
    char   id[ID_LEN];      /* дансны дугаар (давхцахгүй) */
    char   owner[NAME_LEN]; /* эзэмшигч */
    double balance;         /* үлдэгдэл */
    double rate;            /* жилийн хүү, % */
} Account;

/* [Шаардлага 2] прототипууд */
void   trim(char *s);
void   initConsole(void);
void   printMenu(void);
int    readLine(const char *prompt, char *buf, int size);
int    readInt(const char *prompt, int min, int max, int *out);
int    readMoney(const char *prompt, double min, double max, double *out);
int    askText(const char *prompt, char *out, int maxLen, int allowSpace);
int    findById(const Account list[], int n, const char *id);
void   addAccount(Account list[], int *n);
void   listAccounts(const Account list[], int n);
void   transaction(Account list[], int n, int isDeposit);
void   applyAmount(Account *acc, double amount);
void   searchAccounts(const Account list[], int n);
void   sortAccounts(Account list[], int n);
void   showCompound(const Account list[], int n);
double compound(double principal, double ratePercent, int years);
void   removeAccount(Account list[], int *n);
int    loadData(Account list[], int max);
int    saveData(const Account list[], int n);

int main(void) {
    Account accounts[MAX_ACC];
    int count, choice = -1;

    initConsole();
    count = loadData(accounts, MAX_ACC);
    printf("Файлаас %d данс уншлаа.\n", count);
    do {
        printMenu();
        if (!readInt("Сонголт: ", 0, 8, &choice)) choice = 0; /* EOF -> гарах */
        switch (choice) { /* [Шаардлага 3] switch + давталттай цэс */
            case 1: addAccount(accounts, &count);        break;
            case 2: listAccounts(accounts, count);       break;
            case 3: transaction(accounts, count, 1);     break;
            case 4: transaction(accounts, count, 0);     break;
            case 5: searchAccounts(accounts, count);     break;
            case 6: sortAccounts(accounts, count);       break;
            case 7: showCompound(accounts, count);       break;
            case 8: removeAccount(accounts, &count);     break;
            case 0: printf("Гарч байна...\n");           break;
        }
    } while (choice != 0);
    if (saveData(accounts, count))
        printf("%d данс хадгалагдлаа. Баяртай!\n", count);
    else
        printf("! Файлд хадгалж чадсангүй (data/ хавтас байгаа эсэхийг шалгана уу).\n");
    return 0;
}

/* ---------- Туслах функцууд ---------- */

void trim(char *s) {
    size_t len = strlen(s), start = 0;
    while (len > 0 && (s[len-1] == '\n' || s[len-1] == '\r' ||
                       s[len-1] == ' '  || s[len-1] == '\t')) s[--len] = '\0';
    while (s[start] == ' ' || s[start] == '\t') start++;
    if (start > 0) memmove(s, s + start, len - start + 1);
}

void initConsole(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void printMenu(void) {
    printf("\n===== ХАДГАЛАМЖИЙН ДАНСНЫ МЕНЕЖЕР =====\n");
    printf(" 1. Данс нээх\n 2. Дансны жагсаалт\n 3. Орлого хийх\n");
    printf(" 4. Зарлага гаргах\n 5. Хайх (ID / нэр)\n 6. Үлдэгдлээр эрэмбэлэх\n");
    printf(" 7. Нийлмэл хүүгийн тооцоо\n 8. Данс устгах\n 0. Гарах (хадгалах)\n");
}

/* Нэг мөр уншина. EOF бол 0 буцаана. Хэт урт мөрийн үлдсэнийг хаяна. */
int readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, size, stdin) == NULL) { buf[0] = '\0'; return 0; }
    if (strchr(buf, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    trim(buf);
    return 1;
}

/* [Шаардлага 9] Бүхэл тоог зөв орох хүртэл дахин асууна */
int readInt(const char *prompt, int min, int max, int *out) {
    char line[LINE_LEN], *end;
    long v;
    while (1) {
        if (!readLine(prompt, line, sizeof line)) return 0;
        v = strtol(line, &end, 10);
        if (line[0] == '\0' || *end != '\0' || v < min || v > max) {
            printf("  ! Буруу утга. %d-%d хоорондох бүхэл тоо оруулна уу.\n", min, max);
            continue;
        }
        *out = (int)v;
        return 1;
    }
}

int readMoney(const char *prompt, double min, double max, double *out) {
    char line[LINE_LEN], *end;
    double v;
    while (1) {
        if (!readLine(prompt, line, sizeof line)) return 0;
        v = strtod(line, &end);
        if (line[0] == '\0' || *end != '\0' || v != v || v < min || v > max) {
            printf("  ! Буруу утга. %.2f-%.0f хоорондох тоо оруулна уу.\n", min, max);
            continue;
        }
        *out = v;
        return 1;
    }
}

int askText(const char *prompt, char *out, int maxLen, int allowSpace) {
    char line[LINE_LEN];
    while (1) {
        if (!readLine(prompt, line, sizeof line)) return 0;
        if (line[0] == '\0')
            printf("  ! Хоосон байж болохгүй.\n");
        else if ((int)strlen(line) >= maxLen)                 /* [Ш.4] strlen */
            printf("  ! Хэт урт (дээд тал нь %d байт).\n", maxLen - 1);
        else if (strchr(line, ';') != NULL)
            printf("  ! ';' тэмдэгт хэрэглэж болохгүй.\n");
        else if (!allowSpace && strpbrk(line, " \t") != NULL)
            printf("  ! Хоосон зай байж болохгүй.\n");
        else {
            strcpy(out, line);                                /* [Ш.4] strcpy */
            return 1;
        }
    }
}

/* [Шаардлага 5] ID-аар хайлт: олдвол индекс, үгүй бол -1 */
int findById(const Account list[], int n, const char *id) {
    int i;
    for (i = 0; i < n; i++)
        if (strcmp(list[i].id, id) == 0) return i;            /* [Ш.4] strcmp */
    return -1;
}

/* ---------- Үндсэн үйлдлүүд ---------- */

void addAccount(Account list[], int *n) {
    Account a;
    if (*n >= MAX_ACC) { printf("  ! Данс дүүрсэн (%d).\n", MAX_ACC); return; }
    if (!askText("ID (хоосон зайгүй): ", a.id, ID_LEN, 0)) return;
    if (findById(list, *n, a.id) >= 0) { printf("  ! Ийм ID-тай данс байна.\n"); return; }
    if (!askText("Эзэмшигчийн нэр: ", a.owner, NAME_LEN, 1)) return;
    if (!readMoney("Эхний үлдэгдэл: ", 0, MAX_MONEY, &a.balance)) return;
    if (!readMoney("Жилийн хүү % (0-100): ", 0, 100, &a.rate)) return;
    list[*n] = a;
    (*n)++;
    printf("  Данс нээгдлээ: %s\n", a.id);
}

void listAccounts(const Account list[], int n) {
    int i;
    double total = 0;
    if (n == 0) { printf("  (данс алга)\n"); return; }
    /* Кирилл тэмдэгт 2 байт тул толгойг гараар тэгшилсэн */
    printf("\n№    ID                    Үлдэгдэл    Хүү%%  Эзэмшигч\n");
    for (i = 0; i < n; i++) {
        printf("%-4d %-12s %16.2f %7.2f  %s\n", i + 1, list[i].id,
               list[i].balance, list[i].rate, list[i].owner);
        total += list[i].balance;
    }
    printf("Нийт: %d данс, нийт үлдэгдэл %.2f\n", n, total);
}

/* [Шаардлага 7] struct-ыг заагчаар дамжуулж утгыг нь өөрчилнө */
void applyAmount(Account *acc, double amount) {
    acc->balance += amount;
}

void transaction(Account list[], int n, int isDeposit) {
    char id[ID_LEN];
    double amt;
    int idx;
    if (!askText("Дансны ID: ", id, ID_LEN, 0)) return;
    idx = findById(list, n, id);
    if (idx < 0) { printf("  ! Данс олдсонгүй.\n"); return; }
    if (!readMoney("Дүн: ", 0.01, MAX_MONEY, &amt)) return;
    if (!isDeposit && amt > list[idx].balance) {
        printf("  ! Үлдэгдэл хүрэлцэхгүй (одоо %.2f).\n", list[idx].balance);
        return;
    }
    if (isDeposit && list[idx].balance + amt > MAX_MONEY) {
        printf("  ! Дээд хязгэрээс хэтэрнэ.\n");
        return;
    }
    applyAmount(&list[idx], isDeposit ? amt : -amt);
    printf("  Амжилттай. Шинэ үлдэгдэл: %.2f\n", list[idx].balance);
}

/* [Шаардлага 5] хайлт: ID-аар (яг) эсвэл нэрээр (хэсэгчлэн) */
void searchAccounts(const Account list[], int n) {
    char key[NAME_LEN];
    int mode, i, hit, found = 0;
    printf("  1) ID-аар   2) Нэрээр (хэсэгчлэн)\n");
    if (!readInt("  Төрөл: ", 1, 2, &mode)) return;
    if (!askText("  Хайх утга: ", key, NAME_LEN, 1)) return;
    for (i = 0; i < n; i++) {
        switch (mode) {
            case 1:  hit = (strcmp(list[i].id, key) == 0);       break;
            default: hit = (strstr(list[i].owner, key) != NULL); break; /* [Ш.4] strstr */
        }
        if (hit) {
            printf("  %s | %s | %.2f | %.2f%%\n", list[i].id, list[i].owner,
                   list[i].balance, list[i].rate);
            found++;
        }
    }
    if (!found) printf("  Олдсонгүй.\n");
}

/* [Шаардлага 5] эрэмбэлэлт: үлдэгдлээр (insertion sort) */
void sortAccounts(Account list[], int n) {
    int order, i, j;
    Account cur;
    if (n < 2) { printf("  Эрэмбэлэх зүйл алга.\n"); return; }
    printf("  1) Өсөх   2) Буурах\n");
    if (!readInt("  Чиглэл: ", 1, 2, &order)) return;
    for (i = 1; i < n; i++) {
        cur = list[i];
        j = i - 1;
        while (j >= 0 && (order == 1 ? list[j].balance > cur.balance
                                     : list[j].balance < cur.balance)) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = cur;
    }
    listAccounts(list, n);
}

/* [Шаардлага 6] рекурсив функц: жил бүр хүү нэмэгдэнэ */
double compound(double principal, double ratePercent, int years) {
    if (years == 0) return principal;
    return compound(principal * (1.0 + ratePercent / 100.0), ratePercent, years - 1);
}

void showCompound(const Account list[], int n) {
    char id[ID_LEN];
    int idx, years;
    double result;
    if (!askText("Дансны ID: ", id, ID_LEN, 0)) return;
    idx = findById(list, n, id);
    if (idx < 0) { printf("  ! Данс олдсонгүй.\n"); return; }
    if (!readInt("Хэдэн жил (1-50): ", 1, 50, &years)) return;
    result = compound(list[idx].balance, list[idx].rate, years);
    printf("  %.2f -> %d жилийн дараа %.2f (хүү: +%.2f)\n",
           list[idx].balance, years, result, result - list[idx].balance);
}

void removeAccount(Account list[], int *n) {
    char id[ID_LEN];
    int idx, i;
    if (!askText("Устгах ID: ", id, ID_LEN, 0)) return;
    idx = findById(list, *n, id);
    if (idx < 0) { printf("  ! Данс олдсонгүй.\n"); return; }
    for (i = idx; i < *n - 1; i++) list[i] = list[i + 1];
    (*n)--;
    printf("  Устгагдлаа.\n");
}

/* ---------- [Шаардлага 8] Файл ---------- */

/* Мөр бүр: id;нэр;үлдэгдэл;хүү. Файл байхгүй бол хоосноор эхэлнэ. */
int loadData(Account list[], int max) {
    FILE *f = fopen(DATA_FILE, "r");
    char line[LINE_LEN];
    int n = 0, bad = 0;
    Account a;
    if (f == NULL) return 0;
    while (n < max && fgets(line, sizeof line, f) != NULL) {
        trim(line);
        if (line[0] == '\0') continue;
        /* 15 = ID_LEN-1, 63 = NAME_LEN-1 */
        if (sscanf(line, "%15[^;];%63[^;];%lf;%lf", a.id, a.owner, &a.balance, &a.rate) == 4
            && a.balance >= 0 && a.balance <= MAX_MONEY
            && a.rate >= 0 && a.rate <= 100
            && findById(list, n, a.id) < 0)
            list[n++] = a;
        else
            bad++;
    }
    fclose(f);
    if (bad > 0) printf("  ! Файлын %d буруу мөрийг алгаслаа.\n", bad);
    return n;
}

int saveData(const Account list[], int n) {
    FILE *f = fopen(DATA_FILE, "w");
    int i;
    if (f == NULL) return 0;
    for (i = 0; i < n; i++)
        fprintf(f, "%s;%s;%.2f;%.2f\n", list[i].id, list[i].owner,
                list[i].balance, list[i].rate);
    fclose(f);
    return 1;
}
