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
#include <mutex>
#include <random>
#include <set>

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

// Global variables simulating a banking system
double g_accountBalance = 10000.0;  // Starting balance
int g_transactionId = 1000;         // Transaction ID counter
std::mutex g_balanceMutex;
std::mutex g_transactionIdMutex;

// Structure to represent a transaction
struct Transaction {
    int id;
    int atmId;
    std::string type;  // "DEPOSIT" or "WITHDRAWAL"
    double amount;
    double balanceBefore;
    double balanceAfter;
    std::string timestamp;
};

// Get current timestamp as string
std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    ss << "." << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

// Format transaction for logging
std::string formatTransaction(const Transaction& t) {
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2);
    ss << "----------------------------------------\n";
    ss << "Transaction ID: " << t.id << "\n";
    ss << "ATM ID: " << t.atmId << "\n";
    ss << "Type: " << t.type << "\n";
    ss << "Amount: $" << t.amount << "\n";
    ss << "Balance Before: $" << t.balanceBefore << "\n";
    ss << "Balance After: $" << t.balanceAfter << "\n";
    ss << "Timestamp: " << t.timestamp << "\n";
    ss << "----------------------------------------\n\n";
    return ss.str();
}

// Simulate ATM processing transactions
void atmSimulator(const std::string& filename, bool useMutex, std::mutex* fileMutex,
                  int atmId, int numTransactions) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> amountDist(50.0, 500.0);
    std::uniform_int_distribution<> typeDist(0, 1);
    
    for (int i = 0; i < numTransactions; ++i) {
        Transaction t;
        t.atmId = atmId;
        t.amount = std::round(amountDist(gen) * 100.0) / 100.0;
        t.type = (typeDist(gen) == 0) ? "WITHDRAWAL" : "DEPOSIT";
        t.timestamp = getCurrentTimestamp();
        
        if (useMutex) {
            // === WITH MUTEX: SAFE ===
            // Get transaction ID safely
            {
                std::lock_guard<std::mutex> idLock(g_transactionIdMutex);
                t.id = g_transactionId++;
            }
            
            // Process transaction safely
            {
                std::lock_guard<std::mutex> balanceLock(g_balanceMutex);
                t.balanceBefore = g_accountBalance;
                
                if (t.type == "DEPOSIT") {
                    g_accountBalance += t.amount;
                } else {
                    g_accountBalance -= t.amount;
                }
                
                t.balanceAfter = g_accountBalance;
            }
            
            // Write to file safely
            {
                std::lock_guard<std::mutex> fileLock(*fileMutex);
                std::ofstream file(filename, std::ios::app);
                if (file.is_open()) {
                    file << formatTransaction(t);
                }
            }
        } else {
            // === WITHOUT MUTEX: UNSAFE ===
            // Race condition on transaction ID
            t.id = g_transactionId++;
            
            // Race condition on balance reading and updating
            t.balanceBefore = g_accountBalance;
            
            // Simulate processing delay (makes race conditions more likely)
            std::this_thread::sleep_for(std::chrono::microseconds(50));
            
            if (t.type == "DEPOSIT") {
                g_accountBalance += t.amount;
            } else {
                g_accountBalance -= t.amount;
            }
            
            t.balanceAfter = g_accountBalance;
            
            // Race condition on file writing
            std::ofstream file(filename, std::ios::app);
            if (file.is_open()) {
                file << formatTransaction(t);
            }
        }
        
        // Simulate time between transactions
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

// Analyze the log file to detect issues
void analyzeLogFile(const std::string& filename, int expectedTransactions, 
                    double initialBalance, bool shouldBeSafe) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "Could not open " << filename << " for analysis.\n";
        return;
    }
    
    std::set<int> transactionIds;
    double calculatedBalance = initialBalance;
    int transactionCount = 0;
    std::string line;
    
    Transaction current;
    while (std::getline(file, line)) {
        if (line.find("Transaction ID: ") != std::string::npos) {
            current.id = std::stoi(line.substr(16));
            transactionIds.insert(current.id);
            transactionCount++;
        } else if (line.find("Type: ") != std::string::npos) {
            current.type = line.substr(6);
        } else if (line.find("Amount: $") != std::string::npos) {
            current.amount = std::stod(line.substr(9));
            
            if (current.type == "DEPOSIT") {
                calculatedBalance += current.amount;
            } else {
                calculatedBalance -= current.amount;
            }
        }
    }
    
    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "ANALYSIS: " << (shouldBeSafe ? "WITH MUTEX" : "WITHOUT MUTEX") << "\n";
    std::cout << std::string(50, '=') << "\n";
    std::cout << "Expected transactions: " << expectedTransactions << "\n";
    std::cout << "Transactions found: " << transactionCount << "\n";
    std::cout << "Unique transaction IDs: " << transactionIds.size() << "\n";
    
    if (transactionCount != static_cast<int>(transactionIds.size())) {
        std::cout << "⚠️  DUPLICATE TRANSACTION IDs DETECTED!\n";
        std::cout << "   Lost " << (transactionCount - transactionIds.size()) << " unique IDs\n";
    } else {
        std::cout << "✓  All transaction IDs are unique\n";
    }
    
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\nBalance verification:\n";
    std::cout << "Initial balance: $" << initialBalance << "\n";
    std::cout << "Calculated balance (from transactions): $" << calculatedBalance << "\n";
    std::cout << "Final g_accountBalance: $" << g_accountBalance << "\n";
    
    double difference = std::abs(calculatedBalance - g_accountBalance);
    if (difference > 0.01) {
        std::cout << "⚠️  BALANCE MISMATCH! Difference: $" << difference << "\n";
        std::cout << "   This indicates race conditions on balance updates!\n";
    } else {
        std::cout << "✓  Balance is consistent\n";
    }
}

void demonstrateWithoutMutex() {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "DEMONSTRATION: BANK SYSTEM WITHOUT MUTEX (UNSAFE)\n";
    std::cout << std::string(60, '=') << "\n";
    std::cout << "Simulating 4 ATMs processing 50 transactions each...\n";
    std::cout << "Initial account balance: $10,000.00\n\n";
    
    const std::string filename = "bank_unsafe.log";
    std::ofstream clearFile(filename, std::ios::trunc);
    clearFile << "BANK TRANSACTION LOG - WITHOUT MUTEX PROTECTION\n";
    clearFile << "WARNING: This log may contain race conditions!\n\n";
    clearFile.close();
    
    g_accountBalance = 10000.0;
    g_transactionId = 1000;
    
    const int numAtms = 4;
    const int transactionsPerAtm = 50;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> atms;
    for (int i = 1; i <= numAtms; ++i) {
        atms.emplace_back(atmSimulator, filename, false, nullptr, i, transactionsPerAtm);
    }
    
    for (auto& atm : atms) {
        atm.join();
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "Processing completed in " << duration.count() << " ms\n";
    analyzeLogFile(filename, numAtms * transactionsPerAtm, 10000.0, false);
}

void demonstrateWithMutex() {
    std::cout << "\n\n" << std::string(60, '=') << "\n";
    std::cout << "DEMONSTRATION: BANK SYSTEM WITH MUTEX (SAFE)\n";
    std::cout << std::string(60, '=') << "\n";
    std::cout << "Simulating 4 ATMs processing 50 transactions each...\n";
    std::cout << "Initial account balance: $10,000.00\n\n";
    
    const std::string filename = "bank_safe.log";
    std::ofstream clearFile(filename, std::ios::trunc);
    clearFile << "BANK TRANSACTION LOG - WITH MUTEX PROTECTION\n";
    clearFile << "All operations are thread-safe!\n\n";
    clearFile.close();
    
    std::mutex fileMutex;
    g_accountBalance = 10000.0;
    g_transactionId = 1000;
    
    const int numAtms = 4;
    const int transactionsPerAtm = 50;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> atms;
    for (int i = 1; i <= numAtms; ++i) {
        atms.emplace_back(atmSimulator, filename, true, &fileMutex, i, transactionsPerAtm);
    }
    
    for (auto& atm : atms) {
        atm.join();
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "Processing completed in " << duration.count() << " ms\n";
    analyzeLogFile(filename, numAtms * transactionsPerAtm, 10000.0, true);
}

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
        
        std::cout << "\n\n" << std::string(60, '=') << "\n";
        std::cout << "SUMMARY\n";
        std::cout << std::string(60, '=') << "\n";
        std::cout << "Two log files have been generated:\n";
        std::cout << "1. bank_unsafe.log - Shows race conditions and data corruption\n";
        std::cout << "2. bank_safe.log   - Shows proper synchronization\n\n";
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}