/* The C library calls ncal needs and Blood's std does not offer: locales, wide
   characters, dates, and the terminal database. Text stays raw bytes in the
   locale's encoding. Each function gets it as a pointer and a length, and the
   functions that return text write it to out, which has room for size bytes.
   They return its length, or -1 if there is none. */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <langinfo.h>
#include <locale.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>
#include <wctype.h>

/* From ncurses, whose headers define too many other names. */
int tgetent(char *, const char *);
char *tgetstr(const char *, char **);

static int64_t put(uint8_t *out, size_t size, const char *s, size_t len) {
    if (len > size) return -1;
    memcpy(out, s, len);
    return (int64_t)len;
}

/* A NUL-terminated copy of a slice. */
static char *copy_string(const uint8_t *s, size_t len) {
    char *p = malloc(len + 1);
    if (!p) abort();
    if (len > 0) memcpy(p, s, len);
    p[len] = '\0';
    return p;
}

/* The wide characters of a slice, NUL-terminated, or NULL if it is not valid
   in the locale's encoding. */
static wchar_t *widen(const uint8_t *s, size_t len, size_t *wide_len) {
    char *p = copy_string(s, len);
    /* There are never more characters than bytes. */
    wchar_t *wide = calloc(len + 1, sizeof *wide);
    if (!wide) abort();
    *wide_len = mbstowcs(wide, p, len + 1);
    free(p);
    if (*wide_len != (size_t)-1) return wide;
    free(wide);
    return NULL;
}

/* Writes wide characters in the locale's encoding, if they have one. */
static int64_t put_wide(uint8_t *out, size_t size, const wchar_t *wide, size_t len) {
    size_t max = (len + 1) * MB_CUR_MAX;
    char *p = malloc(max);
    if (!p) abort();
    size_t n = wcstombs(p, wide, max);
    int64_t result = n == (size_t)-1 ? -1 : put(out, size, p, n);
    free(p);
    return result;
}

/* Adopts the locale of the environment. Returns 0, or errno if that failed and
   the "C" locale stays in effect. */
int32_t ncal_init(void) {
    if (setlocale(LC_ALL, "")) return 0;
    return errno ? errno : EINVAL;
}

/* The name of the locale used for dates. */
int64_t ncal_time_locale(uint8_t *out, size_t size) {
    const char *name = setlocale(LC_TIME, NULL);
    return name ? put(out, size, name, strlen(name)) : -1;
}

/* strftime(3) of a date and weekday (from 0, Sunday). */
int64_t ncal_strftime(const uint8_t *spec, size_t len, int64_t y, int64_t m, int64_t d,
                      int64_t wday, uint8_t *out, size_t size) {
    struct tm tm;
    memset(&tm, 0, sizeof tm);
    tm.tm_year = (int)y - 1900;
    tm.tm_mon = (int)m - 1;
    tm.tm_mday = (int)d;
    tm.tm_wday = (int)wday;
    char *format = copy_string(spec, len);
    size_t n = strftime((char *)out, size, format, &tm);
    free(format);
    return (int64_t)n;
}

/* Whether the locale puts the day before the month. */
bool ncal_day_first(void) {
#ifdef D_MD_ORDER
    return *nl_langinfo(D_MD_ORDER) == 'd';
#else
    /* D_FMT describes the numeric date, including year-first formats. */
    for (const char *p = nl_langinfo(D_FMT); (p = strchr(p, '%')); p++) {
        char c = p[1] == 'O' ? p[2] : p[1];
        if (c && strchr("de", c)) return true;
        if (c && strchr("mbBhDF", c)) return false;
    }
    return false;
#endif
}

/* Parses a full or abbreviated month name into 1 to 12, or returns 0. */
int64_t ncal_parse_month(const uint8_t *name, size_t len) {
    static const char *const formats[] = {"%B", "%b"};
    char *s = copy_string(name, len);
    int64_t m = 0;
    for (int i = 0; i < 2 && !m; i++) {
        struct tm tm;
        memset(&tm, 0, sizeof tm);
        const char *end = strptime(s, formats[i], &tm);
        if (end && !*end) m = tm.tm_mon + 1;
    }
    free(s);
    return m;
}

/* The text with its first character in upper case, or -1 if the text is not
   valid in the locale's encoding. */
int64_t ncal_capitalize(const uint8_t *name, size_t len, uint8_t *out, size_t size) {
    size_t wide_len;
    wchar_t *wide = widen(name, len, &wide_len);
    if (!wide) return -1;
    wide[0] = (wchar_t)towupper((wint_t)wide[0]);
    int64_t n = put_wide(out, size, wide, wide_len);
    free(wide);
    return n;
}

/* The longest prefix of the text that fits in the given columns, or -1 if the
   text is not valid in the locale's encoding. */
int64_t ncal_shorten(const uint8_t *name, size_t len, int64_t columns, uint8_t *out,
                     size_t size) {
    size_t wide_len;
    wchar_t *wide = widen(name, len, &wide_len);
    if (!wide) return -1;
    while (wcswidth(wide, wide_len) > columns) wide[--wide_len] = L'\0';
    int64_t n = put_wide(out, size, wide, wide_len);
    free(wide);
    return n;
}

/* The width of the text, or -1 if it is not valid in the locale's encoding or
   has unprintable characters. */
int64_t ncal_columns(const uint8_t *text, size_t len) {
    size_t wide_len;
    wchar_t *wide = widen(text, len, &wide_len);
    if (!wide) return -1;
    int64_t width = wcswidth(wide, wide_len);
    free(wide);
    return width;
}

/* The current local date. */
void ncal_today(int64_t *y, int64_t *m, int64_t *d) {
    time_t now = time(NULL);
    struct tm tm;
    memset(&tm, 0, sizeof tm);
    localtime_r(&now, &tm);
    *y = tm.tm_year + 1900;
    *m = tm.tm_mon + 1;
    *d = tm.tm_mday;
}

/* The control sequence of the terminal for a termcap capability. */
int64_t ncal_capability(const uint8_t *name, size_t len, uint8_t *out, size_t size) {
    /* ncurses ignores the buffer, and reads TERM for a null name. */
    if (tgetent(NULL, NULL) != 1) return -1;
    char *id = copy_string(name, len);
    const char *sequence = tgetstr(id, NULL);
    free(id);
    return sequence ? put(out, size, sequence, strlen(sequence)) : -1;
}
