/*
 * This File is part of Davix+, a fork of CERN Davix
 * Copyright (C) Thorben Jändling 2026
 * Derived from CERN Davix (LGPL-2.1-or-later)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
*/

#ifndef DAVIX_H
#define DAVIX_H

/**
 * @file davix.h
 * @brief C ABI for davix+ (Context, RequestParams, DavPosix)
 *
 * Opaque pointers, errno-style out-param errors. Thread-safety is that of
 * DavPosix; this facade adds no process-wide lock.
 */

#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>

#ifdef __cplusplus
#  ifndef __DAVIX_INSIDE__
#    define __DAVIX_INSIDE__
#  endif
#  include <davix.hpp>
#endif

#ifndef DAVIX_EXPORT
#  ifdef __GNUC__
#    define DAVIX_EXPORT __attribute__((visibility("default")))
#  else
#    define DAVIX_EXPORT
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __cplusplus
typedef struct Davix_context* davix_sess_t;
typedef struct Davix_error* davix_error_t;
typedef struct davix_request_params* davix_params_t;
#endif

typedef struct Davix_posix* davix_posix_t;
typedef struct Davix_fd davix_fd_t;
typedef struct Davix_dir_handle davix_dir_t;

enum davix_protocol {
    DAVIX_PROTOCOL_AUTO = 0,
    DAVIX_PROTOCOL_HTTP = 1,
    DAVIX_PROTOCOL_WEBDAV = 2,
    DAVIX_PROTOCOL_AWS_S3 = 3,
    DAVIX_PROTOCOL_AZURE = 4,
    DAVIX_PROTOCOL_GCLOUD = 5,
    DAVIX_PROTOCOL_SWIFT = 6,
    DAVIX_PROTOCOL_CS3 = 7,
    DAVIX_PROTOCOL_NEXTCLOUD = 8
};

DAVIX_EXPORT davix_sess_t davix_context_new(void);
DAVIX_EXPORT void davix_context_free(davix_sess_t ctx);

DAVIX_EXPORT davix_params_t davix_params_new(void);
DAVIX_EXPORT void davix_params_free(davix_params_t p);
DAVIX_EXPORT int davix_params_set_login_password(davix_params_t p, const char* login, const char* password);
DAVIX_EXPORT int davix_params_set_protocol(davix_params_t p, int protocol);
DAVIX_EXPORT int davix_params_set_staging_directory(davix_params_t p, const char* path);
DAVIX_EXPORT int davix_params_set_nc_files_root(davix_params_t p, const char* url);
DAVIX_EXPORT int davix_params_set_nc_uploads_root(davix_params_t p, const char* url);
DAVIX_EXPORT int davix_params_set_nc_userid(davix_params_t p, const char* userid);
DAVIX_EXPORT int davix_params_set_nc_chunk_threshold(davix_params_t p, uint64_t bytes);
DAVIX_EXPORT int davix_params_set_nc_chunk_size(davix_params_t p, uint64_t bytes);
DAVIX_EXPORT int davix_params_set_nc_chunking(davix_params_t p, int enabled);
DAVIX_EXPORT int davix_params_set_operation_timeout(davix_params_t p, long seconds);
DAVIX_EXPORT int davix_params_set_connection_timeout(davix_params_t p, long seconds);
DAVIX_EXPORT int davix_params_set_ssl_ca_check(davix_params_t p, int enabled);
DAVIX_EXPORT int davix_params_add_header(davix_params_t p, const char* key, const char* val);

DAVIX_EXPORT davix_posix_t davix_posix_new(davix_sess_t ctx);
DAVIX_EXPORT void davix_posix_free(davix_posix_t posix);

DAVIX_EXPORT davix_fd_t* davix_posix_open(davix_posix_t posix, const davix_params_t params,
                                          const char* url, int flags, davix_error_t* err);
DAVIX_EXPORT int davix_posix_close(davix_posix_t posix, davix_fd_t* fd, davix_error_t* err);
DAVIX_EXPORT ssize_t davix_posix_read(davix_posix_t posix, davix_fd_t* fd, void* buf, size_t count, davix_error_t* err);
DAVIX_EXPORT ssize_t davix_posix_pread(davix_posix_t posix, davix_fd_t* fd, void* buf, size_t count, off_t offset, davix_error_t* err);
DAVIX_EXPORT ssize_t davix_posix_write(davix_posix_t posix, davix_fd_t* fd, const void* buf, size_t count, davix_error_t* err);
DAVIX_EXPORT ssize_t davix_posix_pwrite(davix_posix_t posix, davix_fd_t* fd, const void* buf, size_t count, off_t offset, davix_error_t* err);
DAVIX_EXPORT off_t davix_posix_lseek(davix_posix_t posix, davix_fd_t* fd, off_t offset, int whence, davix_error_t* err);
DAVIX_EXPORT int davix_posix_fileno(davix_posix_t posix, davix_fd_t* fd, davix_error_t* err);

DAVIX_EXPORT int davix_posix_stat(davix_posix_t posix, const davix_params_t params, const char* url, struct stat* st, davix_error_t* err);
DAVIX_EXPORT int davix_posix_mkdir(davix_posix_t posix, const davix_params_t params, const char* url, mode_t mode, davix_error_t* err);
DAVIX_EXPORT int davix_posix_rmdir(davix_posix_t posix, const davix_params_t params, const char* url, davix_error_t* err);
DAVIX_EXPORT int davix_posix_unlink(davix_posix_t posix, const davix_params_t params, const char* url, davix_error_t* err);
DAVIX_EXPORT int davix_posix_rename(davix_posix_t posix, const davix_params_t params, const char* src, const char* dst, davix_error_t* err);

DAVIX_EXPORT davix_dir_t* davix_posix_opendir(davix_posix_t posix, const davix_params_t params, const char* url, davix_error_t* err);
DAVIX_EXPORT struct dirent* davix_posix_readdir(davix_posix_t posix, davix_dir_t* dir, davix_error_t* err);
DAVIX_EXPORT int davix_posix_closedir(davix_posix_t posix, davix_dir_t* dir, davix_error_t* err);

DAVIX_EXPORT void davix_error_clear(davix_error_t* err);
DAVIX_EXPORT const char* davix_error_msg(davix_error_t err);
DAVIX_EXPORT int davix_error_code(davix_error_t err);
DAVIX_EXPORT const char* davix_error_scope(davix_error_t err);
DAVIX_EXPORT int davix_error_to_errno(davix_error_t err);

#ifdef __cplusplus
}
#endif

#endif /* DAVIX_H */
