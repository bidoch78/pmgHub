#include <pmgHubStorage.hpp>
#include <LittleFS.h>

namespace pmgHub {

    storage::storage() {
        
        _webReady = _webFS.begin(false, "/web", 10, "web");
        if (!_webReady) {
            Serial.println("Failed to mount web filesystem");
        }
        else {
            //Clean
            cleanupTmpFiles(_webFS, "/");
        }

        _dataReady = _dataFS.begin(true, "/storage", 10, "storage");
        if (!_dataReady) {
            Serial.println("Failed to mount storage filesystem");
        }
        else {
            //Clean
            cleanupTmpFiles(_dataFS, "/");
        }

    }

    fs::LittleFSFS& storage::getWebFS() { return _webFS; }
    fs::LittleFSFS& storage::getDataFS() { return _dataFS; } 

    bool storage::isWebReady() const { return _webReady; }
    bool storage::isDataReady() const { return _dataReady; }

    storageWriteFile storage::getWebFile(const char* filename) { return storageWriteFile(_webFS, _webReady, filename); }
    storageWriteFile storage::getDataFile(const char* filename) { return storageWriteFile(_dataFS, _dataReady, filename); }

    //////////////////////
    //////////////////////

    storageWriteFile::storageWriteFile(fs::LittleFSFS& fs, bool fsIsReady, const char* filename): _fs(fs), _fsIsReady(fsIsReady), _filename(filename) {
        if (_filename.empty()) { _error = FSerror::FILENAMEERROR; return; } 
        if (!fsIsReady) { _error = FSerror::FILESYSTEMISNOTREADY; return; }
        _tmpFileName = _filename + ".tmp";
    }

    storageWriteFile::~storageWriteFile() { abort(); }   

    bool storageWriteFile::open() {

        if (_error != FSerror::NOERROR) return false;

        if (_isOpen) return false;

        _file = _fs.open(_tmpFileName.c_str(), "w");

        if (!_file) { _error = FSerror::OPENFILEERROR; return false; }

        _isOpen = true;

        return true;

    }

    size_t storageWriteFile::write(const uint8_t* data, size_t size) {

        if (!_isOpen || _error != FSerror::NOERROR) return 0;

        size_t written = _file.write(data, size);

        if (written != size) _error = FSerror::WRITEFILEERROR;

        return written;
    }    

    bool storageWriteFile::close() {

        if (!_isOpen) return false;

        _file.flush();
        _file.close();

        _isOpen = false;

        if (_error != FSerror::NOERROR) {
            _fs.remove(_tmpFileName.c_str());
            return false;
        }

        if (!_fs.rename(_tmpFileName.c_str(), _filename.c_str())) {
            _error = FSerror::RENAMEFILEERROR;
            return false;
        }

        return true;        

    }

    void storageWriteFile::abort() {

        if (!_isOpen) return;

        _file.close();
        _isOpen = false;

        _fs.remove(_tmpFileName.c_str());        

    }

    fs::File& storageWriteFile::get() { return _file; }

    bool storageWriteFile::hasError() const { return _error != FSerror::NOERROR; }

    std::string storageWriteFile::getError() const {
        switch(_error) {
            case FSerror::NOERROR: return "no error";
            case FSerror::FILENAMEERROR: return "wrong filename";
            case FSerror::FILESYSTEMISNOTREADY: return "filesystem is not ready";
            case FSerror::RENAMEFILEERROR: return "error during renaming file";
            case FSerror::OPENFILEERROR: return "error during opening file";
            case FSerror::WRITEFILEERROR: return "error during writinf file";
            default: return "unexpected error";
        }
    }

    size_t storage::cleanupTmpFiles(fs::LittleFSFS& fs, const char* directory) {

        size_t removed = 0;

        fs::File root = fs.open(directory);

        if (!root || !root.isDirectory()) return 0;

        fs::File file = root.openNextFile();

        while (file) {

            std::string filename = file.path();

            if (file.isDirectory()) {
                file.close();
                //Call recursively
                removed += storage::cleanupTmpFiles(fs, filename.c_str());
            }
            else {
                bool isTmp = filename.size() >= 4 && filename.compare(filename.size() - 4, 4, ".tmp") == 0;
                file.close();
                if (isTmp && fs.remove(filename.c_str())) ++removed;
            }

            file = root.openNextFile();
        }

        root.close();
        return removed;

    }

}