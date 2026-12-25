/* <dir> and <include> with wildcards: every package's directories, their
   configuration files in the files' names' order.  And /etc's fonts.conf,
   which takes the place of the package's.  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fontconfig/fontconfig.h>

static char top[] = "/tmp/fcwildXXXXXX";

static void
make (const char *name, const char *text)
{
    char path[200];
    FILE *f;

    snprintf (path, sizeof path, "%s/%s", top, name);
    if (!text) {
	if (mkdir (path, 0755) != 0)
	    abort();
	return;
    }
    if (!(f = fopen (path, "w")))
	abort();
    fputs (text, f);
    if (fclose (f) != 0)
	abort();
}

/* LIST's files or directories under TOP, but for TOP's own names: "a/x b/y ". */
static int
check (const char *what, FcStrList *list, const char *want)
{
    char got[1000] = "";
    FcChar8 *s;

    while ((s = FcStrListNext (list)))
	if (strncmp ((char *)s, top, strlen (top)) == 0) {
	    strcat (got, (char *)s + strlen (top) + 1);
	    strcat (got, " ");
	}
    FcStrListDone (list);
    printf ("%s: %s\n", what, got);
    if (strcmp (got, want) == 0)
	return 0;
    printf ("  not %s\n", want);
    return 1;
}

int
main (void)
{
    static const char empty[] = "<fontconfig></fontconfig>";
    char conf[1000];
    FcConfig *config;
    FcChar8 *file;
    int bad = 0;

    if (!mkdtemp (top))
	abort();
    make ("a", NULL);
    make ("a/conf.d", NULL);
    make ("a/fonts", NULL);
    make ("a/conf.d/60-last.conf", empty);
    make ("a/conf.d/20-same.conf", empty);
    make ("a/conf.d/README", "not a configuration file");
    make ("a/conf.d/20-same.conf.bak", "nor this");
    make ("b", NULL);
    make ("b/conf.d", NULL);
    make ("b/fonts", NULL);
    make ("b/conf.d/10-first.conf", empty);
    make ("b/conf.d/20-same.conf", empty);
    make ("none", NULL);
    make ("etc", NULL);
    make ("etc/own", NULL);
    make ("etc/own/50-own.conf", empty);

    snprintf (conf, sizeof conf,
              "<fontconfig><dir>%s/etc</dir><dir>%s/*/fonts</dir><dir>%s/*/nothing</dir>"
              "<include>%s/*/conf.d:%s/etc/own</include>"
              "<include ignore_missing=\"yes\">%s/*/nothing</include></fontconfig>",
              top, top, top, top, top, top);
    config = FcConfigCreate();
    if (!FcConfigParseAndLoadFromMemory (config, (const FcChar8 *)conf, FcTrue)) {
	puts ("the configuration does not load");
	bad = 1;
    }
    bad |= check ("files", FcConfigGetConfigFiles (config),
                  "b/conf.d/10-first.conf a/conf.d/20-same.conf b/conf.d/20-same.conf "
                  "etc/own/50-own.conf a/conf.d/60-last.conf ");
    bad |= check ("fonts", FcConfigGetFontDirs (config), "etc a/fonts b/fonts ");
    FcConfigDestroy (config);

    /* Nothing there, and that not said to be all right: an error. */
    snprintf (conf, sizeof conf, "<fontconfig><include>%s/*/nothing</include></fontconfig>", top);
    config = FcConfigCreate();
    if (FcConfigParseAndLoadFromMemory (config, (const FcChar8 *)conf, FcTrue)) {
	puts ("an <include> of nothing loads");
	bad = 1;
    }
    FcConfigDestroy (config);

    make ("etc/fonts", NULL);
    make ("etc/fonts/fonts.conf", empty);
    setenv ("FONTCONFIG_SYSROOT", top, 1);
    config = FcConfigCreate();
    file = FcConfigGetFilename (config, (const FcChar8 *)"fonts.conf");
    if (!file) {
	puts ("/etc/fonts/fonts.conf is not found");
	bad = 1;
    }
    FcStrFree (file);
    FcConfigDestroy (config);
    return bad;
}
