/*
 * Compile-as-C smoke test for davix.h
 */
#include <davix.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    davix_sess_t ctx = davix_context_new();
    if (ctx == NULL) {
        fprintf(stderr, "davix_context_new failed\n");
        return 1;
    }

    davix_params_t p = davix_params_new();
    if (p == NULL) {
        davix_context_free(ctx);
        return 1;
    }

    if (davix_params_set_protocol(p, DAVIX_PROTOCOL_NEXTCLOUD) != 0)
        return 1;
    if (davix_params_set_login_password(p, "user", "token") != 0)
        return 1;
    if (davix_params_set_nc_files_root(p, "http://127.0.0.1/files/u/") != 0)
        return 1;
    if (davix_params_set_nc_uploads_root(p, "http://127.0.0.1/uploads/u/") != 0)
        return 1;
    if (davix_params_set_nc_userid(p, "u") != 0)
        return 1;
    if (davix_params_set_staging_directory(p, "/tmp") != 0)
        return 1;
    if (davix_params_set_nc_chunk_threshold(p, 100ULL * 1024ULL * 1024ULL) != 0)
        return 1;

    davix_posix_t posix = davix_posix_new(ctx);
    if (posix == NULL)
        return 1;

    davix_error_t err = NULL;
    davix_error_clear(&err);
    if (davix_error_to_errno(NULL) != 0)
        return 1;

    davix_posix_free(posix);
    davix_params_free(p);
    davix_context_free(ctx);
    return 0;
}
