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

#include "NextcloudIO.hpp"
#include "nextcloud_utils.hpp"

#include <core/ContentProvider.hpp>
#include <davix_context_internal.hpp>
#include <fileops/fileutils.hpp>
#include <utils/davix_logger_internal.hpp>
#include <ctime>
#include <sstream>

namespace Davix {

static bool is_nextcloud_operation(IOChainContext & context) {
    if (context._reqparams == NULL)
        return false;
    const RequestProtocol::Protocol proto = context._reqparams->getProtocol();
    if (proto == RequestProtocol::Nextcloud)
        return true;
    if (proto != RequestProtocol::Auto)
        return false;
    return ContextExplorer::lookupNextcloudHost(context._context, nextcloudHostKey(context._uri)) == 1;
}

static void cacheFromRequest(IOChainContext & iocontext, HttpRequest & req) {
    nextcloudConsiderResponse(iocontext._context, iocontext._uri, std::string(), &req);
}

static bool should_chunk(IOChainContext & context, dav_size_t size) {
    if (!is_nextcloud_operation(context))
        return false;
    if (!context._reqparams->getNextcloudChunking())
        return false;
    if (context._reqparams->getNextcloudUploadsRoot().empty())
        return false;
    if (size < context._reqparams->getNextcloudChunkThreshold())
        return false;
    return true;
}

static time_t effectiveMtime(IOChainContext & iocontext) {
    if (iocontext._mtime != 0)
        return iocontext._mtime;
    return std::time(NULL);
}

static void checkRequest(HttpRequest & req, DavixError ** tmp_err, const char * what) {
    if (!*tmp_err && httpcodeIsValid(req.getRequestCode()) == false) {
        httpcodeToDavixError(req.getRequestCode(), davix_scope_io_buff(),
                             what, tmp_err);
    }
    checkDavixError(tmp_err);
}

NextcloudIO::NextcloudIO() : HttpIOChain() { }

NextcloudIO::~NextcloudIO() { }

dav_ssize_t NextcloudIO::writeFromProvider(IOChainContext & iocontext, ContentProvider &provider) {
    if (!is_nextcloud_operation(iocontext)) {
        CHAIN_FORWARD(writeFromProvider(iocontext, provider));
    }

    const dav_ssize_t raw_size = provider.getSize();
    const dav_size_t size = (raw_size > 0) ? static_cast<dav_size_t>(raw_size) : 0;

    if (!should_chunk(iocontext, size)) {
        return writeSinglePut(iocontext, provider);
    }

    return writeChunked(iocontext, provider);
}

dav_ssize_t NextcloudIO::writeSinglePut(IOChainContext & iocontext, ContentProvider &provider) {
    DavixError * tmp_err = NULL;

    DAVIX_SLOG(DAVIX_LOG_DEBUG, DAVIX_LOG_CHAIN, "Nextcloud single PUT size {}", provider.getSize());
    PutRequest req(iocontext._context, iocontext._uri, &tmp_err);
    if (!tmp_err) {
        RequestParams params(iocontext._reqparams);
        params.addHeader("X-OC-Mtime", nextcloudMtimeString(effectiveMtime(iocontext)));
        req.setParameters(params);
        req.setRequestBody(provider);
        req.executeRequest(&tmp_err);
        checkRequest(req, &tmp_err, "write error: ");
        cacheFromRequest(iocontext, req);
    }
    checkDavixError(&tmp_err);
    return provider.getSize();
}

void NextcloudIO::abortUpload(IOChainContext & iocontext, const std::string & collection_url) {
    if (collection_url.empty())
        return;
    DAVIX_SLOG(DAVIX_LOG_WARNING, DAVIX_LOG_CHAIN, "Nextcloud chunk abort DELETE {}", collection_url);
    DavixError * tmp_err = NULL;
    try {
        Uri uri(collection_url);
        DeleteRequest req(iocontext._context, uri, &tmp_err);
        if (tmp_err) {
            DavixError::clearError(&tmp_err);
            return;
        }
        req.setParameters(iocontext._reqparams);
        req.executeRequest(&tmp_err);
        DavixError::clearError(&tmp_err);
    } catch (...) {
        DavixError::clearError(&tmp_err);
    }
}

dav_ssize_t NextcloudIO::writeChunked(IOChainContext & iocontext, ContentProvider &provider) {
    const dav_ssize_t raw_size = provider.getSize();
    const dav_size_t total = (raw_size > 0) ? static_cast<dav_size_t>(raw_size) : 0;
    dav_size_t chunk_size = iocontext._reqparams->getNextcloudChunkSize();
    if (chunk_size < NEXTCLOUD_MIN_CHUNK_SIZE)
        chunk_size = NEXTCLOUD_MIN_CHUNK_SIZE;

    const std::string destination = iocontext._uri.getString();
    const std::string uploads_root = iocontext._reqparams->getNextcloudUploadsRoot();
    const std::string upload_id = nextcloudMakeUploadId();
    const std::string collection_url = nextcloudJoinUrl(uploads_root, upload_id);
    std::ostringstream total_ss;
    total_ss << total;
    const std::string total_str = total_ss.str();

    DAVIX_SLOG(DAVIX_LOG_DEBUG, DAVIX_LOG_CHAIN,
               "Nextcloud chunk v2 size {} chunk {} collection {}",
               total, chunk_size, collection_url);

    if (!provider.rewind()) {
        throw DavixException(davix_scope_io_buff(), StatusCode::SystemError,
                             "Nextcloud chunked upload: unable to rewind content provider");
    }

    try {
        DavixError * tmp_err = NULL;
        Uri collection_uri(collection_url);
        HttpRequest mkcol(iocontext._context, collection_uri, &tmp_err);
        checkDavixError(&tmp_err);
        RequestParams mkcol_params(iocontext._reqparams);
        mkcol_params.addHeader("Destination", destination);
        mkcol.setParameters(mkcol_params);
        mkcol.setRequestMethod("MKCOL");
        mkcol.executeRequest(&tmp_err);
        checkRequest(mkcol, &tmp_err, "Nextcloud MKCOL error: ");

        std::vector<char> buffer(static_cast<size_t>(chunk_size));
        size_t part = 1;
        dav_size_t remaining = total;
        while (remaining > 0) {
            const dav_size_t to_read = (remaining < chunk_size) ? remaining : chunk_size;
            const ssize_t n = provider.pullBytes(&buffer[0], static_cast<size_t>(to_read));
            if (n < 0) {
                throw DavixException(davix_scope_io_buff(), StatusCode::SystemError,
                                     "Nextcloud chunked upload: content provider read failed");
            }
            if (n == 0)
                break;

            const std::string chunk_url = nextcloudJoinUrl(collection_url, nextcloudChunkName(part));
            Uri chunk_uri(chunk_url);
            DavixError * put_err = NULL;
            PutRequest put(iocontext._context, chunk_uri, &put_err);
            checkDavixError(&put_err);
            RequestParams put_params(iocontext._reqparams);
            put_params.addHeader("Destination", destination);
            put_params.addHeader("OC-Total-Length", total_str);
            put.setParameters(put_params);
            put.setRequestBody(&buffer[0], static_cast<dav_size_t>(n));
            put.executeRequest(&put_err);
            checkRequest(put, &put_err, "Nextcloud chunk PUT error: ");

            remaining -= static_cast<dav_size_t>(n);
            part++;
        }

        const std::string file_url = nextcloudJoinUrl(collection_url, ".file");
        Uri file_uri(file_url);
        DavixError * move_err = NULL;
        HttpRequest move(iocontext._context, file_uri, &move_err);
        checkDavixError(&move_err);
        RequestParams move_params(iocontext._reqparams);
        move_params.addHeader("Destination", destination);
        move_params.addHeader("OC-Total-Length", total_str);
        move_params.addHeader("X-OC-Mtime", nextcloudMtimeString(effectiveMtime(iocontext)));
        move.setParameters(move_params);
        move.setRequestMethod("MOVE");
        move.executeRequest(&move_err);
        checkRequest(move, &move_err, "Nextcloud MOVE .file error: ");
        cacheFromRequest(iocontext, move);
    } catch (...) {
        abortUpload(iocontext, collection_url);
        throw;
    }

    return provider.getSize();
}

}
