#ifndef FILEPROCESSOR_HPP
#define FILEPROCESSOR_HPP

#include <string>
#include <mutex>
#include <fstream>

/**
 * FileProcessor - Demonstrates multithreading with and without mutex
 * 
 * Scenario: Multiple threads reading/writing to shared file
 * - WITHOUT mutex: Data corruption, interleaved writes, race conditions
 * - WITH mutex: Clean, ordered access to file
 */
class FileProcessor {
private:
    std::string filename;
    std::mutex* fileMutex;  // Optional mutex for synchronized access
    bool useMutex;
    
public:
    FileProcessor(const std::string& file, bool withMutex);
    ~FileProcessor();
    
    void writeToFile(const std::string& data, int threadId);
    std::string readFromFile();
    
    void clearFile();
};

#endif // FILEPROCESSOR_HPP