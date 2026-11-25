/*
 * Offline validity check for Safe Mode kill switch (.safemode.disable).
 * Does not touch /private/var/ammonia — compiles the same logic gates.
 *
 * Build (from repo root after cmake):
 *   cc -I. -Iutilities -o /tmp/test_amsafemode_disable \
 *      utilities/test_amsafemode_disable.c
 * Or: make -C build && ctest / run script below.
 */
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>

/* Mirror SupportFolderP with a temp dir via env for this test binary. */
static char g_root[1024];

static const char *Root(void) { return g_root; }

static bool FileExists(const char *path)
{
    struct stat st;
    return path && stat(path, &st) == 0;
}

static void Touch(const char *rel)
{
    char path[1200];
    snprintf(path, sizeof(path), "%s/%s", Root(), rel);
    int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0666);
    assert(fd >= 0);
    close(fd);
}

static void UnlinkRel(const char *rel)
{
    char path[1200];
    snprintf(path, sizeof(path), "%s/%s", Root(), rel);
    unlink(path);
}

/* Inline copies of the disable gates (keep in sync with AMSafeMode.m). */
static bool IsDisabled(void)
{
    char path[1200];
    snprintf(path, sizeof(path), "%s/.safemode.disable", Root());
    return FileExists(path);
}

static bool IsActive(void)
{
    if (IsDisabled())
        return false;
    char path[1200];
    snprintf(path, sizeof(path), "%s/.safemode", Root());
    return FileExists(path);
}

static int EnterWouldWrite(void)
{
    /* Returns 1 if Enter would write the marker. */
    return IsDisabled() ? 0 : 1;
}

int main(void)
{
    char tmpl[] = "/tmp/amsafemodeXXXXXX";
    char *dir = mkdtemp(tmpl);
    assert(dir);
    snprintf(g_root, sizeof(g_root), "%s", dir);

    /* Baseline: inactive */
    assert(!IsActive());
    assert(!IsDisabled());
    assert(EnterWouldWrite() == 1);

    /* Sticky marker alone → active */
    Touch(".safemode");
    assert(IsActive());

    /* Kill switch → inactive even with sticky marker (Salty case) */
    Touch(".safemode.disable");
    assert(IsDisabled());
    assert(!IsActive());
    assert(EnterWouldWrite() == 0);

    /* Remove kill switch → sticky still present → active again */
    UnlinkRel(".safemode.disable");
    assert(IsActive());

    /* Remove sticky → inactive */
    UnlinkRel(".safemode");
    assert(!IsActive());

    /* Cleanup */
    rmdir(dir);
    printf("test_amsafemode_disable: OK\n");
    return 0;
}
