#include <gio/gio.h>
#include <stdio.h>
#define KEY "night-light-"
static const char *keys[] = {KEY "enabled", KEY "temperature", KEY "schedule-automatic", KEY "schedule-from", KEY "schedule-to"};
static const char *modes[] = {"gentle","balanced","reading","evening","off","restore",NULL};
static const unsigned temps[] = {5700,5000,4000,4500};
static GSettings *settings;
static char *backup;

static void fail(const char *msg) {
    g_printerr("BlueShift — %s\n",msg);
    exit(1);
}
static char *status(void) {
    if (!g_settings_get_boolean(settings,keys[0])) return g_strdup("Night Light is off");
    double from=g_settings_get_double(settings,keys[3]), to=g_settings_get_double(settings,keys[4]);
    const char *schedule=g_settings_get_boolean(settings,keys[2]) ? "Sunset to sunrise" :
        from==to ? "All day" : "Custom schedule";
    return g_strdup_printf("%s · Target %u K",schedule,g_settings_get_uint(settings,keys[1]));
}
static void save_original(void) {
    if (g_file_test(backup,G_FILE_TEST_EXISTS)) return;
    GVariantBuilder b;
    g_variant_builder_init(&b,G_VARIANT_TYPE_VARDICT);
    for (unsigned i=0;i<G_N_ELEMENTS(keys);i++) {
        g_autoptr(GVariant) value=g_settings_get_value(settings,keys[i]);
        g_variant_builder_add(&b,"{sv}",keys[i],value);
    }
    g_autoptr(GVariant) dict=g_variant_ref_sink(g_variant_builder_end(&b));
    g_autofree char *data=g_variant_print(dict,TRUE);
    g_autofree char *dir=g_path_get_dirname(backup);
    GError *error=NULL;
    if (g_mkdir_with_parents(dir,0700)) fail("Cannot create backup directory");
    if (!g_file_set_contents_full(backup,data,-1,G_FILE_SET_CONTENTS_CONSISTENT,0600,&error))
        fail(error->message);
}
static void restore(void) {
    g_autofree char *data=NULL;
    if (!g_file_get_contents(backup,&data,NULL,NULL)) fail("No saved settings found");
    g_autoptr(GVariant) dict=g_variant_parse(G_VARIANT_TYPE_VARDICT,data,NULL,NULL,NULL);
    if (!dict) fail("Unreadable backup");
    for (unsigned i=0;i<G_N_ELEMENTS(keys);i++) {
        g_autoptr(GVariant) current=g_settings_get_value(settings,keys[i]);
        g_autoptr(GVariant) value=g_variant_lookup_value(dict,keys[i],g_variant_get_type(current));
        if (!value || !g_settings_set_value(settings,keys[i],value)) fail("Invalid backup value");
    }
}
int main(int argc,char **argv) {
    settings=g_settings_new("org.gnome.settings-daemon.plugins.color");
    backup=g_build_filename(g_get_user_config_dir(),"blueshift","original",NULL);
    g_autofree char *description=status();
    if (argc==2 && g_str_equal(argv[1],"status")) { puts(description); return 0; }
    g_autofree char *choice=NULL;
    if (argc==1) {
        const char *args[]={"zenity","--list","--title=BlueShift","--width=510","--height=390",
            "--text",description,"--column=Mode","--column=Profile","--column=Target","--column=Schedule",
            "--hide-column=1","--print-column=1","--ok-label=Apply",
            "gentle","Gentle · Smallest tint","5700 K","All day",
            "balanced","Balanced · Everyday","5000 K","All day",
            "reading","Reading · Warmer","4000 K","All day",
            "evening","Evening","4500 K","Sunset to sunrise",
            "off","Original colors","Off","",
            "restore","Restore initial settings","","",NULL};
        int result;
        if (!g_spawn_sync(NULL,(char **)args,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,&choice,NULL,&result,NULL))
            fail("Cannot launch Zenity");
        if (result || !*g_strstrip(choice)) return 0;
    } else if (argc==2) choice=g_strdup(argv[1]);
    unsigned mode=0;
    while (modes[mode] && g_strcmp0(choice,modes[mode])) mode++;
    if (!modes[mode]) {
        puts("Usage: blueshift [gentle|balanced|reading|evening|off|restore|status]");
        return argc==2 && g_str_equal(argv[1],"--help") ? 0 : 2;
    }
    for (unsigned i=0;i<G_N_ELEMENTS(keys);i++)
        if (!g_settings_is_writable(settings,keys[i])) fail("Night Light settings are locked");
    g_settings_delay(settings);
    if (mode==5) restore();
    else {
        save_original();
        if (!g_settings_set_boolean(settings,keys[0],mode!=4)) fail("Cannot change Night Light");
        if (mode<4) {
            if (!g_settings_set_uint(settings,keys[1],temps[mode]) ||
                !g_settings_set_boolean(settings,keys[2],mode==3)) fail("Cannot change temperature");
            if (mode!=3 && (!g_settings_set_double(settings,keys[3],0) ||
                            !g_settings_set_double(settings,keys[4],0))) fail("Cannot set schedule");
        }
    }
    g_settings_apply(settings);
    g_settings_sync();
    g_autofree char *updated=status();
    puts(updated);
    return 0;
}
