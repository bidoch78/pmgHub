#pragma once

#include <LittleFS.h>

namespace pmgHub {
    
    class storageWriteFile {

        public:

            enum class FSerror : uint8_t {
                NOERROR = 0,
                FILESYSTEMISNOTREADY = 1,
                FILENAMEERROR = 2,
                RENAMEFILEERROR = 3,
                WRITEFILEERROR = 4,
                OPENFILEERROR = 5,
                UNEXPECTEDERROR = 100
            };            

        private:

            fs::LittleFSFS& _fs;

            bool _fsIsReady;

            std::string _filename;
            std::string _tmpFileName;

            fs::File _file;
            
            FSerror _error = FSerror::NOERROR;

            bool _isOpen = false;

        public:

            storageWriteFile(fs::LittleFSFS& fs, bool fsIsReady, const char* filename);
            ~storageWriteFile();

            storageWriteFile(const storageWriteFile&) = delete;
            storageWriteFile& operator=(const storageWriteFile&) = delete;

            bool open();
            bool close();
            void abort();
            File& get();
            size_t write(const uint8_t* data, size_t size);
            bool hasError() const;
            std::string getError() const;

    };

    class storage {

        private:

            fs::LittleFSFS _webFS;
            fs::LittleFSFS _dataFS;

            bool _webReady = false;
            bool _dataReady = false;     

        public:

            storage();
            ~storage() = default;

            fs::LittleFSFS& getWebFS();
            fs::LittleFSFS& getDataFS();

            bool isWebReady() const;
            bool isDataReady() const;

            storageWriteFile getWebFile(const char* filename);
            storageWriteFile getDataFile(const char* filename);

            size_t cleanupTmpFiles(fs::LittleFSFS& fs, const char* directory);

    };

}