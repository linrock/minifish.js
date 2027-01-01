#include <libc.h>

// Provided by the page.
__attribute__((import_name("now"))) double js_now(void);
__attribute__((import_name("log"))) double js_log(double);
__attribute__((import_name("pow"))) double js_pow(double, double);
__attribute__((import_name("print"))) void js_print(const char *, int);

FILE *stdin, *stdout, *stderr;

void *memcpy(void *d, const void *s, size_t n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, size_t n) { char *a = d; while (n--) *a++ = c; return d; }
void *memmove(void *d, const void *s, size_t n)
{
  char *a = d; const char *b = s;
  if (a < b) while (n--) *a++ = *b++;
  else while (n--) a[n] = b[n];
  return d;
}

size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strncmp(const char *a, const char *b, size_t n)
{
  for (; n; n--, a++, b++)
    if (*a != *b || !*a) return (unsigned char)*a - (unsigned char)*b;
  return 0;
}
int strcmp(const char *a, const char *b) { return strncmp(a, b, (size_t)-1); }
char *strcpy(char *d, const char *s) { char *p = d; do *p = *s++; while (*p++); return d; }
char *strncpy(char *d, const char *s, size_t n) { size_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
char *strcat(char *d, const char *s) { strcpy(d + strlen(d), s); return d; }
char *strstr(const char *s, const char *t)
{
  for (size_t n = strlen(t); ; s++) {
    if (!strncmp(s, t, n)) return (char *)s;
    if (!*s) return NULL;
  }
}

static int one_of(char c, const char *set) { while (*set) if (*set++ == c) return 1; return 0; }
char *strtok(char *s, const char *sep)
{
  static char *next;
  if (!s) s = next;
  if (!s) return NULL;
  while (*s && one_of(*s, sep)) s++;
  if (!*s) return next = NULL;
  char *start = s;
  while (*s && !one_of(*s, sep)) s++;
  next = *s ? s + 1 : NULL;
  *s = 0;
  return start;
}

long strtol(const char *s, char **end, int base)
{
  long v = 0; int neg = 0;
  while (isspace(*s)) s++;
  if (*s == '-' || *s == '+') neg = *s++ == '-';
  while (*s >= '0' && *s <= '9') v = v * base + (*s++ - '0');
  if (end) *end = (char *)s;
  return neg ? -v : v;
}
int atoi(const char *s) { return strtol(s, NULL, 10); }

int isblank(int c) { return c == ' ' || c == '\t'; }
int isspace(int c) { return c == ' ' || (c >= 9 && c <= 13); }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int toupper(int c) { return islower(c) ? c - 32 : c; }
int tolower(int c) { return isupper(c) ? c + 32 : c; }
int abs(int x) { return x < 0 ? -x : x; }
double log(double x) { return js_log(x); }
double pow(double x, double y) { return js_pow(x, y); }

// The engine allocates its tables once and keeps them, so nothing is freed.
static _Alignas(64) char arena[4 << 20];
static size_t used;
void *malloc(size_t n)
{
  n = (n + 63) & ~(size_t)63;
  if (used + n > sizeof arena) __builtin_trap();
  return arena + (used += n) - n;
}
void *calloc(size_t a, size_t b) { return malloc(a * b); }
void free(void *p) { (void)p; }
void exit(int code) { (void)code; __builtin_trap(); }

// Formats the subset the engine prints: %s %d %u %c %lld %llu.
static int format(char *out, const char *f, va_list args)
{
  char *p = out;
  for (; *f; f++) {
    if (*f != '%') { *p++ = *f; continue; }
    int l = 0;
    while (*++f == 'l') l++;
    if (*f == 's') { const char *s = va_arg(args, const char *); while (*s) *p++ = *s++; }
    else if (*f == 'c') *p++ = va_arg(args, int);
    else if (*f == 'd' || *f == 'u') {
      long long v = l == 2 ? va_arg(args, long long) : *f == 'u' ? (long long)va_arg(args, unsigned) : va_arg(args, int);
      unsigned long long u = v;
      if (*f == 'd' && v < 0) { *p++ = '-'; u = -u; }
      char digits[24]; int n = 0;
      do digits[n++] = '0' + u % 10; while (u /= 10);
      while (n) *p++ = digits[--n];
    }
  }
  *p = 0;
  return p - out;
}
int sprintf(char *out, const char *f, ...) { va_list a; va_start(a, f); int n = format(out, f, a); va_end(a); return n; }
int printf(const char *f, ...) { char out[1024]; va_list a; va_start(a, f); int n = format(out, f, a); va_end(a); js_print(out, n); return n; }
int fprintf(FILE *to, const char *f, ...) { (void)to; char out[1024]; va_list a; va_start(a, f); int n = format(out, f, a); va_end(a); js_print(out, n); return n; }
int fflush(FILE *f) { (void)f; return 0; }
void flockfile(FILE *f) { (void)f; }
void funlockfile(FILE *f) { (void)f; }

int gettimeofday(struct timeval *tv, void *zone)
{
  (void)zone;
  double ms = js_now();
  tv->tv_sec = ms / 1000;
  tv->tv_usec = (ms - tv->tv_sec * 1000.0) * 1000;
  return 0;
}
