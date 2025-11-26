#include "Logger.hpp"
#include "DatabaseCache.hpp"
#include "FileProcessor.hpp"
#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>

// PART 1: SMART POINTERS (unique_ptr and shared_ptr)
void demonstrateUniquePtr() {
    std::cout << "\n=== UNIQUE_PTR DEMONSTRATION ===" << std::endl;
    std::cout << "Use case: Application logging system" << std::endl;
    std::cout << "Why unique_ptr: Only ONE logger should write to file\n" << std::endl;
    
    // Create logger with exclusive ownership
    auto logger1 = createLogger("app.log");
    logger1->log("Application started");
    logger1->log("Processing request #1");
    
    std::cout << "\nTransferring ownership to subsystem..." << std::endl;
    auto logger2 = std::move(logger1);  // Move ownership
    
    std::cout << "logger1 is now empty: " << (logger1 ? "no" : "yes") << std::endl;
    std::cout << "logger2 owns the logger: " << (logger2 ? "yes" : "no") << std::endl;
    
    logger2->log("Ownership transferred");
    logger2->log("Request completed");
    
    // Attempting to copy would cause compilation error:
    // auto logger3 = logger2;  // ERROR: copy constructor deleted
}

void demonstrateSharedPtr() {
    std::cout << "\n\n=== SHARED_PTR DEMONSTRATION ===" << std::endl;
    std::cout << "Use case: Database cache shared by multiple components" << std::endl;
    std::cout << "Why shared_ptr: Multiple users need same cached data\n" << std::endl;
    
    DatabaseCache cache;
    
    std::cout << "\n--- UI Component requesting data ---" << std::endl;
    auto uiData = cache.query(101);
    std::cout << "UI using data: " << uiData->getData() << std::endl;
    
    std::cout << "\n--- Background Processor requesting SAME data ---" << std::endl;
    auto processorData = cache.query(101);  
    std::cout << "Processor using data: " << processorData->getData() << std::endl;
    
    std::cout << "\n--- Report Generator requesting SAME data ---" << std::endl;
    auto reportData = cache.query(101);  
    std::cout << "Report using data: " << reportData->getData() << std::endl;
    
    cache.displayCacheStatus();
    
    std::cout << "All three components share the SAME object in memory" << std::endl;
    std::cout << "Reference count = 4 (3 users + 1 in cache)" << std::endl;
    
    std::cout << "\n--- UI Component releases data ---" << std::endl;
    uiData.reset();  
    cache.displayCacheStatus();
    
    std::cout << "--- Processor releases data ---" << std::endl;
    processorData.reset();
    cache.displayCacheStatus();
    
    std::cout << "Data still alive because Report still holds reference" << std::endl;
    std::cout << "Object deleted only when ALL references are gone\n" << std::endl;
}

// unique_ptr vs shared_ptr (why they are not interchangeable):
// - shared_ptr = multiple owners (e.g., cached DB data used by UI + worker + reports).
//   unique_ptr cannot be copied → only one component could use the data.
// - unique_ptr = exclusive ownership (e.g., Logger must be the ONLY writer).
//   shared_ptr would allow multiple loggers → conflicting writes + corrupted file.
// Conclusion: shared_ptr for shared access; unique_ptr for exclusive resources.


// PART 2: MULTITHREADING WITH MUTEX

// Global log entry ID generator (simulates real-world request/log IDs)
int g_nextLogId = 1;
std::mutex g_logIdMutex;

// Heavy workload: write multiple lines with calculations
void heavyWriterThread(const std::string& filename, bool useMutex, std::mutex* mtx, 
                       int threadId, int numOperations) {
    for (int i = 0; i < numOperations; ++i) {
        int logId;
        if (useMutex) {
            // protect ID generation with mutex
            std::lock_guard<std::mutex> idLock(g_logIdMutex);
            logId = g_nextLogId++;
        } else {
            // no synchronization, data race on g_nextLogId, can cause duplicate / skipped IDs
            logId = g_nextLogId++;   
        }
        
        std::stringstream ss;
        
        // Simulate data processing
        int result = 0;
        for (int j = 0; j < 100; ++j) {
            result += (threadId * i * j) % 1000;
        }
        
        // Create multi-line entry
        ss << "=== Thread-" << threadId << " Entry " << i << " ===" << std::endl;
        ss << "LogEntryID: " << logId << std::endl;
        ss << "Timestamp: " << std::chrono::system_clock::now().time_since_epoch().count() << std::endl;
        // ss << "Computation result: " << result << std::endl;
        ss << "Data: ";
        for (int k = 0; k < 10; ++k) {
            ss << (threadId * 1000 + i * 10 + k) << " ";
        }
        ss << std::endl;
        ss << "--- End Entry ---" << std::endl << std::endl;
        
        std::string data = ss.str();
        
        if (useMutex && mtx) {
            // WITH MUTEX: Safe access
            std::lock_guard<std::mutex> lock(*mtx);
            std::ofstream file(filename, std::ios::app);
            if (file.is_open()) {
                file << data;
            }
        } else {
            // WITHOUT MUTEX: Unsafe access
            std::ofstream file(filename, std::ios::app);
            if (file.is_open()) {
                // Simulate processing time to increase race condition probability
                std::this_thread::sleep_for(std::chrono::microseconds(100));
                file << data;
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void demonstrateWithoutMutex() {
    std::cout << "\n=== MULTITHREADING WITHOUT MUTEX (UNSAFE) ===" << std::endl;
    std::cout << "Scenario: 5 threads, 200 entries each, NO synchronization\n" << std::endl;
    
    const std::string filename = "output_unsafe.txt";
    std::ofstream clearFile(filename, std::ios::trunc);
    clearFile.close();
    
    g_nextLogId = 1;  // reset global ID

    const int numThreads = 5;
    const int opsPerThread = 200;
    
    std::cout << "Starting threads (global LogEntryID without sync)..." << std::endl;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> threads;
    for (int i = 1; i <= numThreads; ++i) {
        threads.emplace_back(heavyWriterThread, filename, false, nullptr, i, opsPerThread);
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    int expectedEntries = numThreads * opsPerThread;
    
    std::cout << "\n[RESULTS - WITHOUT MUTEX]" << std::endl;
    std::cout << "Execution time: " << duration.count() << " ms" << std::endl;
    std::cout << "Expected number of unique LogEntryID values: " << expectedEntries << std::endl;
    std::cout << "g_nextLogId final value: " << g_nextLogId << " (should be " 
              << expectedEntries + 1 << " if all IDs were used)" << std::endl;
}

void demonstrateWithMutex() {
    std::cout << "\n\n=== MULTITHREADING WITH MUTEX (SAFE) ===" << std::endl;
    std::cout << "Scenario: 5 threads, 200 entries each, WITH mutex synchronization\n" << std::endl;
    
    const std::string filename = "output_safe.txt";
    std::ofstream clearFile(filename, std::ios::trunc);
    clearFile.close();
    
    std::mutex fileMutex;
    g_nextLogId = 1;  // reset global ID
    
    const int numThreads = 5;
    const int opsPerThread = 200;
    
    std::cout << "Starting threads (global LogEntryID WITH sync)..." << std::endl;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> threads;
    for (int i = 1; i <= numThreads; ++i) {
        threads.emplace_back(heavyWriterThread, filename, true, &fileMutex, i, opsPerThread);
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    int expectedEntries = numThreads * opsPerThread;
    
    std::cout << "\n[RESULTS - WITH MUTEX]" << std::endl;
    std::cout << "Execution time: " << duration.count() << " ms" << std::endl;
    std::cout << "Expected number of unique LogEntryID values: " << expectedEntries << std::endl;
    std::cout << "g_nextLogId final value: " << g_nextLogId << " (should be " 
              << expectedEntries + 1 << " and will be, with proper locking)" << std::endl;
}

// Main
int main() {
    std::cout << "PART 1: Smart Pointers" << std::endl;
    
    try {
        // Part 1: Smart Pointers
        demonstrateUniquePtr();
        demonstrateSharedPtr();
        
        std::cout << "\nPART 2: Multithreading & Synchronization" << std::endl;
        
        // Part 2: Multithreading
        demonstrateWithoutMutex();
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        demonstrateWithMutex();
        std::this_thread::sleep_for(std::chrono::seconds(1));

        std::cout << "\n\nAll demonstrations completed!" << std::endl;
        
        std::cout << "\nGenerated files:" << std::endl;
        std::cout << "- app.log (Logger output)" << std::endl;
        std::cout << "- output_unsafe.txt (without mutex - corrupted data)" << std::endl;
        std::cout << "- output_safe.txt (with mutex - clean output)" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}