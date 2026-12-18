/*
 * This File is part of Davix, The IO library for HTTP based protocols
 * Copyright (C) CERN 2013
 * Author: Adrien Devresse <adrien.devresse@cern.ch>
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

#include <davix_internal.hpp>
#include <davixcontext.hpp>

#include <utils/stringutils.hpp>
#include <utils/davix_uri.hpp>
#include <utils/davix_env_variables.hpp>
#include <modules/modules_profiles.hpp>
#include <backend/SessionFactory.hpp>
#include <davix_context_internal.hpp>
#include <core/RedirectionResolver.hpp>

#include <curl/curl.h>

#include <set>
#include <map>
#include <mutex>
#include <atomic>
#include <cstdint>

namespace Davix{

struct LibPath;


static LibPath lib_path;


static bool redirCachingDisabled(){
    return EnvUtils::getDisableRedirectCachingFlag();
}

static std::atomic<uint64_t> posix_dev_seq{1};

static uint64_t nextPosixDev() {
    uint64_t id = posix_dev_seq.fetch_add(1, std::memory_order_relaxed);
    if (id == 0)
        id = posix_dev_seq.fetch_add(1, std::memory_order_relaxed);
    return id;
}

///  Implementation f the core logic in davix
struct ContextInternal
{
    ContextInternal():
        _fsess(new SessionFactory()),
        _redirectionResolver(new RedirectionResolver(!redirCachingDisabled())),
        _hook_list(),
        _nc_detect_lock(),
        _nc_detect(),
        _posix_dev(nextPosixDev())
    {
            DAVIX_SLOG(DAVIX_LOG_DEBUG, DAVIX_LOG_CORE, "libdavix path {}, version: {}", getLibPath(), version());
    }

    ContextInternal(const ContextInternal & orig) :
        _fsess(new SessionFactory()),
        _redirectionResolver(new RedirectionResolver(!redirCachingDisabled())),
        _hook_list(orig._hook_list),
        _nc_detect_lock(),
        _nc_detect(),
        _posix_dev(orig._posix_dev)
    {
        std::lock_guard<std::mutex> lock(orig._nc_detect_lock);
        _nc_detect = orig._nc_detect;
    }

    virtual ~ContextInternal(){}

    // implementation of getSessionFactory
    inline SessionFactory* getSessionFactory(){
         return _fsess.get();
    }

    inline RedirectionResolver* getRedirectionResolver() {
        return _redirectionResolver.get();
    }

    std::unique_ptr<SessionFactory>  _fsess;
    std::unique_ptr<RedirectionResolver> _redirectionResolver;
    HookList _hook_list;

    mutable std::mutex _nc_detect_lock;
    std::map<std::string, int> _nc_detect;
    uint64_t _posix_dev;
};

///////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////


Context::Context() :
    _intern(new ContextInternal())
{
}

Context::Context(const Context &c) :
    _intern(new ContextInternal(*(c._intern))){
}

Context & Context::operator=(const Context & c){
    if( this != &c ){
        if( _intern != NULL)
            delete _intern;
        _intern = new ContextInternal(*(c._intern));
    }
    return *this;
}

Context::~Context(){
    delete _intern;
}

Context* Context::clone(){
    return new Context(*this);
}


void Context::setSessionCaching(bool caching){
    _intern->_fsess->setSessionCaching(caching);
}

bool Context::getSessionCaching() const{
    return _intern->_fsess->getSessionCaching();
}

void Context::clearCache() {
  _intern->_fsess.reset(new SessionFactory());
}

HttpRequest* Context::createRequest(const std::string & url, DavixError** err){
    return new HttpRequest(*this, Uri(url), err);
}


HttpRequest* Context::createRequest(const Uri &uri, DavixError **err){
    return new HttpRequest(*this, uri, err);
}


void Context::loadModule(const std::string &name){
    if( StrUtil::compare_ncase("grid",name) == 0){
        loadGridProfile(*this);
        return;
    }
    DAVIX_SLOG(DAVIX_LOG_WARNING, DAVIX_LOG_CORE, "No module named {} found", name);
}

HookList & Context::getHookList(){
    return _intern->_hook_list;
}

SessionFactory& ContextExplorer::SessionFactoryFromContext(Context & c){
    return *(c._intern->getSessionFactory());
}

RedirectionResolver & ContextExplorer::RedirectionResolverFromContext(Context &c) {
    return *c._intern->getRedirectionResolver();
}

void ContextExplorer::cacheNextcloudHost(Context & c, const std::string & host_key, bool is_nc) {
    if (host_key.empty())
        return;
    std::lock_guard<std::mutex> lock(c._intern->_nc_detect_lock);
    c._intern->_nc_detect[host_key] = is_nc ? 1 : -1;
}

int ContextExplorer::lookupNextcloudHost(Context & c, const std::string & host_key) {
    if (host_key.empty())
        return 0;
    std::lock_guard<std::mutex> lock(c._intern->_nc_detect_lock);
    std::map<std::string, int>::const_iterator it = c._intern->_nc_detect.find(host_key);
    if (it == c._intern->_nc_detect.end())
        return 0;
    return it->second;
}

dev_t ContextExplorer::posixDev(Context & c) {
    dev_t d = static_cast<dev_t>(c._intern->_posix_dev);
    return d == 0 ? static_cast<dev_t>(1) : d;
}

LibPath::LibPath(){
    Dl_info shared_lib_infos;

    // do an address resolution on a local function
    // get this resolution to determine davix shared library path at runtime
    if( dladdr((void*) &version, &shared_lib_infos) != 0){
        path = shared_lib_infos.dli_fname;
    }

}

const std::string & version(){
    static const std::string _version = DAVIX_VERSION_STRING;
    return _version;
}

const std::string backendRuntimeVersion() {
    curl_version_info_data *data = curl_version_info(CURLVERSION_NOW);

    std::ostringstream ss;
    ss << data->version << " " << data->ssl_version;

    return ss.str();
}

const std::string backendHeadersVersion() {
    std::ostringstream ss;
    ss << LIBCURL_VERSION;

    return ss.str();
}


const std::string & getLibPath(){
    return lib_path.path;
}


} // End Davix
