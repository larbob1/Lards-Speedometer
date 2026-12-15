#pragma once
#include "runtime_preferences.hpp"
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>
#include <cstdint>

namespace lards_speedo {
// Host-neutral filesystem executor. One outstanding request/result, no host
// calls and no filesystem work under the mailbox mutex. Owner must stop and
// join on a normal thread before DLL teardown (never under the loader lock).
// Not yet activated by the ModSDK adapter.
class IoWorker {
public:
    enum class Kind {save,refresh};
    struct Request {
        Kind kind;
        std::uint64_t id;
        Preferences preferences{};
    };
    struct Result {
        Kind kind;
        std::uint64_t id;
        bool saved=false;
        CatalogStatus status=CatalogStatus::io_error;
        ThemeCatalog catalog{};
    };
    explicit IoWorker(std::filesystem::path root):root_(std::move(root)),thread_([this]{run();}){}
    ~IoWorker(){stop();}
    IoWorker(const IoWorker&)=delete;
    IoWorker& operator=(const IoWorker&)=delete;
    // A rejected submission leaves ownership of the request with the caller.
    bool try_submit(const Request& request){
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        if(!lock.owns_lock()||stopping_||busy_)return false;
        pending_=request;
        busy_=true;
        lock.unlock();
        wake_.notify_one();
        return true;
    }
    std::optional<Result> try_take(){
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        if(!lock.owns_lock()||!complete_)return std::nullopt;
        auto result=std::move(complete_);
        complete_.reset();
        busy_=false;
        return result;
    }
    // Single owner, outside loader lock; drains an accepted request.
    void stop(){
        {std::lock_guard<std::mutex> lock(mutex_);stopping_=true;}
        wake_.notify_one();
        if(thread_.joinable())thread_.join();
    }
private:
    void run(){
        for(;;){
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock,[this]{return stopping_||pending_.has_value();});
            if(!pending_)return;
            auto request=std::move(*pending_);
            pending_.reset();
            lock.unlock();
            Result result{request.kind,request.id};
            try{
                if(request.kind==Kind::save)
                    result.saved=save_runtime_preferences(root_,request.preferences);
                else result.status=result.catalog.refresh(root_/"themes");
            }catch(...){
                result.saved=false;
                result.status=CatalogStatus::io_error;
            }
            lock.lock();
            complete_.emplace(std::move(result));
        }
    }
    const std::filesystem::path root_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::optional<Request> pending_;
    std::optional<Result> complete_;
    bool busy_=false,stopping_=false;
    std::thread thread_; // last: all shared state initialized before start
};
}
