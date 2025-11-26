#ifndef DATABASECACHE_HPP
#define DATABASECACHE_HPP

#include <string>
#include <map>
#include <memory>
#include <iostream>

/**
 * CachedData - Simulates expensive database query result
 */
class CachedData {
private:
    std::string data;
    int queryId;
    
public:
    CachedData(const std::string& d, int id) : data(d), queryId(id) {
        std::cout << "  [CachedData] Created: Query " << queryId 
                  << " (data: " << data << ")" << std::endl;
    }
    
    ~CachedData() {
        std::cout << "  [CachedData] Destroyed: Query " << queryId << std::endl;
    }
    
    const std::string& getData() const { return data; }
    int getId() const { return queryId; }
};

/**
 * DatabaseCache - Real-life example for shared_ptr
 * 
 * Use case: Multiple components need access to cached query results
 * - UI needs to display data
 * - Background processor needs same data
 * - Report generator needs same data
 * - All share SAME cached data (avoid re-querying database)
 * 
 * Why shared_ptr?
 * - Multiple owners need access to same cache entry
 * - Cache deleted only when ALL users are done
 * - Cannot use unique_ptr (need multiple simultaneous access)
 */
class DatabaseCache {
private:
    std::map<int, std::shared_ptr<CachedData>> cache;
    
public:
    DatabaseCache() {
        std::cout << "[DatabaseCache] Created" << std::endl;
    }
    
    ~DatabaseCache() {
        std::cout << "[DatabaseCache] Destroyed (cached items: " 
                  << cache.size() << ")" << std::endl;
    }
    
    // Returns shared_ptr - multiple users can hold reference
    std::shared_ptr<CachedData> query(int queryId);
    
    void displayCacheStatus() const;
    size_t getCacheSize() const { return cache.size(); }
};

#endif // DATABASECACHE_HPP