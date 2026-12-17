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

#include <davix.h>
#include <cerrno>
#include <ctime>

using Davix::Context;
using Davix::RequestParams;
using Davix::DavPosix;
using Davix::DavixError;
using Davix::RequestProtocol;
using Davix::StatusCode;

static Context* as_ctx(davix_sess_t s) {
    return reinterpret_cast<Context*>(s);
}

static RequestParams* as_params(davix_params_t p) {
    return reinterpret_cast<RequestParams*>(p);
}

static const RequestParams* as_cparams(const davix_params_t p) {
    return reinterpret_cast<const RequestParams*>(p);
}

static DavPosix* as_posix(davix_posix_t p) {
    return reinterpret_cast<DavPosix*>(p);
}

static DavixError** as_err(davix_error_t* err) {
    return reinterpret_cast<DavixError**>(err);
}

static DAVIX_FD* as_fd(davix_fd_t* fd) {
    return fd;
}

static DAVIX_DIR* as_dir(davix_dir_t* dir) {
    return dir;
}

extern "C" {

davix_sess_t davix_context_new(void) {
    try {
        return reinterpret_cast<davix_sess_t>(new Context());
    } catch (...) {
        return NULL;
    }
}

void davix_context_free(davix_sess_t ctx) {
    delete as_ctx(ctx);
}

davix_params_t davix_params_new(void) {
    try {
        return reinterpret_cast<davix_params_t>(new RequestParams());
    } catch (...) {
        return NULL;
    }
}

void davix_params_free(davix_params_t p) {
    delete as_params(p);
}

int davix_params_set_login_password(davix_params_t p, const char* login, const char* password) {
    if (p == NULL || login == NULL || password == NULL)
        return -1;
    as_params(p)->setClientLoginPassword(login, password);
    return 0;
}

int davix_params_set_protocol(davix_params_t p, int protocol) {
    if (p == NULL)
        return -1;
    as_params(p)->setProtocol(static_cast<RequestProtocol::Protocol>(protocol));
    return 0;
}

int davix_params_set_staging_directory(davix_params_t p, const char* path) {
    if (p == NULL || path == NULL)
        return -1;
    as_params(p)->setStagingDirectory(path);
    return 0;
}

int davix_params_set_nc_files_root(davix_params_t p, const char* url) {
    if (p == NULL || url == NULL)
        return -1;
    as_params(p)->setNextcloudFilesRoot(url);
    return 0;
}

int davix_params_set_nc_uploads_root(davix_params_t p, const char* url) {
    if (p == NULL || url == NULL)
        return -1;
    as_params(p)->setNextcloudUploadsRoot(url);
    return 0;
}

int davix_params_set_nc_userid(davix_params_t p, const char* userid) {
    if (p == NULL || userid == NULL)
        return -1;
    as_params(p)->setNextcloudUserId(userid);
    return 0;
}

int davix_params_set_nc_chunk_threshold(davix_params_t p, uint64_t bytes) {
    if (p == NULL)
        return -1;
    as_params(p)->setNextcloudChunkThreshold(bytes);
    return 0;
}

int davix_params_set_nc_chunk_size(davix_params_t p, uint64_t bytes) {
    if (p == NULL)
        return -1;
    as_params(p)->setNextcloudChunkSize(bytes);
    return 0;
}

int davix_params_set_nc_chunking(davix_params_t p, int enabled) {
    if (p == NULL)
        return -1;
    as_params(p)->setNextcloudChunking(enabled != 0);
    return 0;
}

int davix_params_set_operation_timeout(davix_params_t p, long seconds) {
    if (p == NULL)
        return -1;
    struct timespec ts;
    ts.tv_sec = seconds;
    ts.tv_nsec = 0;
    as_params(p)->setOperationTimeout(&ts);
    return 0;
}

int davix_params_set_connection_timeout(davix_params_t p, long seconds) {
    if (p == NULL)
        return -1;
    struct timespec ts;
    ts.tv_sec = seconds;
    ts.tv_nsec = 0;
    as_params(p)->setConnectionTimeout(&ts);
    return 0;
}

int davix_params_set_ssl_ca_check(davix_params_t p, int enabled) {
    if (p == NULL)
        return -1;
    as_params(p)->setSSLCAcheck(enabled != 0);
    return 0;
}

int davix_params_add_header(davix_params_t p, const char* key, const char* val) {
    if (p == NULL || key == NULL || val == NULL)
        return -1;
    as_params(p)->addHeader(key, val);
    return 0;
}

davix_posix_t davix_posix_new(davix_sess_t ctx) {
    if (ctx == NULL)
        return NULL;
    try {
        return reinterpret_cast<davix_posix_t>(new DavPosix(as_ctx(ctx)));
    } catch (...) {
        return NULL;
    }
}

void davix_posix_free(davix_posix_t posix) {
    delete as_posix(posix);
}

davix_fd_t* davix_posix_open(davix_posix_t posix, const davix_params_t params,
                             const char* url, int flags, davix_error_t* err) {
    if (posix == NULL || url == NULL)
        return NULL;
    return as_posix(posix)->open(as_cparams(params), url, flags, as_err(err));
}

int davix_posix_close(davix_posix_t posix, davix_fd_t* fd, davix_error_t* err) {
    if (posix == NULL)
        return -1;
    return as_posix(posix)->close(as_fd(fd), as_err(err));
}

ssize_t davix_posix_read(davix_posix_t posix, davix_fd_t* fd, void* buf, size_t count, davix_error_t* err) {
    if (posix == NULL)
        return -1;
    return as_posix(posix)->read(as_fd(fd), buf, count, as_err(err));
}

ssize_t davix_posix_pread(davix_posix_t posix, davix_fd_t* fd, void* buf, size_t count, off_t offset, davix_error_t* err) {
    if (posix == NULL)
        return -1;
    return as_posix(posix)->pread(as_fd(fd), buf, count, offset, as_err(err));
}

ssize_t davix_posix_write(davix_posix_t posix, davix_fd_t* fd, const void* buf, size_t count, davix_error_t* err) {
    if (posix == NULL)
        return -1;
    return as_posix(posix)->write(as_fd(fd), buf, count, as_err(err));
}

ssize_t davix_posix_pwrite(davix_posix_t posix, davix_fd_t* fd, const void* buf, size_t count, off_t offset, davix_error_t* err) {
    if (posix == NULL)
        return -1;
    return as_posix(posix)->pwrite(as_fd(fd), buf, count, offset, as_err(err));
}

off_t davix_posix_lseek(davix_posix_t posix, davix_fd_t* fd, off_t offset, int whence, davix_error_t* err) {
    if (posix == NULL)
        return (off_t)-1;
    return as_posix(posix)->lseek(as_fd(fd), offset, whence, as_err(err));
}

int davix_posix_fileno(davix_posix_t posix, davix_fd_t* fd, davix_error_t* err) {
    if (posix == NULL)
        return -1;
    return as_posix(posix)->fileno(as_fd(fd), as_err(err));
}

int davix_posix_stat(davix_posix_t posix, const davix_params_t params, const char* url, struct stat* st, davix_error_t* err) {
    if (posix == NULL || url == NULL || st == NULL)
        return -1;
    return as_posix(posix)->stat(as_cparams(params), url, st, as_err(err));
}

int davix_posix_mkdir(davix_posix_t posix, const davix_params_t params, const char* url, mode_t mode, davix_error_t* err) {
    if (posix == NULL || url == NULL)
        return -1;
    return as_posix(posix)->mkdir(as_cparams(params), url, mode, as_err(err));
}

int davix_posix_rmdir(davix_posix_t posix, const davix_params_t params, const char* url, davix_error_t* err) {
    if (posix == NULL || url == NULL)
        return -1;
    return as_posix(posix)->rmdir(as_cparams(params), url, as_err(err));
}

int davix_posix_unlink(davix_posix_t posix, const davix_params_t params, const char* url, davix_error_t* err) {
    if (posix == NULL || url == NULL)
        return -1;
    return as_posix(posix)->unlink(as_cparams(params), url, as_err(err));
}

int davix_posix_rename(davix_posix_t posix, const davix_params_t params, const char* src, const char* dst, davix_error_t* err) {
    if (posix == NULL || src == NULL || dst == NULL)
        return -1;
    return as_posix(posix)->rename(as_cparams(params), src, dst, as_err(err));
}

davix_dir_t* davix_posix_opendir(davix_posix_t posix, const davix_params_t params, const char* url, davix_error_t* err) {
    if (posix == NULL || url == NULL)
        return NULL;
    return as_posix(posix)->opendir(as_cparams(params), url, as_err(err));
}

struct dirent* davix_posix_readdir(davix_posix_t posix, davix_dir_t* dir, davix_error_t* err) {
    if (posix == NULL)
        return NULL;
    return as_posix(posix)->readdir(as_dir(dir), as_err(err));
}

int davix_posix_closedir(davix_posix_t posix, davix_dir_t* dir, davix_error_t* err) {
    if (posix == NULL)
        return -1;
    return as_posix(posix)->closedir(as_dir(dir), as_err(err));
}

void davix_error_clear(davix_error_t* err) {
    DavixError::clearError(as_err(err));
}

const char* davix_error_msg(davix_error_t err) {
    if (err == NULL)
        return "";
    return reinterpret_cast<DavixError*>(err)->getErrMsg().c_str();
}

int davix_error_code(davix_error_t err) {
    if (err == NULL)
        return 0;
    return static_cast<int>(reinterpret_cast<DavixError*>(err)->getStatus());
}

const char* davix_error_scope(davix_error_t err) {
    if (err == NULL)
        return "";
    return reinterpret_cast<DavixError*>(err)->getErrScope().c_str();
}

int davix_error_to_errno(davix_error_t err) {
    if (err == NULL)
        return 0;
    switch (reinterpret_cast<DavixError*>(err)->getStatus()) {
        case StatusCode::OK:
            return 0;
        case StatusCode::FileNotFound:
            return ENOENT;
        case StatusCode::PermissionRefused:
        case StatusCode::AuthenticationError:
        case StatusCode::LoginPasswordError:
            return EACCES;
        case StatusCode::FileExist:
            return EEXIST;
        case StatusCode::IsADirectory:
            return EISDIR;
        case StatusCode::IsNotADirectory:
            return ENOTDIR;
        case StatusCode::InvalidArgument:
            return EINVAL;
        case StatusCode::InvalidFileHandle:
            return EBADF;
        case StatusCode::OperationNonSupported:
            return ENOTSUP;
        case StatusCode::ConnectionTimeout:
        case StatusCode::OperationTimeout:
            return ETIMEDOUT;
        case StatusCode::InsufficientStorage:
            return ENOSPC;
        case StatusCode::Canceled:
            return ECANCELED;
        default:
            return EIO;
    }
}

}
