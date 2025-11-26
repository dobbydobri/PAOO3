#include "DatabaseCache.hpp"
#include <sstream>

std::shared_ptr<CachedData> DatabaseCache::query(int queryId) {
    auto it = cache.find(queryId);
    
    if (it != cache.end()) {
        std::cout << "[DatabaseCache] Cache HIT for query " << queryId 
                  << " (refCount: " << it->second.use_count() << ")" << std::endl;
        return it->second;  // Return existing shared_ptr (increments refCount)
    }
    
    // Simulate expensive database query
    std::cout << "[DatabaseCache] Cache MISS - querying database for " << queryId << std::endl;
    std::stringstream ss;
    ss << "Result_" << queryId;
    
    auto newData = std::make_shared<CachedData>(ss.str(), queryId);
    cache[queryId] = newData;
    
    std::cout << "[DatabaseCache] Cached query " << queryId 
              << " (refCount: " << newData.use_count() << ")" << std::endl;
    
    return newData;
}

void DatabaseCache::displayCacheStatus() const {
    std::cout << "\n[DatabaseCache] Current cache status:" << std::endl;
    for (const auto& entry : cache) {
        std::cout << "  Query " << entry.first 
                  << ": refCount = " << entry.second.use_count()
                  << ", data = " << entry.second->getData() << std::endl;
    }
    std::cout << std::endl;
}