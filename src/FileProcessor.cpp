#include "FileProcessor.hpp"
#include <iostream>
#include <thread>
#include <chrono>

FileProcessor::FileProcessor(const std::string& file, bool withMutex)
    : filename(file), useMutex(withMutex) {
    
    if (useMutex) {
        fileMutex = new std::mutex();
        std::cout << "[FileProcessor] Created WITH mutex protection" << std::endl;
    } else {
        fileMutex = nullptr;
        std::cout << "[FileProcessor] Created WITHOUT mutex (UNSAFE!)" << std::endl;
    }
    
    clearFile();
}

FileProcessor::~FileProcessor() {
    if (fileMutex) {
        delete fileMutex;
        std::cout << "[FileProcessor] Destroyed (mutex cleaned up)" << std::endl;
    } else {
        std::cout << "[FileProcessor] Destroyed" << std::endl;
    }
}

void FileProcessor::writeToFile(const std::string& data, int threadId) {
    if (useMutex && fileMutex) {
        // SAFE: Lock mutex before accessing file
        std::lock_guard<std::mutex> lock(*fileMutex);
        
        std::ofstream file(filename, std::ios::app);
        if (file.is_open()) {
            file << "[Thread-" << threadId << "] " << data << std::endl;
            file.close();
        }
        
        std::cout << "[Thread-" << threadId << "] Wrote with mutex: " << data << std::endl;
        
    } else {
        // UNSAFE: No synchronization - possible data corruption
        std::ofstream file(filename, std::ios::app);
        if (file.is_open()) {
            // Simulate some processing time to increase chance of race condition
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            
            file << "[Thread-" << threadId << "] " << data << std::endl;
            file.close();
        }
        
        std::cout << "[Thread-" << threadId << "] Wrote WITHOUT mutex: " << data << std::endl;
    }
}

std::string FileProcessor::readFromFile() {
    std::string content;
    
    if (useMutex && fileMutex) {
        // SAFE: Lock mutex before reading
        std::lock_guard<std::mutex> lock(*fileMutex);
        
        std::ifstream file(filename);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                content += line + "\n";
            }
            file.close();
        }
        
    } else {
        // UNSAFE: No synchronization
        std::ifstream file(filename);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                content += line + "\n";
            }
            file.close();
        }
    }
    
    return content;
}

void FileProcessor::clearFile() {
    std::ofstream file(filename, std::ios::trunc);
    file.close();
}