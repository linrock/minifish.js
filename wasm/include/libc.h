// Just enough of the C standard library for minifish. The other headers in
// this folder all include this one.
#pragma once
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#define PRIu64 "llu"
#define PRIi64 "lld"
#define EXIT_FAILURE 1
#define EOF (-1)
#ifdef NDEBUG
#define assert(x) ((void)0)
#else
#define assert(x) ((x) ? (void)0 : __builtin_trap())
#endif

void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
size_t strlen(const char *);
int strcmp(const char *, const char *);
int strncmp(const char *, const char *, size_t);
char *strcpy(char *, const char *);
char *strncpy(char *, const char *, size_t);
char *strcat(char *, const char *);
char *strstr(const char *, const char *);
char *strtok(char *, const char *);
long strtol(const char *, char **, int);
int atoi(const char *);

int isspace(int), isblank(int), islower(int), tolower(int), toupper(int);
int abs(int);
double log(double), pow(double, double);

void *malloc(size_t), *calloc(size_t, size_t);
void free(void *);
_Noreturn void exit(int);

typedef int FILE;
typedef long ssize_t;
extern FILE *stdin, *stdout, *stderr;
int printf(const char *, ...), sprintf(char *, const char *, ...), fprintf(FILE *, const char *, ...);
int fflush(FILE *);
void flockfile(FILE *), funlockfile(FILE *);

struct timeval { long tv_sec, tv_usec; };
int gettimeofday(struct timeval *, void *);

// One thread, so locks do nothing. See ../thread.c.
typedef int pthread_t, pthread_mutex_t, pthread_cond_t;
#define pthread_mutex_init(m, a)  ((void)(m))
#define pthread_mutex_destroy(m)  ((void)(m))
#define pthread_mutex_lock(m)     ((void)(m))
#define pthread_mutex_unlock(m)   ((void)(m))
