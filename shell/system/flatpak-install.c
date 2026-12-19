// Installs one app from Flathub for the profile that is logged in, as
// "flatpak install --user" does, and says on standard output how far it has come:
// "progress 45", in percent. The flatpak program does not tell that in a way that
// can be read. Installed as /usr/libexec/albatross/albatross-flatpak and run by
// Flathub (src/flathub.cpp), which has shut apps in before.
//
//   albatross-flatpak org.example.App
//
// What is wrong is written on standard error. It ends with 1, or with 3 if
// nothing was fetched yet, and then the flatpak program is tried instead.

#include <flatpak.h>
#include <stdio.h>

enum { failed = 1, not_begun = 3 };

// How much there is to fetch in all, and in what has been done with.
static guint64 all;
static guint64 done;
static guint64 current;
static gboolean begun;

static void tell(FlatpakTransactionProgress *progress, gpointer data)
{
    const guint64 size = current;
    const int part = flatpak_transaction_progress_get_progress(progress);
    if (all > 0)
        printf("progress %d\n", (int)MIN((done + size * part / 100) * 100 / all, 100));
    fflush(stdout);
    (void)data;
}

static gboolean ready(FlatpakTransaction *transaction, gpointer data)
{
    GList *operations = flatpak_transaction_get_operations(transaction);
    for (GList *found = operations; found; found = found->next)
        all += flatpak_transaction_operation_get_download_size(found->data);
    g_list_free_full(operations, g_object_unref);
    begun = TRUE;
    (void)data;
    return TRUE;
}

static void operation(FlatpakTransaction *transaction, FlatpakTransactionOperation *one,
                      FlatpakTransactionProgress *progress, gpointer data)
{
    current = flatpak_transaction_operation_get_download_size(one);
    flatpak_transaction_progress_set_update_frequency(progress, 500);
    g_signal_connect(progress, "changed", G_CALLBACK(tell), NULL);
    (void)transaction;
    (void)data;
}

static void operation_done(FlatpakTransaction *transaction, FlatpakTransactionOperation *one,
                           const char *commit, int result, gpointer data)
{
    done += flatpak_transaction_operation_get_download_size(one);
    (void)transaction;
    (void)commit;
    (void)result;
    (void)data;
}

// Where what an app needs is fetched from. There is only Flathub.
static int remote(FlatpakTransaction *transaction, const char *ref, const char *runtime,
                  const char *const *remotes, gpointer data)
{
    (void)transaction;
    (void)ref;
    (void)runtime;
    (void)remotes;
    (void)data;
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Use: albatross-flatpak APP\n");
        return not_begun;
    }
    g_autoptr(GError) error = NULL;
    g_autoptr(FlatpakInstallation) installation = flatpak_installation_new_user(NULL, &error);
    if (!installation) {
        fprintf(stderr, "%s\n", error->message);
        return not_begun;
    }
    g_autoptr(FlatpakTransaction) transaction =
        flatpak_transaction_new_for_installation(installation, NULL, &error);
    if (!transaction) {
        fprintf(stderr, "%s\n", error->message);
        return not_begun;
    }
    flatpak_transaction_set_no_interaction(transaction, TRUE);
    flatpak_transaction_add_default_dependency_sources(transaction);
    g_signal_connect(transaction, "ready", G_CALLBACK(ready), NULL);
    g_signal_connect(transaction, "new-operation", G_CALLBACK(operation), NULL);
    g_signal_connect(transaction, "operation-done", G_CALLBACK(operation_done), NULL);
    g_signal_connect(transaction, "choose-remote-for-ref", G_CALLBACK(remote), NULL);

    g_autofree char *ref =
        g_strdup_printf("app/%s/%s/stable", argv[1], flatpak_get_default_arch());
    if (!flatpak_transaction_add_install(transaction, "flathub", ref, NULL, &error)
        || !flatpak_transaction_run(transaction, NULL, &error)) {
        fprintf(stderr, "%s\n", error->message);
        return begun ? failed : not_begun;
    }
    return 0;
}
